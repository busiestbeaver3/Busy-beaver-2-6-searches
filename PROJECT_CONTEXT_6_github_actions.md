# PROJECT CONTEXT 6: GitHub Actions runbook for the BB(2,6) holdout campaign (general instructions)

**Document version 4.** Updated 28 Dec 2026 (v3 was 12 Dec 2026) against the repo and workflows as they stood after the u15 sweep and the two segment-chain confirmations. It adds to PROJECT_CONTEXT_4.md (the tmx accelerator suite) and the earlier contexts. A copy of this file also sits in the repo root: replace **both** copies (project and repo) when it changes.

## 0. MAINTENANCE RULE (read first)
This runbook describes a **process**, not one sweep. It must be kept true. **Update it whenever any of the following changes, in the same chat where the change is made, and re-save it to the project and the repo:**
- the repo URL, visibility, or the file names/layout in section 2;
- any workflow `.yml` in `.github/workflows/`: its `env:` keys, defaults, jobs, runner type, or trigger;
- any helper script's arguments or output files;
- the verification rules (section 4), engine source files (hash in `manifest.json`), or the known-answer gates;
- GitHub limits or behaviour that this document states (section 8);
- the way the user and Claude exchange files (section 7).

When updating: bump the version number, add one line to the change log (section 11), and edit the affected section. Do **not** put sweep-specific results in sections 1 to 10 (except the dated measurements in section 9, which are labelled as such); those go in the dated run log (section 12).
If a new chat finds that reality differs from this document (a file is missing, a workflow field has another name), **trust reality, tell the user, and propose the corrected text**.

## 1. What this is
- A public GitHub repo whose Actions work on the BB(2,6) holdout list (2 states, 6 symbols; list of 389,503 unique machines). Goal: decide machines (halt, or never-halt) and push simulation reach, with every decision independently confirmed.
- Division of labour: the **human** does the clicking on github.com (typically on an iPad) and attaches result files to the Claude chat. **Claude** has no network and no GitHub connector in the chat. Claude writes and tests code on a small sandbox (1 CPU, 4 GB, `gcc`, `python3`, no network, commands over 300 s are killed), prepares list files and edits, analyses results, and keeps this document current.
- Repo: **https://github.com/busiestbeaver3/Busy-beaver-2-6-searches** (public: unlimited Actions minutes on standard runners).
- Code format: bbchallenge. Rows joined by `_`, each entry `write digit, L or R, next state letter`; `---` = undefined transition = halt, step not counted; `xyZ` = explicit halt, step counted (supported by u13 and tmx; **not** by `gen_dsim.py`, section 2).
- **State of the campaign (28 Dec 2026):** 389,503 machines; **89,987 decided** (82,440 never-halt, 7,547 halt); **299,516 undecided** (current working list `2x6_holdouts_299516.txt.gz`). Longest verified halt: 3.6e19 steps. Details of how each was decided: section 5a.

