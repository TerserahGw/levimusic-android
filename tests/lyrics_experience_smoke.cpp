#include "../src/LyricsExperience.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lm_lyrics_experience;
 assert(introEnd(200,3)==0&&introEnd(2000,3)==2000&&introEnd(9000,3)==3000);
 assert(instrumentStyle(0,2)==3&&instrumentStyle(0,4)==6);
 for(int i=1;i<=6;++i){assert(!instrumentText(i).empty());for(int t=0;t<100;++t){auto m=instrumental(i,t*.1f,2,.8f);assert(std::isfinite(m.lift)&&m.scale>0.f);}}
 assert(transition(0,620)==1.f&&transition(310,620)==.5f&&transition(620,620)==0.f);
}
