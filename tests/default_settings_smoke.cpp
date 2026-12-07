#include "../src/DefaultSettings.hpp"
#include <cassert>
int main(){
 std::map<std::string,std::string> fresh;lm_defaults::seedFresh(fresh);
 assert(fresh.size()==101&&fresh.at("lyricGlobalScale")=="100"&&fresh.at("lyricTrackingMode")=="4"&&fresh.at("hudLyricSize")=="68"&&fresh.at("lyricFlightStabilizer")=="100");
 assert(fresh.at("hudKaraokeStyle")=="3"&&fresh.at("ambientEnvironment")=="false"&&fresh.at("ambientAuroraRadius")=="100"&&fresh.at("ambientFlightAura")=="false"&&fresh.at("ambientGroundOffset")=="-17"&&fresh.at("ambientGroundStyle")=="7");
 std::map<std::string,std::string> legacy{{"hudKaraokeStyle","4"},{"hudLyricX","42"}};lm_defaults::migrateHud(legacy);assert(legacy.at("hudKaraokeStyle")=="3"&&legacy.at("hudLyricX")=="42");
 for(int i=0;i<=3;++i)assert(lm_defaults::capsuleStyle(i)==i);
 assert(lm_defaults::capsuleStyle(4)==3&&lm_defaults::capsuleStyle(-1)==0);
 assert(!fresh.count("chruServer")&&!fresh.count("lyricV5Debug")&&!fresh.count("menuRenderer")&&!fresh.count("bridgeKey"));
 std::map<std::string,std::string> existing{{"lyricTrackingMode","2"}};lm_defaults::seedFresh(existing);assert(existing.size()==1&&existing.at("lyricTrackingMode")=="2");
}