## 2. Repo layout (flat, top level; never nest or rename)
| File | Role |
|---|---|
| `u13.c`, `blk.h`, `common.h`, `analyse.h` | engine **u13**: dense interned-id block macro machine, automatic block size, 128-bit counts, exact cycle detection. Build: `gcc -O2 -march=native -I. -o u13 u13.c -lm` |
| `tmx.c` | verifier / accelerator suite (any Q<=16, S<=10): plain, scan, jit, windows, block macros `mac<k>`, `macsel`, `phase`, `smart`, hashlife `hl<J>`, `hlbig`, **`hlgc<J>` (hashlife with garbage collection)**, exact-N fingerprints. Build: `gcc -O2 -Wno-unused-result -o tmx tmx.c -lm`. Current version: SHA-256 prefix `aed4ad8e97334621` (shown by u13 manifests), SHA-1 prefix `19582a976f` (shown by u14 and u15 manifests). |
| `u13_plan.py`, `u13_sweep.py`, `u13_merge.py` | slice planner, sweep (u13 plus verification, **deep and ultra modes**), merger |
| `u14_sweep.py`, `u14_merge.py`, `tcd.c`, `tcverify.py` | u14: tmx engines (`macsel`, `hl10`) plus a cycler / translated-cycler decider, with verification. Superseded for sweeping by u15; still the only place the cycler decider is wired in |
| `u15_sweep.py`, `u15_merge.py` | **u15: time-boxed successive-halving sweep** (hlgc10 + macsel per rung), verification by a different code base. The current sweep tool |
| `lfar_L2.cpp`, `lfar_job.sh`, `lfar_merge.py`, `verify_lfar.py`, `LFAR.lean` | LFAR non-halting prover (finite-automaton certificates), independent Python certificate checker, Lean soundness proof |
| `snap.c`, `bseg.c`, `gen_dsim.py`, `dconfirm.py` | **segment-chain confirmation** (section 4.4): `snap` writes exact snapshots from hashlife, `bseg` re-checks a segment with a tmx block engine started from a snapshot, `gen_dsim.py` generates a plain direct simulator `dsim`, `dconfirm.py` orchestrates and merges |
| `.github/workflows/u13_run.yml` | sweep / re-verify / deep / ultra confirm (section 3) |
| `.github/workflows/u14_run.yml` | u14 sweep |
| `.github/workflows/u15_run.yml` | u15 sweep |
| `.github/workflows/lfar_run.yml` | LFAR run |
| `.github/workflows/direct_confirm.yml` | segment-chain confirmation of one machine |
| `.github/workflows/verify.yml` | "LFAR Formal Verification" (Lean). **Not yet run by us** (open item, section 12) |
| `2x6_holdouts_389503.txt.gz` | original list. Keep unchanged: old results store indices into it |
| `2x6_holdouts_383735.txt.gz` | earlier working list (u14 run 3 indices). Keep while results refer to it |
| `2x6_holdouts_300378.txt.gz` | list used by the u15 run (u15 result indices). Keep while that result is needed |
| `2x6_holdouts_299516.txt.gz` | **current working list** (undecided only). Use for new sweeps. Indices differ from every other list, never mix them |
| `2x6_decided.txt` | every decided machine: code, kind (`halt`/`nonhalt`), steps (`-` for LFAR non-halts), old index in the 389,503 list, basis text |
| small `*.txt` lists (`reverify_halts_*.txt`, `confirm_*.txt`) | one-off confirm lists; may be deleted once their results are merged |
| `results/<kind>_<TAG>/` | committed outputs of each run (`u13_run<N>`, `u14_run<N>`, `u15_run<N>`, `lfar_lfar<N>`, `direct_direct<N>`) |
| `PROJECT_CONTEXT_6_github_actions.md`, `README.md` | this runbook (copy), a one-line readme |

Files that do **not** belong: top-level copies of workflow files (`u13_sweep.yml`, `u14_run.yml`, `lfar_run.yml`): GitHub only runs workflows from `.github/workflows/`. Delete the strays so nobody edits the wrong copy (three taps per file). Build products (`tmx`, `u13`, `dsim`, `bseg`, `snap`) are never committed.

Upload quirks: GitHub's uploader skips hidden folders, so `.github/workflows/<name>.yml` is created with Add file, Create new file (type the full path as the name, paste the text). Downloads may arrive renamed (for example `tmx 2.c`): rename them back before running. After pressing Commit a white screen can appear: reload the main page and look at the file's commit time before retrying; upload one file at a time; wait for the progress bar to finish before tapping Commit.

## 3. How to run (iPad-safe procedure)
Every workflow has no inputs: its popup is a branch box and one button. Settings live in its `env:` block.
1. On github.com open `.github/workflows/<name>.yml`, tap the pencil, edit **only** the `env:` block (keep indentation exactly), Commit.
2. Actions tab, pick the workflow, **Run workflow**, green button.
3. Green tick = finished; results are committed to `results/<kind>_<TAG>/` and the Summary on the run page shows the table. Red = open the failed job and copy the last 30 lines of its log to Claude.
One-time repo setting needed by every merge job: Settings, Actions, General, Workflow permissions, **Read and write**.

### 3.1 u15 run (current sweep)
```
env:
  LIST: 2x6_holdouts_299516.txt.gz
  START: "0"
  END: "0"
  SHARDS: "20"        # 20 = the concurrency limit of a free account: one full wave
  HOURS: "5.5"        # time box per job (job limit 6 h)
  VCAP: "300"         # seconds a verifying engine may take per decision
  DEEPN: "2000"       # size of deep_list.txt written by the merge
  TAG: run${{ github.run_number }}
```
Each job gets a contiguous slice and runs rungs (section 4.2). Known-answer gate per job (below). Outputs: `summary.md`, `decided_new.txt`, `claims_unverified.txt`, `halts.txt`, `top_reach.txt`, `deep_list.txt`, `manifest.json`, `merged.jsonl.gz`.

