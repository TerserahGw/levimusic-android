#include "../src/CinematicLyricsLayout.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lyra_cine_lyrics;
 Controls a,b;
 a.update(3,250,5,70,1,16,true);
 b.update(6,250,5,70,1,16,true);
 const float sa=glyphScale(a,28,9,false,true,1),sb=glyphScale(b,28,9,false,true,1);
 assert(sa>0&&std::abs(sb/sa-2.f)<.001f);
 Controls small=a;small.multiplier=.5f;
 assert(glyphScale(small,28,9,false,true,1)<sa);
 Controls large=a;large.multiplier=10.f;
 assert(glyphScale(large,28,9,false,true,1)>=sa);
 assert(glyphScale(large,500,9,false,true,1)*500<=large.depth*.58f+.001f);
 assert(glyphScale(large,28,9,true,true,1)<glyphScale(large,28,9,false,true,1));
 assert(lensScale(45)<1&&std::abs(lensScale(70)-1)<.001f&&lensScale(110)>1);
 assert(std::abs(glyphScale(a,1,1,false,false,1)-glyphScale(b,1,1,false,false,1))<.001f || glyphScale(a,1,1,false,false,1)<glyphScale(b,1,1,false,false,1));
 Controls c=a,d=a;
 for(int i=0;i<30;++i)c.update(6,1000,12,110,-1,1000.f/30,false);
 for(int i=0;i<60;++i)d.update(6,1000,12,110,-1,1000.f/60,false);
 assert(std::abs(c.depth-d.depth)<.001f&&std::abs(c.multiplier-d.multiplier)<.001f&&std::abs(c.side-d.side)<.001f);
 assert(seasonalDate(2026,12,23)==0&&seasonalDate(2026,12,24)==1&&seasonalDate(2026,12,26)==1&&seasonalDate(2026,12,27)==0);
 assert(seasonalDate(2026,12,30)==0&&seasonalDate(2026,12,31)==2&&seasonalDate(2027,1,1)==2&&seasonalDate(2027,1,2)==0);
 assert(seasonalDate(2027,12,25)==0);
 assert(std::isfinite(lyra_cine_lyrics::compositionLane(.32f,4.f,NAN,NAN)));
 assert(lyra_cine_lyrics::compositionLane(.32f,100.f,4.f,1.f)==0.f);
 assert(lyra_cine_lyrics::compositionSide(.01f,1.f,2,false)==1.f);
 assert(lyra_cine_lyrics::compositionSide(.1f,1.f,2,false)==-1.f);
 assert(lyra_cine_lyrics::compositionSide(-.1f,-1.f,2,false)==1.f);
 assert(lyra_cine_lyrics::compositionSide(0.f,1.f,2,true)==-1.f);
}
