#!/usr/bin/env python3
"""u15_sweep.py LIST START END [--hours H] [--workers W] [--out F] [--mult 4] [--frac 0.25] [--maxrungs 9] [--vcap 300] [--reserve 600]
Time-boxed successive-halving sweep of one slice of LIST (one GitHub job).  Every machine gets rung 0; after each rung only the top fraction by PROJECTED
reach (decades of step count per CPU-second is what buys decisions) is promoted to a rung that is `mult` times longer, so all rungs cost the same CPU time
and the whole job finishes at its deadline with all workers busy.  Per rung a machine runs one hashlife engine (hlgc10: hashlife with garbage collection)
and one block-macro engine (macsel: block size chosen by successive halving); the family that reached further last rung gets 65% of the time.
Decisions: halt (status 1) must be re-derived by an engine of a DIFFERENT code base (other tmx family, or u13) with none disagreeing;
non-halt (status 2: exact cycle / runs over blank) must be confirmed by tmx mac8 or mac6.  Unconfirmed claims stay in the record (v=false) for a confirm run.
Records use the u14 schema (i,s,l,eng,n,by,v,hv,hv_bad) so u14_merge-style merging works: the last record per index wins."""
import sys,os,json,subprocess,re,math,time,gzip
from multiprocessing import Pool
H=os.path.dirname(os.path.abspath(__file__)); TMX=os.path.join(H,"tmx"); U13=os.path.join(H,"u13")
FAM={"hlgc10":"H","hl10":"H","hlbig":"H","macsel":"B","mac12":"B","mac21":"B","mac8":"B","mac6":"B","u13":"U"}
RX=re.compile(r"RES status=(-?\d+) steps=(\d+) log=([\d.]+)")
def run1(tool,code,secs):
    secs=max(0.2,secs); cmd=[U13,code,"%.2f"%secs] if tool=="u13" else [TMX,tool,code,"%.2f"%secs]
    try: o=subprocess.run(cmd,capture_output=True,text=True,timeout=secs+25).stdout
    except subprocess.TimeoutExpired: return (-1,0,0.0)
    m=RX.search(o); return (int(m[1]),int(m[2]),float(m[3])) if m else (-2,0,0.0)
def verify_halt(code,by,n,te,vcap,dl):
    """re-derive a halt count with engines of other code bases; returns (v,hv,bad)"""
    vt=min(vcap,max(20.0,10*te)); hv={}; fam=FAM.get(by,"B")
    order=["u13","macsel","mac21"] if fam=="H" else ["u13","hlgc10","hl10"]
    for e in order:
        if time.time()+5>dl+vcap: break
        st,nn,lg=run1(e,code,min(vt,max(5.0,dl+vcap-time.time())))
        hv[e]=nn if st==1 else None
        if st==1 and nn==n: break
        if st==1 and nn!=n: break
    agree=any(v==n for v in hv.values()); bad=sum(1 for v in hv.values() if v is not None and v!=n)
    return (agree and bad==0),{k:(str(v) if v is not None else None) for k,v in hv.items()},bad
def verify_nonhalt(code,by,vcap):
    ch={}
    for e in ("mac8","mac6"):
        if e==by: continue
        ch[e]=run1(e,code,min(60.0,vcap))[0]
    return (any(v==2 for v in ch.values()) and not any(v==1 for v in ch.values())),ch
def work(a):
    i,code,t,plan,vcap,dl,rung=a; r=dict(i=i,s=0,l=0.0,eng={},rung=rung); t0=time.time()
    for e,fr in plan:
        rem=dl-time.time()
        if rem<1.0: break
        st,n,lg=run1(e,code,min(t*fr,rem)); r["eng"][e]=(st,round(lg,2)); r["l"]=max(r["l"],lg)
        if st in(1,2):
            r["s"]=st; r["n"]=str(n); r["by"]=e; te=time.time()-t0
            if st==1:
                v,hv,bad=verify_halt(code,e,n,te,vcap,dl); r["v"]=v; r["hv"]=hv; r["hv_bad"]=bad
            else:
                v,ch=verify_nonhalt(code,e,vcap); r["v"]=v; r["hv"]=ch
            break
    r["tt"]=round(time.time()-t0,2); return r
