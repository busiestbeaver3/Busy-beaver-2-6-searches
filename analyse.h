/* extracted from tmx5.c: trace-based period analysis -> candidate block sizes */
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
