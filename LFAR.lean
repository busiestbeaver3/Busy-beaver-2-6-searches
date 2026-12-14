/-
  LFAR.lean -- soundness proof and certificate checker for the "learned FAR" decider (lfar, sweep L1_lfar).
  Lean 4, core library only (no Mathlib, no Batteries).

  STATUS: compiled with Lean 4.36.0 on AXLE (axle.axiommath.ai), 13 December 2026, without imports.
  Warnings only: the missing `Mathlib.Tactic` / default header (not needed), and `holdout17` using the
  extra `native_decide` axiom. `check_sound`, `never_halts`, `verifyCert_sound` and `neverHalts_of_mirror`
  drew no axiom or `sorry` warning.  The full certificate file has NOT yet been run through this checker.

  Run the checker over a certificate file:
      lean --run LFAR.lean holdouts_389503.txt L1_certificates.tsv
  (much faster if compiled: put it in a `lake` project as the executable's root.)

  What is proved:  `check M n delta R A = true  →  M never halts from the blank tape`.
  R (the NFA) and A (the accepting set) are computed by `saturate`, about which NOTHING is proved:
  `check` re-tests every closure condition on whatever `saturate` returns.
  Not covered by the proof: parsing of the machine and certificate strings, and (for `native_decide`
  or `--run`) the Lean compiler.
-/

namespace LFAR

abbrev Sym := Fin 6
abbrev St := Fin 2

/-- `some (write, moveRight, nextState)`; `none` is an undefined transition, i.e. halting. -/
abbrev TM := St → Sym → Option (Sym × Bool × St)

/-- `left` and `right` list the cells outwards from the head; cells beyond the lists are blank. -/
structure Config where
  left : List Sym
  head : Sym
  state : St
  right : List Sym

def step (M : TM) (c : Config) : Option Config :=
  match M c.state c.head with
  | none => none
  | some (w, true, q) => some ⟨w :: c.left, c.right.headD 0, q, c.right.tail⟩
  | some (w, false, q) => some ⟨c.left.tail, c.left.headD 0, q, w :: c.right⟩

def run (M : TM) : Nat → Config → Option Config
  | 0, c => some c
  | n+1, c =>
    match step M c with
    | none => none
    | some c' => run M n c'

def init : Config := ⟨[], 0, 0, []⟩

def NeverHalts (M : TM) : Prop := ∀ n, run M n init ≠ none

/- ------------------------------------------------------------------------------------------
   The abstract argument.  A DFA with states `0..n-1` reads the tape left of the head from the far
   end.  NFA states are `2*d+q` (DFA state d, head state q) plus `2*n` (HALT); `T s i j` is an NFA
   edge and `A` the states that accept when only blanks remain.
   ------------------------------------------------------------------------------------------ -/
structure Invariant (M : TM) where
  n : Nat
  delta : Nat → Sym → Nat
  T : Sym → Nat → Nat → Prop
  A : Nat → Prop
  n_pos : 0 < n
  delta_lt : ∀ d s, d < n → delta d s < n
  delta_zero : delta 0 0 = 0
  halt_acc : A (2*n)
  halt_loop : ∀ s, T s (2*n) (2*n)
  halt_edge : ∀ d q s, d < n → M q s = none → T s (2*d+q.val) (2*n)
  right_edge : ∀ d q s w q', d < n → M q s = some (w, true, q') →
    T s (2*d+q.val) (2*(delta d w)+q'.val)
  left_edge : ∀ d0 b q s w q' j k, d0 < n → M q s = some (w, false, q') →
    T b (2*d0+q'.val) j → T w j k → T s (2*(delta d0 b)+q.val) k
  blank : ∀ i j, T 0 i j → A j → A i
  start : ¬ A 0

variable {M : TM}

def dfa (I : Invariant M) : List Sym → Nat
  | [] => 0
  | s :: l => I.delta (dfa I l) s

theorem dfa_lt (I : Invariant M) (l : List Sym) : dfa I l < I.n := by
  induction l with
  | nil => exact I.n_pos
  | cons s l ih => exact I.delta_lt _ s ih

theorem dfa_split (I : Invariant M) (l : List Sym) :
    dfa I l = I.delta (dfa I l.tail) (l.headD 0) := by
  cases l with
  | nil => exact I.delta_zero.symm
  | cons s l => rfl

def Accp (I : Invariant M) : Nat → List Sym → Prop
  | i, [] => I.A i
  | i, s :: r => ∃ j, I.T s i j ∧ Accp I j r

theorem acc_cons (I : Invariant M) (i : Nat) (s : Sym) (r : List Sym) :
    Accp I i (s :: r) ↔ ∃ j, I.T s i j ∧ Accp I j r := Iff.rfl

theorem acc_halt (I : Invariant M) (r : List Sym) : Accp I (2*I.n) r := by
  induction r with
  | nil => exact I.halt_acc
  | cons s r ih => exact (acc_cons I _ _ _).mpr ⟨_, I.halt_loop s, ih⟩

/-- an explicit blank at the far end of the right side may be dropped -/
theorem acc_blank (I : Invariant M) (i : Nat) (r : List Sym)
    (h : Accp I i (r.headD 0 :: r.tail)) : Accp I i r := by
  cases r with
  | nil =>
    obtain ⟨j, hT, hj⟩ := (acc_cons I _ _ _).mp h
    exact I.blank _ _ hT hj
  | cons s r => exact h

def Accepts (I : Invariant M) (c : Config) : Prop :=
  Accp I (2 * dfa I c.left + c.state.val) (c.head :: c.right)

theorem accepts_of_halt (I : Invariant M) (c : Config) (h : step M c = none) : Accepts I c := by
  have hm : M c.state c.head = none := by
    cases hm : M c.state c.head with
    | none => rfl
    | some t =>
      obtain ⟨w, d, q⟩ := t
      cases d <;> simp [step, hm] at h
  exact (acc_cons I _ _ _).mpr ⟨_, I.halt_edge _ _ _ (dfa_lt I c.left) hm, acc_halt I c.right⟩

/-- acceptance is closed under predecessors -/
theorem accepts_back (I : Invariant M) (c c' : Config) (h : step M c = some c')
    (hc : Accepts I c') : Accepts I c := by
  obtain ⟨l, s, q, r⟩ := c
  cases hm : M q s with
  | none => simp [step, hm] at h
  | some t =>
    obtain ⟨w, d, q'⟩ := t
    cases d with
    | true =>
      have h' : step M ⟨l, s, q, r⟩ = some ⟨w :: l, r.headD 0, q', r.tail⟩ := by
        simp only [step, hm]
      rw [h'] at h
      injection h with h
      subst h
      have hedge := I.right_edge _ q s w q' (dfa_lt I l) hm
      have htail : Accp I (2 * I.delta (dfa I l) w + q'.val) r := acc_blank I _ r hc
      exact (acc_cons I _ _ _).mpr ⟨_, hedge, htail⟩
    | false =>
      have h' : step M ⟨l, s, q, r⟩ = some ⟨l.tail, l.headD 0, q', w :: r⟩ := by
        simp only [step, hm]
      rw [h'] at h
      injection h with h
      subst h
      have hc2 : Accp I (2 * dfa I l.tail + q'.val) (l.headD 0 :: w :: r) := hc
      obtain ⟨j, h1, hj⟩ := (acc_cons I _ _ _).mp hc2
      obtain ⟨k, h2, h3⟩ := (acc_cons I _ _ _).mp hj
      have hedge := I.left_edge _ _ q s w q' j k (dfa_lt I l.tail) hm h1 h2
      rw [← dfa_split I l] at hedge
      exact (acc_cons I _ _ _).mpr ⟨k, hedge, h3⟩

theorem accepts_of_run_none (I : Invariant M) :
    ∀ (n : Nat) (c : Config), run M n c = none → Accepts I c
  | 0, c, h => by simp [run] at h
  | n+1, c, h => by
    cases hs : step M c with
    | none => exact accepts_of_halt I c hs
    | some c' =>
      have h' : run M n c' = none := by simpa [run, hs] using h
      exact accepts_back I c c' hs (accepts_of_run_none I n c' h')

theorem never_halts (I : Invariant M) : NeverHalts M := by
  intro n h
  have ha : Accepts I init := accepts_of_run_none I n init h
  obtain ⟨j, hT, hj⟩ := (acc_cons I _ _ _).mp ha
  exact I.start (I.blank _ _ hT hj)

/- ---------------------------------------- mirror image ------------------------------------- -/
def mirrorTM (M : TM) : TM := fun q s => (M q s).map (fun t => (t.1, !t.2.1, t.2.2))

def Config.mirror (c : Config) : Config := ⟨c.right, c.head, c.state, c.left⟩

theorem step_mirror (M : TM) (c : Config) :
    step (mirrorTM M) c.mirror = (step M c).map Config.mirror := by
  obtain ⟨l, s, q, r⟩ := c
  cases hm : M q s with
  | none => simp [step, mirrorTM, Config.mirror, hm]
  | some t =>
    obtain ⟨w, d, q'⟩ := t
    cases d <;> simp [step, mirrorTM, Config.mirror, hm]

theorem run_mirror (M : TM) :
    ∀ (n : Nat) (c : Config), run (mirrorTM M) n c.mirror = (run M n c).map Config.mirror
  | 0, _ => rfl
  | n+1, c => by
    simp only [run]
    rw [step_mirror]
    cases step M c with
    | none => rfl
    | some c' => exact run_mirror M n c'

theorem neverHalts_of_mirror (M : TM) (H : NeverHalts (mirrorTM M)) : NeverHalts M := by
  intro n h
  apply H n
  have e := run_mirror M n init
  rw [h] at e
  exact e

/- ----------------------------------------- the checker ------------------------------------- -/
def syms : List Sym := [0, 1, 2, 3, 4, 5]
def states : List St := [0, 1]
theorem mem_syms : ∀ s : Sym, s ∈ syms := by decide
theorem mem_states : ∀ q : St, q ∈ states := by decide

def allBelow (n : Nat) (p : Nat → Bool) : Bool := (List.range n).all p

theorem allBelow_spec {n : Nat} {p : Nat → Bool} (h : allBelow n p = true) (i : Nat) (hi : i < n) :
    p i = true :=
  List.all_eq_true.mp h i (List.mem_range.mpr hi)

theorem allSym_spec {p : Sym → Bool} (h : syms.all p = true) (s : Sym) : p s = true :=
  List.all_eq_true.mp h s (mem_syms s)

theorem allSt_spec {p : St → Bool} (h : states.all p = true) (q : St) : p q = true :=
  List.all_eq_true.mp h q (mem_states q)

def subset (a b : Nat) : Bool := (a ||| b) == b

theorem subset_spec {a b k : Nat} (h : subset a b = true) (ha : a.testBit k = true) :
    b.testBit k = true := by
  have h' : a ||| b = b := by simpa [subset] using h
  rw [← h', Nat.testBit_or, ha, Bool.true_or]

/-- DFA table: `delta[d*6+s]` -/
def dl (delta : Array Nat) (d : Nat) (s : Sym) : Nat := delta.getD (d*6+s.val) 0

/-- NFA row: bit j of `row n R s i` says there is an edge i -s-> j -/
def row (n : Nat) (R : Array Nat) (s : Sym) (i : Nat) : Nat := R.getD (s.val*(2*n+1)+i) 0

def chkDelta (n : Nat) (delta : Array Nat) : Bool :=
  allBelow n (fun d => syms.all (fun s => decide (dl delta d s < n)))

def chkLoop (n : Nat) (R : Array Nat) : Bool :=
  syms.all (fun s => (row n R s (2*n)).testBit (2*n))

def chkCell (M : TM) (n : Nat) (delta R : Array Nat) (d : Nat) (q : St) (s : Sym) : Bool :=
  match M q s with
  | none => (row n R s (2*d+q.val)).testBit (2*n)
  | some (w, true, q') => (row n R s (2*d+q.val)).testBit (2*(dl delta d w)+q'.val)
  | some (w, false, q') =>
    syms.all (fun b => allBelow (2*n+1) (fun j =>
      !((row n R b (2*d+q'.val)).testBit j) ||
        subset (row n R w j) (row n R s (2*(dl delta d b)+q.val))))

def chkEdges (M : TM) (n : Nat) (delta R : Array Nat) : Bool :=
  allBelow n (fun d => states.all (fun q => syms.all (fun s => chkCell M n delta R d q s)))

def chkBlank (n : Nat) (R : Array Nat) (A : Nat) : Bool :=
  allBelow (2*n+1) (fun i => allBelow (2*n+1) (fun j =>
    !((row n R 0 i).testBit j && A.testBit j) || A.testBit i))

def check (M : TM) (n : Nat) (delta R : Array Nat) (A : Nat) : Bool :=
  decide (0 < n) && chkDelta n delta && (dl delta 0 0 == 0) && A.testBit (2*n) && chkLoop n R
    && chkEdges M n delta R && chkBlank n R A && !(A.testBit 0)

theorem check_sound (M : TM) (n : Nat) (delta R : Array Nat) (A : Nat)
    (h : check M n delta R A = true) : NeverHalts M := by
  simp only [check, Bool.and_eq_true] at h
  obtain ⟨⟨⟨⟨⟨⟨⟨h0, h1⟩, h2⟩, h3⟩, h4⟩, h5⟩, h6⟩, h7⟩ := h
  unfold chkDelta at h1
  unfold chkLoop at h4
  unfold chkEdges at h5
  unfold chkBlank at h6
  have hn : 0 < n := of_decide_eq_true h0
  have hlt : ∀ d s, d < n → dl delta d s < n := fun d s hd =>
    of_decide_eq_true (allSym_spec (allBelow_spec h1 d hd) s)
  have hcell : ∀ d q s, d < n → chkCell M n delta R d q s = true := fun d q s hd =>
    allSym_spec (allSt_spec (allBelow_spec h5 d hd) q) s
  refine never_halts (M := M)
    { n := n
      delta := dl delta
      T := fun s i j => i < 2*n+1 ∧ j < 2*n+1 ∧ (row n R s i).testBit j = true
      A := fun i => A.testBit i = true
      n_pos := hn
      delta_lt := hlt
      delta_zero := eq_of_beq h2
      halt_acc := h3
      halt_loop := ?loop
      halt_edge := ?halt
      right_edge := ?right
      left_edge := ?left
      blank := ?blank
      start := ?start }
  case loop =>
    intro s
    exact ⟨by omega, by omega, allSym_spec h4 s⟩
  case halt =>
    intro d q s hd hm
    have c := hcell d q s hd
    simp only [chkCell, hm] at c
    have := q.isLt
    exact ⟨by omega, by omega, c⟩
  case right =>
    intro d q s w q' hd hm
    have c := hcell d q s hd
    simp only [chkCell, hm] at c
    have := q.isLt
    have := q'.isLt
    have := hlt d w hd
    exact ⟨by omega, by omega, c⟩
  case left =>
    intro d0 b q s w q' j k hd hm hb hw
    have c := hcell d0 q s hd
    simp only [chkCell, hm] at c
    have c2 := allBelow_spec (allSym_spec c b) j hb.2.1
    have hsub : subset (row n R w j) (row n R s (2*(dl delta d0 b)+q.val)) = true := by
      simpa [hb.2.2] using c2
    have := q.isLt
    have := hlt d0 b hd
    exact ⟨by omega, hw.2.1, subset_spec hsub hw.2.2⟩
  case blank =>
    intro i j hT hA
    have c := allBelow_spec (allBelow_spec h6 i hT.1) j hT.2.1
    have hA' : A.testBit j = true := hA
    have hT' : (row n R 0 i).testBit j = true := hT.2.2
    simpa [hT', hA'] using c
  case start =>
    intro hA
    have hA' : A.testBit 0 = true := hA
    simp [hA'] at h7

/- ------------------------- untrusted search for the closed NFA (no proofs needed) ---------- -/
def saturate (M : TM) (n : Nat) (delta : Array Nat) : Array Nat × Nat := Id.run do
  let N := 2*n+1
  let H := 2*n
  let mut R : Array Nat := (List.replicate (6*N) 0).toArray
  for s in syms do
    R := R.set! (s.val*N+H) (1 <<< H)
  for d in [0:n] do
    for q in states do
      for s in syms do
        let idx := s.val*N + (2*d+q.val)
        match M q s with
        | none => R := R.set! idx (R.getD idx 0 ||| (1 <<< H))
        | some (w, true, q') => R := R.set! idx (R.getD idx 0 ||| (1 <<< (2*(dl delta d w)+q'.val)))
        | some (_, false, _) => pure ()
  let mut changed := true
  while changed do
    changed := false
    for d0 in [0:n] do
      for q in states do
        for s in syms do
          match M q s with
          | some (w, false, q') =>
            for b in syms do
              let mask := R.getD (b.val*N + (2*d0+q'.val)) 0
              let idx := s.val*N + (2*(dl delta d0 b)+q.val)
              let mut acc := R.getD idx 0
              for j in [0:N] do
                if mask.testBit j then
                  acc := acc ||| R.getD (w.val*N+j) 0
              if acc != R.getD idx 0 then
                R := R.set! idx acc
                changed := true
          | _ => pure ()
  let mut A : Nat := 1 <<< H
  let mut grow := true
  while grow do
    grow := false
    for i in [0:N] do
      if !(A.testBit i) && (R.getD i 0 &&& A) != 0 then
        A := A ||| (1 <<< i)
        grow := true
  return (R, A)

def verifyCert (M : TM) (mirror : Bool) (n : Nat) (delta : Array Nat) : Bool :=
  let M' := cond mirror (mirrorTM M) M
  let p := saturate M' n delta
  check M' n delta p.1 p.2

theorem verifyCert_sound (M : TM) (mirror : Bool) (n : Nat) (delta : Array Nat)
    (h : verifyCert M mirror n delta = true) : NeverHalts M := by
  cases mirror with
  | false => exact check_sound M n delta (saturate M n delta).1 (saturate M n delta).2 h
  | true =>
    exact neverHalts_of_mirror M (check_sound (mirrorTM M) n delta
      (saturate (mirrorTM M) n delta).1 (saturate (mirrorTM M) n delta).2 h)

/- --------------------------------------- parsing and main ---------------------------------- -/
/-- standard text format, e.g. `1RB3RA4LA0RB5RB4LB_2LA1RB4LA---5RB2LA` -/
def parseTM (s : String) : TM :=
  let a := s.toList.toArray
  fun q sym =>
    let p := q.val*19 + 3*sym.val
    let c0 := a.getD p '-'
    if c0 == '-' then none
    else some (⟨(c0.toNat - '0'.toNat) % 6, Nat.mod_lt _ (by decide)⟩,
               a.getD (p+1) 'R' == 'R',
               if a.getD (p+2) 'A' == 'A' then 0 else 1)

/-- `dfa=a.b.c.d.e.f|...` as a flat table -/
def parseDfa (s : String) : Array Nat :=
  ((s.splitOn "|").flatMap (fun r => (r.splitOn ".").map (fun x => x.toNat?.getD 0))).toArray

def field (info key : String) : String :=
  match (info.splitOn " ").find? (fun t => t.startsWith (key ++ "=")) with
  | some t => (t.splitOn "=").getD 1 ""
  | none => ""

/- Two of the machines as theorems (#17 and #43 of the earlier per-machine work). -/
theorem holdout17 : NeverHalts (parseTM "1RB3RA4LA0RB5RB4LB_2LA1RB4LA---5RB2LA") :=
  verifyCert_sound _ false 13
    (parseDfa "0.1.12.2.12.3|12.12.12.12.12.4|12.12.12.12.12.5|12.12.12.12.12.6|12.12.12.12.12.7|12.12.12.12.12.8|12.12.12.12.12.9|12.12.12.12.12.10|12.12.12.12.12.5|12.12.12.12.12.11|12.12.12.12.12.1|12.12.12.12.12.3|12.12.12.12.12.12")
    (by native_decide)

end LFAR

open LFAR in
def main (args : List String) : IO UInt32 := do
  match args with
  | [listFile, certFile] =>
    let machines := ((← IO.FS.readFile listFile).splitOn "\n").toArray
    let mut ok := 0
    let mut bad := 0
    for line in (← IO.FS.readFile certFile).splitOn "\n" do
      let f := line.splitOn "\t"
      if f.getD 1 "" == "N" then
        let mid := (f.getD 0 "").toNat?.getD 0
        let info := f.getD 4 ""
        let n := (field info "n").toNat?.getD 0
        let delta := parseDfa (field info "dfa")
        let M := parseTM (machines.getD mid "")
        if delta.size == n*6 && verifyCert M (field info "mirror" == "1") n delta then
          ok := ok + 1
        else
          bad := bad + 1
          IO.println s!"FAIL {mid}"
    IO.println s!"verified {ok}, failed {bad}"
    return (if bad == 0 then 0 else 1)
  | _ =>
    IO.println "usage: lean --run LFAR.lean holdouts.txt certificates.tsv"
    return 2
