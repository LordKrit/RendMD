// catches lightning, draws it in, throws it back (film: Yoda on Geonosis and in the Senate).   absorb gla outdir      30 frames a second
// pose: everything in units from the middle between the feet: fwd, left, up from the floor; angles in degrees
#include "clip.h"
#include <array>
constexpr int A=0;
enum{PF,PX,PZ,PP,PY,PR, SP,SY,SR, HP,HY,HR, LFF,LFx,LFZ,LFY,LFP, RFF,RFx,RFZ,RFY,RFP, LHF,LHx,LHZ,LHfF,LHfX,LHfZ,LHpF,LHpX,LHpZ,LHE, RHF,RHx,RHZ,RHfF,RHfX,RHfZ,RHpF,RHpX,RHpZ,RHE, SPL,CUP, CLU,CLF, NC};
using P=std::array<double,NC>;struct Key{double t;P p;};
static Rig R;static Fr ref[3];   // fingers: loose, spread, cupped
static double pch(const std::vector<Key>&k,int c,double t){int n=k.size();if(t<=k[0].t)return k[0].p[c];if(t>=k[n-1].t)return k[n-1].p[c];int i=0;while(k[i+1].t<t)i++;auto d=[&](int a){return(k[a+1].p[c]-k[a].p[c])/(k[a+1].t-k[a].t);};auto m=[&](int a){if(a==0||a==n-1)return 0.;double x=d(a-1),y=d(a);if(x*y<=0)return 0.;double h0=k[a].t-k[a-1].t,h1=k[a+1].t-k[a].t,w1=2*h1+h0,w2=h1+2*h0;return(w1+w2)/(w1/x+w2/y);};
 double h=k[i+1].t-k[i].t,u=(t-k[i].t)/h,a=k[i].p[c],b=k[i+1].p[c],m0=m(i)*h,m1=m(i+1)*h;return a*(2*u*u*u-3*u*u+1)+m0*(u*u*u-2*u*u+u)+b*(3*u*u-2*u*u*u)+m1*(u*u*u-u*u);}
static V W(double f,double x,double z){return{x,-f,z+FLOOR};}static V D(double f,double x,double z){return nrm({x,-f,z});}
static Q E(double pitch,double yaw,double roll){// pitch: forward over, yaw: to the left, roll: to the left side
 return ax({0,0,1},yaw*DEG)*ax({1,0,0},pitch*DEG)*ax({0,1,0},roll*DEG);}
