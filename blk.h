/* blk.h - shared block-table core (interned ids, run stacks, lazy block fill, exact-N fingerprint). Used by u13, rl, and later engines. */
#ifndef BLK_H
#define BLK_H
#include "common.h"
#include "analyse.h"
typedef struct{u32 v;u64 c;}Run; typedef struct{Run*a;long n,cap;}Stk;
typedef struct{u32 nid,cost;int8_t st,dir,nms,known;}Ent; /* st 0 ok 1 halt 2 loop 3 complex */
typedef struct{int k,CB,NMS;u64 MSK;u64*key;u32 nid,idcap;u32*tab;u32 tmask;Ent*ent;u64 entcap;int cap_hit;
 Stk L,R;int ms;u32 cur;u128 steps;u64 macro;int hasss;Stk sL,sR;int sms;u32 scur;}E;
static const u128 CAPV=(u128)1000000000000ULL*1000000000000ULL*1000000000000ULL;
static int ENTMAX=25;
static u64 hh(u64 x){x+=0x9e3779b97f4a7c15ull;x=(x^(x>>30))*0xbf58476d1ce4e5b9ull;x=(x^(x>>27))*0x94d049bb133111ebull;return x^(x>>31);}
static void spush(Stk*s,u32 v,u64 c){if(!c)return;if(v==0&&s->n==0)return;if(s->n&&s->a[s->n-1].v==v){s->a[s->n-1].c+=c;return;}
 if(s->n==s->cap){s->cap=s->cap?s->cap*2:1024;s->a=realloc(s->a,sizeof(Run)*s->cap);}s->a[s->n].v=v;s->a[s->n].c=c;s->n++;}
static inline u32 spop(Stk*s){if(!s->n)return 0;Run*r=&s->a[s->n-1];u32 v=r->v;if(--r->c==0)s->n--;return v;}
static void scopy(Stk*d,Stk*s){if(d->cap<s->n+1){d->cap=s->n+1;d->a=realloc(d->a,sizeof(Run)*d->cap);}d->n=s->n;memcpy(d->a,s->a,sizeof(Run)*s->n);}
static E*e_new(int k){E*e=calloc(1,sizeof(E));e->k=k;int cb=1;while((1<<cb)<NS)cb++;e->CB=cb;e->MSK=(1ull<<cb)-1;e->NMS=2*NQ;
 e->idcap=1<<12;e->key=malloc(8*e->idcap);e->tmask=(1u<<16)-1;e->tab=calloc(e->tmask+1,4);e->entcap=(u64)e->idcap*e->NMS;e->ent=calloc(e->entcap,sizeof(Ent));
 e->key[0]=0;e->nid=1;e->tab[hh(0)&e->tmask]=1;return e;}
static void e_free(E*e){free(e->key);free(e->tab);free(e->ent);free(e->L.a);free(e->R.a);free(e->sL.a);free(e->sR.a);free(e);}
static u32 intern(E*e,u64 key){u32 i=hh(key)&e->tmask;for(;;){u32 t=e->tab[i];if(!t)break;if(e->key[t-1]==key)return t-1;i=(i+1)&e->tmask;}
 if(e->nid>=e->idcap){if((u64)e->idcap*2*e->NMS>(1ull<<ENTMAX)){e->cap_hit=1;return 0;}u32 nc=e->idcap*2;e->key=realloc(e->key,8*(size_t)nc);e->ent=realloc(e->ent,sizeof(Ent)*(size_t)nc*e->NMS);memset(e->ent+(size_t)e->idcap*e->NMS,0,sizeof(Ent)*(size_t)(nc-e->idcap)*e->NMS);e->idcap=nc;}
 u32 id=e->nid++;e->key[id]=key;
 if((u64)e->nid*2>e->tmask){u32 nm=(e->tmask+1)*2-1;u32*nt=calloc(nm+1,4);for(u32 j=0;j<id;j++){u32 x=hh(e->key[j])&nm;while(nt[x])x=(x+1)&nm;nt[x]=j+1;}free(e->tab);e->tab=nt;e->tmask=nm;}
 u32 x=hh(key)&e->tmask;while(e->tab[x])x=(x+1)&e->tmask;e->tab[x]=id+1;return id;}
