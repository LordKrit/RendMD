// RendMD lava picture: hot streaks carried along by a swirling flow. seamless. R heat, G B flow, A ripples of the skin
#include <cstdio>
#include <cmath>
#include <vector>
#include <thread>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
using namespace std; typedef float f; static int S=2048;
static inline uint32_t H(uint32_t x){x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;return x;}
static inline f R(int x,int y,int s){return (H(x*73856093u^y*19349663u^s*83492791u)&0xffffff)/16777216.f;}
// gradient noise with period P cells
static f G(f x,f y,int P,int s){int X=floorf(x),Y=floorf(y);f u=x-X,v=y-Y,a=u*u*u*(u*(u*6-15)+10),b=v*v*v*(v*(v*6-15)+10);auto g=[&](int i,int j){int A=((X+i)%P+P)%P,B=((Y+j)%P+P)%P;f t=6.2831853f*R(A,B,s);return cosf(t)*(u-i)+sinf(t)*(v-j);};
 return 1.5f*((g(0,0)*(1-a)+g(1,0)*a)*(1-b)+(g(0,1)*(1-a)+g(1,1)*a)*b);}
static f fbm(f x,f y,int P,int o,int s,f k=.5f){f r=0,w=1,t=0;for(int i=0;i<o;i++){r+=w*G(x*P,y*P,P,s+i*17);t+=w;w*=k;P*=2;}return r/t;}
// stream function of the flow
static f psi(f x,f y){return fbm(x,y,3,2,11,.42f)*1.0f+.17f*G(x*9,y*9,9,77)+.050f*G(x*21,y*21,21,91);}
static void vel(f x,f y,f&u,f&v){const f e=1/2048.f;u=(psi(x,y+e)-psi(x,y-e))/(2*e);v=-(psi(x+e,y)-psi(x-e,y))/(2*e);}
int main(int c,char**a){if(c>2)S=atoi(a[2]);vector<f>px(S*S*4);
 // velocity once on a grid
 int N=1024;vector<f>U(N*N*2);{vector<thread>t;for(int k=0;k<2;k++)t.emplace_back([&,k]{for(int y=k;y<N;y+=2)for(int x=0;x<N;x++)vel((x+.5f)/N,(y+.5f)/N,U[(y*N+x)*2],U[(y*N+x)*2+1]);});for(auto&q:t)q.join();}
 auto V=[&](f x,f y,f&u,f&v){x=x*N-.5f;y=y*N-.5f;int X=floorf(x),Y=floorf(y);f p=x-X,q=y-Y;auto at=[&](int i,int j,int k){return U[((((Y+j)%N+N)%N)*N+((X+i)%N+N)%N)*2+k];};auto L=[&](int k){return (at(0,0,k)*(1-p)+at(1,0,k)*p)*(1-q)+(at(0,1,k)*(1-p)+at(1,1,k)*p)*q;};u=L(0);v=L(1);};
 vector<thread>t;for(int k=0;k<2;k++)t.emplace_back([&,k]{for(int y=k;y<S;y+=2)for(int x=0;x<S;x++){f X=(x+.5f)/S,Y=(y+.5f)/S,p=X,q=Y,u,v,u0,v0;V(p,q,u0,v0);
   const int n=70;const f T=.0165f;for(int i=0;i<n;i++){V(p,q,u,v);f p2=p-u*T/n*.5f,q2=q-v*T/n*.5f;V(p2,q2,u,v);p-=u*T/n;q-=v*T/n;}
   // the ink: patches of heat with ragged fine structure, drawn out by the flow
   f wx=fbm(p,q,14,4,301,.6f)*.034f,wy=fbm(p,q,14,4,401,.6f)*.034f;
   f big=fbm(p+wx,q+wy,5,3,501,.55f),mid=fbm(p+wx*1.6f,q+wy*1.6f,17,4,601,.62f),fine=fbm(p+wx,q+wy,61,3,701,.65f);
   f ridge=1-fabsf(2.2f*fbm(p+wx,q+wy,23,3,801,.6f));
   f h=.40f+big*.46f+mid*.80f+fine*.62f+(ridge-.62f)*.50f+.22f*fbm(p+wx*.6f,q+wy*.6f,150,3,951,.6f);
   f*o=&px[(y*S+x)*4];o[0]=h;o[1]=u0;o[2]=v0;o[3]=fbm(X+wx*.4f,Y+wy*.4f,90,3,901,.6f)+.6f*fine;}});for(auto&q:t)q.join();
 // spread heat evenly between dark and bright
 vector<f>s;for(int i=0;i<S*S;i+=7)s.push_back(px[i*4]);sort(s.begin(),s.end());auto P=[&](f k){return s[(size_t)(k*(s.size()-1))];};f lo=P(.02f),hi=P(.985f),mv=0;for(int i=0;i<S*S;i++)mv=max(mv,max(fabsf(px[i*4+1]),fabsf(px[i*4+2])));mv*=.7f;
 FILE*g=fopen(a[1],"wb");vector<uint8_t>b(S*S*4);auto B=[](f x){return(uint8_t)max(0.f,min(255.f,x*255+.5f));};for(int i=0;i<S*S;i++){f*o=&px[i*4];b[i*4]=B((o[0]-lo)/(hi-lo));b[i*4+1]=B(.5f+.5f*o[1]/mv);b[i*4+2]=B(.5f+.5f*o[2]/mv);b[i*4+3]=B(.5f+o[3]);}fwrite(b.data(),1,b.size(),g);fclose(g);}
