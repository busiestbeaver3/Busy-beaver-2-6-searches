#!/usr/bin/env python3
"""u13_plan.py LIST START END SHARDS -> matrix of contiguous slices to $GITHUB_OUTPUT (or stdout). END<=0 means end of list."""
import sys,os,json,gzip
fn=sys.argv[1]; a=int(sys.argv[2]); b=int(sys.argv[3]); sh=max(1,min(256,int(sys.argv[4])))
op=gzip.open if fn.endswith(".gz") else open
n=sum(1 for l in op(fn,"rt") if l.strip())
b=n if b<=0 or b>n else b; a=max(0,a); assert a<b,"empty range (list has %d machines)"%n
tot=b-a; sh=min(sh,tot); ch=-(-tot//sh)
inc=[dict(shard=i,start=a+i*ch,end=min(b,a+(i+1)*ch)) for i in range(sh) if a+i*ch<b]
print("list=%d range=[%d,%d) shards=%d per_shard=%d"%(n,a,b,len(inc),ch),file=sys.stderr)
out=json.dumps(dict(include=inc),separators=(",",":")); go=os.environ.get("GITHUB_OUTPUT")
open(go,"a").write("matrix=%s\n"%out) if go else print(out)
