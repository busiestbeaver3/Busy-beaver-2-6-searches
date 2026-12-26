/* tmx.c - generalised accelerator suite for ARBITRARY (Q states x S symbols) Turing machines (Q<=16, S<=10, symbols are digits).
 * Code format: bbchallenge, rows joined by '_', each entry 3 chars: write digit, L/R, next state letter; '---' = undefined (halt, step not counted); 'Z' next = explicit halt (step counted).
 * usage: tmx TOOL CODE SECONDS   -> one line  RES status=.. steps=.. log=.. note=..
 * status: 0 timeout, 1 halt, 2 non-halt proven, 3 tape limit, 5 saturated 1e36, 8 block too complex, 9 memory cap, 4 unsupported
 * tools: plain scan jit jitscan win cascade macK(mac6..) macsel phase smart hl6 hl10 hlauto hlbig rec */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <unistd.h>
typedef unsigned __int128 u128; typedef uint64_t u64; typedef uint32_t u32;
#define MAXQ 16
#define MAXS 10
static int NQ,NS,CB; static u64 MSK; static int W[MAXQ][MAXS],D[MAXQ][MAXS],NX[MAXQ][MAXS]; static char CODE[400];
static double now(){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec*1e-9;}
static void parse(const char*c){NQ=0;NS=0;const char*p=c;while(*p&&NQ<MAXQ){int a=0;while(*p&&*p!='_'&&a<MAXS){W[NQ][a]=p[0]=='-'?0:p[0]-'0';D[NQ][a]=p[1]=='L'?-1:1;NX[NQ][a]=p[2]=='-'?-1:(p[2]=='Z'?-2:p[2]-'A');a++;p+=3;}NS=a;NQ++;if(*p=='_')p++;}
 CB=1;while((1<<CB)<NS)CB++;MSK=(1ull<<CB)-1;}
static void p128(u128 x,char*b){if(!x){strcpy(b,"0");return;}char t[48];int n=0;while(x){t[n++]='0'+(int)(x%10);x/=10;}for(int i=0;i<n;i++)b[i]=t[n-1-i];b[n]=0;}
static double lg(u128 x){return x?(double)log10l((long double)x):0.0;}
typedef struct{int status;u128 steps;char note[220];}Res;
#define TS (1u<<26)
#define MARG (1u<<22)
static u64 sm(u64 x){x+=0x9e3779b97f4a7c15ull;x=(x^(x>>30))*0xbf58476d1ce4e5b9ull;x=(x^(x>>27))*0x94d049bb133111ebull;return x^(x>>31);}
static void tape_note(unsigned char*t,Res*r){long f=-1,l=-1,nz=0;for(long i=0;i<(long)TS;i++)if(t[i]){if(f<0)f=i;l=i;nz++;}
 if(f>=0)sprintf(r->note+strlen(r->note)," nz=%ld span=%ld",nz,l-f+1);}

/* ===== prof: 3e7-step trace -> growth/self-loop/sweep profile (prescreen) ===== */
static Res e_prof(double dl){Res r;memset(&r,0,sizeof r);unsigned char*t=calloc(TS,1),*p=t+TS/2,*lo=p,*hi=p;int q=0;u64 n=0,selfl=0,sweep=0,cp=1000;long nz=0;int lastd=0;long sp[9]={0};int ns_=0;
 unsigned vis[MAXQ]={0};char buf[160]="";
 for(;;){for(int i=0;i<(1<<20);i++){int a=*p,nx=NX[q][a];vis[q]|=1u<<a;if(nx<0){if(nx==-2){nz+=(W[q][a]!=0)-(a!=0);*p=W[q][a];n++;}r.status=1;goto done;}
   int w=W[q][a],d=D[q][a];nz+=(w!=0)-(a!=0);*p=w;if(nx==q)selfl++;if(d==lastd)sweep++;lastd=d;p+=d;q=nx;n++;if(p<lo)lo=p;if(p>hi)hi=p;
   if(n==cp){char b[40];sprintf(b," %.0e:%ld/%ld",(double)cp,(long)(hi-lo+1),nz);strcat(buf,b);if(ns_<9)sp[ns_++]=hi-lo+1;cp*=10;}
   if(n>=30000000ull)goto done;}
  if(now()>dl)break;if(p<t+MARG||p>t+TS-MARG){r.status=3;break;}}
 done:r.steps=n;{double al=0;if(ns_>=5&&sp[2]>0)al=log((double)sp[ns_-1]/(double)sp[ns_-3])/log(100.0);
 int pairs=0,tot=NQ*NS;for(int q2=0;q2<NQ;q2++)for(int a=0;a<NS;a++)if(vis[q2]>>a&1)pairs++;
 sprintf(r.note,"span/nz@%s | selfloop=%.3f sweep=%.3f alpha=%.2f pairs=%d/%d",buf,n?(double)selfl/n:0,n?(double)sweep/n:0,al,pairs,tot);}
 free(t);return r;}
/* ===== plain direct ===== */
static Res e_plain(double dl){Res r;memset(&r,0,sizeof r);unsigned char*t=calloc(TS,1),*p=t+TS/2;int q=0;u64 n=0;
 for(;;){for(int i=0;i<(1<<20);i++){int a=*p,nx=NX[q][a];if(nx<0){if(nx==-2){*p=W[q][a];n++;}r.status=1;goto done;}*p=W[q][a];p+=D[q][a];q=nx;n++;}
  if(now()>dl)break;if(p<t+MARG||p>t+TS-MARG){r.status=3;break;}}
 done:r.steps=n;tape_note(t,&r);free(t);return r;}
