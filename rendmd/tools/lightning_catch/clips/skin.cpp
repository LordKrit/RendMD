// draws the real character model on clips or stock frames: one row per line of the list.    skin gla model.glm out.ppm cell views  < list
// list:  g first step count [label]   frames of the gla        c file first step count [label]    frames of a .clip / .loco entry
// views: f front, s his left side, r right side, b back, q front left.   left arm blue, right arm red, legs by side green / yellow
#include "clip.h"
#include <iostream>
#include <sstream>
#include <array>
struct Vt{V p;int n;int b[4];double w[4];};struct Sf{std::string n;std::vector<Vt>v;std::vector<std::array<int,3>>t;V c;};
static std::vector<Sf> glm(const char*fn){FILE*f=fopen(fn,"rb");std::vector<uint8_t>d;fseek(f,0,2);d.resize(ftell(f));fseek(f,0,0);if(!fread(d.data(),1,d.size(),f))exit(1);fclose(f);auto I=[&](size_t o){int v;memcpy(&v,&d[o],4);return v;};auto F=[&](size_t o){float v;memcpy(&v,&d[o],4);return(double)v;};
 int ns=I(152),lod=I(148);std::vector<Sf>R;for(int s=0;s<ns;s++){int h=164+I(164+4*s);std::string n=(char*)&d[h];int fl=I(h+64);int o=lod+4+I(lod+4+4*s);int nv=I(o+12),ov=o+I(o+16),nt=I(o+20),ot=o+I(o+24),ob=o+I(o+32);if(n[0]=='*'||fl&1||fl&2||n.find("cap")!=n.npos||n.find("_off")!=n.npos)continue;Sf S;S.n=n;
  for(int i=0;i<nv;i++){int q=ov+32*i;Vt v;v.p={F(q+12),F(q+16),F(q+20)};uint32_t u=I(q+24);v.n=(u>>30)+1;double sum=0;for(int k=0;k<v.n;k++){v.b[k]=I(ob+4*((u>>(5*k))&31));if(k==v.n-1)v.w[k]=1-sum;else{int w=d[q+28+k]|((u>>(12+k*2))&0x300);v.w[k]=w/1023.;sum+=v.w[k];}}S.v.push_back(v);}
  for(int i=0;i<nt;i++)S.t.push_back({I(ot+12*i),I(ot+12*i+4),I(ot+12*i+8)});
  auto has=[&](const char*a){return n.find(a)!=n.npos;};S.c=has("l_arm")||has("l_hand")?V{.35,.6,1}:has("r_arm")||has("r_hand")?V{1,.5,.4}:has("l_leg")?V{.5,.85,.5}:has("r_leg")?V{.9,.85,.45}:has("head")?V{.95,.8,.7}:V{.75,.75,.75};if(!nt)continue;R.push_back(S);}return R;}
int main(int ac,char**av){Rig R;if(ac<6||!R.load(av[1]))return 1;auto M=glm(av[2]);int C=atoi(av[4]);std::string vw=av[5];std::vector<std::vector<Fr>>rows;std::string l;
 while(std::getline(std::cin,l)){std::istringstream s(l);std::string k,f;int a,st,n;s>>k;if(k=="c")s>>f;s>>a>>st>>n;std::vector<Fr>r;if(k=="g"){for(int i=0;i<n;i++){std::vector<X>w;R.g.pose(a+i*st,w);Fr q;for(int b=0;b<NB;b++)q.w[b]=w[b];facefix(q);r.push_back(q);}}else{Clip c;if(!c.load(f)){fprintf(stderr,"no %s\n",f.c_str());return 2;}for(int i=0;i<n;i++)r.push_back(c.f[std::min((int)c.f.size()-1,a+i*st)]);}rows.push_back(r);}
 size_t cols=0;for(auto&r:rows)cols=std::max(cols,r.size());int W=C*cols*vw.size(),H=C*rows.size();W=C*cols;H=C*rows.size()*vw.size();std::vector<uint8_t>im(W*H*3,28);std::vector<float>z(W*H,-1e9f);
 for(size_t r=0;r<rows.size();r++)for(size_t v=0;v<vw.size();v++)for(size_t c=0;c<rows[r].size();c++){const Fr&f=rows[r][c];V o=R.J(f,PEL);double a=vw[v]=='f'?0:vw[v]=='s'?90:vw[v]=='r'?-90:vw[v]=='b'?180:40;a*=DEG;int ox=c*C,oy=(r*vw.size()+v)*C;double S=C/72.;
  auto pr=[&](V p){p.x-=o.x;p.y-=o.y;double x=p.x*cos(a)+p.y*sin(a),y=-p.x*sin(a)+p.y*cos(a);return V{ox+C*.5+x*S,oy+C*.94-(p.z-FLOOR)*S,-y};};
  for(auto&s:M){std::vector<V>q(s.v.size());for(size_t i=0;i<q.size();i++){V p;for(int k=0;k<s.v[i].n;k++)p=p+(f.w[s.v[i].b[k]>=NB?CRA:s.v[i].b[k]]*s.v[i].p)*s.v[i].w[k];q[i]=pr(p);}
   for(auto&t:s.t){V A=q[t[0]],B=q[t[1]],D=q[t[2]];V n=nrm(cross(B-A,D-A));double L=.3+.7*fabs(n.z)*.75+.2*std::max(0.,-n.y);int x0=std::max(ox,(int)std::min({A.x,B.x,D.x})),x1=std::min(ox+C-1,(int)std::max({A.x,B.x,D.x})+1),y0=std::max(oy,(int)std::min({A.y,B.y,D.y})),y1=std::min(oy+C-1,(int)std::max({A.y,B.y,D.y})+1);double ar=(B.x-A.x)*(D.y-A.y)-(B.y-A.y)*(D.x-A.x);if(fabs(ar)<1e-6)continue;
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){double px=x+.5,py=y+.5,u=((B.x-px)*(D.y-py)-(B.y-py)*(D.x-px))/ar,w=((D.x-px)*(A.y-py)-(D.y-py)*(A.x-px))/ar,g=1-u-w;if(u<0||w<0||g<0)continue;double Z=u*A.z+w*B.z+g*D.z;if(Z<=z[y*W+x])continue;z[y*W+x]=Z;uint8_t*o_=&im[(y*W+x)*3];o_[0]=cl(s.c.x*L)*255;o_[1]=cl(s.c.y*L)*255;o_[2]=cl(s.c.z*L)*255;}}}}
 FILE*o=fopen(av[3],"wb");fprintf(o,"P6 %d %d 255\n",W,H);fwrite(im.data(),1,im.size(),o);fclose(o);}
