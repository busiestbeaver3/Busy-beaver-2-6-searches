#!/usr/bin/env python3
"""gen_dsim.py CODE OUT.c  -> machine-specific direct simulator (no macros, no skipping, no shared code with tmx/u13).
dsim SNAPS I        : simulate segment I (snapshot I -> snapshot I+1, exactly N[I+1]-N[I] steps) and require the identical configuration.
dsim SNAPS I final  : simulate from snapshot I until the undefined transition (halt), print the number of steps.
Hot loop: one goto-state per (state,symbol); the step counter is checked every 2^20 steps; the head is bounds-checked at the same points."""
import sys
code=sys.argv[1]; rows=code.split("_"); S=len(rows[0])//3; Q=len(rows)
W=[[None]*S for _ in range(Q)];D=[[0]*S for _ in range(Q)];X=[[-1]*S for _ in range(Q)]
for q,r in enumerate(rows):
    for a in range(S):
        e=r[3*a:3*a+3]
        if e[0]=='-': continue
        assert e[2]!='Z',"explicit halt not supported"
        W[q][a]=int(e[0]);D[q][a]=1 if e[1]=='R' else -1;X[q][a]=ord(e[2])-65
o=[]
o.append('#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <time.h>\ntypedef unsigned long long u64;typedef unsigned __int128 u128;\n#define Q %d\n#define S %d\n'%(Q,S))
o.append('static const int TW[Q][S]={%s},TD[Q][S]={%s},TX[Q][S]={%s};\n'%tuple(",".join("{%s}"%",".join(str(-1 if v is None else v) for v in rowv) for rowv in M) for M in (W,D,X)))
o.append('#define TS (1ull<<26)\n#define MARG (1ull<<22)\nstatic unsigned char*T;\n')
# fast core: rem is a multiple of 2^20; returns 0 finished, 1 halted(undefined), 2 bounds error
o.append('static int core(int q,unsigned char*p,u64 rem,int*qo,unsigned char**po,u64*remo){\n unsigned char*lo=T+MARG,*hi=T+TS-MARG;\n switch(q){')
for q in range(Q): o.append('case %d: goto C_%d;'%(q,q))
o.append('}\n')
for q in range(Q):
    o.append('C_%d: switch(*p){'%q+"".join('case %d: goto S_%d_%d;'%(a,q,a) for a in range(S))+'}\n')
    for a in range(S):
        o.append('S_%d_%d:'%(q,a))
        if X[q][a]<0: o.append(' *qo=%d;*po=p;*remo=rem;return 1;\n'%q); continue
        o.append(' *p=%d;p%s;rem--;if(__builtin_expect(!(rem&0xFFFFF),0)){if(!rem){*qo=%d;*po=p;*remo=0;return 0;}if(p<lo||p>hi){*qo=%d;*po=p;*remo=rem;return 2;}}goto C_%d;\n'%(W[q][a],'++' if D[q][a]>0 else '--',X[q][a],X[q][a],X[q][a]))