/* ===== scan: direct + self-loop run skipping (any symbol) ===== */
static Res e_scan(double dl){Res r;memset(&r,0,sizeof r);unsigned char*t=calloc(TS,1),*p=t+TS/2,*lo=t+MARG,*hi=t+TS-MARG;int q=0;u64 n=0;
 for(;;){for(int i=0;i<(1<<18);i++){int a=*p,nx=NX[q][a];if(nx<0){if(nx==-2){*p=W[q][a];n++;}r.status=1;goto done;}
   if(nx==q){int w=W[q][a];unsigned char*s=p;if(D[q][a]>0){while(*p==a&&p<hi){*p=w;p++;}}else{while(*p==a&&p>lo){*p=w;p--;}}n+=(p>s?p-s:s-p);continue;}
   *p=W[q][a];p+=D[q][a];q=nx;n++;}
  if(now()>dl)break;if(p<=lo||p>=hi){r.status=3;break;}}
 done:r.steps=n;tape_note(t,&r);free(t);return r;}
/* ===== jit / jitscan: machine-specific C via gcc ===== */
static Res e_jit_gen(double dl,int scan){double budget=dl-now();Res r;memset(&r,0,sizeof r);char src[64],bin[64],cmd[300];int pid=getpid();sprintf(src,"/tmp/jit_%d.c",pid);sprintf(bin,"/tmp/jit_%d",pid);
 FILE*f=fopen(src,"w");fprintf(f,"#include <stdio.h>\n#include <stdlib.h>\n#include <time.h>\ntypedef unsigned long long u64;static double now(){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec*1e-9;}\nint main(int c,char**v){double dl=now()+atof(v[1]);unsigned char*t=calloc(1u<<26,1),*p=t+(1u<<25),*lo=t+(1<<22),*hi=t+(1<<26)-(1<<22);u64 n=0;goto S_0_0;\n");
 for(int q=0;q<NQ;q++)for(int a=0;a<NS;a++){fprintf(f,"S_%d_%d:",q,a);int nx=NX[q][a];
  if(nx<0){fprintf(f,"%s printf(\"H %%llu\\n\",n);return 0;\n",nx==-2?"n++;":"");continue;}
  if(scan&&nx==q){fprintf(f,"{unsigned char*s=p;while(*p==%d&&p>lo&&p<hi){*p=%d;p%s;}n+=(p>s?p-s:s-p);if(now()>dl||p<=lo||p>=hi){printf(\"T %%llu\\n\",n);return 0;}}\n",a,W[q][a],D[q][a]>0?"++":"--");}
  else fprintf(f,"*p=%d;p+=%d;n++;if(__builtin_expect(!(n&0xFFFFF),0)){if(now()>dl||p<lo||p>hi){printf(\"T %%llu\\n\",n);return 0;}}\n",W[q][a],D[q][a]);
  fprintf(f,"switch(*p){");for(int b=0;b<NS;b++)fprintf(f,"case %d:goto S_%d_%d;",b,nx,b);fprintf(f,"}\n");}
 fprintf(f,"}\n");fclose(f);double t0=now();sprintf(cmd,"gcc -O2 -o %s %s 2>/dev/null",bin,src);if(system(cmd)){r.status=4;return r;}double ct=now()-t0;
 budget-=ct;if(budget<0.05)budget=0.05;sprintf(cmd,"%s %.3f",bin,budget);FILE*p=popen(cmd,"r");char ln[100]={0};char tag;unsigned long long n=0;if(fgets(ln,100,p))sscanf(ln,"%c %llu",&tag,&n);pclose(p);
 r.steps=n;r.status=(ln[0]=='H')?1:0;sprintf(r.note,"compile %.2fs",ct);unlink(src);unlink(bin);return r;}