### 3.2 u13 run (sweep, re-verify, deep and ultra confirm)
```
env:
  LIST: <list file in the repo root>
  START: "0"
  END: "0"           # exclusive; "0" = end of list
  SHARDS: "<1 to 256>"
  SECS: "<seconds per machine>"
  AUDIT: "<audit every N-th machine; 0 = none>"
  WORKERS: "<0 = all cores; use 1 in ultra mode>"
  TAG: run${{ github.run_number }}
```
`SECS` selects the mode of `u13_sweep.py`:
- **SECS < 300 (standard):** u13 runs SECS; each halt is re-derived by tmx `mac4`, `mac8`, `mac12` (60 s each), `hl10` (30 s), `hlbig` (60 s).
- **SECS >= 300 (deep):** 8 verifying engines (`mac4,6,8,12,16,21,hl10,hlbig`) with time scaled by min(5, SECS/180); if u13 times out, `hlbig`, `macsel`, `mac21` may find the halt (then a cross-family agreement is required).
- **SECS >= 3600 (ultra):** one machine at a time, 4 lanes in parallel (u13 | macsel | hlbig then hl10 then mac21 | smart then phase), each up to SECS-120 s, stopping as soon as two different code bases agree. Use `WORKERS "1"` and `SHARDS` = number of machines. Job limit 355 min, so keep SECS <= 18000.
Each job starts with a known-answer gate: BB(5) `1RB1LC_1RC1RB_1RD0LE_1LA1LD_1RZ0LA` must give `status=1 steps=47176870`, and `1RB3RA4LA1LB1RB---_2LA2LB4RB5LB0RA2LB` must give `10708158348`. (The u15 gate additionally runs `hlgc10` on BB(5) and `hlgc10` with a forced tiny node cap on a 4.4e9-step halter.)

### 3.3 lfar run
```
env:
  LIST: 2x6_holdouts_389503.txt.gz
  SHARDS: "80"
  WORKERS: "4"
  PRESET: tail        # l1 | tail | max
  AUDIT: "1"          # 1 = independently re-check every certificate
  SKIP: ""
  TAG: lfar${{ github.run_number }}
```
`lfar1` (preset `tail`, 145 CPU-hours) was run once on the full list. See section 9 for why repeating it on the survivors is poor value.

### 3.4 u14 run
Env keys: `LIST, START, END, SHARDS, SECS` (engine seconds per machine, 3 used), `ENGINES` (`macsel,hl10`), `VSECS` (30), `TCSTEPS` (2e7, cycler decider cap), `DEEPN`, `TAG`. Use only if the cycler decider is wanted; u15 is better for halts.

### 3.5 direct confirm (segment chain, one machine)
```
env:
  CODE: <machine code>
  LOG2DELTA: "40"     # segment length 2^40 steps
  PER: "48"           # segments per verify job (jobs = segments / PER, at most 256)
  BSEG_CAP: "40"      # seconds the block engine may try a segment before direct simulation takes over (0 = direct only)
  BSEG_K: "21"        # block size of that engine
  TAG: direct${{ github.run_number }}
```
Jobs: `produce` (hashlife snapshots at exact step counts, plan), `verify` (matrix; builds `dsim` and `bseg`), `merge` (checks the whole chain; commits `results/direct_<TAG>/` with `summary.md`, `verdict.json`, `snaps.txt`, `res/`). See 4.4 for what VERIFIED means and the limits.

