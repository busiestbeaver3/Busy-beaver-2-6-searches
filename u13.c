/* u13.c - A13 "universal" accelerator: dense interned-id block macro machine over run stacks, auto block size.
 * usage: u13 CODE SECONDS [N] [K]    (K fixed block size; default: auto = period analysis + successive halving)
 * Env: U13_CAL=fraction of SECONDS for block-size selection (default 0.12), U13_ENTMAX=log2 max table entries (default 25)
 * Status: 0 timeout,1 halt,2 non-halt proven,5 saturated(1e36),7 exact-N reached,8 block too complex,9 table cap.
 * With N: stop at exactly N and print FP (tmx fingerprint format). Core ideas: no hashing in the run loop (ids interned at fill),
 * chain steps over equal runs, exact cycle detection, 128-bit step counts. */
#include "blk.h"
/* ---- run: returns 0 timeout,1 halt,2 nonhalt,5 sat,7 exactN,8 complex,9 cap ---- */
static int e_run(E*e,double dl,char*note){
 for(;;){for(int it=0;it<(1<<12);it++){
   Ent*m=&e->ent[(size_t)e->cur*e->NMS+e->ms];if(!m->known){fill(e,e->ms,e->cur);if(e->cap_hit)return 9;m=&e->ent[(size_t)e->cur*e->NMS+e->ms];}
   if(m->st==3)return 8;
   if(STEPN&&m->st!=2){u128 need=m->cost;if(m->st==0&&m->nms==e->ms){Stk*f2=m->dir>0?&e->R:&e->L;if(f2->n&&f2->a[f2->n-1].v==e->cur)need=((u128)f2->a[f2->n-1].c+1)*m->cost;}if(e->steps+need>STEPN){fp_finish(e,m,1);return 7;}}
   if(m->st==1){e->steps+=m->cost;return 1;}
   if(m->st==2){strcpy(note,"inner block loop forever");return 2;}
   int d=m->dir;Stk*fwd=d>0?&e->R:&e->L,*back=d>0?&e->L:&e->R;
   if(m->nms==e->ms){
    if(fwd->n&&fwd->a[fwd->n-1].v==e->cur){Run top=fwd->a[fwd->n-1];if(m->cost&&(u128)top.c+1>CAPV/m->cost)return 5;fwd->n--;e->steps+=(u128)(top.c+1)*m->cost;spush(back,m->nid,top.c+1);e->cur=spop(fwd);goto post;}
    if(!fwd->n&&e->cur==0){strcpy(note,"runs over blank forever");return 2;}}
   e->steps+=m->cost;spush(back,m->nid,1);e->cur=spop(fwd);e->ms=m->nms;
   post:e->macro++;if(e->steps>CAPV)return 5;
   if((e->macro&(e->macro-1))==0){e->hasss=1;scopy(&e->sL,&e->L);scopy(&e->sR,&e->R);e->sms=e->ms;e->scur=e->cur;}
   else if(e->hasss&&e->ms==e->sms&&e->cur==e->scur&&e->L.n==e->sL.n&&e->R.n==e->sR.n&&!memcmp(e->L.a,e->sL.a,sizeof(Run)*e->L.n)&&!memcmp(e->R.a,e->sR.a,sizeof(Run)*e->R.n)){strcpy(note,"exact cycle of run-length configuration");return 2;}
  }
  if(now()>dl)return 0;}}
int main(int c,char**v){if(c<3){fprintf(stderr,"usage: u13 CODE SECONDS [N] [K]\n");return 2;}parse(v[1]);double secs=atof(v[2]);double t0=now(),dl=t0+secs;
 STEPN=(c>3&&strtoull(v[3],0,10)>0)?(u128)strtoull(v[3],0,10):0;int kfix=c>4?atoi(v[4]):0;if(getenv("U13_ENTMAX"))ENTMAX=atoi(getenv("U13_ENTMAX"));
 int cb=1;while((1<<cb)<NS)cb++;int kmax=64/cb;if(kmax>24)kmax=24;
 char note[160]="";int st=0;E*best=NULL;int ks[32],nk=0;
 if(kfix){ks[nk++]=kfix>kmax?kmax:kfix;}else{int cand[32];int n=analyse(cand,kmax);for(int i=0;i<n&&nk<30;i++)ks[nk++]=cand[i];}
 /* successive halving over candidate block sizes (resumable engines, no work discarded) */
 E*es[32];int al[32];int na=nk;for(int i=0;i<nk;i++){es[i]=e_new(ks[i]);al[i]=1;}
 double calf=getenv("U13_CAL")?atof(getenv("U13_CAL")):0.12;double ph=secs*calf;if(ph>4.0)ph=4.0;int term=-1;
 if(nk>1){for(int rd=0;rd<3&&na>1;rd++){double per=ph/3/na;for(int i=0;i<nk;i++){if(!al[i])continue;st=e_run(es[i],now()+per,note);
    if(st==1||st==2||st==5||st==7){term=i;goto fin;}if(st==8||st==9){al[i]=0;na--;}}
   if(na<=1)break;int keep=(na+1)/2;while(na>keep){int w=-1;for(int i=0;i<nk;i++)if(al[i]&&(w<0||es[i]->steps<es[w]->steps))w=i;al[w]=0;na--;}}}
 {int w=-1;for(int i=0;i<nk;i++)if(al[i]&&(w<0||es[i]->steps>es[w]->steps))w=i;if(w<0){printf("RES status=8 steps=0 log=0 note=all block sizes too complex k=0\n");return 0;}
  best=es[w];term=w;st=e_run(best,dl,note);}
 fin:best=es[term];
 {char b[48];p128(best->steps,b);printf("RES status=%d steps=%s log=%.3f note=%s k=%d ids=%u macro=%llu runs=%ld/%ld rate=%.3g\n",st,b,lg(best->steps),note,best->k,best->nid,(unsigned long long)best->macro,best->L.n,best->R.n,(double)best->steps/(now()-t0+1e-9));}
 return 0;}