/* ===== window / cascade: memoised excursions in centred windows (cells packed CB bits) over a direct byte tape ===== */
typedef struct{u64 val,nv;u32 steps;int8_t q,lvl,off,nq,st,used;}CE;
static Res e_cascade(double dl,int single){Res r;memset(&r,0,sizeof r);int maxR=(64/CB-1)/2;int RS[6],nl=0;int cand[5]={2,3,5,8,maxR};
 if(single){RS[nl++]=maxR;}else for(int i=0;i<5;i++)if(cand[i]<=maxR&&(nl==0||cand[i]>RS[nl-1]))RS[nl++]=cand[i];
 unsigned char*t=calloc(TS,1);long pos=TS/2;int q=0;u128 n=0;size_t HS=1u<<21;CE*h=calloc(HS,sizeof(CE));u64 tries[6]={0},hits[6]={0},skipuntil[6]={0},it=0,hitsum=0;u128 sb[6]={0};
 for(;;){
  if(!(++it&0x3FFF)){if(now()>dl)break;if(pos<(long)MARG||pos>(long)(TS-MARG)){r.status=3;break;}}
  int done=0;
  for(int L=nl-1;L>=0&&!done;L--){
   if(it<skipuntil[L])continue;int R=RS[L],WN=2*R+1;u64 v=0;for(int i=0;i<WN;i++)v|=(u64)t[pos-R+i]<<(i*CB);
   u64 key=sm(v*131+q*17+L);CE*e=&h[key&(HS-1)];tries[L]++;
   if(!(e->used&&e->val==v&&e->q==q&&e->lvl==L)){
    int cells[64];for(int i=0;i<WN;i++)cells[i]=(v>>(i*CB))&MSK;int pp=R,qq=q;u64 st=0,cap=20000;int ex=0,hs=0;
    for(;;){int a=cells[pp],nx=NX[qq][a];if(nx<0){if(nx==-2){cells[pp]=W[qq][a];st++;}hs=1;break;}cells[pp]=W[qq][a];st++;pp+=D[qq][a];qq=nx;if(pp<0||pp>=WN){ex=1;break;}if(st>cap)break;}
    if(!(ex||hs)||st<(u64)(L==0?4:R)){if(tries[L]>=256&&hits[L]*50<tries[L]){skipuntil[L]=it+4096;tries[L]=hits[L]=0;}continue;}
    u64 nv=0;for(int i=0;i<WN;i++)nv|=(u64)cells[i]<<(i*CB);
    e->used=1;e->val=v;e->q=q;e->lvl=L;e->nv=nv;e->steps=st;e->st=hs?1:0;e->off=ex?pp-R:0;e->nq=qq;
   } else hits[L]++;
   if(tries[L]>=1024){if(hits[L]*50<tries[L])skipuntil[L]=it+8192;tries[L]=hits[L]=0;}
   n+=e->steps;sb[L]+=e->steps;for(int i=0;i<WN;i++)t[pos-R+i]=(e->nv>>(i*CB))&MSK;
   if(e->st==1){r.status=1;goto fin;}
   pos+=e->off;q=e->nq;done=1;hitsum++;}
  if(!done){int a=t[pos],nx=NX[q][a];
   if(nx<0){if(nx==-2){t[pos]=W[q][a];n++;}r.status=1;goto fin;}
   t[pos]=W[q][a];pos+=D[q][a];q=nx;n++;}}
 fin:r.steps=n;sprintf(r.note,"R=%d.. hits=%llu",RS[nl-1],(unsigned long long)hitsum);tape_note(t,&r);free(t);free(h);return r;}
/* ===== hashlife tree (hash-consed tape tree + memo of "run until head exits node"); level-0 node ids 1..NS = symbols ===== */
typedef struct{u32 node;int8_t entry,q,dir,nq,flag,used;u32 nnode;u128 steps;}HM;
typedef struct{u32*l,*r;uint8_t*lev;u32 n,cap;u32*tab;u32 tmask;u32 blank[40];int j0;HM*memo;u32 mmask;u64 calls;double dl;int abort,mem;}HL;
typedef struct{u32 node;int8_t dir,q,flag;u128 steps;}HR;
static u32 HLCAP=1u<<22;static int HLTB=23;static int GCON=0,HLMB=21;static u64 NGC=0;
static HL*hl_new(int j0){HL*h=calloc(1,sizeof(HL));h->cap=HLCAP;h->l=calloc(h->cap,4);h->r=calloc(h->cap,4);h->lev=calloc(h->cap,1);h->tmask=(1u<<HLTB)-1;h->tab=calloc((size_t)h->tmask+1,4);
 h->mmask=(1u<<HLMB)-1;h->memo=calloc(h->mmask+1,sizeof(HM));h->n=NS+1;h->j0=j0;h->dl=1e18;return h;}
static u32 hl_cons(HL*h,u32 l,u32 r){u64 x=sm(((u64)l<<32)|r);u32 i=x&h->tmask;
 for(;;){u32 id=h->tab[i];if(!id)break;if(h->l[id]==l&&h->r[id]==r)return id;i=(i+1)&h->tmask;}
 if(h->n>=h->cap){h->mem=1;h->abort=1;return l;}
 u32 id=h->n++;h->l[id]=l;h->r[id]=r;h->lev[id]=h->lev[l]+1;h->tab[i]=id;return id;}
static void hl_init_blank(HL*h){h->blank[0]=1;for(int j=1;j<=h->j0;j++)h->blank[j]=hl_cons(h,h->blank[j-1],h->blank[j-1]);}
static HR hl_ev(HL*h,u32 node,int entry,int q0){HR R;memset(&R,0,sizeof R);int lev=h->lev[node];
 if(lev==0){int a=node-1;int nx=NX[q0][a];R.q=q0;R.node=node;if(nx<0){R.flag=1;if(nx==-2){R.node=W[q0][a]+1;R.steps=1;}return R;}
  R.node=W[q0][a]+1;R.dir=D[q0][a];R.q=nx;R.steps=1;return R;}
 u64 mk=sm(((u64)node<<8)|(entry<<5)|q0);HM*m=&h->memo[mk&h->mmask];
 if(m->used&&m->node==node&&m->entry==entry&&m->q==q0){R.node=m->nnode;R.dir=m->dir;R.q=m->nq;R.steps=m->steps;return R;}
 if(!(++h->calls&4095)&&now()>h->dl)h->abort=1;if(h->abort){R.flag=4;return R;}
 u32 A=h->l[node],Bn=h->r[node];int c=entry,e=entry,q=q0;u128 steps=0;u64 it=0;u32 sA=0,sB=0;int sc=-1,sq=-1;
 for(;;){HR r=hl_ev(h,c?Bn:A,e,q);if(r.flag==4){R.flag=4;return R;}
  if(c)Bn=r.node;else A=r.node;steps+=r.steps;q=r.q;
  if(r.flag){R.flag=r.flag;R.node=hl_cons(h,A,Bn);R.q=q;R.steps=steps;if(h->abort)R.flag=4;return R;}
  int d=r.dir;
  if(c==0&&d>0){c=1;e=0;}else if(c==1&&d<0){c=0;e=1;}
  else{R.node=hl_cons(h,A,Bn);R.dir=d;R.q=q;R.steps=steps;if(h->abort){R.flag=4;return R;}
   m=&h->memo[mk&h->mmask];m->used=1;m->node=node;m->entry=entry;m->q=q0;m->nnode=R.node;m->dir=d;m->nq=q;m->steps=steps;return R;}
  it++;if(A==sA&&Bn==sB&&c==sc&&q==sq){R.flag=2;R.node=node;R.steps=steps;return R;}
  if((it&(it-1))==0){sA=A;sB=Bn;sc=c;sq=q;}}}
