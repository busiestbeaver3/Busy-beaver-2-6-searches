#!/usr/bin/env python3
"""u15_merge.py SHARD_DIR OUT_DIR LIST START END DEEPN   merges shard *.jsonl, writes summary.md, decided_new.txt, claims_unverified.txt,
halts.txt, top_reach.txt, deep_list.txt (top DEEPN undecided by reach, for a deeper run), todo_ranges.txt, manifest.json"""
import sys,os,glob,json,gzip,collections,platform,hashlib
sd,od,lst,a,b,deepn=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]),int(sys.argv[5]),int(sys.argv[6])
op=gzip.open if lst.endswith(".gz") else open
L=[l.strip() for l in op(lst,"rt") if l.strip()]; b=b or len(L); os.makedirs(od,exist_ok=True)
R={}
for fn in glob.glob(os.path.join(sd,"**","*.jsonl"),recursive=True):
    for l in open(fn):
        try: r=json.loads(l); R[r["i"]]=r
        except Exception: pass
miss=[i for i in range(a,b) if i not in R]
rng=[];
for i in miss:
    if rng and rng[-1][1]==i: rng[-1][1]=i+1
    else: rng.append([i,i+1])
open(os.path.join(od,"todo_ranges.txt"),"w").write("".join("%d %d\n"%tuple(x) for x in rng))
C=collections.Counter(); dec=[]; unv=[]; halts=[]; und=[]
for i,r in sorted(R.items()):
    c=L[i]
    if r["s"]==3:
        C["claim:"+r["kind"]+(":verified" if r.get("v") else ":UNVERIFIED")]+=1
        (dec if r.get("v") else unv).append("%s\t%s\t%s\t%d\tu15 tcd %s t=%s (python re-check)\n"%(c,"nonhalt","-",i,r["kind"],r["ev"][:2]))
    elif r["s"]==1:
        C["halt:"+("verified" if r.get("v") else "UNCONFIRMED")]+=1; halts.append((r["l"],i,c,r["n"],r.get("v"),r.get("hv_bad",0)))
        if r.get("v"): dec.append("%s\thalt\t%s\t%d\tu15 %s halt; verified by a different code base\n"%(c,r["n"],i,r.get("by")))
        else: unv.append("%s\thalt-unconfirmed\t%s\t%d\n"%(c,r["n"],i))
    elif r["s"]==2:
        C["nonhalt:"+("verified" if r.get("v") else "UNCONFIRMED")]+=1
        (dec if r.get("v") else unv).append("%s\tnonhalt\t%s\t%d\tu15 %s status 2; mac8/mac6 agree\n"%(c,r.get("n","-"),i,r.get("by")) if r.get("v") else "%s\tnonhalt-unconfirmed\t-\t%d\n"%(c,i))
    else: C["undecided"]+=1; und.append((r["l"],i,c,max(r["eng"],key=lambda e:r["eng"][e][1]) if r["eng"] else "-"))
open(os.path.join(od,"decided_new.txt"),"w").write("# code\tkind\tsteps\tindex_in_LIST\tbasis\n"+"".join(dec))
open(os.path.join(od,"claims_unverified.txt"),"w").write("".join(unv))
halts.sort(reverse=True); open(os.path.join(od,"halts.txt"),"w").write("".join("%.3f %d %s %s %s\n"%(h[0],h[1],h[2],h[3],"verified" if h[4] else "UNCONFIRMED") for h in halts))
und.sort(reverse=True); open(os.path.join(od,"top_reach.txt"),"w").write("".join("%.3f %d %s %s\n"%u for u in und[:2000]))
open(os.path.join(od,"deep_list.txt"),"w").write("".join(u[2]+"\n" for u in und[:deepn]))
eng=collections.Counter(u[3] for u in und[:2000])
hl=halts[0][0] if halts else 0; ul=und[0][0] if und else 0
bad=sum(1 for h in halts if h[5])
S=["# u15 sweep summary","","List `%s` indices %d to %d (%d machines); results for %d; missing %d (see todo_ranges.txt)."%(lst,a,b,b-a,len(R),len(miss)),"","| outcome | count |","|---|---|"]
S+=["| %s | %d |"%(k,v) for k,v in sorted(C.items())]
S+=["","Verified decided machines (written to decided_new.txt): %d. Unverified or unconfirmed claims: %d (claims_unverified.txt)."%(len(dec),len(unv)),
 "Halts whose second engine gave a DIFFERENT count (bug reports): %d."%bad,
 "Longest verified-or-not halt: 10^%.2f steps. Longest undecided reach: 10^%.2f."%(hl,ul),"Best engine among top-2000 undecided: %s."%dict(eng),
 "","Reach beyond the audited N is the engine's own count (lower bound); translated-cycler claims are re-checked by an independent plain Python simulation up to 3e6 steps."]
rg=collections.Counter(); rd=collections.Counter(); rt=0.0
for i,r in R.items():
    rg[r.get("rung",0)]+=1
    if r["s"]!=0: rd[r.get("rung",0)]+=1
S+=["","Final rung reached (rung: machines / decisions made at that rung): "+", ".join("%d: %d / %d"%(k,rg[k],rd[k]) for k in sorted(rg))]
open(os.path.join(od,"summary.md"),"w").write("\n".join(S)+"\n")
json.dump(dict(list=lst,a=a,b=b,runner=platform.platform(),cpus=os.cpu_count(),src={f:hashlib.sha1(open(f,'rb').read()).hexdigest()[:10] for f in ("tmx.c","u13.c","u15_sweep.py") if os.path.exists(f)}),open(os.path.join(od,"manifest.json"),"w"),indent=1)
print("\n".join(S))