o.append('return 2;}\n')
o.append(r'''
static int slow(int*q,unsigned char**pp,u64 n){unsigned char*p=*pp;int s=*q;for(u64 i=0;i<n;i++){int a=*p;int nx=TX[s][a];if(nx<0){*q=s;*pp=p;return 1;}*p=TW[s][a];p+=TD[s][a];s=nx;}*q=s;*pp=p;return 0;}
static char*rd(FILE*f,u64*N,int*q,long*ho,char**cells){static char line[1<<22];char*b=line;if(!fgets(line,sizeof line,f))return 0;if(line[0]=='#')return rd(f,N,q,ho,cells);
 char cs[1<<21];if(sscanf(line,"%llu %d %ld %s",N,q,ho,cs)!=4)return 0;*cells=strdup(cs);return b;}
static void canon(unsigned char*p,int q,u64 N,char*out,size_t cap){long f=-1,l=-1;for(long i=0;i<(long)TS;i++)if(T[i]){if(f<0)f=i;l=i;}long pos=p-T;long lo=f<0?pos:(pos<f?pos:f),hi=f<0?pos:(pos>l?pos:l);
 if((size_t)(hi-lo)+64>cap){strcpy(out,"TOOBIG");return;}int n=sprintf(out,"%d %ld ",q,pos-lo);for(long i=lo;i<=hi;i++)out[n++]='0'+T[i];out[n]=0;}
int main(int c,char**v){if(c<3){fprintf(stderr,"usage: dsim SNAPS I [final]\n");return 2;}FILE*f=fopen(v[1],"r");if(!f){perror("snaps");return 2;}int I=atoi(v[2]),fin=c>3&&!strcmp(v[3],"final");
 u64 N[2]={0,0};int q[2]={0,0};long ho[2]={0,0};char*cells[2]={0,0};int idx=0;
 for(;;){u64 n;int qq;long h;char*cl;if(!rd(f,&n,&qq,&h,&cl)){fprintf(stderr,"snapshot %d missing\n",I+(fin?0:1));return 2;}
  if(idx==I){N[0]=n;q[0]=qq;ho[0]=h;cells[0]=cl;if(fin)break;}else if(idx==I+1){N[1]=n;q[1]=qq;ho[1]=h;cells[1]=cl;break;}else free(cl);idx++;}
 if(I==0&&!(N[0]==0&&q[0]==0&&strcmp(cells[0],"0")==0&&ho[0]==0)){printf("SEG %d FAIL snapshot 0 is not the blank initial configuration\n",I);return 1;}
 T=calloc(TS,1);if(!T){return 2;}unsigned char*base=T+TS/2;size_t L=strlen(cells[0]);for(size_t i=0;i<L;i++)base[i]=cells[0][i]-'0';
 unsigned char*p=base+ho[0];int st=q[0];struct timespec t0,t1;clock_gettime(CLOCK_MONOTONIC,&t0);
 u64 total=fin?(1ull<<62):N[1]-N[0];u64 tail=fin?0:total&0xFFFFF,body=total-tail;int rc=0;u64 ran=0;
 if(tail){rc=slow(&st,&p,tail);if(rc==1){printf("SEG %d FAIL halted early (undefined transition) after <%llu steps\n",I,(unsigned long long)tail);return 1;}}
 if(!rc){int qo;unsigned char*po;u64 remo;int r=core(st,p,body,&qo,&po,&remo);st=qo;p=po;
  if(r==2){printf("SEG %d FAIL head left safe tape area\n",I);return 1;}
  if(r==1){ran=tail+(body-remo);if(!fin){printf("SEG %d FAIL halted early after %llu of %llu steps\n",I,(unsigned long long)ran,(unsigned long long)total);return 1;}
   /* undefined transition reached: halt step is not counted */
   clock_gettime(CLOCK_MONOTONIC,&t1);double dt=(t1.tv_sec-t0.tv_sec)+(t1.tv_nsec-t0.tv_nsec)*1e-9;printf("FINAL %d halt_after=%llu rate=%.3g/s\n",I,(unsigned long long)ran,ran/dt);return 0;}}
 if(fin){printf("FINAL %d FAIL no halt within 2^62 steps\n",I);return 1;}
 clock_gettime(CLOCK_MONOTONIC,&t1);double dt=(t1.tv_sec-t0.tv_sec)+(t1.tv_nsec-t0.tv_nsec)*1e-9;
 static char got[1<<22];char want[1<<21];canon(p,st,N[1],got,sizeof got);snprintf(want,sizeof want,"%d %ld %s",q[1],ho[1],cells[1]);
 if(strcmp(got,want)){printf("SEG %d FAIL configuration after %llu steps differs from snapshot %d\n",I,(unsigned long long)total,I+1);return 1;}
 printf("SEG %d OK steps=%llu rate=%.3g/s\n",I,(unsigned long long)total,total/dt);return 0;}
''')
open(sys.argv[2],"w").write("".join(o))