/* ===== block-macro engine over run-length tape (block of k cells = one symbol; chain steps; exact cycle check); mode 1 = hashlife blocks ===== */
typedef struct{u64 v;u128 c;}Run;typedef struct{Run*a;int n,cap;}Stk;
static void spush(Stk*s,u64 v,u128 c){if(!c)return;if(v==0&&s->n==0)return;if(s->n&&s->a[s->n-1].v==v){s->a[s->n-1].c+=c;return;}
 if(s->n==s->cap){s->cap=s->cap?s->cap*2:64;s->a=realloc(s->a,sizeof(Run)*s->cap);}s->a[s->n].v=v;s->a[s->n].c=c;s->n++;}
static u64 spop(Stk*s){if(!s->n)return 0;Run*r=&s->a[s->n-1];u64 v=r->v;if(--r->c==0)s->n--;return v;}
static void scopy(Stk*d,Stk*s){free(d->a);d->a=malloc(sizeof(Run)*(s->n+1));d->n=s->n;d->cap=s->n+1;memcpy(d->a,s->a,sizeof(Run)*s->n);}
typedef struct{u64 nv;u64 cost;int8_t st,dir,nms,known;}MT; /* st: 0 ok,1 halt,2 loop,3 too complex,4 aborted */
typedef struct{u64 v;int ms,used;MT m;}HE;
typedef struct RE{int k,mode,phase,first;HE*h;size_t hmask;HL*hl;Stk L,R;int ms;u64 cur;u128 steps;u64 macro;int ssq;u64 scur;Stk sL,sR;int hasss;}RE;
static RE*re_new(int k,int mode,int phase){RE*e=calloc(1,sizeof(RE));e->k=k;e->mode=mode;e->phase=phase;e->first=phase>0;e->hmask=(1u<<20)-1;e->h=calloc(e->hmask+1,sizeof(HE));
 if(mode==1){e->hl=hl_new(k);hl_init_blank(e->hl);}return e;}
static void re_free(RE*e){free(e->h);free(e->L.a);free(e->R.a);free(e->sL.a);free(e->sR.a);
 if(e->hl){free(e->hl->l);free(e->hl->r);free(e->hl->lev);free(e->hl->tab);free(e->hl->memo);free(e->hl);}free(e);}
static void blk_sim(RE*e,int ms,u64 v,int pos0,MT*m){int k=e->k,q=ms>>1,pos=pos0;u64 val=v,s=0,nxt=1,sval=0;int sq=-1,spos=0;m->known=1;
 for(;;){int sh=pos*CB;int a=(val>>sh)&MSK,nx=NX[q][a];
  if(nx<0){if(nx==-2){val=(val&~(MSK<<sh))|((u64)W[q][a]<<sh);s++;}m->st=1;m->nv=val;m->cost=s;return;}
  val=(val&~(MSK<<sh))|((u64)W[q][a]<<sh);s++;pos+=D[q][a];q=nx;
  if(pos<0){m->dir=-1;m->nms=q*2+1;m->nv=val;m->cost=s;return;}
  if(pos>=k){m->dir=1;m->nms=q*2;m->nv=val;m->cost=s;return;}
  if(sq==q&&spos==pos&&sval==val){m->st=2;return;}
  if(s==nxt){sq=q;spos=pos;sval=val;nxt*=2;}
  if(s>3000000){m->st=3;return;}}}
static void hl_trans(RE*e,int ms,u64 v,MT*m){HL*h=e->hl;u32 node=v?(u32)v:h->blank[h->j0];HR r=hl_ev(h,node,ms&1,ms>>1);m->known=1;
 if(r.flag==4){m->st=4;return;}
 u64 nv=(r.node==h->blank[h->j0])?0:r.node;m->nv=nv;m->cost=(u64)r.steps;if(r.steps>(u128)0xFFFFFFFFFFFFFFFFull){m->st=3;return;} /* cost is 64-bit; never let a halt/loop flag hide an unrepresentable count */
 if(r.flag==1){m->st=1;return;}if(r.flag==2){m->st=2;return;}
 m->dir=r.dir;m->nms=r.q*2+(r.dir>0?0:1);}
static MT*getmt(RE*e,int ms,u64 v){size_t i=sm(v*64+ms)&e->hmask;HE*h=&e->h[i];if(h->used&&h->v==v&&h->ms==ms)return &h->m;
 memset(h,0,sizeof(HE));h->used=1;h->v=v;h->ms=ms;
 if(e->mode==0)blk_sim(e,ms,v,(ms&1)?e->k-1:0,&h->m);else hl_trans(e,ms,v,&h->m);
 if(h->m.st==4)h->used=0;return &h->m;}
static const u128 CAPV=(u128)1000000000000ULL*1000000000000ULL*1000000000000ULL; /* 1e36 */