static Q fr2(V a0,V b0,V a1,V b1){auto F=[](V a,V b){a=nrm(a);V c=nrm(cross(a,b));return bas(a,cross(c,a),c);};return nq(F(a1,b1)*inv(F(a0,b0)));}
static V HN[2];static double HS[2];
static double lastBend[2],lastReach[2],lastWrist[2];
static void arm(Fr&f,int s,V T,V fd,V pd,double swing,const double*fing){// s 0 left 1 right
 const int H=s?25:38,HX=s?26:39,RD=s?27:40,RX=s?28:41,HA=s?29:42,TG=s?36:51;int F[6]={s?30:43,s?31:44,s?32:45,s?33:46,s?34:47,s?35:48};
 Q cl_=f.w[R.g.b[H].par].q;V S=f.w[R.g.b[H].par]*R.p[H];V e0=R.p[RD]-R.p[H],h0=R.p[HA]-R.p[RD];double u=len(e0),l=len(h0);V d=T-S;double Dd=len(d);lastReach[s]=Dd/(u+l);Dd=std::min(Dd,.985*(u+l));V n=nrm(d);double x=(u*u-l*l+Dd*Dd)/(2*Dd),h=sqrt(std::max(0.,u*u-x*x));
 V dn={0,0,-1};dn=nrm(dn-n*dot(dn,n)+V{s?-.001:.001,0,0});V sd=nrm(cross(n,dn));if((s?-1:1)*sd.x<0)sd=sd*-1;V el=dn*cos(swing*DEG)+sd*sin(swing*DEG);V Ej=S+n*x+el*h,Hj=S+n*Dd;
 V a=Ej-S,b=Hj-Ej;V hn=nrm(cross(a,b));if(len(cross(a,b))<1e-3)hn=nrm(cross(a,el*-1));hn=hn*HS[s];   // the axis of the elbow
 f.w[H]={fr2(e0,HN[s],a,hn),{}};f.w[H].t=S-f.w[H].q*R.p[H];f.w[HX]=f.w[H];f.w[HX].t=f.w[H]*R.p[HX]-f.w[HX].q*R.p[HX];
 f.w[RD]={fr2(h0,HN[s],b,hn),{}};V Er=f.w[H]*R.p[RD];f.w[RD].t=Er-f.w[RD].q*R.p[RD];lastBend[s]=acos(cl(dot(nrm(a),nrm(b)),-1,1))/DEG;
 // hand: fingers along fd, palm looks at pd
 V k=(R.p[s?32:45]+R.p[s?34:47]*0)-R.p[HA];V acr=R.p[s?32:45]-R.p[s?34:43];V f0=nrm(k);V pm0=nrm(cross(f0,acr))*(s?-1.:1.);pd=nrm(pd-fd*dot(pd,fd));Q qh=fr2(f0,pm0,fd,pd);
 Q rel=inv(f.w[RD].q)*qh;V rv=qrv(rel);double lim=82*DEG,L=len(rv);V fa=nrm(h0);double tw=dot(rv,fa);V sw=rv-fa*tw;if(len(sw)>lim)sw=sw*(lim/len(sw));lastWrist[s]=len(sw)/DEG;rel=rvq(sw+fa*tw);(void)L;qh=f.w[RD].q*rel;
 V Hw=f.w[RD]*R.p[HA];f.w[RX]={nq(f.w[RD].q*ax(fa,cl(tw,-1.7,1.7)*.5)),{}};f.w[RX].t=f.w[RD]*R.p[RX]-f.w[RX].q*R.p[RX];f.w[HA]={qh,Hw-qh*R.p[HA]};
 // fingers as in the game's own frames, hung on the hand
 for(int i:F){X m[3];for(int r=0;r<3;r++)m[r]=inv(ref[r].w[HA])*ref[r].w[i];Q q=slerp(slerp(m[0].q,m[1].q,fing[0]),m[2].q,fing[1]);V jo=mix(mix(m[0]*R.p[i],m[1]*R.p[i],fing[0]),m[2]*R.p[i],fing[1]);f.w[i]=f.w[HA]*X{q,jo-q*R.p[i]};}
 f.w[TG]=f.w[HA];(void)cl_;}
static Fr make(const P&p){Fr f;Q qp=E(p[PP],p[PY],p[PR]);for(int b=0;b<NB;b++)f.w[b]={qp,{}};f.w[0]={Q{},{0,0,FLOOR}};V at=W(p[PF],p[PX],p[PZ]);f.w[PEL]={qp,at-qp*R.p[PEL]};
 auto put=[&](int b,Q q){R.put(f,b,q);};put(MOT,qp);for(int b:{LF,LFX,LT,LA,RF,RFX,RT,RA})put(b,qp);
 Q s1=E(p[SP]*.28,p[SY]*.25,p[SR]*.3),s2=E(p[SP]*.34,p[SY]*.35,p[SR]*.35),s3=E(p[SP]*.38,p[SY]*.40,p[SR]*.35);put(L1,qp*s1);put(L2,f.w[L1].q*s2);put(THO,f.w[L2].q*s3);
 Q look=E(p[HP],p[HY],p[HR]);Q ch=f.w[THO].q;put(CER,slerp(ch,look,.45));put(CRA,look);
 put(LCL,ch*ax({0,1,0},-p[CLU]*DEG)*ax({0,0,1},-p[CLF]*DEG));put(RCL,ch*ax({0,1,0},p[CLU]*DEG)*ax({0,0,1},p[CLF]*DEG));
 double fi[2]={p[SPL],p[CUP]};arm(f,0,W(p[LHF],p[LHx],p[LHZ]),D(p[LHfF],p[LHfX],p[LHfZ]),D(p[LHpF],p[LHpX],p[LHpZ]),p[LHE],fi);arm(f,1,W(p[RHF],p[RHx],p[RHZ]),D(p[RHfF],p[RHfX],p[RHfZ]),D(p[RHpF],p[RHpX],p[RHpZ]),p[RHE],fi);
 for(int s=0;s<2;s++){int o=s?RFF:LFF;int hip=s?RF:LF,kn=s?RT:LT,an=s?RA:LA;// knee over the foot: turn the leg with the foot first
  Q fo=ax({0,0,1},p[o+3]*DEG)*ax({1,0,0},p[o+4]*DEG);R.turn(f,hip,ax({0,0,1},(p[o+3]-p[PY])*.7*DEG)*ax({1,0,0},-25*DEG));R.turn(f,kn,ax(f.w[hip].q*V{1,0,0},45*DEG));
  R.ik(f,hip,kn,an,W(p[o],p[o+1],p[o+2]+ANK),.985);V j=R.J(f,an);f.w[an]={fo,j-fo*R.p[an]};int tl=s?RTAIL:LTAIL;R.put(f,tl,slerp(qp,f.w[hip].q,.6));}
 facefix(f);f.c[0]=p[LFZ]<.3;f.c[1]=p[RFZ]<.3;return f;}
