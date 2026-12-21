#!/usr/bin/env python3
"""u13_merge.py SHARD_DIR OUT_DIR LIST START END : merge shard outputs of u13_sweep.py.
Writes merged.jsonl.gz, summary.md, halts.txt, top_reach.txt, audit_failures.txt, unconfirmed.txt, todo_ranges.txt (index ranges still missing), manifest.json."""
import sys,os,glob,json,gzip,hashlib,statistics
src,dst,lst=sys.argv[1],sys.argv[2],sys.argv[3]; a=int(sys.argv[4]); b=int(sys.argv[5]); os.makedirs(dst,exist_ok=True)
H=os.path.dirname(os.path.abspath(__file__))
op=gzip.open if lst.endswith(".gz") else open
codes=[l.strip() for l in op(lst,"rt") if l.strip()]; b=len(codes) if b<=0 or b>len(codes) else b
recs={}
for f in sorted(glob.glob(os.path.join(src,"**","*.jsonl"),recursive=True)):
    for l in open(f):
        if l.strip(): r=json.loads(l); recs[r["i"]]=r
R=[recs[i] for i in sorted(recs)]
with gzip.open(os.path.join(dst,"merged.jsonl.gz"),"wt") as g:
    for r in R: g.write(json.dumps(r,separators=(",",":"))+"\n")
miss=[];i=a
while i<b:
    if i in recs: i+=1; continue
    j=i
    while j<b and j not in recs: j+=1
    miss.append((i,j)); i=j
open(os.path.join(dst,"todo_ranges.txt"),"w").write("".join("%d %d\n"%m for m in miss))
St={}; 
for r in R: St[r["s"]]=St.get(r["s"],0)+1
halts=[r for r in R if r["s"]==1]; nh=[r for r in R if r["s"]==2]; au=[r for r in R if "au" in r]
au_ok=[r for r in au if r["au"]["ok"]]; au_bad=[r for r in au if r["au"]["mismatch"]]; au_none=[r for r in au if not r["au"]["ok"] and not r["au"]["mismatch"]]
open(os.path.join(dst,"halts.txt"),"w").write("".join("%d %s steps=%s k=%d verified=%s engines=%s\n"%(r["i"],codes[r["i"]],r["n"],r["k"],r.get("hv_ok"),r.get("hv")) for r in halts))
top=sorted([r for r in R if r["s"] in (0,5)],key=lambda r:-r["l"])[:100]
open(os.path.join(dst,"top_reach.txt"),"w").write("".join("%d %s log10=%.2f status=%d k=%d\n"%(r["i"],codes[r["i"]],r["l"],r["s"],r["k"]) for r in top))
open(os.path.join(dst,"audit_failures.txt"),"w").write("".join("%d %s %s\n"%(r["i"],codes[r["i"]],r["au"]) for r in au_bad)+"".join("HALT-DISAGREE %d %s %s\n"%(r["i"],codes[r["i"]],r.get("hv")) for r in halts if not r.get("hv_ok")))
unc=[r for r in nh if not r.get("nh_confirmed")]
open(os.path.join(dst,"unconfirmed.txt"),"w").write("".join("%d %s %s\n"%(r["i"],codes[r["i"]],r.get("note")) for r in unc))
runners=sorted({open(f).read().strip() for f in glob.glob(os.path.join(src,"**","runner*.txt"),recursive=True)})
metas=[json.load(open(f)) for f in glob.glob(os.path.join(src,"**","*.meta.json"),recursive=True)]
man=dict(records=len(R),range=[a,b],list=lst,list_sha256=hashlib.sha256(open(lst,"rb").read()).hexdigest(),commit=os.environ.get("GITHUB_SHA",""),run_id=os.environ.get("GITHUB_RUN_ID",""),
  u13_sources_sha256={f:hashlib.sha256(open(os.path.join(H,f),"rb").read()).hexdigest()[:16] for f in ("u13.c","blk.h","common.h","analyse.h")},
  tmx_c_sha256=hashlib.sha256(open(os.path.join(H,"tmx.c"),"rb").read()).hexdigest()[:16],runners=runners,seconds_per_machine=sorted({m["secs"] for m in metas}),shards=len(metas))
json.dump(man,open(os.path.join(dst,"manifest.json"),"w"),indent=1)
ls=[r["l"] for r in R if r["s"] in (0,5)]
q=lambda p:ls[int(p*(len(ls)-1))] if ls else 0
ls.sort()
L=["# u13 sweep summary","","list `%s` range [%d,%d) records %d of %d  commit `%s`"%(os.path.basename(lst),a,b,len(R),b-a,man["commit"][:10]),
 "engine sources (sha256 prefix): %s; tmx.c %s"%(man["u13_sources_sha256"],man["tmx_c_sha256"]),"runners: %s"%("; ".join(runners) or "-"),"",
 "## Outcome (status: 0 timeout, 1 halt, 2 non-halt proven by exact cycle, 5 saturated 1e36, 8 block too complex, 9 table cap)","","| status | machines |","|---|---|"]+["| %s | %d |"%(k,v) for k,v in sorted(St.items())]
L+=["","## Reach of undecided machines (log10 steps)","","min %.2f, median %.2f, p90 %.2f, p99 %.2f, max %.2f"%(ls[0] if ls else 0,q(.5),q(.9),q(.99),ls[-1] if ls else 0),""]
L+=["## Verification","","- fingerprint audit (u13 vs tmx block macros vs tmx hashlife, exact N): audited %d, all engines agree %d, MISMATCH %d, only one engine produced a fingerprint %d"%(len(au),len(au_ok),len(au_bad),len(au_none)),
 "- halts: %d found, verified (>=2 tmx engines give u13's exact count, none differs): %d; disagreeing engine (hv_bad>0): %d"%(len(halts),sum(1 for r in halts if r.get("hv_ok")),sum(1 for r in halts if r.get("hv_bad"))),
 "- non-halt proofs: %d claimed, %d confirmed by a second engine, %d unconfirmed (see unconfirmed.txt)"%(len(nh),len(nh)-len(unc),len(unc))]
if halts: L+=["","## HALTING machines","","| index | code | steps | verified |","|---|---|---|---|"]+["| %d | `%s` | %s | %s |"%(r["i"],codes[r["i"]],r["n"],r.get("hv_ok")) for r in halts[:200]]
L+=["","## Top 15 reach","","| index | code | log10 |","|---|---|---|"]+["| %d | `%s` | %.2f |"%(r["i"],codes[r["i"]],r["l"]) for r in top[:15]]
L+=["","## Coverage","","missing index ranges: %s"%(", ".join("%d-%d"%m for m in miss[:20]) or "none (complete)")]
open(os.path.join(dst,"summary.md"),"w").write("\n".join(L)+"\n"); print("\n".join(L))