/* ===== exact-N mode: stop at exactly STEPN steps and print a canonical tape fingerprint (for cross-engine verification) ===== */
static u128 STEPN=0;static unsigned char FC[8192];static int FCN,FPOS,FQ;
static int exp_node(HL*h,u32 n,unsigned char*out){if(h->lev[n]==0){out[0]=n-1;return 1;}int a=exp_node(h,h->l[n],out);return a+exp_node(h,h->r[n],out+a);}
static int expand_blk(RE*e,u64 v,unsigned char*out){if(e->mode==0){for(int i=0;i<e->k;i++)out[i]=(v>>(i*CB))&MSK;return e->k;}HL*h=e->hl;u32 node=v?(u32)v:h->blank[h->j0];return exp_node(h,node,out);}
static void part_finish(RE*e,MT*m,int first){u128 rem=STEPN-e->steps;int d=m->dir;
 if(!first&&m->st==0&&m->nms==e->ms){Stk*fwd=d>0?&e->R:&e->L,*back=d>0?&e->L:&e->R;
  if(fwd->n&&fwd->a[fwd->n-1].v==e->cur&&m->cost){u128 f=rem/m->cost;if(f>0){u128 c=fwd->a[fwd->n-1].c;spush(back,m->nv,f);if(c==f)fwd->n--;else fwd->a[fwd->n-1].c=c-f;e->steps+=f*m->cost;rem-=f*m->cost;}}}
 FCN=expand_blk(e,e->cur,FC);int pos=first?e->phase:((e->ms&1)?FCN-1:0);int q=e->ms>>1;
 for(u128 s=0;s<rem;s++){int a=FC[pos],nx=NX[q][a];if(nx<0){if(nx==-2)FC[pos]=W[q][a];break;}FC[pos]=W[q][a];pos+=D[q][a];q=nx;}
 FPOS=pos;FQ=q;e->steps=STEPN;}
static const u64 PM=(1ull<<61)-1,BH=1000003;
static u64 mulm(u64 a,u64 b){return (u64)((u128)a*b%PM);}
static u64 powm(u64 b,u128 e){u64 r=1;while(e){if(e&1)r=mulm(r,b);b=mulm(b,b);e>>=1;}return r;}
typedef struct{u64 H;int started;u128 lz,tz;}FH;
static void fh_run(FH*f,const unsigned char*pat,int l,u128 cnt){if(!cnt)return;int nzf=-1,nzl=-1;for(int i=0;i<l;i++)if(pat[i]){if(nzf<0)nzf=i;nzl=i;}
 if(nzf<0){if(!f->started)f->lz+=(u128)l*cnt;else{f->H=mulm(f->H,powm(BH,(u128)l*cnt));f->tz+=(u128)l*cnt;}return;}
 int i0=0;if(!f->started){f->lz+=nzf;i0=nzf;f->started=1;}
 for(int i=i0;i<l;i++)f->H=(mulm(f->H,BH)+pat[i])%PM;
 u64 hp=0;for(int i=0;i<l;i++)hp=(mulm(hp,BH)+pat[i])%PM;
 if(cnt>1){u128 rest=cnt-1;u64 bl=powm(BH,l),blc=powm(BH,(u128)l*rest);u64 geo=mulm((blc+PM-1)%PM,powm((bl+PM-1)%PM,PM-2));f->H=(mulm(f->H,blc)+mulm(hp,geo))%PM;}
 f->tz=l-1-nzl;}
static void fp_print(RE*e){FH f={0,0,0,0};unsigned char buf[8192];u128 cum=0;char a[48];
 for(int i=0;i<e->L.n;i++){int l=expand_blk(e,e->L.a[i].v,buf);fh_run(&f,buf,l,e->L.a[i].c);cum+=(u128)l*e->L.a[i].c;}
 fh_run(&f,FC,FCN,1);
 for(int i=e->R.n-1;i>=0;i--){int l=expand_blk(e,e->R.a[i].v,buf);fh_run(&f,buf,l,e->R.a[i].c);}
 u64 H=mulm(f.H,powm(powm(BH,PM-2),f.tz));long long rel=(long long)((__int128)(cum+FPOS)-(__int128)f.lz);
 p128(STEPN,a);printf("FP steps=%s state=%d rel=%lld hash=%llu\n",a,FQ,rel,(unsigned long long)H);}
static void fp_plain(u128 N){unsigned char*t=calloc(TS,1),*p=t+TS/2;int q=0;u128 n=0;
 while(n<N){int a=*p,nx=NX[q][a];if(nx<0){if(nx==-2){*p=W[q][a];n++;}char b[48];p128(n,b);printf("HALT steps=%s\n",b);return;}*p=W[q][a];p+=D[q][a];q=nx;n++;if(p<t+8||p>t+TS-8){printf("TAPELIMIT\n");return;}}
 long f=-1,l=-1;for(long i=0;i<(long)TS;i++)if(t[i]){if(f<0)f=i;l=i;}u64 H=0;for(long i=f;i<=l;i++)H=(mulm(H,BH)+t[i])%PM;char b[48];p128(N,b);printf("FP steps=%s state=%d rel=%ld hash=%llu\n",b,q,(long)((p-t)-f),(unsigned long long)H);}
/* hashlife garbage collection: keep only nodes reachable from the tape (run stacks, current block, blank nodes); children have smaller ids than parents.
 memo entries survive when both their node and result node survive. Macro-transition cache and cycle snapshot are dropped (cheap to rebuild). */
