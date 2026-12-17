#include "../src/WorldMusicExperience.hpp"
#include <cassert>
int main(){
 using namespace lyra_world_music;
 assert(style(3,0,0)==0&&style(3,3,0)==3&&style(3,3,2)==1);
 assert(coverGrid(3)==24&&bars(2)==12);
 assert(progress(0,0)==0&&progress(300,200)==1);
 Reveal r;assert(r.update(1,true,false,true,false,0,10000,5,.1f)>0);
 for(int i=0;i<10;++i)r.update(1,true,false,true,true,1000,10000,5,.1f);
 assert(r.alpha==0);
 for(int i=0;i<10;++i)r.update(1,true,false,true,true,9000,10000,5,.1f);
 assert(r.alpha>.99f);
 assert(r.update(2,false,false,true,false,0,10000,5,.1f)==0);
 assert(r.update(0,true,true,true,false,0,10000,5,.1f)==0);
}
