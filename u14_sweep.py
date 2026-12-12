#!/usr/bin/env python3
"""u14_sweep.py LIST START END SECS OUT.jsonl [--workers W] [--engines macsel,hl10] [--tcsteps N] [--vsecs V]
Per machine: (1) tcd cycler / translated-cycler decider (plain, capped at --tcsteps steps) with independent in-process re-check of its claim;
(2) tmx accelerator engines (default macsel then hl10, SECS split equally) for reach, halts and block-engine non-halt claims;
(3) verification: halt -> a second, different tmx engine must give the same step count; non-halt (status 2) -> mac8 must also report 2.
Record: i, code, s (0 undecided, 1 halt, 2 non-halt, 3 TC/cycler claim), l (best log10 reach), eng (engine -> status,log), kind, v (verified), n (steps)."""
import sys,os,json,subprocess,re,math,time,gzip
from multiprocessing import Pool
H=os.path.dirname(os.path.abspath(__file__)); TMX=os.path.join(H,"tmx"); TCD=os.path.join(H,"tcd")
sys.path.insert(0,H)
import tcverify
def tmx(tool,code,secs):
    try: o=subprocess.run([TMX,tool,code,"%.2f"%secs],capture_output=True,text=True,timeout=secs+20).stdout
    except subprocess.TimeoutExpired: return (-1,0,0.0)
    m=re.search(r"RES status=(-?\d+) steps=(\d+) log=([\d.]+)",o)
    return (int(m[1]),int(m[2]),float(m[3])) if m else (-2,0,0.0)
def work(a):
    i,code,secs,engines,tcsteps,vsecs=a; r=dict(i=i,s=0,l=0.0,eng={})
    t=subprocess.run([TCD,"="+code,"0","0",str(tcsteps)],capture_output=True,text=True).stdout.split()
    if len(t)>=3 and t[2] in("CYCLER","TCR","TCL"):
        ok=tcverify.check(code,t[2],[int(x) for x in t[3:]]) if int(t[4])<=3_000_000 else None
        r.update(s=3,kind=t[2],ev=t[3:],v=ok); return r
    if len(t)>=4 and t[2]=="HALT": r["tc_halt"]=int(t[3])
    per=secs/len(engines); best=None
    for e in engines:
        st,n,lg=tmx(e,code,per); r["eng"][e]=(st,round(lg,2)); r["l"]=max(r["l"],lg)
        if st in(1,2): best=(e,st,n); break
    if best:
        e,st,n=best; r["s"]=st; r["n"]=str(n); r["by"]=e
        if st==1:
            oth={x:tmx(x,code,vsecs) for x in ("mac8","hl10","mac6") if x!=e}
            r["hv"]={x:(v[1] if v[0]==1 else None) for x,v in oth.items()}
            agree=sum(1 for v in r["hv"].values() if v==n); bad=sum(1 for v in r["hv"].values() if v is not None and v!=n)
            r["v"]=(agree>=1 and bad==0); r["hv_bad"]=bad
        else:
            ch={x:tmx(x,code,vsecs)[0] for x in ("mac8","mac6") if x!=e}
            r["hv"]=ch; r["v"]=any(v==2 for v in ch.values()) and not any(v==1 for v in ch.values())
    return r
if __name__=="__main__":
    ar=sys.argv[1:]; opt=lambda k,d:(ar[ar.index(k)+1] if k in ar else d)
    lst,a,b,secs,out=ar[0],int(ar[1]),int(ar[2]),float(ar[3]),ar[4]
    W=int(opt("--workers","0")) or os.cpu_count(); engines=opt("--engines","macsel,hl10").split(","); tcs=int(opt("--tcsteps","20000000")); vs=float(opt("--vsecs","30"))
    op=gzip.open if lst.endswith(".gz") else open
    L=[l.strip() for l in op(lst,"rt") if l.strip()]; b=b or len(L)
    done=set()
    if os.path.exists(out): done={json.loads(l)["i"] for l in open(out)}
    jobs=[(i,L[i],secs,engines,tcs,vs) for i in range(a,b) if i not in done]
    with open(out,"a") as f, Pool(W) as P:
        for r in P.imap_unordered(work,jobs,chunksize=1): f.write(json.dumps(r)+"\n"); f.flush()
