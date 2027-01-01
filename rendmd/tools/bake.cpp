// RendMD light baker: path traced lightmaps, directions, vertex light and a light volume for characters.
// bake scene.bin out.rmd [quality 1=normal] [scale 4]
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>
#include <thread>
#include <atomic>
#include <functional>
#include <map>
#include <cstdint>
#include <array>
using namespace std;
struct V{float x,y,z;V(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
 V operator+(V o)const{return V(x+o.x,y+o.y,z+o.z);}V operator-(V o)const{return V(x-o.x,y-o.y,z-o.z);}V operator*(float s)const{return V(x*s,y*s,z*s);}V operator*(V o)const{return V(x*o.x,y*o.y,z*o.z);}V&operator+=(V o){x+=o.x;y+=o.y;z+=o.z;return*this;}
 float operator[](int i)const{return(&x)[i];}};
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V cross(V a,V b){return V(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline float len(V a){return sqrtf(dot(a,a));}static inline V norm(V a){float l=len(a);return l>1e-12f?a*(1/l):V(0,0,1);}
static inline float lum(V c){return c.x*.2126f+c.y*.7152f+c.z*.0722f;}
struct Rng{uint64_t s;Rng(uint64_t a){s=a*0x9E3779B97F4A7C15ull+0x1234567;for(int i=0;i<3;i++)u();}uint32_t u(){s^=s<<13;s^=s>>7;s^=s<<17;return(uint32_t)(s>>24);}float f(){return(u()&0xffffff)*(1.f/16777216.f);}};
struct Mat{V alb;int glow,skip,sky,two;V e;float miny;};
struct Tri{V p[3];float st[3][2],lm[3][2];V n[3];int mat,surf,page,open;V g;};
struct Zone{V a,b,lamp,fill;float dist;};struct Area{V p,n;float A;V L;};
vector<Mat>M;vector<vector<V>>G;vector<Tri>T;vector<Zone>Z;vector<Area>AL;float lampR;V skyL,sunD,sunC;float sunS;int pages;
vector<int>vid;vector<array<float,6>>vr;V vmin,vstep;int vn[3];
static const Zone&zone(V p){for(auto&z:Z)if(p.x>=z.a.x&&p.x<z.b.x&&p.y>=z.a.y&&p.y<z.b.y&&p.z>=z.a.z&&p.z<z.b.z)return z;return Z.back();}
// ------------------------------------------------ BVH
struct N{V a;int l;V b;int c;};vector<N>B;vector<int>ord;struct PT{V a,e1,e2;int t;};vector<PT>pt;
static void build(){int n=0;vector<V>c,lo,hi;for(int i=0;i<(int)T.size();i++){auto&t=T[i];if(M[t.mat].skip||t.open)continue;ord.push_back(i);}
 n=ord.size();lo.resize(T.size());hi.resize(T.size());c.resize(T.size());
 for(int i:ord){auto&t=T[i];V a(1e9,1e9,1e9),b(-1e9,-1e9,-1e9);for(auto&p:t.p){a=V(min(a.x,p.x),min(a.y,p.y),min(a.z,p.z));b=V(max(b.x,p.x),max(b.y,p.y),max(b.z,p.z));}lo[i]=a;hi[i]=b;c[i]=(a+b)*.5f;}
 B.reserve(2*n);B.push_back(N());struct J{int node,s,e;};vector<J>st{{0,0,n}};
 while(!st.empty()){J j=st.back();st.pop_back();V a(1e9,1e9,1e9),b=a*-1,ca=a,cb=b;auto ext=[](V&a,V&b,V l,V h){a=V(min(a.x,l.x),min(a.y,l.y),min(a.z,l.z));b=V(max(b.x,h.x),max(b.y,h.y),max(b.z,h.z));};
  for(int i=j.s;i<j.e;i++){ext(a,b,lo[ord[i]],hi[ord[i]]);ext(ca,cb,c[ord[i]],c[ord[i]]);}
  B[j.node].a=a;B[j.node].b=b;int cnt=j.e-j.s;int bax=-1,bs=0;float bc=1e30;
  if(cnt>3)for(int ax=0;ax<3;ax++){float r=cb[ax]-ca[ax];if(r<1e-3)continue;const int K=16;V l[K],h[K];int k[K]={};for(int i=0;i<K;i++){l[i]=V(1e9,1e9,1e9);h[i]=l[i]*-1;}
   for(int i=j.s;i<j.e;i++){int q=min(K-1,(int)((c[ord[i]][ax]-ca[ax])/r*K));k[q]++;ext(l[q],h[q],lo[ord[i]],hi[ord[i]]);}
   auto ar=[](V a,V b){V d=b-a;return d.x*d.y+d.y*d.z+d.z*d.x;};float ra[K];int rn[K];V x(1e9,1e9,1e9),y=x*-1;int s=0;for(int i=K-1;i>0;i--){if(k[i])ext(x,y,l[i],h[i]);s+=k[i];rn[i]=s;ra[i]=s?ar(x,y):0;}
   x=V(1e9,1e9,1e9);y=x*-1;s=0;for(int i=0;i<K-1;i++){if(k[i])ext(x,y,l[i],h[i]);s+=k[i];if(!s||!rn[i+1])continue;float q=ar(x,y)*s+ra[i+1]*rn[i+1];if(q<bc){bc=q;bax=ax;bs=i;}}}
  if(bax<0){B[j.node].l=j.s;B[j.node].c=cnt;continue;}
  float r=cb[bax]-ca[bax];auto mid=partition(ord.begin()+j.s,ord.begin()+j.e,[&](int t){return min(15,(int)((c[t][bax]-ca[bax])/r*16))<=bs;});int m=mid-ord.begin();
  int l=B.size();B.push_back(N());B.push_back(N());B[j.node].l=l;B[j.node].c=0;st.push_back({l,j.s,m});st.push_back({l+1,m,j.e});}
 for(int i:ord){auto&t=T[i];pt.push_back({t.p[0],t.p[1]-t.p[0],t.p[2]-t.p[0],i});}}
struct Hit{float t;int tri;float u,v;bool back;};
static atomic<long long>rays;
static bool trace(V o,V d,float tmax,Hit*h){ // h null: any hit
 V id(1/(fabsf(d.x)<1e-9f?1e-9f:d.x),1/(fabsf(d.y)<1e-9f?1e-9f:d.y),1/(fabsf(d.z)<1e-9f?1e-9f:d.z));int st[64],sp=0;st[sp++]=0;bool any=false;if(h){h->t=tmax;h->tri=-1;}
 while(sp){const N&n=B[st[--sp]];if(n.c){for(int i=n.l;i<n.l+n.c;i++){const PT&t=pt[i];V p=cross(d,t.e2);float det=dot(t.e1,p);if(fabsf(det)<1e-9f)continue;float q=1/det;V s=o-t.a;float u=dot(s,p)*q;if(u<0||u>1)continue;V r=cross(s,t.e1);float v=dot(d,r)*q;if(v<0||u+v>1)continue;float k=dot(t.e2,r)*q;if(k<=1e-3f||k>=tmax)continue;
    if(!h){if(M[T[t.t].mat].sky)continue;return true;}tmax=k;h->t=k;h->tri=t.t;h->u=u;h->v=v;h->back=det<0;any=true;}continue;}
  auto bx=[&](const N&n){float a=(n.a.x-o.x)*id.x,b=(n.b.x-o.x)*id.x;float t0=min(a,b),t1=max(a,b);a=(n.a.y-o.y)*id.y;b=(n.b.y-o.y)*id.y;t0=max(t0,min(a,b));t1=min(t1,max(a,b));a=(n.a.z-o.z)*id.z;b=(n.b.z-o.z)*id.z;t0=max(t0,min(a,b));t1=min(t1,max(a,b));return(t1>=max(t0,0.f)&&t0<tmax)?max(t0,0.f):1e30f;};
  float a=bx(B[n.l]),b=bx(B[n.l+1]);if(a<=b){if(b<1e30f)st[sp++]=n.l+1;if(a<1e30f)st[sp++]=n.l;}else{if(a<1e30f)st[sp++]=n.l;if(b<1e30f)st[sp++]=n.l+1;}}
 return any;}
static void par(int n,function<void(int,int)>f,int chunk=256){atomic<int>k(0);int nt=max(1u,thread::hardware_concurrency());vector<thread>th;for(int t=0;t<nt;t++)th.emplace_back([&]{for(;;){int a=k.fetch_add(chunk);if(a>=n)break;f(a,min(n,a+chunk));}});for(auto&t:th)t.join();}
static void basis(V n,V&a,V&b){a=norm(fabsf(n.z)<.9f?cross(V(0,0,1),n):cross(V(1,0,0),n));b=cross(n,a);}
// ------------------------------------------------ emission and lights
static V emis(const Tri&t,float u,float v,V p){const Mat&m=M[t.mat];if(m.sky)return skyL;if(lum(m.e)>0&&p.y>=m.miny)return m.e;if(m.glow<0)return V();
 float s=t.st[0][0]*(1-u-v)+t.st[1][0]*u+t.st[2][0]*v,q=t.st[0][1]*(1-u-v)+t.st[1][1]*u+t.st[2][1]*v;s-=floorf(s);q-=floorf(q);V g=G[m.glow][min(127,(int)(q*128))*128+min(127,(int)(s*128))];
 float k=max(g.x,max(g.y,g.z));k=min(1.f,max(0.f,(k-.012f)/.5f));return g*zone(p).lamp*(lampR*k*k*(3-2*k));}
// lamps outside LZ are left out, surfaces outside QZ get a quarter of the rays (env LZ=lo,hi QZ=lo,hi; DOTF: LZ=-900,2600 QZ=350,1900)
static float LZ0=-1e9,LZ1=1e9,QZ0=-1e9,QZ1=1e9;
struct Lt{V p,n,L;float A,r;};vector<Lt>LT;
static void lights(){for(auto&a:AL)LT.push_back({a.p,a.n,a.L,a.A,sqrtf(a.A)*.5f});
 map<array<int,8>,int>cell;vector<pair<array<int,8>,Lt>>acc; // patches: emissive area binned on a grid by facing
 for(auto&t:T){const Mat&m=M[t.mat];if((m.skip&&lum(m.e)<=0)||!(m.sky||m.glow>=0||lum(m.e)>0))continue;V e1=t.p[1]-t.p[0],e2=t.p[2]-t.p[0];float A=.5f*len(cross(e1,e2));if(A<.01f)continue;
  float zc=(t.p[0].z+t.p[1].z+t.p[2].z)/3;(void)zc;float g=m.sky?192:(lum(m.e)>0?64:24);float st=m.sky?48:(lum(m.e)>0?12:4);float el=max(len(e1),max(len(e2),len(t.p[2]-t.p[1])));if(m.sky&&el>5000){g=el*.5f;st=el/12;}	// a sky that is far away: larger pieces, there would be millions
  if(!m.sky&&lum(m.e)<=0&&(min(t.p[0].z,min(t.p[1].z,t.p[2].z))>LZ1||max(t.p[0].z,max(t.p[1].z,t.p[2].z))<LZ0))continue;
  int k=min(400,max(1,(int)ceilf(el/st)));float dA=A/(k*k);
  for(int i=0;i<k;i++)for(int j=0;j<k;j++){float u=(i+.5f)/k,v=(j+.5f)/k;if(u+v>1){u=1-u;v=1-v;}V p=t.p[0]+e1*u+e2*v;if(p.z<LZ0||p.z>LZ1)continue;V L=emis(t,u,v,p);if(lum(L)<.02f)continue;
   array<int,8>q{(int)floorf(p.x/g),(int)floorf(p.y/g),(int)floorf(p.z/g),(int)lroundf(t.g.x*2),(int)lroundf(t.g.y*2),(int)lroundf(t.g.z*2),(int)g,0};auto it=cell.find(q);if(it==cell.end()){cell[q]=LT.size();LT.push_back({p*dA,t.g*dA,L*dA,dA,0});}else{Lt&l=LT[it->second];l.p+=p*dA;l.n+=t.g*dA;l.L+=L*dA;l.A+=dA;}}}
 for(size_t i=AL.size();i<LT.size();i++){Lt&l=LT[i];float q=1/l.A;l.p=l.p*q;l.L=l.L*q;l.n=norm(l.n);l.r=min(sqrtf(l.A)*.5f,l.A>1e7f?1e5f:40.f);}
 printf("light patches %zu\n",LT.size());}
// ------------------------------------------------ receivers
struct Rc{V p,n;int pg,x,y,tri;int of=-1;};   // of: a further surface on the same spot of the light pages (the map compiler lets equal ones share), index of the first
struct Out{V c;V dir;bool ok=true;float in=0;float var=0;};   // var: how unsure the brightness still is (variance of the mean)
// surfaces that share a spot: the brighter one counts for more, the other is often hidden somewhere
static void share(vector<Rc>&R,vector<Out>&O){struct A{V c,d;float w=0;bool ok=false;};map<int,A>q;auto add=[](A&a,const Out&o){if(!o.ok)return;float w=lum(o.c)+1e-6f;a.c+=o.c*w;a.d+=o.dir*w;a.w+=w;a.ok=true;};
 for(size_t i=0;i<R.size();i++)if(R[i].of>=0){auto it=q.find(R[i].of);if(it==q.end()){it=q.insert({R[i].of,A()}).first;add(it->second,O[R[i].of]);}add(it->second,O[i]);}
 for(auto&e:q)if(e.second.ok){Out&o=O[e.first];o.c=e.second.c*(1/e.second.w);o.dir=e.second.d*(1/e.second.w);o.ok=true;}for(size_t i=0;i<R.size();i++)if(R[i].of>=0)O[i]=O[R[i].of];}
static void raster(int S,vector<Rc>&R,vector<int>&own){own.assign((size_t)pages*S*S,-1);vector<float>best((size_t)pages*S*S,1e9);vector<Rc>ex;vector<size_t>exi;map<array<int,4>,char>seen;
 for(int i=0;i<(int)T.size();i++){auto&t=T[i];if(t.page<0)continue;float x[3],y[3];for(int k=0;k<3;k++){x[k]=t.lm[k][0]*S;y[k]=t.lm[k][1]*S;}float ar=(x[1]-x[0])*(y[2]-y[0])-(x[2]-x[0])*(y[1]-y[0]);if(fabsf(ar)<1e-6f)continue;
  int x0=max(0,(int)floorf(min({x[0],x[1],x[2]})-1.5f)),x1=min(S-1,(int)ceilf(max({x[0],x[1],x[2]})+1.5f)),y0=max(0,(int)floorf(min({y[0],y[1],y[2]})-1.5f)),y1=min(S-1,(int)ceilf(max({y[0],y[1],y[2]})+1.5f));
  for(int b=y0;b<=y1;b++)for(int a=x0;a<=x1;a++){float px=a+.5f,py=b+.5f;float u=((px-x[0])*(y[2]-y[0])-(x[2]-x[0])*(py-y[0]))/ar,v=((x[1]-x[0])*(py-y[0])-(px-x[0])*(y[1]-y[0]))/ar;float d=0;
   if(u<0||v<0||u+v>1){float bd=1e9,bu=0,bv=0;for(int e=0;e<3;e++){int f=(e+1)%3;float ex=x[f]-x[e],ey=y[f]-y[e];float q=min(1.f,max(0.f,((px-x[e])*ex+(py-y[e])*ey)/max(ex*ex+ey*ey,1e-9f)));float dx=x[e]+ex*q-px,dy=y[e]+ey*q-py;float dd=dx*dx+dy*dy;if(dd<bd){bd=dd;float w[3]={0,0,0};w[e]=1-q;w[f]=q;bu=w[1];bv=w[2];}}d=sqrtf(bd);if(d>1.45f)continue;u=bu;v=bv;}
   size_t id=((size_t)t.page*S+b)*S+a;if(d>=best[id]){if(d<.72f&&best[id]<.72f&&own[id]>=0&&T[R[own[id]].tri].surf!=t.surf){V p=t.p[0]*(1-u-v)+t.p[1]*u+t.p[2]*v,n=norm(t.n[0]*(1-u-v)+t.n[1]*u+t.n[2]*v);if(dot(n,t.g)<.1f)n=t.g;if(len(p-R[own[id]].p)>6&&!seen.count({t.page,a,b,t.surf})){seen[{t.page,a,b,t.surf}]=1;ex.push_back({p+t.g*.35f,n,t.page,a,b,i});exi.push_back(id);}}continue;}best[id]=d;V p=t.p[0]*(1-u-v)+t.p[1]*u+t.p[2]*v,n=norm(t.n[0]*(1-u-v)+t.n[1]*u+t.n[2]*v);if(dot(n,t.g)<.1f)n=t.g;
   if(own[id]<0){own[id]=R.size();R.push_back({p+t.g*.35f,n,t.page,a,b,i});}else R[own[id]]={p+t.g*.35f,n,t.page,a,b,i};}}
 for(size_t k=0;k<ex.size();k++){ex[k].of=own[exi[k]];R.push_back(ex[k]);}if(ex.size())printf("shared spots %zu of %zu\n",ex.size(),R.size());}
// light straight from lamps, sky, sun. Every lamp that matters at a spot is asked on its own, with rays spread evenly over it: no luck of
// the draw, so no blotches beside a lamp. The many faint ones share the rest of the rays.
static void direct(vector<Rc>&R,int spp,vector<Out>&O,bool lowfar,float c=96,uint64_t seed=0){
 vector<pair<uint64_t,int>>k(R.size());for(size_t i=0;i<R.size();i++){auto&r=R[i];int ax=fabsf(r.n.x)>fabsf(r.n.y)?(fabsf(r.n.x)>fabsf(r.n.z)?0:2):(fabsf(r.n.y)>fabsf(r.n.z)?1:2);int f=ax*2+(r.n[ax]<0);auto q=[&](float v){return(uint64_t)((int)floorf(v/c)+4096)&8191;};k[i]={q(r.p.x)<<30|q(r.p.y)<<17|q(r.p.z)<<4|f,(int)i};}
 sort(k.begin(),k.end());vector<int>gs;for(size_t i=0;i<k.size();i++)if(!i||k[i].first!=k[i-1].first)gs.push_back(i);gs.push_back(k.size());
 par(gs.size()-1,[&](int ga,int gb){vector<float>cdf(LT.size()),wt(LT.size());vector<int>big;vector<float>est;for(int g=ga;g<gb;g++){int f=k[gs[g]].first&15;V ax;(&ax.x)[f/2]=f&1?-1:1;V ce0;for(int i=gs[g];i<gs[g+1];i++)ce0+=R[k[i].second].p;ce0=ce0*(1.f/(gs[g+1]-gs[g]));float s=0;
   for(size_t i=0;i<LT.size();i++){auto&l=LT[i];V d=l.p-ce0;float d2=dot(d,d),dl=sqrtf(d2)+1e-3f;float slack=min(1.f,.94f*c/dl);float cr=min(1.f,max(0.f,dot(d,ax)/dl*.6f+.4f+slack)),ce=min(1.f,max(0.f,-dot(d,l.n)/dl+slack));wt[i]=lum(l.L)*l.A*cr*ce/(d2+c*c*.12f);s+=wt[i];}
   if(s<=0&&lum(sunC)<=0)continue;big.clear();for(size_t i=0;i<LT.size();i++)if(wt[i]>s*.004f)big.push_back(i);if(big.size()>96){nth_element(big.begin(),big.begin()+96,big.end(),[&](int a,int b){return wt[a]>wt[b];});big.resize(96);}for(int i:big)wt[i]=-wt[i];
   float rest=0;for(size_t i=0;i<LT.size();i++){rest+=max(0.f,wt[i]);cdf[i]=rest;}est.resize(big.size());
   for(int q=gs[g];q<gs[g+1];q++){int id=k[q].second;auto&r=R[id];Rng rg((id*7919ull+spp)^(seed*0x51ED270B9F3Cull));int n=spp;if(lowfar&&(r.p.z<QZ0||r.p.z>QZ1))n=max(8,spp/4);V acc,dir;float var=0;const V gn=T[r.tri].g;
    float es=0;for(size_t b=0;b<big.size();b++){auto&l=LT[big[b]];V d=l.p-r.p;float d2=dot(d,d),dl=sqrtf(d2)+1e-3f,sl=min(1.f,l.r/dl);float cr=dot(d,r.n)/dl+sl,ce=-dot(d,l.n)/dl+sl;est[b]=cr>0&&ce>0?lum(l.L)*l.A*min(1.f,cr)*min(1.f,ce)/(3.14159f*max(d2,l.A*.35f)):0;es+=est[b];}
    float rs=rest>0?rest/s:0;
    for(size_t b=0;b<big.size();b++){if(est[b]<=es*1e-4f)continue;auto&l=LT[big[b]];int m=(int)ceilf(sqrtf(min(100.f,max(1.f,n*(1-rs)*est[b]/es*1.3f))));V b1,b2;basis(l.n,b1,b2);float j1=rg.f(),j2=rg.f(),sw=1.f/(m*m),l1=0,l2=0;
     for(int u=0;u<m;u++)for(int v=0;v<m;v++){float x=(u+(m>1?rg.f():j1))/m,y=(v+(m>1?rg.f():j2))/m;V p=l.p+b1*((x*2-1)*l.r)+b2*((y*2-1)*l.r)+l.n*.6f;V d=p-r.p;float d2=dot(d,d),dl=sqrtf(d2);d=d*(1/dl);float cr=dot(d,r.n),ce=-dot(d,l.n);if(cr<=0||ce<=0||dot(d,gn)<=0)continue;rays++;if(trace(r.p,d,dl-1.2f,nullptr))continue;V w=l.L*(cr*ce*l.A/(3.14159f*max(d2,l.A*.35f))*sw);acc+=w;float t=lum(w);dir+=d*t;t*=m*m;l1+=t*sw;l2+=t*t*sw;}
     var+=m>1?max(0.f,l2-l1*l1)*sw*.5f:est[b]*est[b]*.25f;}
    if(rest>0){int nr=max(6,(int)(n*max(.25f,rs)));float j=rg.f(),l1=0,l2=0;for(int a=0;a<nr;a++){float x=(a+j)/nr*rest;int i=lower_bound(cdf.begin(),cdf.end(),x)-cdf.begin();if(i>=(int)LT.size())i=LT.size()-1;float pdf=(cdf[i]-(i?cdf[i-1]:0))/rest;if(pdf<=0)continue;auto&l=LT[i];V b1,b2;basis(l.n,b1,b2);V p=l.p+b1*((rg.f()*2-1)*l.r)+b2*((rg.f()*2-1)*l.r)+l.n*.6f;V d=p-r.p;float d2=dot(d,d),dl=sqrtf(d2);d=d*(1/dl);float cr=dot(d,r.n),ce=-dot(d,l.n);if(cr<=0||ce<=0||dot(d,gn)<=0)continue;
      rays++;if(trace(r.p,d,dl-1.2f,nullptr))continue;V w=l.L*(cr*ce*l.A/(3.14159f*max(d2,l.A*.35f))/(pdf*nr));acc+=w;float t=lum(w);dir+=d*t;t*=nr;l1+=t/nr;l2+=t*t/nr;}var+=max(0.f,l2-l1*l1)/nr*.6f;}
    if(lum(sunC)>0){int m=max(9,n/5);V b1,b2;basis(sunD,b1,b2);int hit=0;float ph0=rg.f();for(int a=0;a<m;a++){float rr=sqrtf((a+rg.f())/m)*sunS,ph=6.2832f*(a*.618034f+ph0);V d=norm(sunD+b1*(rr*cosf(ph))+b2*(rr*sinf(ph)));float c=dot(d,r.n);if(c<=0||dot(d,gn)<=0)continue;Hit h;rays++;trace(r.p,d,1e5,&h);if(h.tri<0||!M[T[h.tri].mat].sky)continue;hit++;V v=sunC*(c/m);acc+=v;dir+=d*lum(v);}float p=(float)hit/m;var+=p*(1-p)/m*lum(sunC)*lum(sunC)*.4f;}
    O[id].c=acc;O[id].dir=dir;O[id].var=var;}}},4);}
// light already on the map, looked up where a ray lands
struct Cache{int S;vector<V>c;}CA;static vector<V>VC; static vector<V>triV;
static V lit(const Tri&t,int ti,float u,float v){if(t.page<0)return triV[ti];float x=(t.lm[0][0]*(1-u-v)+t.lm[1][0]*u+t.lm[2][0]*v)*CA.S,y=(t.lm[0][1]*(1-u-v)+t.lm[1][1]*u+t.lm[2][1]*v)*CA.S;int a=min(CA.S-1,max(0,(int)x)),b=min(CA.S-1,max(0,(int)y));return CA.c[((size_t)t.page*CA.S+b)*CA.S+a];}
static void gather(vector<Rc>&R,int spp,vector<Out>&O,bool fill,uint64_t seed=0){par(R.size(),[&](int a,int b){vector<V>sv,sd;for(int i=a;i<b;i++){auto&r=R[i];Rng g((i*104729ull+spp)^(seed*0x9E3779B97Full));int n=(r.p.z<QZ0||r.p.z>QZ1)?max(16,spp/4):spp;V b1,b2;basis(r.n,b1,b2);sv.clear();sd.clear();int back=0;const Zone&z=zone(r.p);float j1=g.f(),j2=g.f();
   for(int s=0;s<n;s++){float u=(s+g.f())/n,ph=6.28318f*(s*.618034f+j2);u=u+j1;u-=floorf(u);float rr=sqrtf(u);V d=b1*(rr*cosf(ph))+b2*(rr*sinf(ph))+r.n*sqrtf(max(0.f,1-u));Hit h;trace(r.p,d,1e5,&h);V v;float t=1e5;if(h.tri>=0){const Tri&q=T[h.tri];const Mat&m=M[q.mat];t=h.t;if(h.back&&!m.two&&!m.sky){back++;continue;}if(!m.sky)v=m.alb*lit(q,h.tri,h.u,h.v);}
    if(fill)v+=z.fill*(1-expf(-t/z.dist));sv.push_back(v);sd.push_back(d);}
   rays+=n;O[i].ok=back<n*.35f;O[i].in=(float)back/n;int m=max(1,(int)sv.size());float mean=0;for(auto&v:sv)mean+=lum(v);mean/=m;float cap=mean*10+.01f;V acc,dir;float l1=0,l2=0;for(size_t q=0;q<sv.size();q++){float l=lum(sv[q]);if(l>cap){sv[q]=sv[q]*(cap/l);l=cap;}acc+=sv[q];dir+=sd[q]*l;l1+=l;l2+=l*l;}l1/=m;l2/=m;O[i].c=acc*(1.f/m);O[i].dir=dir*(1.f/m);O[i].var=max(0.f,l2-l1*l1)/m;}},128);
 // points that see the inside of walls lie in one. But a whole surface of them is something behind bars or a lattice: it keeps its light
 map<int,array<int,2>>q;for(size_t i=0;i<R.size();i++)if(T[R[i].tri].page>=0){auto&a=q[T[R[i].tri].surf];a[0]++;a[1]+=O[i].ok;}
 for(size_t i=0;i<R.size();i++)if(!O[i].ok&&T[R[i].tri].page>=0&&O[i].in<.93f){auto&a=q[T[R[i].tri].surf];if(a[1]<a[0]*.12f)O[i].ok=true;}}
// fill texels that sit inside walls, and the gutters, from their neighbours
static void dilate(int S,vector<V>&c,vector<V>&d,vector<char>&ok,int it){for(int k=0;k<it;k++){vector<char>o2=ok;vector<V>c2=c,d2=d;par(pages,[&](int a,int b){for(int p=a;p<b;p++)for(int y=0;y<S;y++)for(int x=0;x<S;x++){size_t i=((size_t)p*S+y)*S+x;if(ok[i])continue;V s,e;float n=0;for(int v=-1;v<=1;v++)for(int u=-1;u<=1;u++){int X=x+u,Y=y+v;if(X<0||Y<0||X>=S||Y>=S)continue;size_t q=((size_t)p*S+Y)*S+X;if(ok[q]){float w=u&&v?.7f:1;s+=c[q]*w;e+=d[q]*w;n+=w;}}if(n>0){c2[i]=s*(1/n);d2[i]=e*(1/n);o2[i]=1;}}},1);c=c2;d=d2;ok=o2;}}
// Smoothing inside one surface plane, wider with every pass. It evens out differences as large as the noise it still expects at that spot and
// leaves larger ones alone: edges of shadows stay where they are.
static void clean(int S,vector<Rc>&R,vector<int>&own,vector<Out>&O,int passes,float K,float eps){
 auto same=[&](const Rc&r,int X,int Y,float far)->int{if(X<0||Y<0||X>=S||Y>=S)return -1;int q=own[((size_t)r.pg*S+Y)*S+X];if(q<0||!O[q].ok||dot(R[q].n,r.n)<.92f)return -1;V dp=R[q].p-r.p;if(fabsf(dot(dp,r.n))>4+.03f*len(dp)||dot(dp,dp)>far*far)return -1;return q;};
 {vector<Out>o2=O;par(R.size(),[&](int a,int b){for(int i=a;i<b;i++){auto&r=R[i];if(!O[i].ok||r.of>=0)continue;float m[9];int k=0;for(int v=-1;v<=1;v++)for(int u=-1;u<=1;u++)if(u||v){int q=same(r,r.x+u,r.y+v,130);if(q>=0)m[k++]=lum(O[q].c);}if(k<4)continue;sort(m,m+k);float l=lum(O[i].c),lo=m[0],hi=m[k-1],g=.12f*m[k/2]+.0015f;if(l>hi+g||l<lo-g){float w=l>hi?hi:lo;if(l>1e-6f){o2[i].c=O[i].c*(w/l);o2[i].dir=O[i].dir*(w/l);}else o2[i].c=V(w,w,w);}}},1024);O=o2;}   // single spots that stick out of all their neighbours
 static const float kr[3]={.375f,.25f,.0625f};
 for(int ps=0,step=1;ps<passes;ps++,step*=2){vector<Out>o2=O;par(R.size(),[&](int a,int b){for(int i=a;i<b;i++){auto&r=R[i];if(!O[i].ok||r.of>=0)continue;float l0=0,w0=0,va=0;for(int v=-1;v<=1;v++)for(int u=-1;u<=1;u++){int q=same(r,r.x+u,r.y+v,130);if(q<0)continue;float w=(u?1.f:2.f)*(v?1.f:2.f);va+=O[q].var*w;l0+=lum(O[q].c)*w;w0+=w;}va/=w0;l0/=w0;float lc=lum(O[i].c),sd=K*sqrtf(va)+eps*l0+.0004f;
    V s,d;float n=0,vs=0;for(int v=-2;v<=2;v++)for(int u=-2;u<=2;u++){int q=same(r,r.x+u*step,r.y+v*step,150.f*step);if(q<0)continue;float dl=fabsf(lum(O[q].c)-lc);float w=kr[abs(u)]*kr[abs(v)]*(u||v?expf(-dl/sd):1);s+=O[q].c*w;d+=O[q].dir*w;vs+=O[q].var*w*w;n+=w;}o2[i].c=s*(1/n);o2[i].dir=d*(1/n);o2[i].var=vs/(n*n);}},1024);for(size_t i=0;i<R.size();i++)if(R[i].of>=0)o2[i]=o2[R[i].of];O=o2;}}
// The same light twice, with different rays. Where the two do not agree it is still noise: those spots get more rays, again and again, until
// hardly any are left. Returns the mean of all passes; says how much was left.
template<class F>static void agree(const char*what,int S,vector<Rc>&R,vector<int>&own,vector<Out>&O,int passes,float K,float eps,int rounds,F run){
 size_t n=R.size();vector<Out>A(n),B(n);vector<char>oka;run(R,A,1);share(R,A);run(R,B,2);share(R,B);vector<int>cnt(n,1);
 for(int t=0;;t++){vector<Out>a=A,b=B;clean(S,R,own,a,passes,K,eps);clean(S,R,own,b,passes,K,eps);vector<char>bad(n);atomic<int>nb(0);
  par(n,[&](int p,int q){for(int i=p;i<q;i++){if(!a[i].ok)continue;float x=lum(a[i].c),y=lum(b[i].c);if(fabsf(x-y)>.07f*(x+y)*.5f+.0012f){bad[i]=1;nb++;}}},4096);
  printf("  %s pass %d: %.2f%% of the spots not settled, rays %.0fM\n",what,t+1,100.*nb/max<size_t>(1,n),rays/1e6);
  if(t>=rounds||nb<(int)(n*.002)){O.resize(n);for(size_t i=0;i<n;i++){O[i]=A[i];O[i].c=(A[i].c+B[i].c)*.5f;O[i].dir=(A[i].dir+B[i].dir)*.5f;O[i].var=(A[i].var+B[i].var)*.25f;O[i].ok=A[i].ok||B[i].ok;O[i].in=(A[i].in+B[i].in)*.5f;}clean(S,R,own,O,passes,K,eps);return;}
  // the spots and their surroundings once more, with as many rays as they had so far
  vector<char>w(n);par(n,[&](int p,int q){for(int i=p;i<q;i++){auto&r=R[i];if(r.of>=0)continue;for(int v=-2;v<=2&&!w[i];v++)for(int u=-2;u<=2;u++){int X=r.x+u,Y=r.y+v;if(X<0||Y<0||X>=S||Y>=S)continue;int o=own[((size_t)r.pg*S+Y)*S+X];if(o>=0&&bad[o]){w[i]=1;break;}}}},4096);
  vector<Rc>E;vector<int>id;for(size_t i=0;i<n;i++)if(w[i]||bad[i]){E.push_back(R[i]);E.back().of=-1;id.push_back(i);}vector<Out>e(E.size());
  for(int h=0;h<2;h++){auto&H=h?B:A;for(int m=0;m<(1<<t);m++){run(E,e,10+t*40+m*2+h);for(size_t i=0;i<E.size();i++){Out&o=H[id[i]];float c=cnt[id[i]]+m,q=1/(c+1);o.c=(o.c*c+e[i].c)*q;o.dir=(o.dir*c+e[i].dir)*q;o.var=(o.var*c*c+e[i].var)*q*q;}}}
  for(int i:id)cnt[i]+=1<<t;}}
static uint32_t rgb9e5(V c){float m=max(c.x,max(c.y,c.z));if(!(m>0))return 0;m=min(m,65408.f);int e=max(-16,(int)floorf(log2f(m)))+16;float d=exp2f((float)(e-24));if((int)floorf(m/d+.5f)==512){d*=2;e++;}auto q=[&](float v){return(uint32_t)min(511,max(0,(int)floorf(v/d+.5f)));};return q(c.x)|q(c.y)<<9|q(c.z)<<18|(uint32_t)e<<27;}
int main(int ac,char**av){if(getenv("LZ"))sscanf(getenv("LZ"),"%f,%f",&LZ0,&LZ1);if(getenv("QZ"))sscanf(getenv("QZ"),"%f,%f",&QZ0,&QZ1);setvbuf(stdout,0,_IONBF,0);FILE*f=fopen(av[1],"rb");float Q=ac>3?atof(av[3]):1;int SC=ac>4?atoi(av[4]):4;int h[6];if(fread(h,4,6,f)!=6)return 1;pages=h[5];auto rd=[&](void*p,size_t n){if(fread(p,1,n,f)!=n)exit(2);};
 M.resize(h[1]);for(auto&m:M)rd(&m,sizeof(Mat));G.resize(h[2]);for(auto&g:G){g.resize(128*128);rd(g.data(),128*128*12);}
 vector<float>tv((size_t)h[3]*30);rd(tv.data(),tv.size()*4);vector<int>ti((size_t)h[3]*4);rd(ti.data(),ti.size()*4);T.resize(h[3]);for(int i=0;i<h[3];i++){auto&t=T[i];for(int k=0;k<3;k++){float*q=&tv[(size_t)i*30+k*10];t.p[k]=V(q[0],q[1],q[2]);t.st[k][0]=q[3];t.st[k][1]=q[4];t.lm[k][0]=q[5];t.lm[k][1]=q[6];t.n[k]=V(q[7],q[8],q[9]);}t.mat=ti[i*4];t.surf=ti[i*4+1];t.page=ti[i*4+2];t.open=ti[i*4+3];t.g=norm(cross(t.p[1]-t.p[0],t.p[2]-t.p[0]));if(M[t.mat].skip)t.page=t.page;}
 vid.resize(h[4]);rd(vid.data(),h[4]*4);vr.resize(h[4]);rd(vr.data(),h[4]*24);int n;rd(&n,4);Z.resize(n);for(auto&z:Z)rd(&z,52);rd(&lampR,4);rd(&skyL,12);rd(&sunD,12);rd(&sunC,12);rd(&sunS,4);rd(&n,4);AL.resize(n);for(auto&a:AL)rd(&a,40);rd(&vmin,12);rd(&vstep,12);rd(vn,12);struct XVol{V lo,st;int n[3];};vector<XVol>XV;{int k=0;if(fread(&k,4,1,f)==1&&k>0){XV.resize(k);for(auto&x:XV)rd(&x,36);}}fclose(f);
 if(getenv("LIST")){map<int,pair<V,float>>q;for(auto&t:T){const Mat&m=M[t.mat];if((m.skip&&lum(m.e)<=0)||!(m.glow>=0||lum(m.e)>0))continue;V e1=t.p[1]-t.p[0],e2=t.p[2]-t.p[0];float A=.5f*len(cross(e1,e2));int k=min(60,max(2,(int)(max(len(e1),len(e2))/6)));for(int i=0;i<k;i++)for(int j=0;j<k;j++){float u=(i+.5f)/k,v=(j+.5f)/k;if(u+v>1){u=1-u;v=1-v;}V p=t.p[0]+e1*u+e2*v;if(p.y<0||p.y>3150||p.z<300||p.z>1500)continue;q[t.mat].first+=emis(t,u,v,p)*(A/(k*k));q[t.mat].second+=A/(k*k);}}for(auto&x:q)printf("mat %d  power %.0f %.0f %.0f area %.0f\n",x.first,x.second.first.x,x.second.first.y,x.second.first.z,x.second.second);return 0;}
 build();printf("bvh %zu nodes %zu tris\n",B.size(),pt.size());lights();
 // vertex lit surfaces: average per triangle for bounces
 triV.assign(T.size(),V());vector<Rc>VR;for(auto&v:vr){V n=norm(V(v[3],v[4],v[5]));VR.push_back({V(v[0],v[1],v[2])+n*.6f,n,0,0,0,0});}
 // which vertices a vertex lit triangle has, by place and facing
 vector<array<int,3>>VT3(T.size(),{-1,-1,-1});{map<array<int,4>,int>at;auto K=[](V p,V n){return array<int,4>{(int)lroundf(p.x*8),(int)lroundf(p.y*8),(int)lroundf(p.z*8),(int)lroundf(n.x*4)*10000+(int)lroundf(n.y*4)*100+(int)lroundf(n.z*4)};};for(size_t i=0;i<vr.size();i++)at[K(V(vr[i][0],vr[i][1],vr[i][2]),norm(V(vr[i][3],vr[i][4],vr[i][5])))]=i;
  for(size_t i=0;i<T.size();i++)if(T[i].page<0){array<int,3>q;bool ok=true;for(int k=0;k<3;k++){auto it=at.find(K(T[i].p[k],norm(T[i].n[k])));if(it==at.end()){ok=false;break;}q[k]=it->second;}if(ok)VT3[i]=q;}}
 // Rc.tri is used for the geometric side: give vertices a triangle of their own
 {size_t b=T.size();for(auto&r:VR){Tri t{};t.g=r.n;t.page=-1;t.open=1;t.mat=0;r.tri=T.size();T.push_back(t);}triV.resize(T.size());(void)b;}
 int S1=128;vector<Rc>R1;vector<int>O1;raster(S1,R1,O1);printf("coarse texels %zu\n",R1.size());
 vector<Out>D1(R1.size()),I1(R1.size()),VD(VR.size()),VI(VR.size());direct(R1,(int)(48*Q),D1,true);share(R1,D1);direct(VR,(int)(96*Q),VD,false);printf("direct 1x, rays %.0fM\n",rays/1e6);
 CA.S=S1;auto refresh=[&](bool ind){vector<V>c((size_t)pages*S1*S1),d(c.size());vector<char>ok(c.size());for(size_t i=0;i<R1.size();i++){size_t q=((size_t)R1[i].pg*S1+R1[i].y)*S1+R1[i].x;if(ind&&!I1[i].ok)continue;c[q]=D1[i].c+I1[i].c;ok[q]=1;}dilate(S1,c,d,ok,3);CA.c=c;V s;for(size_t i=0;i<VR.size();i++)s+=VD[i].c+VI[i].c;s=s*(1.f/max<size_t>(1,VR.size()));fill(triV.begin(),triV.end(),s);for(size_t i=0;i<VT3.size();i++)if(VT3[i][0]>=0){V q;for(int k=0;k<3;k++)q+=VD[VT3[i][k]].c+VI[VT3[i][k]].c;triV[i]=q*(1/3.f);}};
 refresh(false);for(int b=0;b<4;b++){gather(R1,(int)(96*Q),I1,true);share(R1,I1);gather(VR,(int)(192*Q),VI,true);refresh(true);double a=0;for(auto&o:I1)a+=lum(o.c);printf("bounce %d mean %.4f rays %.0fM\n",b+1,a/I1.size(),rays/1e6);}
 // final gather at 2x
 int RD=getenv("ROUNDS")?atoi(getenv("ROUNDS")):3;int S2=256;vector<Rc>R2;vector<int>O2;raster(S2,R2,O2);vector<Out>I2(R2.size());agree("bounce",S2,R2,O2,I2,4,2.6f,.05f,max(0,RD-2),[&](vector<Rc>&r,vector<Out>&o,int sd){gather(r,(int)(90*Q),o,true,sd);});printf("indirect 2x %zu rays %.0fM\n",R2.size(),rays/1e6);
 vector<V>c2((size_t)pages*S2*S2),d2(c2.size());vector<char>k2(c2.size());for(size_t i=0;i<R2.size();i++)if(I2[i].ok){size_t q=((size_t)R2[i].pg*S2+R2[i].y)*S2+R2[i].x;c2[q]=I2[i].c;d2[q]=I2[i].dir;k2[q]=1;}dilate(S2,c2,d2,k2,4);
 // lamps and sky: many rays at 2x, cleaned, and full size only where a shadow edge runs
 vector<Out>D2(R2.size());agree("lamps",S2,R2,O2,D2,3,2.2f,.02f,RD,[&](vector<Rc>&r,vector<Out>&o,int sd){direct(r,(int)(70*Q),o,true,96,sd);});for(size_t i=0;i<R2.size();i++)D2[i].ok=I2[i].ok;printf("direct 2x rays %.0fM\n",rays/1e6);
 int S=128*SC;vector<Rc>R4;vector<int>O4;raster(S,R4,O4);vector<Out>D4(R4.size());vector<Rc>E;vector<int>Ei;
 vector<V>e2((size_t)pages*S2*S2),f2(e2.size());vector<char>kd(e2.size());for(size_t i=0;i<R2.size();i++)if(D2[i].ok){size_t q=((size_t)R2[i].pg*S2+R2[i].y)*S2+R2[i].x;e2[q]=D2[i].c;f2[q]=D2[i].dir;kd[q]=1;}dilate(S2,e2,f2,kd,4);
 {vector<char>need(R4.size());par(R4.size(),[&](int a,int b){for(int i=a;i<b;i++){auto&r=R4[i];int X=r.x*S2/S,Y=r.y*S2/S;float lo=1e9,hi=0;for(int v=-1;v<=1;v++)for(int u=-1;u<=1;u++){int p=X+u,q=Y+v;if(p<0||q<0||p>=S2||q>=S2)continue;int o=O2[((size_t)r.pg*S2+q)*S2+p];if(o<0||!D2[o].ok||dot(R2[o].n,r.n)<.9f)continue;float l=lum(D2[o].c);lo=min(lo,l);hi=max(hi,l);}
    need[i]=(r.p.z>QZ0&&r.p.z<QZ1)&&(hi-lo>.10f*hi+.008f||lo>1e8);if(!need[i]){float x=(r.x+.5f)*S2/S-.5f,y=(r.y+.5f)*S2/S-.5f;int x0=floorf(x),y0=floorf(y);V s,e;float n=0;for(int v=0;v<2;v++)for(int u=0;u<2;u++){int p=min(S2-1,max(0,x0+u)),q=min(S2-1,max(0,y0+v));size_t j=((size_t)r.pg*S2+q)*S2+p;if(!kd[j])continue;float w=(u?x-x0:1-x+x0)*(v?y-y0:1-y+y0)+1e-4f;int o=O2[j];if(o>=0&&dot(R2[o].n,r.n)<.7f)w*=.001f;s+=e2[j]*w;e+=f2[j]*w;n+=w;}if(n>0){D4[i].c=s*(1/n);D4[i].dir=e*(1/n);}}}},1024);
  for(size_t i=0;i<R4.size();i++)if(need[i]){E.push_back(R4[i]);Ei.push_back(i);}}
 printf("fine texels %zu, edges %zu\n",R4.size(),E.size());{vector<Out>De(E.size());direct(E,(int)(120*Q),De,true,96,77);vector<int>id(E.size()),cn(E.size(),1),at(R4.size(),-1);for(size_t i=0;i<id.size();i++){id[i]=i;at[Ei[i]]=i;}
  for(int t=0;t<RD;t++){vector<int>q;{vector<char>w(E.size());for(int i:id)if(sqrtf(De[i].var)>.05f*lum(De[i].c)+.0015f)for(int v=-1;v<=1;v++)for(int u=-1;u<=1;u++){int X=E[i].x+u,Y=E[i].y+v;if(X<0||Y<0||X>=S||Y>=S)continue;int o=O4[((size_t)E[i].pg*S+Y)*S+X];if(o>=0&&at[o]>=0)w[at[o]]=1;}for(size_t i=0;i<w.size();i++)if(w[i])q.push_back(i);}printf("  edges pass %d: %.2f%% of the spots not settled\n",t+1,100.*q.size()/max<size_t>(1,E.size()));if(q.size()<E.size()/500)break;id=q;vector<Rc>F;for(int i:id)F.push_back(E[i]);vector<Out>o(F.size());
   for(int m=0;m<(1<<t);m++){direct(F,(int)(120*Q),o,true,96,100+t*40+m);for(size_t i=0;i<id.size();i++){Out&d=De[id[i]];float c=cn[id[i]]++,k=1/(c+1);d.c=(d.c*c+o[i].c)*k;d.dir=(d.dir*c+o[i].dir)*k;d.var=(d.var*c*c+o[i].var)*k*k;}}}
  for(size_t i=0;i<E.size();i++)D4[Ei[i]]=De[i];share(R4,D4);}clean(S,R4,O4,D4,3,1.8f,.015f);printf("direct %dx rays %.0fM\n",SC,rays/1e6);
 vector<V>c((size_t)pages*S*S),dd(c.size());vector<char>ok(c.size());
 par(R4.size(),[&](int a,int b){for(int i=a;i<b;i++){auto&r=R4[i];float x=(r.x+.5f)*S2/S-.5f,y=(r.y+.5f)*S2/S-.5f;int X=floorf(x),Y=floorf(y);V s,e;float n=0;bool own=false;for(int v=0;v<2;v++)for(int u=0;u<2;u++){int p=min(S2-1,max(0,X+u)),q=min(S2-1,max(0,Y+v));size_t j=((size_t)r.pg*S2+q)*S2+p;if(!k2[j])continue;float w=(u?x-X:1-x+X)*(v?y-Y:1-y+Y)+1e-4f;int o=O2[j];if(o>=0){if(dot(R2[o].n,r.n)<.7f)w*=.001f;if(I2[o].ok)own=true;}s+=c2[j]*w;e+=d2[j]*w;n+=w;}
   size_t j=((size_t)r.pg*S+r.y)*S+r.x;if(n<=0)continue;c[j]=D4[i].c+s*(1/n);dd[j]=D4[i].dir+e*(1/n);ok[j]=own;}},1024);
 dilate(S,c,dd,ok,6);
 // volume: six faces, the strongest lamp apart. The first goes into light.rmd, more of them (rooms far apart) into <out>.vol = light_vol.rmd
 FILE*vf=nullptr;if(!XV.empty()){vf=fopen((string(av[2])+".vol").c_str(),"wb");int hh[2]={0x564C4D52,(int)XV.size()};fwrite(hh,4,2,vf);}
 for(int xv=-1;xv<(int)XV.size();xv++){if(xv>=0){vmin=XV[xv].lo;vstep=XV[xv].st;for(int k=0;k<3;k++)vn[k]=XV[xv].n[k];}int nv=vn[0]*vn[1]*vn[2];vector<array<V,8>>vo(nv);{vector<Rc>P;for(int i=0;i<nv;i++){V p=vmin+V(i%vn[0],(i/vn[0])%vn[1],i/vn[0]/vn[1])*vstep;static const V ax[6]={V(1,0,0),V(-1,0,0),V(0,1,0),V(0,-1,0),V(0,0,1),V(0,0,-1)};for(auto&a:ax){Tri t{};t.g=a;t.page=-1;t.open=1;P.push_back({p,a,0,0,0,(int)T.size()});T.push_back(t);}}triV.resize(T.size(),triV[0]);
  vector<Out>A(P.size()),E(P.size());direct(P,(int)(48*Q),A,false,256);printf("volume direct\n");gather(P,(int)(72*Q),E,true);
  for(int i=0;i<nv;i++){int bad=0;V dir;float tot=0;for(int k=0;k<6;k++){bad+=!E[i*6+k].ok;dir+=A[i*6+k].dir;tot+=lum(A[i*6+k].c);}auto&o=vo[i];for(int k=0;k<6;k++)o[k]=A[i*6+k].c+E[i*6+k].c;o[6]=dir;o[7]=V(bad>=2,0,0);
   // directed part: what the faces towards the light have more than the faces away from it
   V nd=norm(dir);V col;float w=0;for(int k=0;k<6;k++){float d=dot(P[i*6+k].n,nd);if(d>0){col+=A[i*6+k].c*d;w+=d*d;}}col=col*(w>0?1/w:0);float conc=tot>1e-6f?min(1.f,len(dir)/tot*1.2f):0;col=col*(conc*.75f);for(int k=0;k<6;k++){float d=max(0.f,dot(P[i*6+k].n,nd));V r=o[k]-col*d;o[k]=V(max(r.x,o[k].x*.15f),max(r.y,o[k].y*.15f),max(r.z,o[k].z*.15f));}o[6]=nd;o[7]=V(o[7].x,0,0);static vector<V>*dc=nullptr;if(!dc)dc=new vector<V>;dc->resize(nv);(*dc)[i]=col;if(i==nv-1){if(xv>=0){f=vf;fwrite(&vmin,12,1,f);fwrite(&vstep,12,1,f);fwrite(vn,4,3,f);}else{f=fopen(av[2],"wb");
     int hd[12]={0x314C4D52,1,pages,S,S2,h[4],vn[0],vn[1],vn[2],0,0,0};fwrite(hd,4,12,f);fwrite(&vmin,12,1,f);fwrite(&vstep,12,1,f);
     vector<uint32_t>px(c.size());for(size_t q=0;q<c.size();q++)px[q]=rgb9e5(c[q]);fwrite(px.data(),4,px.size(),f);
     vector<uint8_t>dp((size_t)pages*S2*S2*3,128);int st=S/S2;for(int p=0;p<pages;p++)for(int y=0;y<S2;y++)for(int x=0;x<S2;x++){V s;float l=0;for(int v=0;v<st;v++)for(int u=0;u<st;u++){size_t q=((size_t)p*S+y*st+v)*S+x*st+u;s+=dd[q];l+=lum(c[q]);}float k=l>1e-6f?min(1.f,len(s)/l):0;V n=norm(s)*k;size_t q=(((size_t)p*S2+y)*S2+x)*3;for(int a=0;a<3;a++)dp[q+a]=(uint8_t)min(255.f,max(0.f,(n[a]*.5f+.5f)*255+.5f));}fwrite(dp.data(),1,dp.size(),f);
     fwrite(vid.data(),4,vid.size(),f);px.resize(VR.size());for(size_t q=0;q<VR.size();q++)px[q]=rgb9e5(VD[q].c+VI[q].c);fwrite(px.data(),4,px.size(),f);}
     for(int q=0;q<nv;q++){uint32_t w[8];for(int k=0;k<6;k++)w[k]=rgb9e5(vo[q][k]);w[6]=rgb9e5((*dc)[q]);V n=vo[q][6];w[7]=(uint32_t)(uint8_t)(n.x*127+128)|(uint32_t)(uint8_t)(n.y*127+128)<<8|(uint32_t)(uint8_t)(n.z*127+128)<<16|(vo[q][7].x>0?0u:255u)<<24;fwrite(w,4,8,f);}if(xv<0)fclose(f);}}}}if(vf)fclose(vf);
 printf("done, rays %.0fM\n",rays/1e6);}
