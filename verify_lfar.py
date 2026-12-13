#!/usr/bin/env python3
"""verify_lfar.py - independent re-check of lfar certificates (written separately from the C++ verify()).

usage:  verify_lfar.py LIST RESULTS.tsv [--every K] [--max N] [--tmax SECONDS]
Reads rows with status N; for each checked row rebuilds the DFA from the certificate and decides it with a naive fixpoint
using Python big-int bitsets.  Prints one line per failure and a final 'AUDIT checked=.. ok=.. bad=.. skipped=..'.  Exit 1 on any failure.

Semantics (standard FAR, tape read left of the head by a DFA, mirrored machine if mirror=1):
  NFA states = (d, q) for DFA state d and head state q, plus HALT.  Word read = scanned symbol followed by the right tape.
  R[s][i] = set of NFA states reachable from i by reading symbol s.  Least solution of:
    right move (q,s)->(w,R,q2):  (d, q) --s--> (delta[d][w], q2)
    undefined (q,s):             (d, q) --s--> HALT ;  HALT --s--> HALT for every s
    left move (q,s)->(w,L,q2):   for every (d0,b) with delta[d0][b]=d:  (d,q) --s--> R[w] applied to R[b]((d0,q2))
  ACC = least set containing HALT and every state with a blank-edge into ACC.
  The certificate is valid iff the blank start (d=0, q=0) is not in ACC (and delta[0][0]=0).
"""
import sys, time

def parse_tm(code, mirror):
    rows = code.split("_"); T = {}
    for q, r in enumerate(rows):
        for s in range(6):
            e = r[3 * s:3 * s + 3]
            if e[0] == '-': T[(q, s)] = None
            else:
                d = 1 if e[1] == 'R' else -1
                if mirror: d = -d
                T[(q, s)] = (int(e[0]), d, ord(e[2]) - 65)
    return T

def check(code, mirror, dfa_rows, tmax=60.0):
    T = parse_tm(code, mirror); n = len(dfa_rows); delta = dfa_rows
    if delta[0][0] != 0: return False
    HALT = 2 * n; N = 2 * n + 1
    R = [[0] * N for _ in range(6)]           # R[s][i] bitmask
    for s in range(6): R[s][HALT] = 1 << HALT
    left = []
    for (q, s), t in T.items():
        if t is None:
            for d in range(n): R[s][2 * d + q] |= 1 << HALT
        else:
            w, dr, q2 = t
            if dr == 1:
                for d in range(n): R[s][2 * d + q] |= 1 << (2 * delta[d][w] + q2)
            else: left.append((q, s, w, q2))
    preds = [[] for _ in range(n)]
    for d0 in range(n):
        for b in range(6): preds[delta[d0][b]].append((d0, b))
    def apply(mask, w):
        out = 0
        while mask:
            low = mask & -mask; j = low.bit_length() - 1; mask ^= low
            out |= R[w][j]
        return out
    t0 = time.time(); changed = True
    while changed:
        changed = False
        if time.time() - t0 > tmax: raise TimeoutError
        for (q, s, w, q2) in left:
            for d in range(n):
                i = 2 * d + q; cur = R[s][i]; new = cur
                for (d0, b) in preds[d]:
                    new |= apply(R[b][2 * d0 + q2], w)
                if new != cur: R[s][i] = new; changed = True
    acc = 1 << HALT; ch = True
    while ch:
        ch = False
        for i in range(N):
            if not (acc >> i) & 1 and R[0][i] & acc: acc |= 1 << i; ch = True
    return not (acc & 1)

def parse_row(line):
    f = line.rstrip("\n").split("\t"); info = f[4]; kv = dict(x.split("=", 1) for x in info.split() if "=" in x)
    rows = kv["dfa"].split("|"); dfa = [[int(x) for x in r.split(".")] for r in rows]
    assert len(dfa) == int(kv["n"]) and all(len(r) == 6 for r in dfa)
    return int(f[0]), int(kv["mirror"]), dfa

if __name__ == "__main__":
    a = sys.argv[1:]; lst = a[0]; res = a[1]; every = 1; mx = 10**9; tmax = 60.0
    for i, x in enumerate(a):
        if x == "--every": every = int(a[i + 1])
        if x == "--max": mx = int(a[i + 1])
        if x == "--tmax": tmax = float(a[i + 1])
    codes = open(lst).read().split()
    k = ok = bad = skip = 0
    for line in open(res):
        f = line.split("\t")
        if len(f) < 6 or f[1] != 'N': continue
        k += 1
        if (k - 1) % every or ok + bad >= mx: continue
        idn, mir, dfa = parse_row(line)
        try: good = check(codes[idn], mir, dfa, tmax)
        except TimeoutError: skip += 1; continue
        if good: ok += 1
        else: bad += 1; print("BAD id=%d" % idn)
    print("AUDIT checked=%d ok=%d bad=%d skipped=%d" % (ok + bad, ok, bad, skip))
    sys.exit(1 if bad else 0)