static void hl_gc(RE*e){HL*h=e->hl;u32 n0=h->n;unsigned char*mk=calloc(n0,1);u32*mp=calloc(n0,4);
#define MKR(v) {u32 _v=(u32)(v);if(_v)mk[_v]=1;}
 for(int i=0;i<e->L.n;i++)MKR(e->L.a[i].v);for(int i=0;i<e->R.n;i++)MKR(e->R.a[i].v);MKR(e->cur);for(int j=0;j<=h->j0;j++)MKR(h->blank[j]);
 for(u32 id=n0-1;id>(u32)NS;id--)if(mk[id]){mk[h->l[id]]=1;mk[h->r[id]]=1;}
 for(u32 id=1;id<=(u32)NS;id++){mk[id]=1;mp[id]=id;}
 u32 n=NS+1;memset(h->tab,0,((size_t)h->tmask+1)*4);
 for(u32 id=NS+1;id<n0;id++)if(mk[id]){u32 l=mp[h->l[id]],r=mp[h->r[id]];h->l[n]=l;h->r[n]=r;h->lev[n]=h->lev[id];u32 i=sm(((u64)l<<32)|r)&h->tmask;while(h->tab[i])i=(i+1)&h->tmask;h->tab[i]=n;mp[id]=n++;}
 for(int i=0;i<e->L.n;i++)if(e->L.a[i].v)e->L.a[i].v=mp[(u32)e->L.a[i].v];for(int i=0;i<e->R.n;i++)if(e->R.a[i].v)e->R.a[i].v=mp[(u32)e->R.a[i].v];
 if(e->cur)e->cur=mp[(u32)e->cur];for(int j=0;j<=h->j0;j++)h->blank[j]=mp[h->blank[j]];
 size_t MS=(size_t)h->mmask+1;HM*old=h->memo;HM*nw=calloc(MS,sizeof(HM));
 for(size_t i=0;i<MS;i++){HM*m=&old[i];if(!m->used||m->node>=n0||m->nnode>=n0||!mk[m->node]||!mk[m->nnode])continue;HM x=*m;x.node=mp[m->node];x.nnode=mp[m->nnode];
  u64 key=sm(((u64)x.node<<8)|(x.entry<<5)|x.q);nw[key&h->mmask]=x;}
 free(old);h->memo=nw;h->n=n;h->mem=0;h->abort=0;memset(e->h,0,(e->hmask+1)*sizeof(HE));e->hasss=0;NGC++;free(mk);free(mp);}
static int re_run(RE*e,double dl,char*note){u128 gcat=0;int gcn=0;if(e->hl){e->hl->dl=dl;if(!e->hl->mem)e->hl->abort=0;}
 for(;;){for(int it=0;it<(1<<12);it++){
   MT*m;int first=0;MT tmp;
   if(e->first){e->first=0;memset(&tmp,0,sizeof tmp);blk_sim(e,0,0,e->phase,&tmp);m=&tmp;first=1;}else m=getmt(e,e->ms,e->cur);
   if(m->st==4){if(e->hl&&e->hl->mem){if(!GCON)return 9;if(gcn&&e->steps==gcat){if(++gcn>2)return 9;}else gcn=1;gcat=e->steps;hl_gc(e);if(e->hl->n>e->hl->cap/4*3)return 9;continue;}return 0;}
   if(m->st==3)return 8;
   if(STEPN&&m->st!=2){u128 need=m->cost;if(!first&&m->st==0&&m->nms==e->ms){Stk*f2=m->dir>0?&e->R:&e->L;if(f2->n&&f2->a[f2->n-1].v==e->cur)need=(f2->a[f2->n-1].c+1)*(u128)m->cost;}if(e->steps+need>STEPN){part_finish(e,m,first);return 7;}}
   if(m->st==1){e->steps+=m->cost;return 1;}
   if(m->st==2){strcpy(note,"inner block loop forever");return 2;}
   int d=m->dir;Stk*fwd=d>0?&e->R:&e->L,*back=d>0?&e->L:&e->R;
   if(!first&&m->nms==e->ms){
    if(fwd->n&&fwd->a[fwd->n-1].v==e->cur){Run top=fwd->a[fwd->n-1];if(m->cost&&top.c+1>CAPV/m->cost)return 5;fwd->n--;e->steps+=(top.c+1)*m->cost;spush(back,m->nv,top.c+1);e->cur=spop(fwd);goto post;}
    if(!fwd->n&&e->cur==0){strcpy(note,"runs over blank forever");return 2;}}
   e->steps+=m->cost;spush(back,m->nv,1);e->cur=spop(fwd);e->ms=m->nms;
   post:e->macro++;
   if(e->steps>CAPV)return 5;
   if((e->macro&(e->macro-1))==0){e->hasss=1;scopy(&e->sL,&e->L);scopy(&e->sR,&e->R);e->ssq=e->ms;e->scur=e->cur;}
   else if(e->hasss&&e->ms==e->ssq&&e->cur==e->scur&&e->L.n==e->sL.n&&e->R.n==e->sR.n&&!memcmp(e->L.a,e->sL.a,sizeof(Run)*e->L.n)&&!memcmp(e->R.a,e->sR.a,sizeof(Run)*e->R.n)){strcpy(note,"exact cycle of run-length configuration");return 2;}
  }
  if(now()>dl)return 0;}}
static Res re_res(RE*e,int st,char*note){Res r;memset(&r,0,sizeof r);r.status=st;strncpy(r.note,note,150);r.steps=e->steps;
 sprintf(r.note+strlen(r.note)," macro=%llu runs=%d/%d",(unsigned long long)e->macro,e->L.n,e->R.n);return r;}
