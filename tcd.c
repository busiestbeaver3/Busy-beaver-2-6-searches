/* tcd.c - cycler / translated-cycler decider for arbitrary (Q,S) machines (bbchallenge code; symbols are digits).
 * usage: tcd LISTFILE START END MAXSTEPS     one output line per machine, 0-based indices, END exclusive (0 = to end)
 *   i CODE HALT steps | i CODE CYCLER t1 t2 | i CODE TCR t1 t2 pos1 pos2 d | i CODE TCL ... | i CODE UNK steps reason
 * Translated cycler (right; left = mirror): at right-record times t1<t2 (head on a fresh cell, all cells to its right blank) the state is equal and the
 * tape in [pos-d,pos] is equal, d = largest leftward excursion from pos1 during [t1,t2].  The run t1..t2 reads only that window (and blanks beyond),
 * so it repeats translated by pos2-pos1 forever.  Cycler: equal state, head position and full tape at two times (Brent checkpoints, exact compare). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define MAXQ 16
#define MAXS 10
#define WMAX 400
#define HIST 3000
#define TSZ (1<<24)
static int NQ,NS,W[MAXQ][MAXS],D[MAXQ][MAXS],NX[MAXQ][MAXS];
static void parse(const char*c){NQ=0;NS=0;const char*p=c;while(*p&&NQ<MAXQ){int a=0;while(*p&&*p!='_'&&a<MAXS){W[NQ][a]=p[0]=='-'?0:p[0]-'0';D[NQ][a]=p[1]=='L'?-1:1;NX[NQ][a]=p[2]=='-'?-1:(p[2]=='Z'?-2:p[2]-'A');a++;p+=3;}NS=a;NQ++;if(*p=='_')p++;}}
typedef struct{int q;long x,t,mn;unsigned char win[WMAX+1];}Rec;
typedef struct{Rec*r;long n;long curmin;}Side;
static unsigned char*tape;
static Side SD[2];
static long RT1,RT2,RP1,RP2,RD;
/* new record on side s (0: right sg=+1, 1: left sg=-1) at actual pos, time t, state q. returns 1 if translated cycler proven */
static int record(int s,int q,long pos,long t){
  int sg=s?-1:1;long x=sg*pos;Side*S=&SD[s];
  Rec*r=&S->r[S->n%HIST];r->q=q;r->x=x;r->t=t;r->mn=S->curmin<x?S->curmin:x;
  for(int k=0;k<=WMAX;k++)r->win[k]=tape[pos-sg*k];
  long low=r->mn;long cnt=S->n<HIST?S->n:HIST-1;int hit=0;
  for(long k=1;k<=cnt;k++){Rec*o=&S->r[(S->n-k)%HIST];
    long d=o->x-low;if(d<0)d=0;if(d>WMAX)break;
    if(o->q==q&&x>o->x&&memcmp(o->win,r->win,d+1)==0){RT1=o->t;RT2=t;RP1=sg*o->x;RP2=pos;RD=d;hit=1;break;}
    if(o->mn<low)low=o->mn;}
  S->n++;S->curmin=x;return hit;}
int main(int c,char**v){if(c<5){fprintf(stderr,"usage: tcd LIST START END MAXSTEPS\n");return 2;}
 FILE*f=(v[1][0]=='=')?fmemopen(v[1]+1,strlen(v[1])-1,"r"):fopen(v[1],"r");if(!f){perror("list");return 2;}long a=atol(v[2]),b=atol(v[3]),MAXS_=atol(v[4]);
 tape=malloc(TSZ);for(int s=0;s<2;s++)SD[s].r=malloc(sizeof(Rec)*HIST);
 unsigned char*snap=malloc(8192);char code[400];long idx=-1;
 while(fscanf(f,"%399s",code)==1){idx++;if(idx<a)continue;if(b&&idx>=b)break;parse(code);
  memset(tape,0,TSZ);long pos=TSZ/2,lo=pos,hi=pos,t=0;int q=0;SD[0].n=SD[1].n=0;SD[0].curmin=0;SD[1].curmin=0;
  long cp=1,spos=-1,slo=0,shi=0;int sq=-1;int verdict=0;const char*why="steps";
  /* time-0 records */
  if(record(0,q,pos,0)||record(1,q,pos,0)){}
  for(;t<MAXS_;){
   int sy=tape[pos],nx=NX[q][sy];
   if(nx<0){if(nx==-2)t++;verdict=1;break;}
   tape[pos]=W[q][sy];pos+=D[q][sy];q=nx;t++;
   if(pos>hi){hi=pos;if(pos>=TSZ-WMAX-8){why="tape";break;}if(record(0,q,pos,t)){verdict=3;break;}}
   else if(pos<lo){lo=pos;if(pos<=WMAX+8){why="tape";break;}if(record(1,q,pos,t)){verdict=4;break;}}
   else{ /* inside visited span: update current-min on each side */ }
   { long xr=pos,xl=-pos;if(xr<SD[0].curmin)SD[0].curmin=xr;if(xl<SD[1].curmin)SD[1].curmin=xl;}
   if(q==sq&&pos==spos&&lo==slo&&hi==shi&&memcmp(snap,tape+slo,shi-slo+1)==0){verdict=2;RT1=cp>>1;RT2=t;break;}
   if(t==cp){cp<<=1;if(hi-lo<8000){sq=q;spos=pos;slo=lo;shi=hi;memcpy(snap,tape+lo,hi-lo+1);}else sq=-1;}
  }
  if(verdict==1)printf("%ld %s HALT %ld\n",idx,code,t);
  else if(verdict==2)printf("%ld %s CYCLER %ld %ld\n",idx,code,RT1,RT2);
  else if(verdict==3)printf("%ld %s TCR %ld %ld %ld %ld %ld\n",idx,code,RT1,RT2,RP1-(TSZ/2),RP2-(TSZ/2),RD);
  else if(verdict==4)printf("%ld %s TCL %ld %ld %ld %ld %ld\n",idx,code,RT1,RT2,RP1-(TSZ/2),RP2-(TSZ/2),RD);
  else printf("%ld %s UNK %ld %s\n",idx,code,t,why);
 }
 return 0;}
