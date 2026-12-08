#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include "engine.h"
#define PI 3.14159265358979323846
#define EPS 1e-9
typedef struct { double c[3]; } Poly;
static const char *p; static int bad,depth,mode,kind,seen_x; static double scale,shift; static char variable='x';
static double vals[26]; static int stored[26]; static char last[512], last_full[512]; static int degrees;
static Poly cn(double v){Poly a={{v,0,0}};return a;}
static int zero(double x){return fabs(x)<EPS;}
static int constant(Poly a){return zero(a.c[1])&&zero(a.c[2]);}
static Poly add(Poly a,Poly b,int s){for(int i=0;i<3;i++)a.c[i]+=s*b.c[i];return a;}
static Poly mul(Poly a,Poly b){Poly r=cn(0);for(int i=0;i<3;i++)for(int j=0;j<3;j++){double t=a.c[i]*b.c[j];if(i+j<3)r.c[i+j]+=t;else if(!zero(t))bad=1;}return r;}
static Poly divp(Poly a,Poly b){if(!constant(b)||zero(b.c[0])){bad=1;return cn(0);}for(int i=0;i<3;i++)a.c[i]/=b.c[0];return a;}
static Poly sum(void); static Poly unary(void);
static int take(char c){if(*p==c){p++;return 1;}return 0;}
static Poly atom(void){Poly r=cn(0);if(++depth>40){bad=1;depth--;return r;}if(take('(')){r=sum();if(!take(')'))bad=1;goto done;}
 if(isdigit((unsigned char)*p)||*p=='.'){char *e;double d=strtod(p,&e);if(e==p){bad=1;goto done;}p=e;r=cn(d);goto done;}
 if(!strncmp(p,"pi",2)){p+=2;r=cn(PI);goto done;}
 const char *names[]={"sqrt","sin","cos","tan","ln","exp","abs"};int f=-1;for(int i=0;i<7;i++){int n=strlen(names[i]);if(!strncmp(p,names[i],n)){f=i;p+=n;break;}}
 if(f>=0){int sq=0;if(take('^')){if(take('2'))sq=1;else bad=1;}int prior=mode;mode=1;Poly a;if(take('(')){a=sum();if(!take(')'))bad=1;}else if(*p==variable){p++;a=cn(0);a.c[1]=1;}else{bad=1;a=cn(0);}mode=prior;
   if(constant(a)){double d=a.c[0];if(f>=1&&f<=3&&degrees)d*=PI/180;switch(f){case 0:d=sqrt(d);break;case 1:d=sin(d);break;case 2:d=cos(d);break;case 3:if(zero(cos(d)))bad=1;d=tan(d);break;case 4:d=log(d);break;case 5:d=exp(d);break;case 6:d=fabs(d);break;}r=cn(d);}
   else if(f>=1&&f<=3&&!prior&&zero(a.c[2])&&!zero(a.c[1])){if(seen_x||(kind&&(kind!=f||!zero(scale-a.c[1])||!zero(shift-a.c[0]))))bad=1;kind=f;scale=a.c[1];shift=a.c[0];r=cn(0);r.c[1]=1;}
   else {bad=1;} if(sq)r=mul(r,r);goto done;
 }
 if(*p>='a'&&*p<='z'){char v=*p++;if(v==variable){if(!mode){if(kind)bad=1;seen_x=1;}r.c[1]=1;}else if(stored[v-'a'])r=cn(vals[v-'a']);else if(v=='e')r=cn(exp(1));else bad=1;goto done;}
 bad=1;
 done: depth--;return r;}
