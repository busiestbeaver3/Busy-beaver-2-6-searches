#!/usr/bin/env python3
"""dconfirm.py - orchestration of the direct-simulation confirmation chain.
  plan  SNAPS            -> matrix of shards (GITHUB_OUTPUT 'matrix')
  run   SNAPS SHARD NSH  -> run this shard's tasks (4 dsim processes at a time), write out/res_<SHARD>.txt
  merge SNAPS RESDIR OUT CODE -> check the whole chain, write OUT/summary.md and OUT/verdict.json; exit 1 unless VERIFIED
CHAIN CLAIM (what VERIFIED means): the blank initial configuration, simulated by an independent direct simulator with no macro steps,
reaches snapshot 1 after exactly N1 steps, snapshot 2 after N2-N1 more steps, ..., snapshot K, and from snapshot K the machine reaches an
undefined transition after exactly H more steps; so the machine halts after exactly N_K + H steps. The snapshots are only hints
(produced by hashlife); every segment is checked for exact equality of state, head and tape."""
import sys,os,json,re,subprocess,concurrent.futures as cf
def load(fn):
    hdr={};snaps=[]
    for l in open(fn):
        l=l.rstrip("\n")
        if l.startswith("# code "): hdr["code"]=l[7:]
        elif l.startswith("# halt "): hdr["halt"]=int(l[7:])
        elif l and not l.startswith("#"):
            a=l.split(" "); snaps.append((int(a[0]),int(a[1]),int(a[2]),a[3]))
    return hdr,snaps
def tasks(snaps):
    K=len(snaps)-1; return [(i,False) for i in range(K)]+[(K,True)]
def plan(fn):
    hdr,sn=load(fn); T=tasks(sn); per=4; sh=min(256,-(-len(T)//per))
    out=json.dumps(dict(include=[dict(shard=i,nsh=sh) for i in range(sh)]),separators=(",",":"))
    print("tasks=%d shards=%d"%(len(T),sh),file=sys.stderr)
    go=os.environ.get("GITHUB_OUTPUT"); open(go,"a").write("matrix=%s\n"%out) if go else print(out)
def run(fn,shard,nsh):
    hdr,sn=load(fn); mine=[t for j,t in enumerate(tasks(sn)) if j%nsh==shard]; os.makedirs("out",exist_ok=True)
    def one(t):
        i,fin=t; cmd=["./dsim",fn,str(i)]+(["final"] if fin else [])
        r=subprocess.run(cmd,capture_output=True,text=True); return (r.stdout.strip() or "ERR rc=%d %s"%(r.returncode,r.stderr.strip()[:200]))
    with cf.ThreadPoolExecutor(4) as ex, open("out/res_%d.txt"%shard,"w") as f:
        for line in ex.map(one,mine): f.write(line+"\n"); f.flush(); print(line,flush=True)
def merge(fn,resdir,outdir,code):
    hdr,sn=load(fn); K=len(sn)-1; problems=[]; seg={}; fin=None; rates=[]
    if hdr.get("code")!=code: problems.append("snapshot file is for a different code: %s"%hdr.get("code"))
    if sn[0]!=(0,0,0,"0"): problems.append("snapshot 0 is not the blank initial configuration")
    for a,b in zip(sn,sn[1:]):
        if b[0]<=a[0]: problems.append("step numbers not increasing at %d"%b[0]); break
    for f in os.listdir(resdir) if os.path.isdir(resdir) else []:
        if not re.fullmatch(r"res_\d+\.txt",f): continue
        for l in open(os.path.join(resdir,f)):
            m=re.match(r"SEG (\d+) OK steps=(\d+) rate=([\d.e+]+)/s",l)
            if m: seg[int(m[1])]=int(m[2]); rates.append(float(m[3])); continue
            m=re.match(r"FINAL (\d+) halt_after=(\d+) rate=([\d.e+]+)/s",l)
            if m: fin=(int(m[1]),int(m[2])); rates.append(float(m[3])); continue
            problems.append("task failed: "+l.strip()[:160])
    for i in range(K):
        if i not in seg: problems.append("segment %d not verified"%i)
        elif seg[i]!=sn[i+1][0]-sn[i][0]: problems.append("segment %d verified %d steps, expected %d"%(i,seg[i],sn[i+1][0]-sn[i][0]))
    total=None
    if fin is None: problems.append("final segment missing")
    else:
        if fin[0]!=K: problems.append("final segment index %d != %d"%(fin[0],K))
        total=sn[K][0]+fin[1]
        if "halt" in hdr and total!=hdr["halt"]: problems.append("direct total %d differs from hashlife halt %d"%(total,hdr["halt"]))
    ok=not problems
    os.makedirs(outdir,exist_ok=True)
    v=dict(code=code,verified=ok,halt_steps=total if ok else None,hashlife_halt=hdr.get("halt"),segments=K,segments_ok=len(seg),problems=problems[:50])
    json.dump(v,open(os.path.join(outdir,"verdict.json"),"w"),indent=1)
    s=["# Direct-simulation confirmation","","code `%s`"%code,"","**%s**"%("VERIFIED: halts after exactly %d steps (independent direct simulation, %d segments, no macro steps)"%(total,K+1) if ok else "NOT VERIFIED"),"",
       "- segments verified: %d of %d, final segment: %s"%(len(seg),K,"ok" if fin else "missing"),"- hashlife claim: %s"%hdr.get("halt")]
    if rates: s.append("- direct simulator rate: median %.2e steps/s per process"%sorted(rates)[len(rates)//2])
    s+=["- problems: %s"%("none" if ok else "")]+["  - "+p for p in problems[:30]]
    open(os.path.join(outdir,"summary.md"),"w").write("\n".join(s)+"\n"); print("\n".join(s)); sys.exit(0 if ok else 1)
if __name__=="__main__":
    c=sys.argv[1]
    if c=="plan": plan(sys.argv[2])
    elif c=="run": run(sys.argv[2],int(sys.argv[3]),int(sys.argv[4]))
    elif c=="merge": merge(*sys.argv[2:6])
