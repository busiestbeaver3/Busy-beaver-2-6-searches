/* common.h - shared parse / timing / exact-N fingerprint (same hash convention as tmx fp*) */
#ifndef COMMON_H
#define COMMON_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
typedef unsigned __int128 u128; typedef uint64_t u64; typedef uint32_t u32; typedef uint8_t u8;
#define MAXQ 16
#define MAXS 10
static int NQ,NS; static int W[MAXQ][MAXS],D[MAXQ][MAXS],NX[MAXQ][MAXS];
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void parse(const char*c){NQ=0;NS=0;const char*p=c;while(*p&&NQ<MAXQ){int a=0;while(*p&&*p!='_'&&a<MAXS){W[NQ][a]=p[0]=='-'?0:p[0]-'0';D[NQ][a]=p[1]=='L'?-1:1;NX[NQ][a]=p[2]=='-'?-1:(p[2]=='Z'?-2:p[2]-'A');a++;p+=3;}NS=a;NQ++;if(*p=='_')p++;}}
static void p128(u128 x,char*b){if(!x){strcpy(b,"0");return;}char t[48];int n=0;while(x){t[n++]='0'+(int)(x%10);x/=10;}for(int i=0;i<n;i++)b[i]=t[n-1-i];b[n]=0;}
static double lg(u128 x){return x?(double)log10l((long double)x):0.0;}
static const u64 PM=(1ull<<61)-1,BH=1000003;
static inline u64 mulm(u64 a,u64 b){return (u64)((u128)a*b%PM);}
/* flat tape fingerprint: FP steps= state= rel= hash=   (identical to tmx fp_plain) */
static void fp_flat(const u8*t,long len,long head,int q,u128 N){long f=-1,l=-1;for(long i=0;i<len;i++)if(t[i]){f=i;break;}
 if(f>=0)for(long i=len-1;i>=0;i--)if(t[i]){l=i;break;}
 u64 H=0;for(long i=f;f>=0&&i<=l;i++)H=(mulm(H,BH)+t[i])%PM;char b[48];p128(N,b);printf("FP steps=%s state=%d rel=%ld hash=%llu\n",b,q,f>=0?head-f:0,(unsigned long long)H);}
static void tape_stats(const u8*t,long len,long*nz,long*span){long f=-1,l=-1,n=0;for(long i=0;i<len;i++)if(t[i]){if(f<0)f=i;l=i;n++;}*nz=n;*span=f<0?0:l-f+1;}
#endif
