#include "../src/CinematicSmart.hpp"
#include "../src/CinematicScenes.hpp"
#include <cassert>
#include <cmath>
#include <vector>
int main(){
 using namespace lyra_cine_smart;
 Cue c;c.timed=true;c.vocal=true;c.words=16;c.duration=2000;c.elapsed=1000;c.end=2000;
 assert(density(c)==8&&preferredFamily(c)==1&&durationFactor(c,100)>1);
 assert(holdForPhrase(c,200)&&!holdForPhrase(c,2200));
 assert(phraseExtension(c,0,2200)==1000);
 assert(phraseExtension(c,400,300)==300);
 assert(phraseExtension(c,1200,2200)==0);
 assert(phraseExtension(c,0,0)==0);
 struct Word{int startMs,endMs;};
 const std::vector<Word> words{{0,400},{420,850},{900,1200},{1550,1900},{1930,2200},{2250,2500}};
 const auto p=wordPhrase(words,700,5000);
 assert(p.end==1200&&p.density>0);
 c.phraseEnd=1500;assert(phraseExtension(c,0,2200)==500);
 c.end=-1;assert(phraseExtension(c,0,2200)==500);
 c.end=1300;assert(phraseExtension(c,0,2200)==300);
 c.end=2000;
 c.localDensity=2;assert(density(c)==2);
 assert(wordPhrase(std::vector<Word>{},100,500).end==500);
 assert(placement(0,2,100,3,5,false)==1);
 assert(placement(2,1,0,0,8,false)==2);
 assert(placement(0,2,100,1,0,false)==3);
 assert(placement(0,0,0,0,0,false)==1);
 assert(visibleWeight(-1,0,0,1)==0&&visibleWeight(4,0,0,1)==1);
 assert(visibleWeight(4,12,0,1)==0);
 assert(visibleWeight(4,0,0,1,5,0)==0);
 assert(visibleWeight(4,0,0,1,.2f,.2f)==1);
 const auto off=targetOffset(2,1,1,1,100);assert(std::sqrt(off.x*off.x+off.y*off.y+off.z*off.z)<=.38001f);
 assert(targetOffset(8,0,0,1,100).x==0&&targetOffset(1,0,0,0,100).x==0&&targetOffset(1,0,0,1,0).x==0);
 assert(targetOffset(1,0,0,1,50).x>0);
 float a=0,b=0;for(int i=0;i<30;++i)a=smooth(a,1,1000.f/30,85);for(int i=0;i<60;++i)b=smooth(b,1,1000.f/60,85);assert(std::abs(a-b)<.0001f);
 lyra_cine::Director d;uint32_t seed=73;bool seen[32]={};int first=d.next(seed,0,2);assert(lyra_cine::family(first)==2);seen[first]=true;
 for(int i=1;i<32;++i){int shot=d.next(seed,0,2);assert(!seen[shot]);seen[shot]=true;}
 assert(lyra_cine_smart::trackCardActive(1000,1000,0,3000,true));
 assert(lyra_cine_smart::trackCardAlpha(1000,1000,0,3000,true)==0.f);
 assert(!lyra_cine_smart::trackCardActive(5000,1000,2000,3000,true));
 assert(!lyra_cine_smart::trackCardActive(17000,1000,0,3000,true));
 assert(!lyra_cine_smart::trackCardActive(1000,1000,0,3000,false));
 assert(lyra_cine_smart::readyTrack(1200,1000,1100,0));
 assert(!lyra_cine_smart::readyTrack(1200,0,1100,0));
 assert(!lyra_cine_smart::readyTrack(1200,1000,1300,0));
 assert(!lyra_cine_smart::readyTrack(1200,1000,900,0));
 assert(!lyra_cine_smart::readyTrack(1200,1000,1100,1100));
 const auto finiteCard=lyra_cine_smart::cardLayout(800,450,100,NAN,NAN);
 assert(std::isfinite(finiteCard.side)&&std::isfinite(finiteCard.y));
}