def plan_rungs(N,W,budget,mult,frac,maxr=9):
    ns=[N]
    while len(ns)<maxr and ns[-1]*frac>=2*W: ns.append(int(math.ceil(ns[-1]*frac)))
    denom=sum(n*mult**k for k,n in enumerate(ns)); t0=budget*W/denom
    return ns,[t0*mult**k for k in range(len(ns))]
def engine_plan(prev):
    """prev: eng dict of the last rung -> [(engine,fraction)]"""
    if not prev: return [("hlgc10",0.5),("macsel",0.5)]
    h=prev.get("hlgc10",(0,0)); b=prev.get("macsel",(0,0))
    if b[0] in (8,): return [("hlgc10",1.0)]
    if h[0] in (8,9): return [("macsel",1.0)]
    return [("hlgc10",0.65),("macsel",0.35)] if h[1]>=b[1] else [("macsel",0.65),("hlgc10",0.35)]
if __name__=="__main__":
    ar=sys.argv[1:]; opt=lambda k,d:(ar[ar.index(k)+1] if k in ar else d)
    lst,a,b=ar[0],int(ar[1]),int(ar[2]); hours=float(opt("--hours","5.5")); W=int(opt("--workers","0")) or os.cpu_count()
    out=opt("--out","out/shard_%d.jsonl"%a); mult=float(opt("--mult","4")); frac=float(opt("--frac","0.25")); vcap=float(opt("--vcap","300")); maxr=int(opt("--maxrungs","9")); reserve=float(opt("--reserve","600"))
    op=gzip.open if lst.endswith(".gz") else open; L=[l.strip() for l in op(lst,"rt") if l.strip()]; b=min(b or len(L),len(L))
    os.makedirs(os.path.dirname(out) or ".",exist_ok=True); T0=time.time(); DL=T0+hours*3600; SEARCH_DL=DL-reserve
    decided=set()
    if os.path.exists(out):
        for l in open(out):
            try:
                r=json.loads(l)
                if r["s"]!=0: decided.add(r["i"])
            except Exception: pass
    idx=[i for i in range(a,b) if i not in decided]; N=len(idx)
    ns,ts=plan_rungs(N,W,max(60.0,SEARCH_DL-time.time()),mult,frac,maxr)
    print("slice [%d,%d): %d machines, %d workers; rungs n=%s t=%s"%(a,b,N,W,ns,[round(x,2) for x in ts]),flush=True)
    state={i:dict(eng={},hist=[]) for i in idx}; alive=list(idx); nd=0; f=open(out,"a")
    with Pool(W) as P:
        for k,(nk,tk) in enumerate(zip(ns,ts)):
            if time.time()>SEARCH_DL-1: break
            if k>0:
                def proj(i):
                    h=state[i]["hist"]; l1=h[-1][1]
                    sl=1.0
                    if len(h)>=2 and h[-1][0]>h[-2][0]: sl=min(3.0,max(0.3,(h[-1][1]-h[-2][1])/math.log10(h[-1][0]/h[-2][0])))
                    return l1+sl*math.log10(tk/h[-1][0])
                alive=sorted(alive,key=proj,reverse=True)[:nk]
            tasks=[(i,L[i],tk,engine_plan(state[i]["eng"]),vcap,SEARCH_DL+vcap,k) for i in alive]
            t1=time.time(); newalive=[]
            for r in P.imap_unordered(work,tasks,chunksize=1):
                i=r["i"]; state[i]["eng"]=r["eng"]; state[i]["hist"].append((tk,r["l"])); r["tk"]=round(tk,2)
                f.write(json.dumps(r)+"\n"); f.flush()
                if r["s"]==0: newalive.append(i)
                else: nd+=1
            alive=newalive
            print("rung %d: %d machines x %.1fs: %.0fs wall, undecided %d, decided so far %d, best reach 10^%.2f"%(k,len(tasks),tk,time.time()-t1,len(alive),nd,max([state[i]["hist"][-1][1] for i in alive]+[0])),flush=True)
    print("done in %.0fs; decided %d of %d"%(time.time()-T0,nd,N),flush=True)
