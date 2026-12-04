#include "../src/LyricsExperience.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lm_lyrics_experience;
 assert(vocalEnd(1000,10000,0,-1,-1)==10000);
 assert(vocalEnd(1000,10000,0,3500,3600)==4100);
 assert(vocalEnd(1000,4000,0,3900,4300)==4000);
 assert(introEnd(200,3)==0&&introEnd(2000,3)==2000&&introEnd(9000,3)==3000);
 assert(instrumentStyle(0,2)==3&&instrumentStyle(0,4)==6);
 for(int i=1;i<=6;++i){assert(!instrumentText(i).empty());for(int t=0;t<100;++t){auto m=instrumental(i,t*.1f,2,.8f);assert(std::isfinite(m.lift)&&m.scale>0.f);}}
 assert(transition(0,620)==1.f&&transition(310,620)==.5f&&transition(620,620)==0.f);
 assert(handoff(0,true).scale<1.f&&handoff(1,true).scale==1.f&&handoff(1,true).lift==0.f);
 assert(handoff(0,false).scale==1.f&&handoff(1,false).scale<1.f&&handoff(1,false).lift>0.f);
}
