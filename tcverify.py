#!/usr/bin/env python3
"""tcverify.py OUT.txt  - independent re-check of tcd claims by plain Python simulation (separate code path).
CYCLER t1 t2: state, head offset and full tape equal at t1 and t2.   TCR/TCL t1 t2 pos1 pos2 d: re-simulate to t2, check records, state equality, and window equality
over [pos-d,pos] (mirror for TCL); also recompute d as the real leftward excursion since t1.  Prints OK/BAD per claim and a summary; exit 1 if any BAD."""
import sys
def parse(code):
    T=[]
    for row in code.split("_"):
        T.append([None if row[i]=='-' else (int(row[i]),1 if row[i+1]=='R' else -1,ord(row[i+2])-65) for i in range(0,len(row),3)])
    return T
def check(code,kind,a):
    T=parse(code);tape={};pos=0;q=0
    t1,t2=a[0],a[1]
    snap1=None;hist=[]
    def cfg(): return (q,pos,tuple(sorted((k,v) for k,v in tape.items() if v)))
    if kind=="CYCLER":
        # t1 here is Brent checkpoint index-2^k position; re-simulate and look for equal config at t1c=t1 and t2
        s1=None
        for t in range(t2+1):
            if t==t1: s1=cfg()
            if t==t2: return s1==cfg() and s1 is not None
            tr=T[q][tape.get(pos,0)]
            if tr is None: return False
            w,d,nq=tr;tape[pos]=w;pos+=d;q=nq
        return False
    p1,p2,d=a[2],a[3],a[4];sg=1 if kind=="TCR" else -1
    best=-10**18;s1=None;low=None
    for t in range(t2+1):
        x=sg*pos
        if t==t1:
            if x!=sg*p1: return False
            s1=(q,{k:tape.get(sg*(x-k),0) for k in range(d+1)});low=x
            # everything beyond pos on the record side blank and pos is a record
            if best>=x: return False
            if any(sg*k>x and v for k,v in tape.items()): return False
        if t>=t1 and low is not None: low=min(low,x)
        if t==t2:
            if x!=sg*p2 or best>=x or s1 is None: return False
            if q!=s1[0]: return False
            if any(sg*k>x and v for k,v in tape.items()): return False
            if (sg*p1)-low!=d: return False          # d must be the exact excursion
            return all(tape.get(sg*(x-k),0)==s1[1][k] for k in range(d+1)) and x>sg*p1
        best=max(best,x)
        tr=T[q][tape.get(pos,0)]
        if tr is None: return False
        w,dd,nq=tr;tape[pos]=w;pos+=dd;q=nq
    return False
def main():
  bad=0;n=0
  for l in open(sys.argv[1]):
      p=l.split()
      if len(p)<4 or p[2] not in("CYCLER","TCR","TCL"): continue
      n+=1;ok=check(p[1],p[2],[int(x) for x in p[3:]])
      if not ok: bad+=1;print("BAD",l.strip())
  print("verified %d claims, %d bad"%(n,bad));sys.exit(1 if bad else 0)
if __name__=="__main__": main()