## 4. Verification protocol (plain whole-run simulation is never used; it is too slow)
### 4.1 Code bases and families
Three code bases give independent evidence: **u13**; **tmx block macros** (`mac<k>`, `macsel`, `phase`, `smart`); **tmx hashlife** (`hl<J>`, `hlbig`, `hlgc<J>`). `hl10`, `hlbig` and `hlgc10` are **one** code base: two of them agreeing is not independent confirmation (the 2026-12 step-count bug hit them together). The direct simulator `dsim` (generated by `gen_dsim.py`, own parser, no macros) is a fourth.
### 4.2 Halts (status 1)
- **Verified** = at least two engines of **different** code bases give the identical count and none that halted gives a different one. In deep mode u13 counts as a code base alongside the tmx families; for halts found by a tmx engine (not u13) at least one agreeing engine must come from the other family.
- u15 applies the same rule inside the sweep: a halt must be re-derived by u13, the other tmx family, or both, within `VCAP` seconds (`v` true/false in the record, `hv` the engine counts, `hv_bad` the number of disagreements). Unverified claims are written to `claims_unverified.txt` and stay undecided until confirmed (recipe 6.2).
- Disagreement (`hv_bad` > 0) = bug report until proven otherwise.
- Counts above 2^64 occur (3.6e19 seen); u13 and tmx use 128-bit counts and two code bases agreed on them.
### 4.3 Non-halts
- **LFAR** certificates: every certificate re-checked by `verify_lfar.py` (independent Python checker) in the run (`AUDIT 1`); all 82,433 were also re-checked by us offline. `LFAR.lean` proves the checker sound; the full certificate file has **not** been run through Lean (open item).
- Exact-cycle claims (u13 status 2 or tmx status 2): re-run by tmx `mac6`, `mac8` (and `hl10` where it finishes); confirmed if they also report status 2.
### 4.4 Segment chain (direct confirm)
For one machine with a tiny tape: hashlife produces the full tape at exact step counts N_k = k * 2^LOG2DELTA (budgeted hashlife in `snap.c`); each segment is then re-simulated from snapshot k for exactly N_(k+1) - N_k steps and must reproduce snapshot k+1 **exactly** (state, head position, tape). Segment 0 starts from the blank tape generated by the verifier, and the last segment must reach the undefined transition after exactly the remaining steps. **VERIFIED** means the chain is complete and the total equals the hashlife count, so the machine halts after exactly that many steps whatever the snapshots' origin. Re-simulation is by `bseg` (tmx block engine, block 21, started from the snapshot; up to `BSEG_CAP` s) with automatic fallback to `dsim`; the summary lists how many segments each handled. Limits: the tape must fit the producer's root (2^15 cells) and `dsim`'s 2^26-byte array; `Z` halts unsupported; snapshots with more than about 4 million cells are rejected by `bseg`; hashlife must be able to reach the halt.
### 4.5 Other checks
- **Fingerprint audit** (every AUDIT-th machine, u13 sweeps): u13 stops at exactly N0 = 10^p steps (p 4 to 8) and prints a tape fingerprint; `tmx fpmac6` and `tmx fphl10` must print the identical one. Mismatch = engine bug until proven otherwise.
- Hashlife often exhausts its node table (status 9; `hlgc` collects garbage instead); a null from it is not a disagreement.
- Limits: fingerprints are exact only up to the audited N (at most 1e8). Reach above that is the engine's own count, a lower bound, unless it ended in a verified halt. Reach depends on runner speed (`manifest.json` lists CPUs and source hashes).

## 5. Reading results
Status codes: 0 timeout (undecided; `l`/`log` = log10 steps reached), 1 halt, 2 non-halt proven by exact cycle, 3 cycler claim (u14), 5 saturated at 1e36, 8 block too complex, 9 table cap.
`merged.jsonl.gz` record (u13): `i` list index, `s` status, `l` log10 steps, `n` steps (string), `k` block size, `w` seconds, optional `hv`, `hv_agree`, `hv_bad`, `hv_ok`, `au`. u14/u15 records: `i, s, l, eng {engine: [status, log10]}, rung, tt, n, by, v, hv, hv_bad`; the **last record per index wins**.
What the user should attach after a run: `summary.md`, `halts.txt`, `audit_failures.txt`, `manifest.json`; for u15 also `decided_new.txt` and `claims_unverified.txt`; for direct confirm `summary.md` and `verdict.json`. `merged.jsonl.gz` is wanted only when asked (warm start, section 12).

