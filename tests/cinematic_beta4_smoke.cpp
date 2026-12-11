#include "../src/LyricsTimedGroups.hpp"
#include "../src/CinematicMotion.hpp"
#include "../src/CinematicSmart.hpp"
#include "../src/CinematicLyricsLayout.hpp"
#include <cassert>
#include <vector>
int main(){
 using lm_timing::WordCue;
 using lm_world3d::timedGroups;
 const std::vector<WordCue> words{{0,100,"so"},{100,200,"lone"},{200,300,"ly"},{300,400,"now"}};
 for(int size:{1,2,4}){
  const auto groups=timedGroups("so lonely now",words,size,false);
  assert(groups.size()==3);
  assert(groups[1].text=="lonely"&&groups[1].first==1&&groups[1].tokens.size()==2&&!groups[1].spaced);
  assert(groups[0].text=="so"&&groups[2].text=="now");
 }
 const std::vector<WordCue> separated{{0,100,"lone"},{100,200,"ly"}};
 assert(timedGroups("lone ly",separated,1,false).empty());
 const auto joined=timedGroups("lonely",separated,1,false);
 assert(joined.size()==1&&joined[0].text=="lonely"&&joined[0].tokens.size()==2);
 assert(timedGroups("wrong text",separated,1,false).empty());
 const std::vector<WordCue> japanese{{0,100,"夜"},{100,200,"空"}};
 assert(timedGroups("夜空",japanese,1,false).empty());
 using namespace lyra_cine;
 assert(shotDuration(8,100,.22f*pi,4.f)==8000);
 assert(shotDuration(8,200,2*pi,4.5f)>8000);
 uint32_t seed=73;Director d;int first=d.next(seed,0,2);int second=d.next(seed,0,2);
 assert(family(first)==2&&family(second)!=2);
 lyra_terrain::Result terrain;
 assert(!lyra_cine_smart::restrictedTerrain(terrain,false));
 assert(lyra_cine_smart::restrictedTerrain(terrain,true));
 terrain.kind=lyra_terrain::Kind::Cave;
 assert(lyra_cine_smart::restrictedTerrain(terrain,false));
 terrain.kind=lyra_terrain::Kind::Open;
 assert(!lyra_cine_smart::restrictedTerrain(terrain,false));
 lyra_cine_smart::Cue cue;cue.energy=1.f;
 assert(lyra_cine_smart::dollyTarget(cue,100)<1.f);
 assert(lyra_cine_smart::dollyTarget(cue,0)==1.f);
 cue.timed=true;cue.vocal=false;
 assert(lyra_cine_smart::dollyTarget(cue,100)>1.f);
 lyra_cine_lyrics::SeasonFade fade;
 for(int i=0;i<12;++i)fade.update(1,.1f);
 assert(fade.kind==1&&fade.mix>.99f);
 fade.update(2,.1f);assert(fade.kind==1&&fade.mix<1.f&&fade.mix>.8f);
 for(int i=0;i<30;++i)fade.update(2,.1f);
 assert(fade.kind==2&&fade.mix>.99f);
 for(int i=0;i<30;++i)fade.update(0,.1f);
 assert(fade.kind==0&&fade.mix==0.f);
 assert(lyra_cine_lyrics::midnightCelebration(2027,1,1,0,0));
 assert(!lyra_cine_lyrics::midnightCelebration(2027,1,1,0,10));
 assert(!lyra_cine_lyrics::midnightCelebration(2026,12,31,23,59));
}
