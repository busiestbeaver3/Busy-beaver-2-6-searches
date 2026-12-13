#!/usr/bin/env python3
"""lfar_merge.py SHARD_DIR OUT_DIR LIST TAG PRESET  - merge shard outputs of lfar_job.sh.
Writes: summary.md, certs.tsv.gz (all N rows with certificates), nonhalt_ids.txt.gz (id, code), undecided_ids.txt.gz, halts.txt, stats.tsv.
Exit 1 if any shard audit reported a bad certificate or a shard is missing."""
import sys, os, glob, gzip, re, collections
sd, od, lst, tag, preset = sys.argv[1:6]
os.makedirs(od, exist_ok=True)
codes = (gzip.open(lst, "rt") if lst.endswith(".gz") else open(lst)).read().split()
shards = sorted(glob.glob(os.path.join(sd, "shard*.tsv.gz")))
cnt = collections.Counter(); cpu = 0.0; seen = set(); lv = collections.Counter(); stg = collections.Counter(); problems = []
fc = gzip.open(os.path.join(od, "certs.tsv.gz"), "wt"); fn = gzip.open(os.path.join(od, "nonhalt_ids.txt.gz"), "wt")
fu = gzip.open(os.path.join(od, "undecided_ids.txt.gz"), "wt"); fh = open(os.path.join(od, "halts.txt"), "w")
for p in shards:
    for line in gzip.open(p, "rt"):
        f = line.rstrip("\n").split("\t")
        if len(f) < 6 or f[5] != "$": continue
        i = int(f[0]); st = f[1]
        if i in seen: problems.append("duplicate id %d" % i); continue
        seen.add(i); cnt[st] += 1; cpu += float(f[3])
        if st == "N":
            fc.write(line); fn.write("%d\t%s\n" % (i, codes[i]))
            m = re.search(r"stage=(\d+) lvl=(\S+)", f[4]); stg[m[1]] += 1; lv[m[1] + ":" + m[2]] += 1
        elif st == "H": fh.write("%d\t%s\n" % (i, codes[i]))
        else: fu.write("%d\n" % i)
for h in (fc, fn, fu, fh): h.close()
nsh = len(shards); aud = [0, 0, 0, 0]
for p in glob.glob(os.path.join(sd, "shard*.audit")):
    t = open(p).read(); m = re.search(r"AUDIT checked=(\d+) ok=(\d+) bad=(\d+) skipped=(\d+)", t)
    if m: aud = [a + int(b) for a, b in zip(aud, m.groups())]
    else: problems.append("no audit line in " + p)
    if "BAD id" in t: problems.append("bad certificate in " + p)
# per-level stats (calls, ms, wins)
S = collections.defaultdict(lambda: [0.0, 0.0, 0.0])
for p in glob.glob(os.path.join(sd, "shard*.stats")):
    for line in open(p):
        k, a, b, c = line.rstrip("\n").split("\t"); S[k][0] += float(a); S[k][1] += float(b); S[k][2] += float(c)
with open(os.path.join(od, "stats.tsv"), "w") as fs:
    for k, v in sorted(S.items()): fs.write("%s\t%.0f\t%.1f\t%.0f\n" % (k, v[0], v[1] / 1000, v[2]))
total = len(codes); done = len(seen)
if done != total: problems.append("only %d of %d machines have a result (missing shards or timeouts)" % (done, total))
with open(os.path.join(od, "summary.md"), "w") as o:
    o.write("# lfar sweep %s (preset %s)\n\n- list: %s, %d machines; results for %d from %d shards\n" % (tag, preset, os.path.basename(lst), total, done, nsh))
    o.write("- **non-halt proofs (N): %d**; undecided (U): %d; halted in sample (H): %d\n" % (cnt["N"], cnt["U"], cnt["H"]))
    o.write("- total decider CPU: %.1f h\n- independent python audit of certificates: checked %d, ok %d, bad %d, skipped (time) %d\n" % (cpu / 3.6e6, aud[0], aud[1], aud[2], aud[3]))
    o.write("- N by stage: %s\n\n## N by level (stage:W:h:mode:period:cap)\n\n| level | N |\n|---|---|\n" % dict(sorted(stg.items())))
    for k, v in lv.most_common(): o.write("| %s | %d |\n" % (k, v))
    o.write("\n## Problems\n\n%s\n" % ("\n".join("- " + x for x in problems) if problems else "none"))
print(open(os.path.join(od, "summary.md")).read())
sys.exit(1 if problems else 0)
