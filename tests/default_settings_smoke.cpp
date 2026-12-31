#include "../src/DefaultSettings.hpp"
#include "../src/SettingsReset.hpp"
#include <cassert>
int main(){
 std::map<std::string,std::string> fresh;lm_defaults::seedFresh(fresh);
 assert(fresh.size()==218&&fresh.at("uiLanguage")=="0"&&fresh.at("lyricGlobalScale")=="135"&&fresh.at("lyricTrackingMode")=="4"&&fresh.at("hudLyricSize")=="68"&&fresh.at("lyricFlightStabilizer")=="100");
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
 assert(camera.size()==90&&camera.at("cineSpeed")=="123"&&camera.at("cineEnabled")=="true"&&camera.at("hudLyricSize")=="99");
 std::map<std::string,std::string> defaults;lm_defaults::seedCamera(defaults);
 // Beta13: untouched/fresh gets Cinematic AFK ON (Beta8 intent); the
 // reset profile row stays "false" so a camera-page reset disarms.
 assert(defaults.size()==89&&defaults.at("cineEnabled")=="true"&&defaults.at("cineDelay")=="60"&&defaults.at("cineManual")=="false"&&defaults.at("cineLyricSize")=="298");
 assert(std::string(lm_defaults::cameraProfile[0][0])=="cineEnabled"&&std::string(lm_defaults::cameraProfile[0][1])=="false");
 // 1.9.10 Beta4: gameplay camera beat removed entirely. Seeding
 // never creates its keys; purge removes a Beta2/3 install's keys
 // (and only those), idempotently.
 assert(!defaults.count("cineGameplayBeat")&&!defaults.count("cineGameplayBeatStrength")&&!defaults.count("cineGameplayBeatReduced"));
 std::map<std::string,std::string> beatOld{{"cineGameplayBeat","true"},{"cineGameplayBeatStrength","60"},{"cineGameplayBeatReduced","true"},{"cineEnabled","false"}};
 assert(lm_defaults::purgeGameplayBeat(beatOld)==3);
 assert(beatOld.size()==1&&beatOld.at("cineEnabled")=="false");
 assert(lm_defaults::purgeGameplayBeat(beatOld)==0);
 assert(lm_defaults::isGameplayBeatKey("cineGameplayBeat")&&lm_defaults::isGameplayBeatKey("cineGameplayBeatStrength")&&lm_defaults::isGameplayBeatKey("cineGameplayBeatReduced")&&!lm_defaults::isGameplayBeatKey("cineBeatSway"));
 lm_defaults::seedCamera(beatOld);
 assert(!beatOld.count("cineGameplayBeat")&&beatOld.at("cineEnabled")=="false");
 // Existing user who never touched cinematic settings: key absent from
 // persisted settings, so the load default turns it on.
 std::map<std::string,std::string> untouched{{"hudTheme","1"},{"volume","80"}};
 lm_defaults::seedCamera(untouched);
 assert(untouched.at("cineEnabled")=="true"&&untouched.at("hudTheme")=="1");
 // Explicit saved off is respected, never overwritten by seeding.
 std::map<std::string,std::string> explicitOff{{"cineEnabled","false"}};
 lm_defaults::seedCamera(explicitOff);
 assert(explicitOff.at("cineEnabled")=="false"&&explicitOff.size()==89);
 // Explicit saved on likewise preserved (also covered by camera above).
 // 1.9.9 Beta2/Beta3 globals: seeded fresh + existing installs, stored wins.
 assert(fresh.at("specialDomain")=="1"&&fresh.at("specialDomainRadius")=="100"&&fresh.at("specialHeroDistance")=="100"&&fresh.at("specialPerimeterWave")=="1"&&fresh.at("specialFootsteps")=="1");
 assert(defaults.at("specialDomain")=="1"&&defaults.at("specialDomainRadius")=="100"&&defaults.at("specialFootsteps")=="1");
 assert(fresh.at("specialAnchorMode")=="0"&&fresh.at("specialFollowDistance")=="18"&&fresh.at("specialFestivity")=="100"&&fresh.at("specialGlowLuxury")=="100"&&fresh.at("specialIntro")=="1"&&fresh.at("specialChorusMoment")=="1"&&fresh.at("specialFloorReflection")=="1"&&fresh.at("specialCoverColor")=="1"&&fresh.at("specialAnimSpeed")=="100");
 assert(defaults.at("specialAnchorMode")=="0"&&defaults.at("specialAnimSpeed")=="100");
 std::map<std::string,std::string> storedGlobal{{"specialAnchorMode","2"},{"specialIntro","0"}};
 lm_defaults::seedCamera(storedGlobal);
 assert(storedGlobal.at("specialAnchorMode")=="2"&&storedGlobal.at("specialIntro")=="0"&&storedGlobal.at("specialFestivity")=="100");
 // Beta6 markers: fresh/seeded untouched; migration infers user-set
 // only from a stored value !=100 (explicit pre-Beta6 100 caveat).
 assert(fresh.at("specialDomainRadiusUserSet")=="0"&&fresh.at("specialHeroDistanceUserSet")=="0");
 assert(defaults.at("specialDomainRadiusUserSet")=="0"&&defaults.at("specialHeroDistanceUserSet")=="0");
 std::map<std::string,std::string> legacy100{{"specialDomainRadius","100"},{"specialHeroDistance","100"}};
 lm_defaults::seedCamera(legacy100);
 assert(legacy100.at("specialDomainRadiusUserSet")=="0"&&legacy100.at("specialHeroDistanceUserSet")=="0");
 std::map<std::string,std::string> legacyUser{{"specialDomainRadius","175"},{"specialHeroDistance","60"}};
 lm_defaults::seedCamera(legacyUser);
 assert(legacyUser.at("specialDomainRadiusUserSet")=="1"&&legacyUser.at("specialHeroDistanceUserSet")=="1");
 assert(legacyUser.at("specialDomainRadius")=="175"&&legacyUser.at("specialHeroDistance")=="60");
 std::map<std::string,std::string> beta6Explicit100{{"specialDomainRadius","100"},{"specialDomainRadiusUserSet","1"}};
 lm_defaults::seedCamera(beta6Explicit100);
 assert(beta6Explicit100.at("specialDomainRadiusUserSet")=="1");
 std::map<std::string,std::string> legacyBad{{"specialDomainRadius","abc"}};
 lm_defaults::migrateSpecialDomainDefaults(legacyBad);
 assert(legacyBad.at("specialDomainRadiusUserSet")=="0");
 std::map<std::string,std::string> explicitOn{{"cineEnabled","true"}};
 lm_defaults::seedCamera(explicitOn);
 assert(explicitOn.at("cineEnabled")=="true");
 // 1.9.10 Beta1: Special Environment defaults OFF, one-time
 // versioned migration. Reset profile row is OFF too.
 assert(lm_defaults::ordinaryResetValue("specialEnvEnabled")=="false");
 // 1.9.10 Beta5: Discord default OFF, cover/progress ON, separate
 // 3D romanization default OFF (independent of HUD romanization).
 assert(lm_defaults::ordinaryResetValue("discordPresence")=="false");
 assert(lm_defaults::ordinaryResetValue("discordCover")=="true");
 assert(lm_defaults::ordinaryResetValue("discordProgress")=="true");
 assert(lm_defaults::ordinaryResetValue("lyric3dRomanized")=="false");
 // Beta11: keybind toast/test-mode are ordinary-resettable (default
 // OFF); the bindings themselves are not in the ordinary profile.
 assert(lm_defaults::ordinaryResetValue("keybindToast")=="false");
 assert(lm_defaults::ordinaryResetValue("keybindTestMode")=="false");
 const char* marker=lm_defaults::kSpecialEnvDefaultMarker;
 // Fresh install (no key): OFF + marker.
 std::map<std::string,std::string> spFresh;
 assert(lm_defaults::migrateSpecialEnvDefaultOff(spFresh));
 assert(spFresh.at("specialEnvEnabled")=="false"&&spFresh.at(marker)=="1");
 // Seeded pre-1.9.10 "true" (indistinguishable from explicit ON):
 // becomes OFF exactly once.
 std::map<std::string,std::string> spSeeded{{"specialEnvEnabled","true"}};
 assert(lm_defaults::migrateSpecialEnvDefaultOff(spSeeded));
 assert(spSeeded.at("specialEnvEnabled")=="false"&&spSeeded.at(marker)=="1");
 // Explicit OFF stays OFF.
 std::map<std::string,std::string> spOff{{"specialEnvEnabled","false"}};
 lm_defaults::migrateSpecialEnvDefaultOff(spOff);
 assert(spOff.at("specialEnvEnabled")=="false"&&spOff.at(marker)=="1");
 std::map<std::string,std::string> spOff0{{"specialEnvEnabled","0"}};
 lm_defaults::migrateSpecialEnvDefaultOff(spOff0);
 assert(spOff0.at("specialEnvEnabled")=="false");
 // Later explicit ON (marker present) is respected forever:
 // migration never repeatedly overrides it.
 spSeeded["specialEnvEnabled"]="true";
 assert(!lm_defaults::migrateSpecialEnvDefaultOff(spSeeded));
 assert(spSeeded.at("specialEnvEnabled")=="true");
 assert(!lm_defaults::migrateSpecialEnvDefaultOff(spSeeded));
 assert(spSeeded.at("specialEnvEnabled")=="true");
 // Migrated install, key missing: defaults OFF, ON still possible
 // afterwards via the toggle (marker already present).
 std::map<std::string,std::string> spMigrated{{marker,"1"}};
 assert(lm_defaults::migrateSpecialEnvDefaultOff(spMigrated));
 assert(spMigrated.at("specialEnvEnabled")=="false");
 // Invalid stored value without marker: OFF.
 std::map<std::string,std::string> spBad{{"specialEnvEnabled","yes"}};
 lm_defaults::migrateSpecialEnvDefaultOff(spBad);
 assert(spBad.at("specialEnvEnabled")=="false"&&spBad.at(marker)=="1");
}