/* ---- controllers: successive halving over block sizes/phases/levels (resumable engines, no work discarded) ---- */
static int terminal(int st){return st==1||st==2||st==5;}
static Res fin_res(RE*e,int st,char*note,const char*tag){Res r=re_res(e,st,note);char b[48];sprintf(b," %s",tag);strncat(r.note,b,48);return r;}
static Res ctl_select(const int*ks,const int*phs,int nk,int mode,double dl,double frac){RE*es[40];int al[40];int na=nk;double t0=now(),ph=(dl-t0)*frac;char note[200]="";Res r;memset(&r,0,sizeof r);
 for(int i=0;i<nk;i++){es[i]=re_new(ks[i],mode,phs?phs[i]:0);al[i]=1;}
 for(int rd=0;rd<3&&na>1;rd++){double per=ph/3/na;
  for(int i=0;i<nk;i++){if(!al[i])continue;int st=re_run(es[i],now()+per,note);
   if(terminal(st)){char tg[40];sprintf(tg,"k=%d ph=%d",ks[i],phs?phs[i]:0);return fin_res(es[i],st,note,tg);}
   if(st==8||st==9){al[i]=0;na--;}}
  if(na<=1)break;int keep=(na+1)/2;
  while(na>keep){int w=-1;for(int i=0;i<nk;i++)if(al[i]&&(w<0||es[i]->steps<es[w]->steps))w=i;al[w]=0;na--;}}
 int w=-1;for(int i=0;i<nk;i++)if(al[i]&&(w<0||es[i]->steps>es[w]->steps))w=i;
 if(w<0){r.status=8;strcpy(r.note,"all candidate sizes too complex");return r;}
 int st=re_run(es[w],dl,note);char tg[40];sprintf(tg,"k=%d ph=%d",ks[w],phs?phs[w]:0);return fin_res(es[w],st,note,tg);}
/* ---- smart: analysis of a 150k-step trace -> tape/sweep periods -> candidate block sizes ---- */
static int tape_periods(const unsigned char*c,long n,int*chosen){double cov[49];double best=0;for(int p=1;p<=48;p++){long seg=0,tot=0;for(long i=0;i+p<n;i++){if(c[i]==c[i+p])seg++;else{if(seg>=2*p+12)tot+=seg+p;seg=0;}}if(seg>=2*p+12)tot+=seg+p;cov[p]=(double)tot/(n?n:1);if(cov[p]>best)best=cov[p];}
 int nc=0;for(int p=1;p<=48&&nc<3;p++){if(cov[p]>=0.3&&cov[p]>=0.6*best){int mult=0;for(int i=0;i<nc;i++)if(p%chosen[i]==0)mult=1;if(!mult)chosen[nc++]=p;}}return nc;}
static int gcdi(int a,int b){return b?gcdi(b,a%b):a;}
static int cand_sizes(int*per,int np,int*out,int kmax){int n=0;int base[5]={1,2,3,4,6};
#define ADDC(x) {int xx=(x);if(xx>=1&&xx<=kmax){int f=0;for(int i=0;i<n;i++)if(out[i]==xx)f=1;if(!f&&n<24)out[n++]=xx;}}
 for(int i=0;i<5;i++)ADDC(base[i]);for(int i=0;i<np;i++)ADDC(per[i]);for(int i=0;i<np;i++)for(int j=i+1;j<np;j++)ADDC(per[i]/gcdi(per[i],per[j])*per[j]);int n0=n;for(int i=0;i<n0;i++)ADDC(2*out[i]);return n;}
static int analyse(int*cands,int kmax){unsigned char*t=calloc(1<<20,1);long pos=1<<19,lo=pos,hi=pos;int q=0;int lastd=0;long runlen=0;int states[4096];int ns=0;int sweepc[49]={0};
 for(int i=0;i<150000;i++){int a=t[pos],nx=NX[q][a];if(nx<0)break;t[pos]=W[q][a];int d=D[q][a];pos+=d;if(pos<lo)lo=pos;if(pos>hi)hi=pos;if(pos<4||pos>(1<<20)-4)break;
  if(d==lastd){runlen++;if(ns<4096)states[ns++]=q;}else{if(runlen>=90&&ns>=30){int*st=states+8;int m=ns-8;for(int p=1;p<=48;p++){if(m<3*p)break;int ok=1;for(int j=0;j+p<m;j++)if(st[j]!=st[j+p]){ok=0;break;}if(ok){sweepc[p]++;break;}}}runlen=1;lastd=d;ns=0;states[ns++]=q;}q=nx;}
 int chosen[8];int nc=tape_periods(t+lo,hi-lo+1,chosen);int per[8],np=0;for(int i=0;i<nc;i++)per[np++]=chosen[i];
 for(int r=0;r<3;r++){int b=0;for(int p=1;p<=48;p++)if(sweepc[p]>sweepc[b])b=p;if(b&&sweepc[b]>0&&np<7){per[np++]=b;sweepc[b]=0;}}free(t);return cand_sizes(per,np,cands,kmax);}