static Poly power(void){Poly a=atom();if(take('^')){Poly b=unary();if(!constant(b)){bad=1;return a;}double e=b.c[0];if(constant(a))return cn(pow(a.c[0],e));if(zero(e-2))return mul(a,a);if(zero(e-1))return a;if(zero(e))return cn(1);bad=1;}return a;}
static Poly unary(void){if(take('+'))return unary();if(take('-'))return mul(cn(-1),unary());return power();}
static Poly prod(void){Poly a=unary();while(!bad){if(take('*'))a=mul(a,unary());else if(take('/'))a=divp(a,unary());else if(*p=='('||isalpha((unsigned char)*p)||isdigit((unsigned char)*p))a=mul(a,unary());else break;}return a;}
static Poly sum(void){Poly a=prod();while(!bad){if(take('+'))a=add(a,prod(),1);else if(take('-'))a=add(a,prod(),-1);else break;}return a;}
static void compact(char *dst,const char *src){while(*src){if(!isspace((unsigned char)*src))*dst++=tolower((unsigned char)*src);src++;}*dst=0;}
static Poly parse(const char *s){p=s;depth=0;Poly a=sum();if(*p||!isfinite(a.c[0])||!isfinite(a.c[1])||!isfinite(a.c[2]))bad=1;return a;}
static double number(const char *s,int *ok){char b[512];compact(b,s);int k=kind,m=mode,sx=seen_x,oldbad=bad;double sc=scale,sh=shift;bad=0;kind=0;mode=0;seen_x=0;Poly r=parse(b);*ok=!bad&&constant(r);kind=k;mode=m;seen_x=sx;scale=sc;shift=sh;bad=oldbad;return r.c[0];}
static void append(char *out,int cap,const char *fmt,...){int n=strlen(out);if(n>=cap-1)return;va_list ap;va_start(ap,fmt);vsnprintf(out+n,cap-n,fmt,ap);va_end(ap);}
static void fmtval(char *b,int cap,double v,int angle){if(zero(v)){snprintf(b,cap,"0");return;}double w=(angle&&!degrees)?v/PI:v;for(int d=1;d<=60;d++){double n=round(w*d);if(fabs(n-w*d)<1e-8&&fabs(n)<1000000){if(angle&&!degrees){if(d==1){if(n==1)snprintf(b,cap,"pi");else if(n==-1)snprintf(b,cap,"-pi");else snprintf(b,cap,"%.0f*pi",n);}else if(n==1)snprintf(b,cap,"pi/%d",d);else if(n==-1)snprintf(b,cap,"-pi/%d",d);else snprintf(b,cap,"%.0f*pi/%d",n,d);}else if(d==1)snprintf(b,cap,"%.0f",n);else snprintf(b,cap,"%.0f/%d",n,d);return;}}snprintf(b,cap,"~%.9g",v);}
static int roots(Poly a,double *r){double A=a.c[2],B=a.c[1],C=a.c[0];if(zero(A)){if(zero(B))return zero(C)?-1:0;r[0]=-C/B;return 1;}double d=B*B-4*A*C;if(d< -EPS)return 0;if(zero(d)){r[0]=-B/(2*A);return 1;}r[0]=(-B-sqrt(d))/(2*A);r[1]=(-B+sqrt(d))/(2*A);return 2;}
static int cmp(const void *a,const void *b){double x=*(const double*)a,y=*(const double*)b;return (x>y)-(x<y);}
static void unique(double *arr,int *n,double x){for(int i=0;i<*n;i++)if(fabs(arr[i]-x)<1e-7)return;if(*n<128)arr[(*n)++]=x;}
static char *prefix(char *q,const char *s){return !strncmp(q,s,strlen(s))?q+strlen(s):q;}
void answer(const char *question,char *out,int cap){char qbuf[512],eq[512];out[0]=0;size_t len=strlen(question);if(len>=sizeof(qbuf)){snprintf(out,cap,"Question too long.");return;}for(size_t i=0;i<=len;i++)qbuf[i]=tolower((unsigned char)question[i]);char *q=qbuf;while(*q==' ')q++;if(!*q){snprintf(out,cap,"Enter a math question.");return;}
 if(!strcmp(q,"help")){snprintf(out,cap,"Try: solve sin(x)=1/2 on [0,2*pi)\nsolve 2sin(x)^2=1\nsolve x^2-5x+6=0\nlet a=3\nsolve a*x=12\nuse degrees\nall solutions");return;}
 if(!strcmp(q,"use degrees")||!strcmp(q,"use radians")){degrees=!strcmp(q,"use degrees");snprintf(out,cap,"Angle mode: %s",degrees?"degrees":"radians");return;}
 int general=!strcmp(q,"all solutions")||!strcmp(q,"find all solutions"); if(general||!strcmp(q,"no decimals")||!strcmp(q,"show steps")){if(!*last){snprintf(out,cap,"Enter an equation first.");return;}strcpy(qbuf,general?last:last_full);q=qbuf;} char original[512];snprintf(original,sizeof(original),"%s",q); 
 if(strstr(q," in degrees")||strstr(q," degrees")){degrees=1;} if(strstr(q," in radians")){degrees=0;}
 const char *notes[]={" no decimals"," exact answers"," show steps"," in degrees"," in radians"," degrees"," radians"};for(int i=0;i<7;i++){char *s=strstr(q,notes[i]);if(s)*s=0;}size_t n=strlen(q);while(n&&(q[n-1]==' '||q[n-1]=='?'||q[n-1]==','))q[--n]=0;
 q=prefix(q,"please ");q=prefix(q,"can you ");q=prefix(q,"could you ");q=prefix(q,"find all solutions of ");q=prefix(q,"find all solutions to ");q=prefix(q,"solve the equation ");q=prefix(q,"solve ");q=prefix(q,"find the exact value of ");q=prefix(q,"evaluate ");q=prefix(q,"simplify ");
 int interval=0,lop=0,hip=0,ok1,ok2;double lo=0,hi=0;char *iv=strstr(q," on ");if(!iv)iv=strstr(q," in [");if(!iv)iv=strstr(q," in (");if(iv){char *start=iv+4;while(*start==' ')start++;char *comma=strchr(start,',');size_t z=strlen(start);if(!comma||z<3||(*start!='['&&*start!='(')||(start[z-1]!=']'&&start[z-1]!=')'))goto unsupported;lop=*start=='(';hip=start[z-1]==')';start[z-1]=0;*comma=0;lo=number(start+1,&ok1);hi=number(comma+1,&ok2);*iv=0;if(!ok1||!ok2||lo>hi)goto unsupported;interval=1;}
 else{iv=strstr(q," from ");int off=6;if(!iv){iv=strstr(q," between ");off=9;}if(iv){char *start=iv+off,*to=strstr(start," to ");int o=4;if(!to){to=strstr(start," and ");o=5;}if(!to)goto unsupported;*to=0;lo=number(start,&ok1);hi=number(to+o,&ok2);*iv=0;if(!ok1||!ok2||lo>hi)goto unsupported;interval=1;}}
 variable='x';char *forv=strstr(q," for ");if(forv&&strlen(forv+5)==1&&isalpha((unsigned char)forv[5])){variable=forv[5];*forv=0;}
 if(!strncmp(q,"let ",4)||!strncmp(q,"set ",4)){char *a=q+4;while(*a==' ')a++;if(*a<'a'||*a>'z')goto unsupported;char v=*a++;while(*a==' ')a++;if(*a!='=')goto unsupported;double d=number(a+1,&ok1);if(!ok1)goto unsupported;stored[v-'a']=1;vals[v-'a']=d;char b[64];fmtval(b,sizeof(b),d,0);snprintf(out,cap,"Stored %c = %s",v,b);return;}
 if(!strcmp(q,"clear variables")){memset(stored,0,sizeof(stored));snprintf(out,cap,"Variables cleared.");return;}
 compact(eq,q);char *e=strchr(eq,'=');if(e){if(strlen(eq)>500)goto unsupported;strcpy(last,eq);if(variable!='x'){size_t l=strlen(last);snprintf(last+l,sizeof(last)-l," for %c",variable);}strcpy(last_full,original);*e=0;}kind=mode=bad=seen_x=0;scale=1;shift=0;Poly a=parse(eq);if(e){Poly b=parse(e+1);a=add(a,b,-1);}if(bad)goto unsupported;
 if(!e){if(!constant(a)||kind)goto unsupported;char b[64];fmtval(b,sizeof(b),a.c[0],0);snprintf(out,cap,"Result: %s",b);return;}
 double r[2];int count=roots(a,r);if(count<0){if(kind==3)snprintf(out,cap,"All values where tan is defined.");else snprintf(out,cap,"All values in the requested domain.");return;}if(!count){snprintf(out,cap,"No real solutions.");return;}
 double all[128];int na=0;char b[64];if(!kind){for(int i=0;i<count;i++)if(!interval||((lop?r[i]>lo+EPS:r[i]>=lo-EPS)&&(hip?r[i]<hi-EPS:r[i]<=hi+EPS)))unique(all,&na,r[i]);}
 else{double unit=degrees?180/PI:1,period=(kind==3?PI:2*PI)*unit/fabs(scale);if(!isfinite(period)||period<EPS)goto unsupported;double base[128];int nb=0;for(int i=0;i<count;i++){double v=r[i];if(kind!=3&&fabs(v)>1+EPS)continue;if(kind!=3)v=fmax(-1,fmin(1,v));double t=kind==1?asin(v):kind==2?acos(v):atan(v);double u[2]={t,kind==1?PI-t:-t};for(int j=0;j<(kind==3?1:2);j++){double x=(u[j]*unit-shift)/scale;x=fmod(x,period);if(x<0)x+=period;if(fabs(x-period)<EPS||zero(x))x=0;unique(base,&nb,x);}}
 if(!interval){if(!nb){snprintf(out,cap,"No real solutions.");return;}qsort(base,nb,sizeof(double),cmp);snprintf(out,cap,"General solutions:\n");for(int i=0;i<nb;i++){char t[64];fmtval(b,sizeof(b),base[i],1);fmtval(t,sizeof(t),period,1);append(out,cap,"%c = %s + %s*n\n",variable,b,t);}append(out,cap,"n is any integer.\n~ means approximate.");return;}
 if((hi-lo)/period>30){snprintf(out,cap,"Interval too large for this prototype. Ask for all solutions instead.");return;}
 for(int i=0;i<nb;i++){double kd=ceil((lo-base[i])/period-EPS),end=floor((hi-base[i])/period+EPS);if(fabs(kd)>1e9||fabs(end)>1e9)goto unsupported;for(int k=(int)kd;k<=(int)end;k++){double x=base[i]+period*k;if((lop?x>lo+EPS:x>=lo-EPS)&&(hip?x<hi-EPS:x<=hi+EPS))unique(all,&na,x);}}}
 if(!na){snprintf(out,cap,"No solutions in this interval.");return;}qsort(all,na,sizeof(double),cmp);snprintf(out,cap,"%d real solution%s:\n",na,na==1?"":"s");for(int i=0;i<na;i++){fmtval(b,sizeof(b),all[i],kind!=0);append(out,cap,"%c = %s\n",variable,b);}append(out,cap,"~ means approximate.");return;
 unsupported:snprintf(out,cap,"I cannot solve that reliably yet. Use one variable, numeric coefficients, and one trig function (same argument). Try help.");
}
