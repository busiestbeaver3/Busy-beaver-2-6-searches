#!/usr/bin/env python3
"""u13_sweep.py LIST START END SECS OUT.jsonl [--workers W] [--audit-every N] [--deadline-min M]
Runs the dense block engine ./u13 on machines LIST[START:END] (one code per line, .gz ok), SECS seconds each, W processes in parallel.
Every record is verified in an independent way:
  * audit (every N-th machine, N=1 = all): u13 stops at exactly N0 steps and prints a tape fingerprint; the independent tmx engines
    (block macros 'fpmac6' and hashlife 'fphl10', separate code base) must print the same fingerprint (N0 = 10^p, p in 4..8, below the reach)
  * every halt (status 1): step count re-derived by tmx mac4, mac8, mac12, hl10, hlbig; verified = at least 2 give the identical count and none differs (fields hv, hv_agree, hv_bad, hv_ok)
  * every non-halt claim (status 2): re-run by tmx mac6 (status 2 = confirmed)
Plain simulation is never used. Writes one JSON line per machine (i=index in list, s=status, l=log10 steps, n=steps, k=block size) and OUT.meta.json."""
import sys,os,re,json,gzip,time,subprocess,argparse,math
from multiprocessing import Pool
H=os.path.dirname(os.path.abspath(__file__))
U13=os.path.join(H,"u13"); TMX=os.path.join(H,"tmx")
def hv_plan(secs):
    """halt re-derivation by tmx (independent of u13). SECS < 300: standard 5 engines. SECS >= 300 (deep mode): 8 engines, time scaled by min(5, SECS/180)."""
    if secs<300: return [("mac4",60),("mac8",60),("mac12",60),("hl10",30),("hlbig",60)]
    sc=min(5.0,secs/180.0)
    return [(e,int(t*sc)) for e,t in (("mac4",60),("mac6",60),("mac8",60),("mac12",60),("mac16",60),("mac21",60),("hl10",30),("hlbig",60))]
FINDERS=("hlbig","macsel","mac21")   # deep mode: if u13 times out, these tmx engines try to find the halt (then everything is re-derived below)
RES=re.compile(r"RES status=(-?\d+) steps=(\d+) log=([\d.]+) note=(.*?)(?: k=(\d+) ids=(\d+) macro=(\d+) runs=(\S+) rate=(\S+))?$")
def run(cmd,t,env=None):
    try: return subprocess.run(cmd,capture_output=True,text=True,timeout=t,env=env).stdout
    except subprocess.TimeoutExpired: return ""
def res(o):
    for l in o.split("\n"):
        m=RES.match(l.strip())
        if m: return dict(s=int(m[1]),n=m[2],l=float(m[3]),note=m[4].strip(),k=int(m[5] or 0))
    return None
def fp(o):
    for l in o.split("\n"):
        if l.startswith("FP "): return l.strip()
    return None