**Decision rules on receiving results:**
| Finding | Action |
|---|---|
| `claims_unverified.txt` / unverified halts | ultra confirm (recipe 6.2); if a count is beyond ultra's reach and the tape is tiny, segment chain (recipe 6.4) |
| `todo_ranges.txt` non-empty | re-run those index ranges |
| audit MISMATCH > 0 or `hv_bad` > 0 | stop; report; reproduce locally with every engine; do not trust that sweep's counts until explained |
| non-halt claim unconfirmed | re-check by another engine; do not publish the claim |
| segment chain NOT VERIFIED | read the listed problems; a failed segment means a bad snapshot or an engine bug: reproduce that segment locally |
| no problems | update `2x6_decided.txt` and the working list (5a), analyse reach, propose the next sweep |

### 5a. Decided machines and list hygiene
- Halters and proven non-halters are **decided** and leave the working list. The list `2x6_holdouts_389503.txt.gz` is kept unchanged; every working list is a derived copy; `2x6_decided.txt` records each removed machine with its index in the original list and its basis. To decide more machines: Claude appends rows to `2x6_decided.txt`, rebuilds the working list, and checks that decided + working = 389,503 with no overlap.
- Current decided set (89,987): **non-halts 82,440** = 82,433 LFAR certificates (`LFAR lfar1; py-checked`) + 7 u13 exact cycles (re-confirmed by tmx). **Halts 7,547**: 5,761 from the first u13 sweep (all re-verified by at least two engines of different code bases, some only after deep or ultra confirm), 633 from u14 run 3 (found by one tmx engine, matched by a second tmx engine, which may be of the same family: the weakest tier, re-verify if the stricter rule is wanted), 1,151 from the re-verification, deep, ultra and u15 runs (each found and matched as in 4.2), and two verified by segment chain (1.13e14 and 1.96e15 steps).
- Never state that a halter, non-halter or reach is *new* without checking known lists, and say whether counts are exact-verified or lower bounds.

## 6. Recipes (substitute numbers; sizes in section 9)
1. **Sweep the whole working list (best current method):** u15 run, section 3.1 (one run is about 440 core-hours).
2. **Confirm unverified halts:** write their codes (one per line) to a file `confirm_<n>.txt`; `u13_run`: `LIST` that file, `SHARDS` = count, `SECS "18000"`, `WORKERS "1"`, `AUDIT "0"`. About 12 of 13 and 18 of 19 verified this way.
3. **Re-verify older halts under the current rule:** list of codes, `SECS "60"` (standard) or `"600"` (deep), `AUDIT "0"`.
4. **One halt that ultra cannot confirm:** direct confirm (section 3.5). Cost scales with step count: about 175 core-hours for 2e15 steps (65% of segments fast), roughly 4.5 times less than direct simulation alone.
5. **Test a range after any code change:** `START "0"`, `END "20000"`, `SHARDS "20"`, `SECS "1"`, `AUDIT "50"` on u13_run.
6. **Custom subset or deeper run of chosen machines:** list file in the repo root, `SHARDS` = count/100 (or the count, up to 256, for long runs), `SECS` up to 18000.
7. **New list from old results:** from `halts.txt` the code is the second whitespace-separated column; `decided_new.txt` and `claims_unverified.txt` have the code first.

## 7. Working rules between Claude and the human
- Presented file cards **cannot be copied from** on the user's iPad. Any text the user must paste (workflows, `env:` blocks) is printed **inline in the chat in a code block**. Files can be downloaded from cards and uploaded through Add file, Upload files.
- Claude's web fetch can open only the repo's main page (not `tree/`, `blob/`, `actions` or raw pages), and only for URLs the user pastes or a search returns; it may show a stored copy several days old. Therefore **the user must attach result files**, or a ZIP of the repo (Code, Download ZIP) when Claude must read many files. Claude cannot start runs, see run status, or push.
- Claude tests helper scripts locally before sending them (1 CPU sandbox; commands over 300 s must be split into chunks writing to files). Anything not run on GitHub itself is said to be untested there.
- Ask the user for green or red status and the last 30 log lines on failure. Common failures: wrong file name or nesting; YAML indentation damaged on paste; missing write permission (merge job 403); list file name mismatch (plan job "file not found"); editing a stray top-level workflow copy.
- Keep instructions numbered, short, and phrased for a phone-sized screen.