/* ---- edge-extension record times (for recurrence fits in python) ---- */
static Res e_rec(double dl){Res r;memset(&r,0,sizeof r);unsigned char*t=calloc(TS,1);long pos=TS/2,lo=pos,hi=pos;int q=0;u64 n=0;
 static u64 rt[2][4000];int rc[2]={0,0};
 for(;;){for(int i=0;i<(1<<20);i++){int a=t[pos],nx=NX[q][a];if(nx<0){if(nx==-2)n++;r.status=1;goto done;}
   t[pos]=W[q][a];pos+=D[q][a];q=nx;n++;int s=-1;if(pos<lo){lo=pos;s=0;}else if(pos>hi){hi=pos;s=1;}if(s>=0&&rc[s]<4000)rt[s][rc[s]++]=n;}
  if(now()>dl)break;if(pos<(long)MARG||pos>(long)(TS-MARG)){r.status=3;break;}}
 done:r.steps=n;printf("L:");for(int i=0;i<rc[0];i++)printf("%llu,",(unsigned long long)rt[0][i]);printf("\nR:");for(int i=0;i<rc[1];i++)printf("%llu,",(unsigned long long)rt[1][i]);printf("\n");free(t);return r;}
static double FRAC=0.35;
static Res lone(int k,int mode,int phase,double dl){char note[200]="";RE*e=re_new(k,mode,phase);int st=re_run(e,dl,note);return re_res(e,st,note);}
int main(int c,char**v){if(c<4){fprintf(stderr,"usage: tmx TOOL CODE SECONDS\n");return 2;}strncpy(CODE,v[2],399);parse(CODE);double dl=now()+atof(v[3]);const char*T=v[1];Res r;memset(&r,0,sizeof r);
 int kmax=64/CB;if(c>4)FRAC=atof(v[4]);
 if(!strncmp(T,"fp",2)){u128 N=(u128)strtoull(getenv("TMX_N"),0,10);const char*U=T+2;if(!strcmp(U,"plain")){fp_plain(N);return 0;}
  RE*e=NULL;if(!strncmp(U,"mac",3)){int k=atoi(U+3),ph=0;if(strchr(U,'p'))ph=atoi(strchr(U,'p')+1);if(k>kmax)k=kmax;e=re_new(k,0,ph);}else if(!strncmp(U,"hl",2))e=re_new(atoi(U+2),1,0);
  if(!e){fprintf(stderr,"bad fp tool\n");return 2;}STEPN=N;char note[200]="";int st=re_run(e,now()+200,note);
  if(st==7)fp_print(e);else{char b[48];p128(e->steps,b);if(st==1)printf("HALT steps=%s\n",b);else printf("NOFP status=%d steps=%s\n",st,b);}return 0;}
 if(!strcmp(T,"prof"))r=e_prof(dl);else if(!strcmp(T,"plain"))r=e_plain(dl);else if(!strcmp(T,"scan"))r=e_scan(dl);else if(!strcmp(T,"jit"))r=e_jit_gen(dl,0);else if(!strcmp(T,"jitscan"))r=e_jit_gen(dl,1);
 else if(!strcmp(T,"win"))r=e_cascade(dl,1);else if(!strcmp(T,"cascade"))r=e_cascade(dl,0);else if(!strcmp(T,"rec"))r=e_rec(dl);
 else if(!strncmp(T,"mac",3)&&strchr(T,'p')&&atoi(T+3)>0){int k=atoi(T+3),ph=atoi(strchr(T,'p')+1);if(k>kmax)k=kmax;if(ph>=k)ph=0;r=lone(k,0,ph,dl);}
 else if(!strncmp(T,"mac",3)&&atoi(T+3)>0){int k=atoi(T+3);if(k>kmax)k=kmax;r=lone(k,0,0,dl);}
 else if(!strcmp(T,"macsel")){int all[16]={1,2,3,4,5,6,7,8,9,10,12,14,16,18,21,24};int ks[16],n=0;for(int i=0;i<16;i++)if(all[i]<=kmax)ks[n++]=all[i];r=ctl_select(ks,NULL,n,0,dl,FRAC);}
 else if(!strcmp(T,"phase")){int ks[24],ph[24],n=0;int kk[3]={6,9,12};for(int a=0;a<3;a++){int k=kk[a];if(k>kmax)continue;int step=a==0?1:(a==1?3:4);for(int p=0;p<k;p+=step){ks[n]=k;ph[n]=p;n++;}}r=ctl_select(ks,ph,n,0,dl,FRAC);}
 else if(!strcmp(T,"smart")){int cand[24];int n=analyse(cand,kmax);r=ctl_select(cand,NULL,n,0,dl,FRAC);}
 
 else if(!strncmp(T,"hlgc",4)){int j=atoi(T+4);if(j<1)j=10;GCON=1;int b=getenv("TMX_CAPBITS")?atoi(getenv("TMX_CAPBITS")):23;HLCAP=1u<<b;HLTB=b+1;if(getenv("TMX_MEMOBITS"))HLMB=atoi(getenv("TMX_MEMOBITS"));r=lone(j,1,0,dl);sprintf(r.note+strlen(r.note)," gc=%llu",(unsigned long long)NGC);}
 else if(!strcmp(T,"hlbig")){HLCAP=1u<<24;HLTB=25;r=lone(8,1,0,dl);}
 else if(!strcmp(T,"hlauto")){int ks[5]={4,6,8,10,12};r=ctl_select(ks,NULL,5,1,dl,FRAC);}
 else if(!strncmp(T,"hl",2)&&atoi(T+2)>0){r=lone(atoi(T+2),1,0,dl);}
 else{fprintf(stderr,"bad tool\n");return 2;}
 char a[48];p128(r.steps,a);printf("RES status=%d steps=%s log=%.3f note=%s\n",r.status,a,lg(r.steps),r.note);return 0;}