CLASS={"u13":"u","hlbig":"h","hl10":"h","hlauto":"h"}      # independent code bases: u13 / tmx hashlife / tmx block macros
def eclass(e): return CLASS.get(e,"b")
def ultra(code,T):
    """ULTRA mode (SECS >= 3600): one machine at a time, 4 engines in parallel (4 lanes), stops as soon as the halt count is verified.
    lanes: u13 | macsel | hlbig then hl10 then mac21 | smart then phase.  Verified = identical halt count from >=2 DIFFERENT code bases
    (u13, tmx block macros, tmx hashlife) and no engine that halted gives a different count."""
    import threading
    out={}; procs=[]; stop=threading.Event(); lock=threading.Lock()
    lanes=[[("u13",T)],[("macsel",T)],[("hlbig",900),("hl10",300),("mac21",max(0,T-1200))],[("smart",T//2),("phase",T//2)]]
    def lane(items):
        for eng,t in items:
            if stop.is_set() or t<5: break
            cmd=[U13,code,"%d"%t] if eng=="u13" else [TMX,eng,code,"%d"%t]
            p=subprocess.Popen(cmd,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True)
            with lock: procs.append(p)
            try: o,_=p.communicate(timeout=t+60)
            except subprocess.TimeoutExpired: p.kill(); o,_=p.communicate()
            with lock: out[eng]=res(o)
    ths=[threading.Thread(target=lane,args=(l,),daemon=True) for l in lanes]
    for th in ths: th.start()
    def verdict():
        with lock: h={e:x["n"] for e,x in out.items() if x and x["s"]==1}
        if not h: return None,[],[],False
        cnt={}
        for v in h.values(): cnt[v]=cnt.get(v,0)+1
        n=max(cnt,key=lambda v:(cnt[v],v)); ag=[e for e,v in h.items() if v==n]; bad=[e for e,v in h.items() if v!=n]
        return n,ag,bad,(len(ag)>=2 and not bad and len({eclass(e) for e in ag})>=2)
    while any(th.is_alive() for th in ths):
        time.sleep(2); n,ag,bad,ok=verdict()
        if ok or bad: break
    stop.set()
    with lock: pl=list(procs)
    for p in pl:
        if p.poll() is None: p.kill()
    for th in ths: th.join(timeout=30)
    n,ag,bad,ok=verdict()
    with lock: reach=max([x["l"] for x in out.values() if x]+[0.0])
    return n,ag,bad,ok,reach,{e:(x["n"] if x and x["s"]==1 else None) for e,x in out.items()}
def work(a):
    i,code,secs,audit_every=a; t=time.time()
    if secs>=3600:
        n,ag,bad,ok,reach,hv=ultra(code,int(secs)-120)
        rec=dict(i=i,s=1 if n else 0,l=(round(math.log10(int(n)),3) if n else reach),n=n or "0",k=0,w=round(time.time()-t,2),by="ultra")
        if n: rec.update(hv=hv,hv_agree=len(ag),hv_bad=len(bad),hv_ok=ok)
        else: rec["hv"]=hv
        return rec
    r=res(run([U13,code,"%g"%secs],secs+60))
    if r is None: return dict(i=i,s=-2,l=0.0,n="0",k=0,w=round(time.time()-t,2),note="nooutput")
    by=None
    if r["s"]==0 and secs>=300:         # deep mode: u13 timed out; let tmx engines try to find the halt
        for eng in FINDERS:
            x=res(run([TMX,eng,code,"%d"%min(secs,300)],min(secs,300)+30))
            if x and x["s"]==1: r=dict(s=1,n=x["n"],l=x["l"],k=0,note=""); by=eng; break
    rec=dict(i=i,s=r["s"],l=r["l"],n=r["n"],k=r["k"],w=round(time.time()-t,2))
    if by: rec["by"]=by
    if r["s"]==2: rec["note"]=r["note"][:60]
    if r["s"]==1:                       # halt: three engines must agree on the exact step count
        hv={}
        for eng,secs_ in hv_plan(secs):
            x=res(run([TMX,eng,code,"%d"%secs_],secs_+30)); hv[eng]=x["n"] if (x and x["s"]==1) else None
        rec["hv"]=hv; rec["hv_agree"]=sum(1 for v in hv.values() if v==r["n"]); rec["hv_bad"]=sum(1 for v in hv.values() if v is not None and v!=r["n"])
        rec["hv_ok"]=rec["hv_agree"]>=2 and rec["hv_bad"]==0       # verified: >=2 independent tmx engines give the identical count, none differs
        if by:                           # halt found by a tmx engine, not by u13: need an agreeing engine from the OTHER family (block macro vs hashlife)
            fam=lambda e: "H" if e.startswith("hl") else "B"
            rec["hv_ok"]=rec["hv_ok"] and any(v==r["n"] and fam(e)!=fam(by) for e,v in hv.items())
    if r["s"]==2:                       # non-halt claim: second engine must also prove it
        b=res(run([TMX,"mac6",code,"60"],90)); rec["nh_confirmed"]=bool(b and b["s"]==2)
    if audit_every and i%audit_every==0:
        steps=int(r["n"]); p=None
        for q in range(8,3,-1):
            if 10**q*2<=steps: p=q; break
        if p is not None and r["s"] in (0,5,1,2):
            N=10**p; f0=fp(run([U13,code,"60",str(N)],90)); env=dict(os.environ,TMX_N=str(N))
            f1=fp(run([TMX,"fpmac6",code,"120"],150,env)); f2=fp(run([TMX,"fphl10",code,"120"],150,env))
            fps=[x for x in (f0,f1,f2) if x]; ok=len(set(fps))==1 and len(fps)>=2 and f0 is not None
            rec["au"]=dict(N=N,n=len(fps),ok=ok if len(set(fps))==1 else False,mismatch=len(set(fps))>1)
    return rec
if __name__=="__main__":
    ap=argparse.ArgumentParser(); ap.add_argument("list"); ap.add_argument("start",type=int); ap.add_argument("end",type=int); ap.add_argument("secs",type=float); ap.add_argument("out")
    ap.add_argument("--workers",type=int,default=0); ap.add_argument("--audit-every",type=int,default=50); ap.add_argument("--deadline-min",type=float,default=330)
    A=ap.parse_args(); W=A.workers or os.cpu_count() or 1
    op=gzip.open if A.list.endswith(".gz") else open
    codes=[l.strip() for l in op(A.list,"rt") if l.strip()]; end=len(codes) if A.end<=0 else min(A.end,len(codes))
    jobs=[(i,codes[i],A.secs,A.audit_every) for i in range(A.start,end)]
    t0=time.time(); dl=t0+A.deadline_min*60; done=0; first_gap=None; bad=0
    with open(A.out,"w") as f, Pool(W) as P:
        it=P.imap(work,jobs,chunksize=1)
        for k in range(len(jobs)):
            if time.time()>dl: break
            try: r=it.next(timeout=max(1,dl-time.time()+200))
            except Exception: break
            f.write(json.dumps(r,separators=(",",":"))+"\n"); done+=1
            if done%200==0: f.flush(); print("%d/%d  %.0fs"%(done,len(jobs),time.time()-t0),flush=True)
        P.terminate()
    json.dump(dict(start=A.start,end=end,done_to=A.start+done,complete=(A.start+done>=end),secs=A.secs,workers=W,wall=round(time.time()-t0,1)),open(A.out+".meta.json","w"))
    print("finished %d/%d machines in %.0fs (workers=%d)"%(done,len(jobs),time.time()-t0,W))