## 8. GitHub facts this runbook relies on (re-check if behaviour changes)
Public repo: unlimited minutes on standard runners; runners 4 vCPU, about 16 GB RAM (AMD EPYC 7763, 9V45, 9V74; Intel Xeon 8573C, 6973P, 6975P, 8370C seen); 6 h per job (we set `timeout-minutes: 355`); **20 concurrent jobs** on a free account; at most 256 matrix jobs per run; artifacts kept 90 days (our shard artifacts 30). A private repo would get a monthly minute allowance and 2-vCPU runners instead. Runner CPUs vary between jobs, so wall-clock-limited reach has noise. Workflow files only run from `.github/workflows/`.

## 9. Sizing rules and measured guidance (estimates unless stated; dated 28 Dec 2026)
- **u15 (measured):** 20 jobs x 5.5 h x 4 cores = about 440 core-hours decided 849 verified halts and left 13 claims unverified, from 300,378 machines. Decisions per rung (each rung costs the same CPU time): rung 0 (0.85 s) 8 of 225,278; rung 1 (3.4 s) 162 of 56,320; rung 2 (14 s) 595 of 14,080; rung 3 (54 s) 81 of 3,520; rung 4 (3.6 min) 12 of 880; rung 5 (14 min) 4 of 300. Middle rungs paid best. Rung 0 mostly repeats earlier sweeps; rungs 4 and 5 gave little for a third of the budget.
- **LFAR (measured, lfar1):** about 145 CPU-hours for 82,433 non-halts; cheap early levels decided almost all of them; the best later level gave about 100 to 165 per CPU-hour and stage 4 (about 29,000 CPU-s) gave none. Repeating `tail` on the survivors is wasted; `max` is untried.
- **Engines on survivors (measured, 8 machines where plain `hl10` hit its node cap):** `hlgc10` reached 0.7 to 1.8 decades further than `hl10`; it beat `macsel` on 3 of 8, `macsel` beat it on 5 of 8 by up to 2.5 decades. Run both families. On one machine block size 18 was 5 to 8 times faster than other fixed sizes, which is why `macsel` (block size by successive halving) is the default block engine.
- **Direct simulator (measured):** about 6e8 steps/s per core with `-O3`; **9.5e8** with `-O3 -march=native -fno-jump-tables -fno-tree-vectorize -falign-functions=64` (workflow build line). Runner median for segment-chain processes: 6.9e8.
- **Block engine from a snapshot (measured):** up to 1.2e11 steps/s on fast segments, about 2e8 steps/s on slow ones (slower than direct, no warm-up gain), so it needs the direct fallback.
- Per machine at SECS seconds with 4 workers: about SECS/4 runner-seconds. Per job (u13) roughly `(machines) x (SECS + overhead) / WORKERS`; each halt adds verification (seconds typical; up to 3.5 min standard, much longer in deep/ultra).
- Speedup of u13 over plain C (about 2e8 steps/s) measured once on 24 machines: 1.4x worst, 7x median, about 1,200x at the 75th percentile; chaotic machines get only the constant factor.

## 10. Extending the process
Add an engine, a different list, or a new check by: changing the repo files, testing locally, updating sections 2 to 6 and the change log. Another symbol or state count works only if u13/tmx support it (tmx: Q<=16, S<=10; `gen_dsim.py` and the segment chain need `---` halts and tiny tapes). Earlier BB(2,5) workflows (`sweep.yml`, `long.yml`, `verify.yml` old version, `tools/`) exist only in the chat bundle `bb25-actions-repo.zip` and are **not** deployed.
**Known weak points and lessons:**
1. *Hashlife 32-bit step-count bug (fixed 2026-12):* `tmx.c` before SHA-256 prefix `6a09e4b8986e4c13` (the first fixed version) truncated halt counts above 2^32 for `hl*`/`hlbig` (and let a halt flag hide the "too complex" flag). Disagreements in u14 run 3 revealed it; six u14 hashlife claims were wrong by multiples of 2^32; all were re-derived. Never trust two hashlife engines as independent.
2. Non-halt detection beyond LFAR is thin: only exact cycles in the engines and the u14 cycler decider. A bouncer-type decider is missing.
3. Reach is mostly the engines' own count; only halts reached by a verified chain are exact.