static void fill(E*e,int ms,u32 id){int k=e->k,CB=e->CB;u64 MSK=e->MSK;int q=ms>>1,pos=(ms&1)?k-1:0;u64 val=e->key[id];u64 s=0,nxt=1,sval=0;int sq=-1,spos=0;
 Ent m;memset(&m,0,sizeof m);m.known=1;
 for(;;){int sh=pos*CB;int a=(val>>sh)&MSK,nx=NX[q][a];
  if(nx<0){if(nx==-2){val=(val&~(MSK<<sh))|((u64)W[q][a]<<sh);s++;}m.st=1;goto fin;}
  val=(val&~(MSK<<sh))|((u64)W[q][a]<<sh);s++;pos+=D[q][a];q=nx;
  if(pos<0){m.dir=-1;m.nms=q*2+1;goto fin;}if(pos>=k){m.dir=1;m.nms=q*2;goto fin;}
  if(sq==q&&spos==pos&&sval==val){m.st=2;e->ent[(size_t)id*e->NMS+ms]=m;return;}
  if(s==nxt){sq=q;spos=pos;sval=val;nxt*=2;}
  if(s>3000000){m.st=3;e->ent[(size_t)id*e->NMS+ms]=m;return;}}
 fin:{u32 n=intern(e,val);if(e->cap_hit)return;m.nid=n;m.cost=(u32)s;e->ent[(size_t)id*e->NMS+ms]=m;}}
/* ---- exact-N fingerprint support (same canonical form as tmx) ---- */
static u64 powm(u64 b,u128 ex){u64 r=1;while(ex){if(ex&1)r=mulm(r,b);b=mulm(b,b);ex>>=1;}return r;}
typedef struct{u64 H;int started;u128 lz,tz;}FH;
static void fh_run(FH*f,const unsigned char*pat,int l,u128 cnt){if(!cnt)return;int nzf=-1,nzl=-1;for(int i=0;i<l;i++)if(pat[i]){if(nzf<0)nzf=i;nzl=i;}
 if(nzf<0){if(!f->started)f->lz+=(u128)l*cnt;else{f->H=mulm(f->H,powm(BH,(u128)l*cnt));f->tz+=(u128)l*cnt;}return;}
 int i0=0;if(!f->started){f->lz+=nzf;i0=nzf;f->started=1;}
 for(int i=i0;i<l;i++)f->H=(mulm(f->H,BH)+pat[i])%PM;
 u64 hp=0;for(int i=0;i<l;i++)hp=(mulm(hp,BH)+pat[i])%PM;
 if(cnt>1){u128 rest=cnt-1;u64 bl=powm(BH,l),blc=powm(BH,(u128)l*rest);u64 geo=mulm((blc+PM-1)%PM,powm((bl+PM-1)%PM,PM-2));f->H=(mulm(f->H,blc)+mulm(hp,geo))%PM;}
 f->tz=l-1-nzl;}
static void expv(E*e,u32 id,unsigned char*o){u64 v=e->key[id];for(int i=0;i<e->k;i++){o[i]=v&e->MSK;v>>=e->CB;}}
static u128 STEPN=0;
static void fp_finish(E*e,Ent*m,int chain_ok){u128 rem=STEPN-e->steps;int d=m->dir;
 if(chain_ok&&m->st==0&&m->nms==e->ms&&m->cost){Stk*fwd=d>0?&e->R:&e->L,*back=d>0?&e->L:&e->R;
  if(fwd->n&&fwd->a[fwd->n-1].v==e->cur){u128 f=rem/m->cost;if(f>0){u64 c=fwd->a[fwd->n-1].c;if(f>c)f=c;spush(back,m->nid,(u64)f);if(c==f)fwd->n--;else fwd->a[fwd->n-1].c=c-(u64)f;e->steps+=f*m->cost;rem-=f*m->cost;}}}
 unsigned char FC[64];expv(e,e->cur,FC);int k=e->k;int pos=(e->ms&1)?k-1:0,q=e->ms>>1;
 for(u128 s=0;s<rem;s++){int a=FC[pos],nx=NX[q][a];if(nx<0){if(nx==-2)FC[pos]=W[q][a];break;}FC[pos]=W[q][a];pos+=D[q][a];q=nx;}
 FH f={0,0,0,0};unsigned char buf[64];u128 cum=0;
 for(long i=0;i<e->L.n;i++){expv(e,e->L.a[i].v,buf);fh_run(&f,buf,k,e->L.a[i].c);cum+=(u128)k*e->L.a[i].c;}
 fh_run(&f,FC,k,1);for(long i=e->R.n-1;i>=0;i--){expv(e,e->R.a[i].v,buf);fh_run(&f,buf,k,e->R.a[i].c);}
 u64 H=mulm(f.H,powm(powm(BH,PM-2),f.tz));long long rel=(long long)((__int128)(cum+pos)-(__int128)f.lz);char b[48];p128(STEPN,b);
 printf("FP steps=%s state=%d rel=%lld hash=%llu\n",b,q,rel,(unsigned long long)H);e->steps=STEPN;}

#endif
