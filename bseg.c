/* bseg.c - verify ONE segment (snapshot I -> snapshot I+1) with a tmx BLOCK-MACRO engine started from the snapshot configuration.
 * usage: bseg CODE SNAPS I macK SECS    (K = block size)
 * Same acceptance rule as dsim: exact equality of state, head and tape after exactly N[I+1]-N[I] steps. Uses tmx.c unmodified (included). */
#define main tmx_main
#include "tmx.c"
#undef main
static char *rdline(FILE*f,int want,u64*N,int*q,long*ho,char*cells){static char line[1<<22];int idx=0;while(fgets(line,sizeof line,f)){if(line[0]=='#')continue;if(idx==want){sscanf(line,"%llu %d %ld %s",N,q,ho,cells);return cells;}idx++;}return 0;}
int main(int c,char**v){if(c<6){fprintf(stderr,"usage: bseg CODE SNAPS I macK SECS\n");return 2;}parse(v[1]);int I=atoi(v[3]);int k=atoi(v[4]+3);double secs=atof(v[5]);
 static char c0[1<<20],c1[1<<20];u64 N0,N1;int q0,q1;long h0,h1;FILE*f=fopen(v[2],"r");if(!f)return 2;
 if(!rdline(f,I,&N0,&q0,&h0,c0)){puts("SEG FAIL no snapshot");return 1;}rewind(f);if(!rdline(f,I+1,&N1,&q1,&h1,c1)){puts("SEG FAIL no next snapshot");return 1;}fclose(f);
 int kmax=64/CB;if(k>kmax)k=kmax;RE*e=re_new(k,0,0);e->first=0;int n0=strlen(c0);int ph=h0%k;long b0=h0-ph; /* block 0 covers cells b0..b0+k-1 */
 #define CELL(i) (((i)>=0&&(i)<n0)?(c0[i]-'0'):0)
 u64 cur=0;for(int j=0;j<k;j++)cur|=(u64)CELL(b0+j)<<(j*CB);
 for(long s=b0-k;s>-(long)k-1&&0;s-=k);
 long lo=b0; while(lo>0)lo-=k; /* leftmost block start <= 0 */
 for(long s=lo;s<b0;s+=k){u64 w=0;for(int j=0;j<k;j++)w|=(u64)CELL(s+j)<<(j*CB);spush(&e->L,w,1);}
 long hi=b0+k; long rb[4096];int nr=0;for(long s=hi;s<n0&&nr<4096;s+=k){u64 w=0;for(int j=0;j<k;j++)w|=(u64)CELL(s+j)<<(j*CB);rb[nr++]=w;}
 for(int i=nr-1;i>=0;i--)spush(&e->R,rb[i],1);
 e->cur=cur;e->ms=q0*2;MT t;memset(&t,0,sizeof t);blk_sim(e,e->ms,cur,ph,&t);
 if(t.st!=0){printf("SEG %d FAIL first block step status %d\n",I,t.st);return 1;}
 {int d=t.dir;Stk*fwd=d>0?&e->R:&e->L,*back=d>0?&e->L:&e->R;e->steps+=t.cost;spush(back,t.nv,1);e->cur=spop(fwd);e->ms=t.nms;}
 u128 total=N1-N0;if(e->steps>total){puts("SEG FAIL segment shorter than first block step");return 1;}
 STEPN=total;char note[200]="";double t0=now();int st=re_run(e,now()+secs,note);double dt=now()-t0;
 if(st!=7){char b[48];p128(e->steps,b);printf("SEG %d INCOMPLETE status=%d reached=%s of %llu in %.1fs\n",I,st,b,(unsigned long long)total,dt);return 3;}
 /* canonical form: L runs, FC block, R runs (reversed) */
 static unsigned char cells[1<<22];int n=0;unsigned char buf[8192];
 for(int i=0;i<e->L.n;i++){int l=expand_blk(e,e->L.a[i].v,buf);for(u128 r=0;r<e->L.a[i].c;r++){if(n+l>(1<<22)-8192){puts("SEG FAIL tape too big");return 1;}memcpy(cells+n,buf,l);n+=l;}}
 long hp=n+FPOS;memcpy(cells+n,FC,FCN);n+=FCN;
 for(int i=e->R.n-1;i>=0;i--){int l=expand_blk(e,e->R.a[i].v,buf);for(u128 r=0;r<e->R.a[i].c;r++){if(n+l>(1<<22)-8192){puts("SEG FAIL tape too big");return 1;}memcpy(cells+n,buf,l);n+=l;}}
 long f1=-1,l1=-1;for(int i=0;i<n;i++)if(cells[i]){if(f1<0)f1=i;l1=i;}long lo2=f1<0?hp:(hp<f1?hp:f1),hi2=f1<0?hp:(hp>l1?hp:l1);
 int ok=(FQ==q1)&&((hp-lo2)==h1)&&((hi2-lo2+1)==(long)strlen(c1));if(ok)for(long i=lo2;i<=hi2;i++)if('0'+cells[i]!=c1[i-lo2]){ok=0;break;}
 printf("SEG %d %s steps=%llu time=%.1fs rate=%.3g/s k=%d\n",I,ok?"OK":"FAIL",(unsigned long long)total,dt,(double)total/dt,k);return ok?0:1;}
