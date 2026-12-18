#include "../src/WorldMusicExperience.hpp"
#include <cassert>
int main(){
 using namespace lyra_world_music;
 assert(style(3,0,0)==0&&style(3,3,0)==3&&style(3,3,2)==1);
 assert(coverGrid(3)==24&&bars(2)==12);
 assert(progress(0,0)==0&&progress(300,200)==1);
 assert(needsHdCover(1,1,false)&&!needsHdCover(1,2,false)&&!needsHdCover(1,1,true)&&!needsHdCover(0,0,false));
 std::vector<unsigned char> rgba(size_t(192)*192*4,0);rgba[0]=255;rgba[3]=255;
 const auto thumb=thumbnail(rgba,192);
 assert(thumb.size()==size_t(96)*96*4&&thumb[0]==255&&thumb[1]==0&&thumb[2]==0&&thumb[3]==64);
 assert(thumbnail(rgba,96).empty());
 Reveal r;assert(r.update(1,true,false,true,false,0,10000,5,.1f)>0);
 for(int i=0;i<10;++i)r.update(1,true,false,true,true,1000,10000,5,.1f);
 assert(r.alpha==0);
 for(int i=0;i<10;++i)r.update(1,true,false,true,true,9000,10000,5,.1f);
 assert(r.alpha>.99f);
 assert(r.update(2,false,false,true,false,0,10000,5,.1f)==0);
 assert(r.update(0,true,true,true,false,0,10000,5,.1f)==0);
 Reveal join;assert(join.update(3,true,false,true,false,40000,200000,5,.1f)==0);
 assert(join.update(3,true,false,true,false,100,200000,5,.1f)>0);
 assert(join.update(3,false,false,true,false,100,200000,5,.2f)==0);
 Reveal repeat;repeat.update(4,true,false,true,true,3000,10000,5,.1f);
 assert(repeat.vocalStarted&&repeat.alpha==0);
 assert(repeat.update(4,true,false,true,false,0,10000,5,.1f)>0&&!repeat.vocalStarted);
 repeat.update(5,false,false,true,false,0,10000,5,.1f);assert(repeat.lastPosition==-1);
 Detail d;assert(d.update(3,.1f)==3);assert(d.update(0,.1f)==0);
 for(int i=0;i<5;++i)assert(d.update(3,.2f)==0);
 assert(d.update(3,.2f)==1);
 assert(d.update(0,.2f)==0);
 assert(approach(0,1,.1f,5)>0&&approach(0,1,.1f,5)<1);
}