## 11. Change log
| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-11 | first hand-off, specific to the first full sweep |
| 2 | 2026-12-11 | rewritten as a general runbook; results moved to section 12; maintenance rule added |
| 3 | 2026-12-12 | decided machines (5,761 halts + 7 non-halts) removed from the working list; added `2x6_holdouts_383735.txt.gz`, `2x6_decided.txt`, section 5a |
| 4 | 2026-12-28 | LFAR (82,433 non-halts), u14 and **u15** sweeps, deep and ultra confirm modes, segment-chain confirmation (`snap.c`, `bseg.c`, `gen_dsim.py`, `dconfirm.py`, `direct_confirm.yml`), hashlife GC engine `hlgc` and step-count fix, new halt rule by code base (4.1, 4.2), measured guidance (section 9), current list `2x6_holdouts_299516.txt.gz`, 89,987 decided |

## 12. Dated run log (the only section meant to change per sweep; not authoritative about the process)
Exact run dates after 12 Dec were not all recorded; ranges are given where unsure.
| Date | List and range | Settings | Outcome in brief | Notes |
|---|---|---|---|---|
| 2026-12-11 | 2x6 list, all 389,503 | SECS 1, 256 shards | 5,761 halts, 7 non-halt proofs, 0 fingerprint mismatches in 7,791 audits; 57 halts without a second engine | older halt rule |
| 2026-12-11 | first 20,000 | 1, 20 | 311 halts, 400/400 audits agree | test |
| 2026-12-12 | review of the sweep | n/a | 7 non-halts re-confirmed; working list 383,735 | |
| before 2026-12-21 | 2x6 list, all | `lfar_run` preset `tail` | 82,433 non-halt certificates, 145 CPU-hours; independently re-checked | results `lfar_lfar1`; not yet removed from the working list at that time |
| before 2026-12-21 | working list 383,735 | `u14_run`, macsel,hl10, 3 s | 633 verified halts, 291 unconfirmed; 3 hashlife disagreements | revealed the hashlife bug (10.1) |
| 2026-12-21 | review of repo ZIP | n/a | decided/working lists rebuilt: LFAR + u14 removed, working list 300,669; `tmx.c` fixed | |
| 2026-12-21 to 25 | 3,579 weak halts | u13 SECS 60, 60 shards | 3,001 + 196 verified; 287 + 95 left | after the fix |
| 2026-12-25 | 382 halts | u13 SECS 600, 96 shards (deep) | 277 + 86 verified | |
| 2026-12-25 to 26 | 19 halts | u13 SECS 18000, 19 shards (ultra) | 18 verified | one left (1.13e14 steps) |
| 2026-12-26 | 1 machine (1.13e14 steps) | direct_confirm, 103 segments of 2^40 | **VERIFIED** by direct simulation | median 6.9e8 steps/s |
| 2026-12-26 to 27 | working list 300,378 | u15_run, 20 shards, HOURS 5.5 | **849 verified halts**, 13 unconfirmed; longest 3.6e19 | working list then 299,529 |
| 2026-12-27 | 13 unconfirmed | u13 ultra, 13 shards | 12 verified | one left (1.96e15 steps), working list 299,517 |
| 2026-12-27 to 28 | 1 machine (1.96e15 steps) | direct_confirm, PER 48, BSEG_CAP 40 | **VERIFIED**, 1,784 segments: 1,168 by bseg, 615 by dsim | working list 299,516 |
**Open follow-ups:** (a) warm-started u15 run on the survivors: needs the previous run's `merged.jsonl.gz` to rank by reach; drop rungs 0, 4 and 5 and put the budget into 3 to 60 s rungs; (b) run `verify.yml` (Lean) on the full LFAR certificate file; (c) optionally re-verify the 633 u14 halts under the code-base rule; (d) bouncer decider; (e) LFAR `max` preset untested; (f) the u15 run's `deep_list.txt` (top 2,000 by reach) has not been used.
Add one row per run: date, list and range, settings, outcome, open follow-ups. Keep it factual and short.

## 13. Opening message for a new chat
"Continue from PROJECT_CONTEXT_6 (runbook, version 4). Repo: github.com/busiestbeaver3/Busy-beaver-2-6-searches. I am on an iPad and can edit files on github.com, run the workflows, and attach results. Task: <what you want>. Tell me if anything in the runbook no longer matches the repo."
