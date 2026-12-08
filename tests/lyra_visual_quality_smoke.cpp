#include "../src/LyraVisualQuality.hpp"
#include "../src/DefaultSettings.hpp"
#include <cassert>
int main(){
 using namespace lyra_quality;
 Settings s{{"lyricGlobalScale","123"},{"uiQualityMode","0"},{"lyricQualityProfile","2"},{"lyricFxQuality","0"}};
 initialize(s,false,2);assert(mode(s)==3);const Values old{0,2,0};assert(read(s)==old);
 assert(select(s,0));assert(read(s)==preset(0));assert(select(s,2));assert(read(s)==preset(2));
 initialize(s,false,0);assert(mode(s)==2&&read(s)==preset(2));assert(select(s,3)&&read(s)==old);
 assert(select(s,1)&&edit(s,2,2));const Values edited{2,2,2};assert(mode(s)==3&&read(s)==edited);
 assert(select(s,2)&&select(s,3)&&read(s)==edited);assert(s.at("lyricGlobalScale")=="123");
 assert(!edit(s,2,4)&&!select(s,5)&&read(s)==edited);
 assert(select(s,4)&&mode(s)==4&&read(s)==preset(4));initialize(s,false,0);assert(mode(s)==4&&read(s)==preset(4));assert(select(s,3)&&read(s)==edited);
 Settings fresh;initialize(fresh,true,0);assert(mode(fresh)==0&&read(fresh)==preset(0));
 for(int tier=0;tier<3;++tier){Settings seeded;lm_defaults::seedFresh(seeded);initialize(seeded,true,tier);assert(mode(seeded)==tier&&read(seeded)==preset(tier)&&seeded.at("ambientEnvironment")=="false"&&seeded.at("visualCustom")==encode(defaults));}
 Settings malformed{{"visualCustom","999"},{"globalVisualQuality","bad"}};initialize(malformed,false,2);assert(mode(malformed)==3&&read(malformed)==defaults);
}
