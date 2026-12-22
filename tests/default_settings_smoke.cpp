#include "../src/DefaultSettings.hpp"
#include <cassert>
int main(){
 std::map<std::string,std::string> fresh;lm_defaults::seedFresh(fresh);
 assert(fresh.size()==199&&fresh.at("lyricGlobalScale")=="135"&&fresh.at("lyricTrackingMode")=="4"&&fresh.at("hudLyricSize")=="68"&&fresh.at("lyricFlightStabilizer")=="100");
 assert(fresh.at("holoEnabled")=="false"&&fresh.at("holoStyle")=="1"&&fresh.at("holoIntro")=="true");
 assert(fresh.at("holoCinematicMode")=="0"&&fresh.at("holoResolution")=="0"&&fresh.at("lyricExpressiveStyle")=="0"&&fresh.at("lyricExpressiveReactive")=="true");
 assert(fresh.at("hudKaraokeStyle")=="3"&&fresh.at("ambientEnvironment")=="true"&&fresh.at("ambientAuroraRadius")=="175"&&fresh.at("ambientFlightAura")=="false"&&fresh.at("ambientGroundOffset")=="-16"&&fresh.at("ambientGroundStyle")=="3");
 assert(fresh.at("ambientAuroraEnabled")=="true"&&fresh.at("ambientAuroraMode")=="0"&&fresh.at("ambientRealAuroraDistance")=="384");
 assert(fresh.at("ambientRealAuroraVolume")=="true"&&fresh.at("ambientRealAuroraIntensity")=="100"&&fresh.at("ambientMeteorMode")=="0"&&fresh.at("ambientAstronomyMode")=="0"&&fresh.at("ambientEnvironmentStable")=="true");
 assert(fresh.at("ambientMusicalTrails")=="false"&&fresh.at("ambientTrailCount")=="3");
 assert(fresh.at("ambientAuroraAltitude")=="30");
 assert(fresh.at("ambientAuroraHeight")=="50");
 assert(fresh.at("ambientAuroraRadius")=="175");
 assert(fresh.at("ambientCelestialIntensity")=="100");
 assert(fresh.at("ambientColorMode")=="1");
 assert(fresh.at("ambientConstellation")=="true"&&fresh.at("ambientAstronomyLines")=="true");
 assert(fresh.at("ambientAstronomyLineThickness")=="100"&&fresh.at("ambientAstronomyLineOpacity")=="62");
 assert(fresh.at("ambientConstellationHeight")=="30");
 assert(fresh.at("ambientEnvironment")=="true");
 assert(fresh.at("ambientGround")=="false");
 assert(fresh.at("ambientGroundOffset")=="-16");
 assert(fresh.at("ambientGroundStyle")=="3");
 assert(fresh.at("ambientGroundLayers")=="3"&&fresh.at("ambientGroundPlacement")=="0");
 for(const char* effect:{"Halo","Stream"}){const std::string prefix=std::string("ambient")+effect;assert(fresh.at(prefix+"Mode")=="1"&&fresh.at(prefix+"Layers")=="3"&&fresh.at(prefix+"Width")=="100");}
 assert(fresh.at("ambientHalo")=="false");
 assert(fresh.at("ambientHaloHeight")=="25");
 assert(fresh.at("ambientHaloRadius")=="19");
 assert(fresh.at("ambientHaloSize")=="108");
 assert(fresh.at("ambientIntensity")=="100");
 assert(fresh.at("ambientMeteor")=="true");
 assert(fresh.at("ambientMeteorHeight")=="15");
 assert(fresh.at("ambientNebula")=="true");
 assert(fresh.at("ambientNebulaDepth")=="150");
 assert(fresh.at("ambientNebulaHeight")=="5");
 assert(fresh.at("ambientNebulaRadius")=="125");
 assert(fresh.at("ambientNebulaSize")=="299");
 assert(fresh.at("ambientReactive")=="true");
 assert(fresh.at("ambientReactivity")=="false");
 assert(fresh.at("ambientStream")=="false");
 assert(fresh.at("ambientStreamHeight")=="4");
 assert(fresh.at("ambientStyle")=="7");assert(fresh.at("ambientLivingWind")=="55"&&fresh.at("ambientLivingAdaptive")=="true"&&fresh.at("ambientSpiritLights")=="false");
 assert(fresh.at("immersiveSound")=="true");
 assert(fresh.at("lyricGlobalScale")=="135");
 for(const char* k:{"globalVisualQuality","uiQualityMode","lyricQualityProfile","lyricFxQuality","visualCustom","menuRenderer","chruServer"})assert(!fresh.count(k));
 std::map<std::string,std::string> legacy{{"hudKaraokeStyle","4"},{"hudLyricX","42"}};lm_defaults::migrateHud(legacy);assert(legacy.at("hudKaraokeStyle")=="3"&&legacy.at("hudLyricX")=="42");
 for(int i=0;i<=3;++i)assert(lm_defaults::capsuleStyle(i)==i);
 assert(lm_defaults::capsuleStyle(4)==3&&lm_defaults::capsuleStyle(-1)==0);
 assert(!fresh.count("chruServer")&&!fresh.count("lyricV5Debug")&&!fresh.count("menuRenderer")&&!fresh.count("bridgeKey"));
 std::map<std::string,std::string> existing{{"lyricTrackingMode","2"}};lm_defaults::seedFresh(existing);assert(existing.size()==1&&existing.at("lyricTrackingMode")=="2");
 std::map<std::string,std::string> envExisting{{"ambientAuroraEnabled","false"},{"ambientNebula","false"}};lm_defaults::seedFresh(envExisting);assert(envExisting.size()==2&&envExisting.at("ambientAuroraEnabled")=="false"&&envExisting.at("ambientNebula")=="false");
 std::map<std::string,std::string> camera{{"cineSpeed","123"},{"cineEnabled","true"},{"hudLyricSize","99"}};
 lm_defaults::seedCamera(camera);
 assert(camera.size()==72&&camera.at("cineSpeed")=="123"&&camera.at("cineEnabled")=="true"&&camera.at("hudLyricSize")=="99");
 std::map<std::string,std::string> defaults;lm_defaults::seedCamera(defaults);
 assert(defaults.size()==71&&defaults.at("cineEnabled")=="false"&&defaults.at("cineDelay")=="60"&&defaults.at("cineManual")=="false"&&defaults.at("cineLyricSize")=="298");
}
