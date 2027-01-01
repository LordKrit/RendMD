// ab/*.clip -> frames.raw in the format clipsw.py reads.   catchpack gla out.raw name...
#include "clip.h"
#include <map>
#include <array>
#include <cstring>
int main(int ac,char**av){Rig R;if(!R.load(av[1]))return 1;std::map<std::array<uint16_t,7>,int>ix;std::vector<uint16_t>pool;std::vector<uint32_t>fr;int n=0;
 for(int a=3;a<ac;a++){Clip c;if(!c.load(std::string("ab/")+av[a]+".clip"))return 2;printf("%s %d %zu\n",av[a],n,c.f.size());for(Fr q:c.f){q.w[ROOT]={{1,0,0,0},{0,0,FLOOR}};q.w[MOT]=q.w[ROOT];
  for(int b=0;b<NB;b++){int p=R.g.b[b].par;X x=p<0?q.w[b]:inv(q.w[p])*q.w[b];if(x.q.w<0)x.q={-x.q.w,-x.q.x,-x.q.y,-x.q.z};auto qq=[](double v){return(uint16_t)std::lround(cl((v+2)*16383,0,65535));};auto t=[](double v){return(uint16_t)std::lround(cl((v+512)*64,0,65535));};std::array<uint16_t,7>k{qq(x.q.w),qq(x.q.x),qq(x.q.y),qq(x.q.z),t(x.t.x),t(x.t.y),t(x.t.z)};auto it=ix.find(k);int id;if(it==ix.end()){id=ix.size();ix[k]=id;pool.insert(pool.end(),k.begin(),k.end());}else id=it->second;fr.push_back(id);}n++;}}
 FILE*o=fopen(av[2],"wb");int h[3]={NB,n,(int)ix.size()};fwrite(h,4,3,o);for(int b=0;b<NB;b++){char s[64]={};strncpy(s,R.g.b[b].n.c_str(),63);fwrite(s,64,1,o);}fwrite(pool.data(),2,pool.size(),o);fwrite(fr.data(),4,fr.size(),o);fclose(o);printf("total %d frames %zu poses\n",n,ix.size());}