struct Set{std::string n;int len;bool loop;std::vector<Key>k;double shake;};
static P mixp(const P&a,const P&b,double t){P o;for(int i=0;i<NC;i++)o[i]=a[i]+(b[i]-a[i])*t;return o;}
struct Ed{P p;Ed(const P&q):p(q){}Ed&s(std::initializer_list<std::pair<int,double>>l){for(auto&x:l)p[x.first]=x.second;return*this;}Ed&hand(int s,V pos,V fi,V pa,double el){int o=s?RHF:LHF;double v[10]={pos.x,pos.y,pos.z,fi.x,fi.y,fi.z,pa.x,pa.y,pa.z,el};for(int i=0;i<10;i++)p[o+i]=v[i];return*this;}Ed&foot(int s,double f,double x,double z,double y,double pi=0){int o=s?RFF:LFF;double v[5]={f,x,z,y,pi};for(int i=0;i<5;i++)p[o+i]=v[i];return*this;}};
int main(int ac,char**av){if(!R.load(av[1]))return 1;std::string od=av[2];auto rd=[&](int fr){std::vector<X>w;R.g.pose(fr,w);Fr f;for(int b=0;b<NB;b++)f.w[b]=w[b];return f;};ref[0]=rd(65666);ref[1]=rd(66360);ref[2]=rd(6680);
 HN[0]=nrm({-.7104,.0525,-.7018});HN[1]=nrm({-.7532,-.0136,.6576});
 for(int s=0;s<2;s++){int H=s?25:38,RDb=s?27:40;double best=0;HS[s]=1;for(int fr:{6122,26956,6686,66357,65666}){Fr f=rd(fr);V a=R.J(f,RDb)-R.J(f,H),b=R.J(f,s?29:42)-R.J(f,RDb);V c=cross(a,b);V n=f.w[H].q*HN[s];double v=dot(nrm(c),n);if(len(c)>best){best=len(c);HS[s]=v>0?1:-1;}}printf("hinge %d sign %.0f\n",s,HS[s]);}
 {Fr f=rd(65666);printf("stance: pelvis %.1f ankles L %.1f %.1f %.1f R %.1f %.1f %.1f hands L %.1f %.1f %.1f\n",R.J(f,PEL).z-FLOOR,R.J(f,LA).x,-R.J(f,LA).y,R.J(f,LA).z-FLOOR,R.J(f,RA).x,-R.J(f,RA).y,R.J(f,RA).z-FLOOR,R.J(f,42).x,-R.J(f,42).y,R.J(f,42).z-FLOOR);}
 P z{};Ed st(z);// stands, ready
 st.s({{PF,-.5},{PZ,32.4},{PP,3},{PY,-8},{SP,4},{SY,-4},{HP,2},{CLU,0},{CLF,0},{SPL,0},{CUP,0}}).foot(0,4.5,6,0,8).foot(1,-5,-6.5,0,-28).hand(0,{4,14,29},{.35,.15,-1},{-.1,-1,0},30).hand(1,{3,-14,29},{.35,-.15,-1},{-.1,1,0},30);P S=st.p;
 // braced against it: rear leg back, trunk leans in, left hand high and out, right hand lower and nearer
 Ed br(S);br.s({{PF,-4.5},{PZ,27.6},{PP,12},{PY,-14},{PR,-2},{SP,15},{SY,8},{SR,2},{HP,5},{HY,2},{HR,-3},{CLU,7},{CLF,13},{SPL,1}}).foot(0,9,6.5,0,8).foot(1,-15.5,-7.5,0,-38).hand(0,{18,8.5,50},{.35,.30,1},{1,.10,-.30},38).hand(1,{15.5,-9.5,43},{.45,-.35,1},{1,-.05,-.25},42);P B=br.p;
 std::vector<Set>all;
 {Set c{"start",14,false,{},0};Ed a(S);c.k.push_back({0,S});a.s({{PF,.8},{PZ,31.6},{PP,5},{SP,8},{SY,-10},{HP,4},{SPL,.5},{CLU,4}}).hand(0,{10,10,40},{.6,0,.8},{.6,-.6,-.2},46).hand(1,{9,-10,39},{.6,0,.8},{.6,.6,-.2},46);c.k.push_back({3,a.p});
  Ed h(a.p);h.s({{PF,1.6},{PZ,30.4},{PP,9},{SP,10},{SY,4},{SPL,1},{CLU,8},{CLF,14}}).foot(1,-8,-7,1.6,-32,14).hand(0,{19.5,7,49},{.3,.2,1},{1,0,-.2},34).hand(1,{19,-7,46},{.3,-.2,1},{1,0,-.2},34);c.k.push_back({5,h.p});
  Ed i(h.p);i.s({{PF,-8.2},{PZ,27.8},{PP,-3},{PY,-18},{SP,22},{SY,-3},{HP,10},{HY,-13},{HR,-9},{CLU,12},{CLF,0}}).foot(1,-15.5,-7.5,0,-38).foot(0,7.5,6.5,.5,8,-6).hand(0,{7.5,10.5,49.5},{.1,.4,1},{1,.1,.05},62).hand(1,{5.5,-11.5,44},{.1,-.4,1},{1,-.1,.05},64);c.k.push_back({8,i.p});
  Ed j(B);j.s({{PF,-5.4},{PZ,26.6},{SP,18},{HP,7}});c.k.push_back({11,j.p});c.k.push_back({14,B});all.push_back(c);}
 {Set c{"hold",60,true,{},1};all.push_back(c);}
 Ed ho(B);// the ball between both hands in front of the chest
 ho.s({{PF,-5.5},{PZ,25.8},{PP,9},{PY,-20},{SP,17},{SY,2},{HP,8},{HY,0},{HR,0},{CLU,3},{CLF,16},{SPL,.35},{CUP,.35}}).hand(0,{11.5,2.6,42.5},{.85,-.35,.45},{.05,-1,-.10},52).hand(1,{9.5,-7.4,40},{.85,.35,.40},{.05,1,.10},54);P H=ho.p;
 {Set c{"gather",16,false,{},0};c.k.push_back({0,B});Ed a(B);a.s({{PF,-3.2},{PZ,26.6},{SP,18},{SY,14}}).hand(0,{19,13,47},{.5,-.2,.8},{.7,-.7,0},40).hand(1,{18,-13,42},{.5,.2,.8},{.7,.7,0},44);c.k.push_back({5,a.p});
  Ed b(H);b.s({{PF,-7.5},{PZ,24.9},{SP,21},{SY,-10},{HP,11}}).hand(0,{9,1.2,41},{.85,-.35,.45},{.05,-1,-.1},56).hand(1,{7,-7.2,38.5},{.85,.35,.4},{.05,1,.1},58);c.k.push_back({11,b.p});c.k.push_back({16,H});all.push_back(c);}
 {Set c{"ball",48,true,{},1.25};all.push_back(c);}
 {Set c{"throw",40,false,{},0};c.k.push_back({0,H});Ed a(H);a.s({{PF,-8},{PZ,24.4},{PY,-26},{SP,20},{SY,-16},{HP,10},{CLF,4}}).hand(0,{6.5,.5,40},{.8,-.3,.5},{.1,-1,0},60).hand(1,{3.5,-9,37.5},{.8,.3,.5},{.1,1,0},62);c.k.push_back({3,a.p});
  Ed b(B);b.s({{PF,3.8},{PZ,26.4},{PP,13},{PY,-4},{SP,13},{SY,14},{HP,3},{CLU,7},{CLF,18},{SPL,1},{CUP,0}}).foot(0,14,6.5,0,5).foot(1,-14.5,-7.5,0,-36,14).hand(0,{25.5,4.2,48},{.25,.15,1},{1,0,-.12},26).hand(1,{25.5,-4.6,46},{.25,-.15,1},{1,0,-.12},26);c.k.push_back({6,b.p});
  Ed b2(b.p);b2.s({{PF,4.6},{PZ,26.0},{SP,15}});b2.hand(0,{27,5,47.5},{.25,.2,1},{1,0,-.1},24).hand(1,{27,-5.4,45.5},{.25,-.2,1},{1,0,-.1},24);c.k.push_back({7.5,b2.p});
  Ed d(S);d.s({{PF,-6.5},{PZ,30.2},{PP,-9},{PY,-10},{SP,-13},{SY,2},{HP,9},{CLU,12},{CLF,-4},{SPL,1}}).foot(0,11,6.5,1.2,8,-16).foot(1,-13,-7.5,1.5,-34,6).hand(0,{13,19,56},{.3,.5,.9},{.9,-.3,.1},60).hand(1,{11,-20,54},{.3,-.5,.9},{.9,.3,.1},60);c.k.push_back({12,d.p});
  Ed e(d.p);e.s({{PF,-10.5},{PZ,27.2},{PP,2},{SP,6},{HP,7},{CLU,5}}).foot(0,2,6.5,1.5,8,-4).foot(1,-19,-8,0,-38).hand(0,{10,20,43},{.7,.5,.1},{.2,-.6,-1},46).hand(1,{5,-21,41},{.6,-.6,.1},{.2,.6,-1},46);c.k.push_back({18,e.p});
  Ed g(S);g.s({{PF,-8.5},{PZ,25.8},{PP,10},{PY,-14},{SP,14},{HP,3}}).foot(0,1.5,6.5,0,8).foot(1,-17,-8,0,-36).hand(0,{13,13,38},{.9,.2,-.2},{.1,-.5,-1},42).hand(1,{7,-15,35},{.8,-.3,-.3},{.1,.6,-1},42);c.k.push_back({23,g.p});
  Ed q(S);q.s({{PF,-6.5},{PZ,31.3}}).foot(0,-1.5,6,0,8).foot(1,-11,-6.5,0,-28).hand(0,{-2,14,30},{.35,.15,-1},{-.1,-1,0},30).hand(1,{-3,-14,30},{.35,-.15,-1},{-.1,1,0},30);c.k.push_back({40,q.p});
  Ed m(mixp(g.p,q.p,.45));m.s({{RFZ,1.6}});m.foot(1,-14,-7.2,1.8,-32,8).foot(0,1.5,6.5,0,8);c.k.push_back({30,m.p});std::sort(c.k.begin(),c.k.end(),[](const Key&a,const Key&b){return a.t<b.t;});all.push_back(c);}
 {// Yoda's repulse: sinks into himself, then opens all round, and is pushed back a little
  Set c{"yoda",32,false,{},0};c.k.push_back({0,S});Ed a(S);a.s({{PF,-1.5},{PZ,26.5},{PP,10},{SP,18},{HP,16},{CLF,12},{SPL,.3},{CUP,.3}}).hand(0,{10,1,42},{.5,-.5,.7},{-.2,-.9,0},50).hand(1,{11.5,-1,39.5},{.5,.5,.7},{-.2,.9,0},50);c.k.push_back({6,a.p});
  Ed b(a.p);b.s({{PF,-2},{PZ,24.2},{PP,14},{SP,24},{HP,20}}).hand(0,{8,.6,41},{.45,-.45,.8},{0,-1,0},56).hand(1,{9,-.6,38.5},{.45,.45,.8},{0,1,0},56);c.k.push_back({9,b.p});
  Ed o1(b.p);o1.s({{PF,-1},{PZ,27.6},{PP,5},{SP,8},{HP,8},{SPL,.8},{CUP,0}}).hand(0,{14,9,47},{.45,-.1,.9},{.5,.85,-.1},62).hand(1,{14,-9.5,46},{.45,.1,.9},{.5,-.85,-.1},62);c.k.push_back({10.3,o1.p});
  Ed d(S);d.s({{PF,0},{PZ,31.8},{PP,-3},{SP,-7},{SY,0},{HP,-2},{CLU,8},{CLF,-6},{SPL,1}}).hand(0,{11,25,49},{.25,.7,.75},{.6,.9,-.1},64).hand(1,{11,-25.5,48},{.25,-.7,.75},{.6,-.9,-.1},64);c.k.push_back({11.5,d.p});
  Ed e(d.p);e.s({{PF,-.8},{PZ,31.2},{SP,-5}}).hand(0,{9,26.5,47},{.25,.75,.7},{.6,.9,-.15},62).hand(1,{9,-27,46},{.25,-.75,.7},{.6,-.9,-.15},62);c.k.push_back({14,e.p});
  Ed g(S);g.s({{PF,-4.5},{PZ,29.8},{PP,6},{SP,8}}).foot(1,-9.5,-7,0,-32).hand(0,{6,18,37},{.7,.4,-.4},{.1,-.5,-1},44).hand(1,{4,-18,36},{.7,-.4,-.4},{.1,.5,-1},44);Ed g0(mixp(e.p,g.p,.5));g0.s({{RFZ,1.5}});c.k.push_back({17,g0.p});c.k.push_back({21,g.p});c.k.push_back({32,S});all.push_back(c);}
 for(auto&c:all){Clip o;double mn=9e9,mxw=0,mxr=0;if(c.loop){// struggle: slow sway, each hand on its own, trembling
   const P&b=c.n=="hold"?B:H;c.k.clear();int N=c.len;for(int i=0;i<N;i++){double a=2*PI*i/N;P p=b;bool ball=c.n=="ball";auto s=[&](int k,double ph){return sin(a*k+ph);};
    p[PF]+=1.1*s(1,0)+.35*s(3,1.3);p[PX]+=.7*s(1,2.2)+.25*s(4,.4);p[PZ]+=.7*s(2,.5)+.2*s(5,1.1);p[PP]+=1.1*s(2,2);p[SP]+=2.2*s(1,.7)+.7*s(5,0);p[SY]+=3*s(1,1.9)+.9*s(4,2.5);p[SR]+=1.3*s(2,.2);p[HP]+=1.6*s(1,1.5)+.5*s(6,.9);p[HY]+=2.4*s(1,2.9);p[HR]+=2*s(2,1.2);
    double q=ball?.6:1;p[LHF]+=q*(1.5*s(1,.4)+.5*s(4,2));p[LHx]+=q*(1.2*s(2,1)+.4*s(5,.3));p[LHZ]+=q*(1.5*s(1,2.4)+.5*s(5,1.7));p[RHF]+=q*(1.5*s(1,1.1)+.5*s(3,.2));p[RHx]+=q*(1.2*s(2,2.6)+.4*s(6,1.8));p[RHZ]+=q*(1.5*s(1,3.3)+.5*s(4,.8));if(ball){double w=.9*s(3,0)+.5*s(7,1);p[LHx]+=w;p[RHx]-=w;}
    double tr=c.shake*.16;p[LHF]+=tr*s(17,.3);p[LHZ]+=tr*s(21,1.3);p[LHx]+=tr*s(19,2);p[RHF]+=tr*s(18,2.3);p[RHZ]+=tr*s(20,.3);p[RHx]+=tr*s(22,1);p[SP]+=.25*s(19,.5);p[HP]+=.3*s(18,1.9);o.f.push_back(make(p));}}
  else for(int i=0;i<c.len;i++){double t=i*(c.n=="start"||c.n=="gather"||c.n=="throw"?double(c.len)/(c.len-1)*(c.n=="throw"?1:1):1);if(c.n=="throw"||c.n=="yoda")t=i;double E1=c.k.back().t;P p;for(int k=0;k<NC;k++){double lag=k<=PR||(k>=LFF&&k<=RFP)?0:k<=SR?.5:k<=HR?.3:.9;double d=std::min(1.,std::min(t,(E1-t))/3.);if(d<0)d=0;if(c.n=="throw"&&t>4.5&&t<8)lag*=.3;if(c.n=="yoda"&&t>9&&t<13)lag*=.3;p[k]=pch(c.k,k,t-lag*d);}o.f.push_back(make(p));}
  for(auto&f:o.f){for(int s=0;s<2;s++){(void)s;}mn=std::min(mn,std::min(R.J(f,LA).z,R.J(f,RA).z)-FLOOR);}
  // checks: elbow bend, wrist, reach, turns from frame to frame
  double jump=0;int jb=0,jf=0;for(size_t i=1;i<o.f.size();i++)for(int b=1;b<NB;b++){double a=len(qrv(inv(o.f[i-1].w[b].q)*o.f[i].w[b].q))/DEG;if(a>jump){jump=a;jb=b;jf=i;}}(void)mxw;(void)mxr;
  printf("%-7s %2zu frames, ankles down to %.2f, largest turn %.0f deg at frame %d bone %s\n",c.n.c_str(),o.f.size(),mn,jump,jf,R.g.b[jb].n.c_str());o.save((od+"/"+c.n+".clip").c_str());}
}
