/* snap.c - exact-step snapshot producer for a (Q x S) machine, built on the hashlife of tmx.c (included, not modified).
 * usage: snap CODE LOG2DELTA  -> stdout: "# code", "# halt N" (hashlife halting count), then lines  "N q hoff cells"  for N = 0, D, 2D, ... (D = 2^LOG2DELTA, all < halt count)
 * Snapshots are only HINTS for the independent direct simulator (dsim): a wrong snapshot makes dsim fail, never a false confirmation.
 * Budgeted hashlife: like hl_ev, but stops after exactly BUD steps and reports where the head is (flag 5, never memoised). */
#define main tmx_main
#include "tmx.c"
#undef main
typedef struct{u32 node;int8_t dir,q,flag;u128 steps;u64 pos;}HB;
static const u128 BIG=((u128)1<<120);
static HB hb_ev(HL*h,u32 node,int entry,int q0,u128 bud);
static HB hb_loop(HL*h,u32 node,u32 A,u32 Bn,int c,int e,int q,u128 bud,int lev){HB R;memset(&R,0,sizeof R);u128 steps=0;u64 it=0;u32 sA=0,sB=0;int sc=-1,sq=-1;
 for(;;){HB r=hb_ev(h,c?Bn:A,e,q,bud-steps);if(r.flag==4){R.flag=4;return R;}
  if(c)Bn=r.node;else A=r.node;steps+=r.steps;q=r.q;
  if(r.flag==1){R.flag=1;R.node=hl_cons(h,A,Bn);R.q=q;R.steps=steps;if(h->abort)R.flag=4;return R;}
  if(r.flag==5){R.flag=5;R.node=hl_cons(h,A,Bn);R.q=q;R.steps=steps;R.pos=(c?((u64)1<<(lev-1)):0)+r.pos;if(h->abort)R.flag=4;return R;}
  int d=r.dir;
  if(c==0&&d>0){c=1;e=0;}else if(c==1&&d<0){c=0;e=1;}
  else{R.node=hl_cons(h,A,Bn);R.dir=d;R.q=q;R.steps=steps;if(h->abort)R.flag=4;return R;}
  it++;if(A==sA&&Bn==sB&&c==sc&&q==sq){R.flag=2;R.node=node;R.steps=steps;return R;}
  if((it&(it-1))==0){sA=A;sB=Bn;sc=c;sq=q;}}}
static HB hb_ev(HL*h,u32 node,int entry,int q0,u128 bud){HB R;memset(&R,0,sizeof R);int lev=h->lev[node];
 if(lev==0){int a=node-1;int nx=NX[q0][a];R.q=q0;R.node=node;
  if(nx<0){R.flag=1;if(nx==-2&&bud>0){R.node=W[q0][a]+1;R.steps=1;}return R;}
  if(bud==0){R.flag=5;R.pos=0;return R;}
  R.node=W[q0][a]+1;R.dir=D[q0][a];R.q=nx;R.steps=1;return R;}
 u64 mk=sm(((u64)node<<8)|(entry<<5)|q0);HM*m=&h->memo[mk&h->mmask];
 if(m->used&&m->node==node&&m->entry==entry&&m->q==q0&&m->steps<=bud){R.node=m->nnode;R.dir=m->dir;R.q=m->nq;R.steps=m->steps;return R;}
 if(bud==0){R.flag=5;R.node=node;R.q=q0;R.pos=entry?(((u64)1<<lev)-1):0;return R;}
 if(!(++h->calls&4095)&&now()>h->dl)h->abort=1;if(h->abort){R.flag=4;return R;}
 R=hb_loop(h,node,h->l[node],h->r[node],entry,entry,q0,bud,lev);
 if(R.flag==0){m=&h->memo[mk&h->mmask];m->used=1;m->node=node;m->entry=entry;m->q=q0;m->nnode=R.node;m->dir=R.dir;m->nq=R.q;m->steps=R.steps;}
 return R;}
static u128 rd(const char*s){u128 x=0;while(*s>='0'&&*s<='9')x=x*10+(*s++-'0');return x;}
static void dump(HL*h,int J,HB*r,u128 N){static unsigned char cells[1<<20];int n=exp_node(h,r->node,cells);long pos=(long)r->pos,f=-1,l=-1;
 for(int i=0;i<n;i++)if(cells[i]){if(f<0)f=i;l=i;}
 long lo=f<0?pos:(pos<f?pos:f),hi=f<0?pos:(pos>l?pos:l);char b[48];p128(N,b);printf("%s %d %ld ",b,r->q,pos-lo);for(long i=lo;i<=hi;i++)putchar('0'+cells[i]);putchar('\n');}
int snap_main(int c,char**v){if(c<3){fprintf(stderr,"usage: snap CODE LOG2DELTA [FROM [TO]]\n");return 2;}parse(v[1]);int lg=atoi(v[2]);u128 DL=(u128)1<<lg;
 HLCAP=1u<<24;HLTB=25;int J=14;HL*h=hl_new(J);hl_init_blank(h);h->dl=1e18;u32 bl=h->blank[J];
 HB r=hb_loop(h,0,bl,bl,1,0,0,BIG,J+1);char b[48];
 if(r.flag!=1){fprintf(stderr,"hashlife did not find a halt (flag %d, dir %d)\n",r.flag,r.dir);return 3;}
 p128(r.steps,b);printf("# code %s\n# halt %s\n",v[1],b);u128 Nh=r.steps;
 u128 FROM=c>3?rd(v[3]):0,TO=c>4?rd(v[4]):Nh;if(FROM==0)printf("0 0 0 0\n");
 for(u128 N=FROM?((FROM+DL-1)/DL)*DL:DL;N<Nh&&N<=TO;N+=DL){HB s=hb_loop(h,0,bl,bl,1,0,0,N,J+1);if(s.flag!=5||s.steps!=N){fprintf(stderr,"budget stop failed at %llu flag=%d\n",(unsigned long long)N,s.flag);return 4;}dump(h,J,&s,N);fflush(stdout);}
 return 0;}
int main(int c,char**v){return snap_main(c,v);}
