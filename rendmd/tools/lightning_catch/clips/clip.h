// a clip = world motion of the _humanoid skeleton: x left, y back, z up, floor at -24, 60 frames a second
#pragma once
#include "mat.h"
constexpr int NB=53;constexpr double FLOOR=-24,ANK=4.2,FPS=60;
struct Fr{X w[NB];uint8_t c[2]{};};   // c: sole stands (0 left, 1 right)
struct Clip{std::vector<Fr>f;
 void save(const char*n)const{FILE*o=fopen(n,"wb");int k=(int)f.size();fwrite(&k,4,1,o);fwrite(f.data(),sizeof(Fr),k,o);fclose(o);}
 bool load(const std::string&n){FILE*o=fopen(n.c_str(),"rb");if(!o)return false;int k;if(fread(&k,4,1,o)!=1)return false;f.resize(k);bool r=fread(f.data(),sizeof(Fr),k,o)==(size_t)k;fclose(o);return r;}};
enum{ROOT,PEL,MOT,LF,LFX,LT,LA,RF,RFX,RT,RA,L1,L2,THO,CER,CRA,RCL=24,RH,RHX,RR,RRX,RHA,LCL=37,LH,LHX,LR,LRX,LHA,LTAIL=49,RTAIL,LTAG,FACE};
struct Rig{Gla g;V p[NB];double fem,tib;
 bool load(const char*n){if(!g.load(n))return false;for(int i=0;i<NB;i++)p[i]=g.b[i].p;fem=len(p[LT]-p[LF]);tib=len(p[LA]-p[LT]);return true;}
 V J(const Fr&f,int b)const{return f.w[b]*p[b];}
 // turn bone b (rotation q against the bind pose), hung at its joint in the parent
 void put(Fr&f,int b,Q q)const{V at=f.w[g.b[b].par]*p[b];f.w[b]={q,at-q*p[b]};}
 void moveall(Fr&f,V d)const{for(int i=0;i<NB;i++)f.w[i].t=f.w[i].t+d;}
 // move bone a with everything that hangs on it by the world rotation r round its joint
 bool under(int b,int a)const{while(b>=0){if(b==a)return true;b=g.b[b].par;}return false;}
 void turn(Fr&f,int a,Q r)const{V c=J(f,a);for(int i=0;i<NB;i++)if(under(i,a)){f.w[i].q=nq(r*f.w[i].q);f.w[i].t=c+r*(f.w[i].t-c);}}
 // two bones: hip, knee, ankle to the point T, knee stays on its side
 void ik(Fr&f,int a,int m,int e,V T,double lim=.992)const{Q keep=f.w[e].q;V A=J(f,a),M=J(f,m),E=J(f,e);double u=len(M-A),l=len(E-M);V d=T-A;double D=len(d);{double s0=.95*(u+l),s1=lim*(u+l);if(D>s0)D=s0+(s1-s0)*(1-exp(-(D-s0)/(s1-s0)));}   // eases into the straight leg, else the knee snaps
  D=std::max(D,fabs(u-l)+.5);V n=nrm(d);
  V k=(M-A)-n*dot(M-A,n);{V z=f.w[a].q*V{0,-1,0};z=z-n*dot(z,n);k=k+nrm(z)*.8;}k=nrm(k);double x=(u*u-l*l+D*D)/(2*D),h=sqrt(std::max(0.,u*u-x*x));V N=A+n*x+k*h;turn(f,a,arc(M-A,N-A));M=J(f,m);E=J(f,e);turn(f,m,arc(E-M,A+n*D-M));turn(f,e,keep*inv(f.w[e].q));}
};
inline void facefix(Fr&f){for(int b=16;b<24;b++)f.w[b]=f.w[CRA];f.w[FACE]=f.w[CRA];}
inline Fr blend(const Rig&r,const Fr&a,const Fr&b,double t){Fr o;for(int i=0;i<NB;i++){int p=r.g.b[i].par;if(p<0){o.w[i]={slerp(a.w[i].q,b.w[i].q,t),mix(a.w[i].t,b.w[i].t,t)};continue;}
  X la=inv(a.w[p])*a.w[i],lb=inv(b.w[p])*b.w[i];Q q=slerp(la.q,lb.q,t);V ja=la*r.p[i],jb=lb*r.p[i];V j=mix(ja,jb,t);o.w[i]=o.w[p]*X{q,j-q*r.p[i]};}
 facefix(o);
 o.c[0]=t<.5?a.c[0]:b.c[0];o.c[1]=t<.5?a.c[1]:b.c[1];return o;}
