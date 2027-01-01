// small maths, GLA and BVH reading for the locomotion tools (Everest Productions, Movie Duels)
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <functional>
struct V{double x=0,y=0,z=0;};
inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}inline V operator*(V a,double s){return{a.x*s,a.y*s,a.z*s};}inline V operator-(V a){return a*-1;}
inline double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}inline double len(V a){return sqrt(dot(a,a));}inline V nrm(V a){double l=len(a);return l>1e-9?a*(1/l):V{1,0,0};}
inline V mix(V a,V b,double t){return a+(b-a)*t;}inline double cl(double x,double a=0,double b=1){return x<a?a:x>b?b:x;}inline double ss(double x){x=cl(x);return x*x*(3-2*x);}
constexpr double PI=3.14159265358979323846,DEG=PI/180;
struct Q{double w=1,x=0,y=0,z=0;};
inline Q operator*(Q a,Q b){return{a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w};}
inline Q inv(Q a){return{a.w,-a.x,-a.y,-a.z};}inline Q nq(Q a){double l=sqrt(a.w*a.w+a.x*a.x+a.y*a.y+a.z*a.z);return{a.w/l,a.x/l,a.y/l,a.z/l};}
inline V operator*(Q q,V v){V u{q.x,q.y,q.z},t=cross(u,v)*2;return v+t*q.w+cross(u,t);}
inline Q ax(V a,double r){a=nrm(a);double s=sin(r/2);return{cos(r/2),a.x*s,a.y*s,a.z*s};}
inline Q rvq(V r){double l=len(r);return l<1e-9?Q{}:ax(r,l);}inline V qrv(Q q){if(q.w<0)q={-q.w,-q.x,-q.y,-q.z};double s=sqrt(q.x*q.x+q.y*q.y+q.z*q.z);if(s<1e-9)return{};double a=2*atan2(s,q.w);return V{q.x,q.y,q.z}*(a/s);}
inline Q slerp(Q a,Q b,double t){return nq(a*rvq(qrv(inv(a)*b)*t));}
inline Q arc(V a,V b){a=nrm(a);b=nrm(b);double d=dot(a,b);if(d<-.99999){V o=fabs(a.x)<.9?V{1,0,0}:V{0,1,0};return ax(cross(a,o),PI);}V c=cross(a,b);return nq({1+d,c.x,c.y,c.z});}
inline Q bas(V x,V y,V z){double t=x.x+y.y+z.z;Q q;if(t>0){double s=sqrt(t+1)*2;q={s/4,(y.z-z.y)/s,(z.x-x.z)/s,(x.y-y.x)/s};}else if(x.x>y.y&&x.x>z.z){double s=sqrt(1+x.x-y.y-z.z)*2;q={(y.z-z.y)/s,s/4,(y.x+x.y)/s,(z.x+x.z)/s};}else if(y.y>z.z){double s=sqrt(1+y.y-x.x-z.z)*2;q={(z.x-x.z)/s,(y.x+x.y)/s,s/4,(z.y+y.z)/s};}else{double s=sqrt(1+z.z-x.x-y.y)*2;q={(x.y-y.x)/s,(z.x+x.z)/s,(z.y+y.z)/s,s/4};}return nq(q);}
struct X{Q q;V t;};inline X operator*(X a,X b){return{nq(a.q*b.q),a.q*b.t+a.t};}inline V operator*(X a,V v){return a.q*v+a.t;}inline X inv(X a){Q q=inv(a.q);return{q,-(q*a.t)};}
struct Bone{std::string n;int par;V p;};   // p = joint in the bind pose
struct Gla{std::vector<uint8_t>d;int nf,ofr,nb,opool;std::vector<Bone>b;std::map<std::string,int>id;
 int I(const char*n)const{auto k=id.find(n);if(k==id.end()){fprintf(stderr,"no bone %s\n",n);exit(1);}return k->second;}
 bool load(const char*fn){FILE*f=fopen(fn,"rb");if(!f)return false;fseek(f,0,2);d.resize(ftell(f));fseek(f,0,0);if(fread(d.data(),1,d.size(),f)!=d.size())return false;fclose(f);auto i=[&](int o){return*(int*)&d[o];};nf=i(76);ofr=i(80);nb=i(84);opool=i(88);
  for(int k=0;k<nb;k++){int o=100+*(int*)&d[100+k*4];Bone B;B.n=(char*)&d[o];B.par=i(o+68);float*m=(float*)&d[o+72];B.p={m[3],m[7],m[11]};id[B.n]=k;b.push_back(B);}return true;}
 X loc(int fr,int k)const{const uint8_t*p=&d[ofr+(fr*nb+k)*3];int ix=p[0]|p[1]<<8|p[2]<<16;const uint16_t*c=(const uint16_t*)&d[opool+ix*14];return{nq({c[0]/16383.-2,c[1]/16383.-2,c[2]/16383.-2,c[3]/16383.-2}),{c[4]/64.-512,c[5]/64.-512,c[6]/64.-512}};}
 void pose(int fr,std::vector<X>&w)const{w.resize(nb);for(int k=0;k<nb;k++){X l=loc(fr,k);w[k]=b[k].par<0?l:w[b[k].par]*l;}}
 V joint(const std::vector<X>&w,int k)const{return w[k]*b[k].p;}};
