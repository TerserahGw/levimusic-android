#pragma once
#include "InfiniteAurora.hpp"
#include "InfiniteMeteor.hpp"
#include "DeepSpaceWorld.hpp"
#include "CosmosDirector.hpp"
#include "AstronomicalSky.hpp"
// World renderer adapted from World Analysis (Copyright 2026 Ekowat),
// itself derived from BedrockTools by RadiantByte. GPL-3.0-only.
#include "WorldLyricsBindings.hpp"
#include "NativeCandidate26711.hpp"
#include "NativeMaterialKey26703.hpp"
#include "MusicReactivity.hpp"
#include "SharedMusicSignal.hpp"
#include "WordTiming.hpp"
#include "LyricsAnimation.hpp"
#include "LyricsGlyphGroups.hpp"
#include "LyricsTimedGroups.hpp"
#include "LyricsEffects.hpp"
#include "LyricsPlacement.hpp"
#include "LyricsSky.hpp"
#include "LyricsUniversalScale.hpp"
#include "LyricsDistance.hpp"
#include "LyricsMotionTracking.hpp"
#include "LyricsFlightDynamics.hpp"
#include "NativeFlightState.hpp"
#include "NativeCameraBasis.hpp"
#include "LyricsExperience.hpp"
#include "LyricsVisualizer.hpp"
#include "AmbientEnvironment.hpp"
#include "ReactiveAtmosphere.hpp"
#include "AdaptiveCinematic.hpp"
#include "CinematicDirector2.hpp"
#include "LyraCinematic.hpp"
#include "CinematicLyricsLayout.hpp"
#include "CinematicTypography.hpp"
#include "CelestialVisuals.hpp"
#include "CelestialRework.hpp"
#include "LivingEnvironment.hpp"
#include "NewEnvironments.hpp"
#include "SpecialScenes.hpp"
#include "GroundResonance.hpp"
#include "WorldMusicExperience.hpp"
#include "ExpressiveLyrics.hpp"
#include "LyricsScreenLayout.hpp"
#include "ImmersiveEnvironment.hpp"
#include "LyraRuntimePressure.hpp"
#include "CosmeticRuntime.hpp"
#include "UltraVisuals.hpp"
#include <pl/memory/Hook.hpp>
#include <pl/memory/Signature.hpp>
#include <android/log.h>
#include <link.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <ctime>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <unistd.h>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_set>
#include <vector>
namespace lm_world3d {
using Clock=std::chrono::steady_clock;
inline int64_t nowMs(){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();}
struct Vec3 {float x=0,y=0,z=0;};
inline Vec3 operator+(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 operator-(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 operator*(Vec3 a,float s){return {a.x*s,a.y*s,a.z*s};}
inline float magnitude2(Vec3 a){return a.x*a.x+a.y*a.y+a.z*a.z;}
inline float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec3 normalized(Vec3 a){float d=std::sqrt(magnitude2(a));return d>.00001f?a*(1.f/d):Vec3{1,0,0};}
inline bool valid(void* ptr){auto n=reinterpret_cast<uintptr_t>(ptr);return n>0x10000 && n%8==0;}
template<class T> inline T read(void* ptr,size_t offset){T value{};std::memcpy(&value,static_cast<char*>(ptr)+offset,sizeof(T));return value;}
enum class State {Idle,Preparing,Ready,Unsupported,BindingMismatch,HookFailed};
inline std::atomic<State> state{State::Idle};
inline std::atomic<bool> enabled{false},installed{false};
inline std::atomic<bool> holoEnabled{false},holoAlways{false},holoIntro{true},holoReactive{true},holoStay{false},holoFacing{true};
inline std::atomic<int> holoStyle{1},holoSize{100},holoDistance{40},holoHeight{10},holoOpacity{85},holoGlow{65},holoDuration{5};
inline std::atomic<int> holoResolution{0},holoCinematicMode{0};
inline std::atomic<int> lyricExpressiveStyle{0},lyricExpressiveStrength{65};
inline std::atomic<bool> lyricExpressiveReactive{true},lyricExpressiveWords{true};
struct HoloCover{std::array<lyra_world_music::CoverLevel,4> levels;};
struct HoloTextRun{float x,y,w,h;uint8_t coverage;};
struct HoloText{float width=0,height=0;std::vector<HoloTextRun> runs;};
using HoloTextPtr=std::shared_ptr<const HoloText>;
struct HoloCue{uint64_t track=0;std::string title,artist;uint64_t art=0;int elapsed=0,total=0;bool playing=false,vocal=false;int64_t time=0;int tier=0;HoloTextPtr titleMesh,artistMesh;};
inline std::mutex holoMutex;
inline HoloCue holoCue;
inline std::array<std::pair<uint64_t,std::shared_ptr<const HoloCover>>,6> holoCovers{};
inline size_t holoCoverCursor=0;
inline uint64_t holoPinnedArt=0;
inline uint64_t holoKey(std::string_view s){if(s.empty())return 0;uint64_t h=1469598103934665603ULL;for(unsigned char c:s){h^=c;h*=1099511628211ULL;}return h?h:1;}
inline void pinHoloCover(std::string_view key){std::lock_guard lock(holoMutex);holoPinnedArt=holoKey(key);}
inline bool knownHoloCover(std::string_view key){
    if(key.empty())return false;
    std::lock_guard lock(holoMutex);const auto id=holoKey(key);
    for(const auto& entry:holoCovers)if(entry.first==id&&entry.second)return true;
    return false;
}
inline bool needsHoloCover(std::string_view key){
    const auto id=holoKey(key);std::lock_guard lock(holoMutex);
    const bool known=std::any_of(holoCovers.begin(),holoCovers.end(),[&](const auto& e){return e.first==id&&bool(e.second);});
    return lyra_world_music::needsHdCover(id,holoPinnedArt,known);
}
inline void rememberHoloCover(std::string_view key,const std::vector<unsigned char>& rgba,int dim){
    if(dim!=lyra_world_music::coverSourceDimension||rgba.size()!=size_t(dim)*dim*4||!needsHoloCover(key))return;
    auto cover=std::make_shared<HoloCover>();
    for(int level=0;level<4;++level)cover->levels[size_t(level)]=lyra_world_music::coverLevel(rgba,dim,level);
    std::lock_guard lock(holoMutex);const auto id=holoKey(key);
    if(id!=holoPinnedArt)return;
    for(auto& entry:holoCovers)if(entry.first==id&&entry.second)return;
    for(size_t i=0;i<holoCovers.size();++i){
        auto& entry=holoCovers[holoCoverCursor++%holoCovers.size()];
        if(entry.first&&entry.first==holoPinnedArt)continue;
        entry={id,std::move(cover)};return;
    }
}
inline void publishHolo(std::string_view track,std::string_view title,std::string_view artist,std::string_view art,int elapsed,int total,bool playing,bool vocal,int tier,HoloTextPtr titleMesh={},HoloTextPtr artistMesh={}){
    std::lock_guard lock(holoMutex);
    const uint64_t id=holoKey(track.empty()?title:track);
    if(holoCue.track!=id||holoCue.title!=title||holoCue.artist!=artist){holoCue.title=title.substr(0,192);holoCue.artist=artist.substr(0,192);}
    holoCue.track=id;holoCue.art=holoKey(art);holoCue.elapsed=elapsed;holoCue.total=total;holoCue.playing=playing;holoCue.vocal=vocal;holoCue.time=nowMs();holoCue.tier=tier;holoCue.titleMesh=std::move(titleMesh);holoCue.artistMesh=std::move(artistMesh);
}

inline std::atomic<int> seasonalPreview{0};
struct SeasonClock{int kind=0;bool midnight=false;int hour=12;int64_t checked=0;}; // hour: local clock, Beta10 night auto-theme
inline SeasonClock seasonClock(){
 static thread_local SeasonClock state;
 const auto now=nowMs();
 if(!state.checked||now<state.checked||now-state.checked>=2000){
  state.checked=now;const std::time_t wall=std::time(nullptr);std::tm local{};
  if(localtime_r(&wall,&local)){
   state.kind=lyra_cine_lyrics::seasonalDate(local.tm_year+1900,local.tm_mon+1,local.tm_mday);
   state.midnight=lyra_cine_lyrics::midnightCelebration(local.tm_year+1900,local.tm_mon+1,local.tm_mday,local.tm_hour,local.tm_min);state.hour=local.tm_hour;
  }else{state.kind=0;state.midnight=false;}
 }
 auto result=state;const int preview=seasonalPreview.load();if(preview>0){result.kind=preview;result.midnight=false;}else if(preview<0){result.kind=0;result.midnight=false;result.hour=12;}return result; // preview -1 forces seasonal off (deterministic tests)
}
inline int activeSeason(){return seasonClock().kind;}
inline std::atomic<bool> ambientEnvironment{true},ambientGround{false},ambientPlaying{false},ambientTrails{true},ambientMusicalTrails{false};
inline std::atomic<int> ambientTrailCount{3},ambientTrailRadius{8},ambientTrailLength{100},ambientTrailSize{100},ambientTrailSpeed{100},ambientTrailIntensity{80};
inline std::atomic<int> ambientStyle{7},ambientIntensity{65},ambientGroundStyle{7},ambientGroundOffset{-16};
inline std::atomic<uint64_t> ambientEpoch{0};
inline std::atomic<int> ambientColorSeconds{4},ambientGroundHeight{100},ambientGroundThickness{100},ambientGroundRotation{100},ambientGroundBeat{100};
inline std::atomic<bool> ambientFlightAura{false};
inline std::atomic<bool> ambientAuroraStabilizer{true},ambientAuroraContinuity{true},ambientMotionStabilizer{true},ambientLyricsProtection{true},ambientGroundHideWater{true},ambientGroundHideGlide{true},ambientGroundHideFlight{true},ambientSmoothQuality{true};
inline std::atomic<float> playbackVisualAlpha{1.f};
inline std::mutex ambientPaletteMutex;
inline std::atomic<int> ambientAuroraAltitude{18};
inline std::atomic<int> ambientAuroraMode{0},ambientRealAuroraSeed{0},ambientRealAuroraDistance{384},ambientRealAuroraAltitude{150},ambientRealAuroraHeight{70},ambientRealAuroraDensity{75};
inline std::atomic<int> ambientRealAuroraIntensity{100},ambientRealAuroraThickness{100},ambientRealAuroraLength{100},ambientRealAuroraWidth{100},ambientRealAuroraSpeed{65},ambientRealAuroraWave{100},ambientRealAuroraRays{100},ambientRealAuroraLayers{3},ambientRealAuroraGlow{100},ambientRealAuroraOpacity{75},ambientRealAuroraColor{1},ambientRealAuroraMusic{100},ambientRealAuroraVolume{1},ambientEnvironmentStable{1};
inline std::atomic<int> ambientMeteorMode{0},ambientAstronomyMode{0},ambientAstronomyTime{0},ambientAstronomyLatitude{0},ambientAstronomyLongitude{0},ambientAstronomyLines{1},ambientAstronomyLineThickness{100},ambientAstronomyLineOpacity{62},ambientAstronomyBrightness{100},ambientAstronomyMilkyWay{1},ambientAstronomyNames{0},ambientDeepSpaceMode{0};
inline std::atomic<int> ambientNebulaDepth{150};
inline std::atomic<int> ambientNebulaHeight{18};
inline std::atomic<int> ambientNebulaRadius{44};
inline std::atomic<int> ambientNebulaSize{150};
inline std::atomic<int> ambientMeteorHeight{30};
inline std::atomic<int> ambientMeteorRadius{58};
inline std::atomic<int> ambientMeteorSize{130};
inline std::atomic<int> ambientConstellationHeight{22};
inline std::atomic<int> ambientConstellationRadius{48};
inline std::atomic<int> ambientConstellationSize{140};
inline std::atomic<int> ambientHaloMode{1},ambientHaloLayers{3},ambientHaloWidth{100};
inline std::atomic<int> ambientStreamMode{1},ambientStreamLayers{3},ambientStreamWidth{100};
inline std::atomic<int> ambientHaloHeight{25};
inline std::atomic<int> ambientHaloRadius{48};
inline std::atomic<int> ambientHaloSize{130};
inline std::atomic<int> ambientStreamHeight{16};
inline std::atomic<int> ambientStreamRadius{42};
inline std::atomic<int> ambientStreamSize{140};
inline std::atomic<int> ambientColorMode{0};
inline std::array<std::atomic<int>,7> ambientEffectColor{};
inline std::atomic<int> ambientVibrancy{100};
inline std::atomic<int> ambientSaturation{110};
inline std::atomic<int> ambientBrightness{115};
inline std::atomic<int> ambientAuroraHeight{100};
inline std::atomic<int> ambientAuroraSpeed{65};
inline std::atomic<int> ambientAuroraBrightness{120};
inline std::atomic<int> ambientAuroraLayers{3};
inline std::atomic<bool> ambientAuroraEnabled{true};
inline std::atomic<bool> ambientNebula{false};
inline std::atomic<bool> ambientMeteor{false};
inline std::atomic<bool> ambientConstellation{false};
inline std::atomic<bool> ambientHalo{false};
inline std::atomic<bool> ambientStream{false};
inline std::atomic<bool> ambientSkyAltitude{true};
inline std::atomic<bool> ambientSkyEnvironment{true},ambientAdaptiveGround{false};
inline std::array<std::atomic<int>,5> ambientEffectMix{{100,100,100,100,100}},ambientEffectSpeed{{100,100,100,100,100}},ambientEffectDensity{{100,100,100,100,100}};
inline std::atomic<int> ambientGroundMix{100},ambientGroundLayers{3},ambientGroundGlow{65},ambientGroundFadeDistance{150},ambientGroundPlacement{0};
inline std::atomic<int> ambientParticleSpeed{100};
inline std::atomic<int> ambientLivingWind{55},ambientFireflyIntensity{100},ambientPetalIntensity{100},ambientStardustIntensity{100},ambientSpiritIntensity{100};
inline std::atomic<bool> ambientLivingAdaptive{true},ambientSpiritLights{false};
inline std::atomic<float> ambientLivingBeatGain{1.f}; // Beta3 runtime multiplier, never persisted
inline std::atomic<int> ambientParticleLifetime{125};
inline std::atomic<int> ambientCelestialIntensity{80};
inline lyra_ambient::Palette ambientTargetPalette=lyra_sky::fallback;
inline void publishAmbientPalette(const lyra_ambient::Palette& p){std::lock_guard lock(ambientPaletteMutex);ambientTargetPalette=p;}
// -1 unknown, 0 instrumental/gap estimate, 1 active timed vocal.
inline std::atomic<int> ambientVocal{-1},ambientSongPosition{-1},ambientSongDuration{0};
inline std::atomic<uint64_t> ambientTrackKey{0};

// 1.9.9 Beta1 Special Environment: mutex-guarded controller + settings,
// fed by LeviMusic (song/master/preview/settings) and advanced only on
// the render thread (fades/phase). Stored user environment settings are
// never touched: suppression is render-pass only, so restore is exact.
struct SpecialState{
 lyra_special::Controller controller;
 lyra_special::Settings settings;
 std::string title,artist;
 bool playing=false;
 bool stopped=false;
 float progress=0.f;
 int matched=-1;
};
inline std::mutex specialMutex;
inline SpecialState specialState;
inline std::atomic<bool> specialRenderWanted{false}; // shown, leaving or preview
inline std::atomic<bool> specialPreviewWanted{false};
inline std::atomic<int> specialDiagIndex{-1},specialDiagQuads{0},specialDiagPhase{0};
inline std::atomic<bool> specialDiagHeld{false};
// 1.9.9 Beta2 global special settings (contract defaults; router feeds
// these via specialSetGlobalSetting, reset/defaults live in
// DefaultSettings.hpp + SettingsReset.hpp ordinary profile).
inline std::atomic<int> specialAnchorMode{0},specialFollowDistance{18},
    specialFestivity{100},specialGlowLuxury{100},specialIntro{1},
    specialChorusMoment{1},specialFloorReflection{1},specialCoverColor{1},
    specialAnimSpeed{100};
// 1.9.9 Beta3 "Domain" globals (same contract/defaults as Beta2 set).
inline std::atomic<int> specialDomain{1},specialDomainRadius{100},
    specialHeroDistance{100},specialPerimeterWave{1},specialFootsteps{1};
// Beta6 user-set markers: 0 = untouched (per-quality default applies
// at render), 1 = explicit user value always wins. Seeded/migrated in
// DefaultSettings (stored !=100 inferred user-set; a pre-Beta6
// explicit 100 is indistinguishable from the old seed and becomes
// untouched -- the documented caveat).
inline std::atomic<int> specialDomainRadiusUserSet{0},
    specialHeroDistanceUserSet{0};
inline lyra_special::GlobalSettings specialGlobalSettings(){
 lyra_special::GlobalSettings g;
 g.anchorMode=specialAnchorMode.load();g.followDistance=specialFollowDistance.load();
 g.festivity=specialFestivity.load();g.glowLuxury=specialGlowLuxury.load();
 g.intro=specialIntro.load();g.chorusMoment=specialChorusMoment.load();
 g.floorReflection=specialFloorReflection.load();g.coverColor=specialCoverColor.load();
 g.animSpeed=specialAnimSpeed.load();
 g.domain=specialDomain.load();g.domainRadius=specialDomainRadius.load();
 g.heroDistance=specialHeroDistance.load();
 g.domainRadiusUserSet=specialDomainRadiusUserSet.load();
 g.heroDistanceUserSet=specialHeroDistanceUserSet.load();
 g.perimeterWave=specialPerimeterWave.load();g.footsteps=specialFootsteps.load();
 return lyra_special::clampGlobal(g);
}
// Returns canonical stored value, or empty string for an unknown key.
inline std::string specialSetGlobalSetting(std::string_view key,std::string_view value){
 int n=0;if(value=="true")n=1;else if(value=="false")n=0;else try{size_t used=0;n=std::stoi(std::string(value),&used);
  if(used!=value.size())return {};}catch(...){return {};}
 std::atomic<int>* slot=nullptr;
 if(key=="specialAnchorMode")slot=&specialAnchorMode;
 else if(key=="specialFollowDistance")slot=&specialFollowDistance;
 else if(key=="specialFestivity")slot=&specialFestivity;
 else if(key=="specialGlowLuxury")slot=&specialGlowLuxury;
 else if(key=="specialIntro")slot=&specialIntro;
 else if(key=="specialChorusMoment")slot=&specialChorusMoment;
 else if(key=="specialFloorReflection")slot=&specialFloorReflection;
 else if(key=="specialCoverColor")slot=&specialCoverColor;
 else if(key=="specialAnimSpeed")slot=&specialAnimSpeed;
 else if(key=="specialDomain")slot=&specialDomain;
 else if(key=="specialDomainRadius")slot=&specialDomainRadius;
 else if(key=="specialHeroDistance")slot=&specialHeroDistance;
 else if(key=="specialDomainRadiusUserSet")slot=&specialDomainRadiusUserSet;
 else if(key=="specialHeroDistanceUserSet")slot=&specialHeroDistanceUserSet;
 else if(key=="specialPerimeterWave")slot=&specialPerimeterWave;
 else if(key=="specialFootsteps")slot=&specialFootsteps;
 else return {};
 *slot=n;
 // Beta6: writing a value is an explicit user choice; writing a
 // marker (reset/migration/backup) sets untouched state directly.
 if(key=="specialDomainRadius")specialDomainRadiusUserSet=1;
 else if(key=="specialHeroDistance")specialHeroDistanceUserSet=1;
 const auto g=specialGlobalSettings(); // clamp + write back canonical
 specialAnchorMode=g.anchorMode;specialFollowDistance=g.followDistance;
 specialFestivity=g.festivity;specialGlowLuxury=g.glowLuxury;
 specialIntro=g.intro;specialChorusMoment=g.chorusMoment;
 specialFloorReflection=g.floorReflection;specialCoverColor=g.coverColor;
 specialAnimSpeed=g.animSpeed;
 specialDomain=g.domain;specialDomainRadius=g.domainRadius;
 specialHeroDistance=g.heroDistance;
 specialDomainRadiusUserSet=g.domainRadiusUserSet;
 specialHeroDistanceUserSet=g.heroDistanceUserSet;
 specialPerimeterWave=g.perimeterWave;specialFootsteps=g.footsteps;
 return std::to_string(slot->load());
}
inline bool specialIsGlobalKey(std::string_view key){
 return key=="specialAnchorMode"||key=="specialFollowDistance"||
  key=="specialFestivity"||key=="specialGlowLuxury"||key=="specialIntro"||
  key=="specialChorusMoment"||key=="specialFloorReflection"||
  key=="specialCoverColor"||key=="specialAnimSpeed"||
  key=="specialDomain"||key=="specialDomainRadius"||
  key=="specialHeroDistance"||key=="specialDomainRadiusUserSet"||
  key=="specialHeroDistanceUserSet"||key=="specialPerimeterWave"||
  key=="specialFootsteps";
}
// Beta2 diagnostics: resolved material, alphas, anchor, chorus.
inline std::atomic<int> specialDiagMaterial{-1}; // index into candidate names
inline std::atomic<int> specialDiagSceneAlpha{0},specialDiagLyricAlpha{0};
inline std::atomic<int> specialDiagAnchorDist{0},specialDiagChorus{0};
inline std::atomic<float> specialDiagAnchorX{0.f},specialDiagAnchorY{0.f},specialDiagAnchorZ{0.f};
// Beta3 domain diagnostics: centre/radius + hero/domain/particle quads.
inline std::atomic<float> specialDiagDomainX{0.f},specialDiagDomainY{0.f},
    specialDiagDomainZ{0.f},specialDiagDomainRadius{0.f};
inline std::atomic<int> specialDiagHeroQuads{0},specialDiagDomainQuads{0},
    specialDiagParticleQuads{0};
// Beta5 "Pijakan" diagnostics: calibrated eye offset + footing quads.
inline std::atomic<float> specialDiagEyeOffset{1.62f};
inline std::atomic<bool> specialDiagEyeCalibrated{false};
inline std::atomic<int> specialDiagInnerFloorQuads{0},
    specialDiagSteppingStoneQuads{0};
// Beta6 diagnostics: scene tier, effective percents, composition.
inline std::atomic<int> specialDiagQualityTier{0},
    specialDiagEffDomainPct{100},specialDiagEffHeroPct{100},
    specialDiagCompClusters{0};
inline std::atomic<float> specialDiagCompSpread{0.f},
    specialDiagCompBackShare{0.f},specialDiagCompFocus{0.f};
// Beta7 Incursion diagnostics: Ultra lock (tier3/budget3600 forced
// by caller+scene regardless of quality), effective domain radius
// and hero distance in metres, and the caller quad budget granted.
inline std::atomic<bool> specialDiagIncursionUltraLocked{false};
inline std::atomic<float> specialDiagEffRadiusM{0.f},
    specialDiagEffHeroM{0.f};
inline std::atomic<int> specialDiagBudget{0};
// Beta9 Incursion sky-event diagnostics.
inline std::atomic<bool> specialDiagSkyEvent{false};
inline std::atomic<float> specialDiagPlanetRadius{0.f},
    specialDiagPlanetSeparation{0.f},specialDiagImpact{0.f};
inline std::atomic<float> specialDiagAngular{0.f},
    specialDiagApproach{0.f},specialDiagEnding{0.f},
    specialDiagFlash{0.f};
inline std::atomic<int> specialDiagPlanetQuads{0},specialDiagSkyQuads{0},
    specialDiagImpactQuads{0},specialDiagSurroundingsQuads{0};
inline const char* specialMaterialName(int i){
 static constexpr const char* names[]={"name_tag_depth_tested",
  "name_tag_depth_tested_with_backface","selection_box"};
 return i>=0&&i<3?names[i]:"unresolved";
}
inline void specialPublishWantedLocked(){
 const auto& c=specialState.controller;
 specialRenderWanted=c.forceOffOthers||c.leaving>=0||c.preview>=0;
 specialPreviewWanted=c.preview>=0;
}
inline void specialSetMaster(bool on){
 std::lock_guard lock(specialMutex);
 specialState.controller.setMaster(on);specialPublishWantedLocked();
}
inline void specialSetPreview(int index){
 std::lock_guard lock(specialMutex);
 specialState.controller.setPreview(index);specialPublishWantedLocked();
}
inline void specialSetPreviewVerse(bool v){
 std::lock_guard lock(specialMutex);
 specialState.controller.setPreviewVerse(v);specialPublishWantedLocked();
}
// Beta11 preview scrub (WebUI namedCommand specialPreviewProgress):
// scrubbing starts the preview at the scrubbed representative
// progress; Verse/Chorus toggle reaches the same state via
// specialSetPreviewVerse (25/75).
inline void specialSetPreviewProgress(int index,float progress01){
 std::lock_guard lock(specialMutex);
 specialState.controller.setPreviewProgress(index,progress01);
 specialPublishWantedLocked();
}
inline int specialSetSetting(int env,int field,int value){
 std::lock_guard lock(specialMutex);
 if(env<0||env>=lyra_special::kCount||field<0||field>=lyra_special::kSettingFields)return value;
 lyra_special::setField(specialState.settings[env],field,value);
 return lyra_special::getField(specialState.settings[env],field);
}
inline int specialGetSetting(int env,int field){
 std::lock_guard lock(specialMutex);
 if(env<0||env>=lyra_special::kCount||field<0||field>=lyra_special::kSettingFields)return 0;
 return lyra_special::getField(specialState.settings[env],field);
}
inline lyra_special::Settings specialSettingsSnapshot(){
 std::lock_guard lock(specialMutex);return specialState.settings;
}
inline void specialApplySettings(const lyra_special::Settings& settings){
 std::lock_guard lock(specialMutex);specialState.settings=settings;
}
// Feed from LeviMusic paint(): title/artist/playing/elapsed/total.
// Recognition runs only when title/artist/playing changes. A paused
// catalog song keeps its environment (held); stop (not playing and
// position reset) or a non-catalog track restores the previous one.
inline void specialOnSong(const std::string& title,const std::string& artist,
                          bool playing,int elapsedMs,int totalMs){
 std::lock_guard lock(specialMutex);
 auto& st=specialState;
 st.progress=totalMs>0?std::clamp(float(elapsedMs)/float(totalMs),0.f,1.f):0.f;
 // Ended (position at duration) counts as stopped, not held-paused.
 // Stopped is part of the change check: pause (held) then stop/seek
 // to start with the same metadata must still restore.
 const bool stopped=!playing&&(title.empty()||elapsedMs<=0||
     (totalMs>0&&elapsedMs>=totalMs-500));
 if(st.title==title&&st.artist==artist&&st.playing==playing&&
    st.stopped==stopped)return;
 st.title=title;st.artist=artist;st.playing=playing;st.stopped=stopped;
 st.matched=stopped?-1:lyra_special::matchSpecial(title,artist);
 if(stopped)st.controller.onPlaybackStopped();
 else st.controller.onSong(st.matched,playing);
 specialPublishWantedLocked();
}
struct SpecialSnapshot{
 // active = shown target (song or preview); leaving = fade-out
 // scene still rendering. Diagnostics below are only populated
 // while active||leaving (Beta10 stale-banner fix).
 bool active=false,held=false,preview=false,master=true,playing=false;
 bool leaving=false,previewVerse=false;
 int previewPct=50; // Beta11 scrub representative progress %
 int index=-1,matched=-1,phase=0,quads=0;
 int sceneAlphaPct=0,lyricAlphaPct=0,anchorDist=0,chorusPct=0;
 float domainX=0.f,domainY=0.f,domainZ=0.f,domainRadius=0.f;
 float eyeOffset=1.62f;bool eyeCalibrated=false;
 int heroQuads=0,domainQuads=0,particleQuads=0;
 int innerFloorQuads=0,steppingStoneQuads=0;
 int qualityTier=0,effDomainPct=100,effHeroPct=100,compClusters=0;
 float compSpread=0.f,compBackShare=0.f,compFocus=0.f;
 bool incursionUltraLocked=false;
 float effRadiusM=0.f,effHeroM=0.f;int budget=0;
 bool skyEvent=false;float planetRadius=0.f,planetSeparation=0.f,impact=0.f;
 float angularDiameter=0.f,approach=0.f,ending=0.f,flash=0.f;
 int planetQuads=0,skyQuads=0,impactQuads=0,surroundingsQuads=0;
 std::string envName,song,artist,material;
};
inline SpecialSnapshot specialSnapshot(){
 SpecialSnapshot out;
 {std::lock_guard lock(specialMutex);
  const auto& c=specialState.controller;
  out.master=c.masterEnabled;out.preview=c.preview>=0;out.previewVerse=c.previewVerse;
  out.previewPct=int(c.previewProgress*100.f+.5f);
  out.index=c.target();out.matched=specialState.matched;
  out.playing=specialState.playing;
  out.active=out.index>=0;
  out.leaving=c.leaving>=0;
  out.held=out.active&&!out.preview&&!specialState.playing;
  out.song=specialState.title;out.artist=specialState.artist;
  if(out.active)out.envName=std::string(lyra_special::kCatalog[size_t(out.index)].environment);
 }
 // Beta10: no shown/preview/leaving scene -> diagnostics reset to
 // defaults instead of leaking the last scene's values (the
 // Incursion skyEvent/flash banner survived until the next special
 // scene because the idle render branch reset only a subset of the
 // diag atomics, and may not run at all once rendering stops).
 if(!out.active&&!out.leaving)return out;
 out.phase=specialDiagPhase.load();out.quads=specialDiagQuads.load();
 out.sceneAlphaPct=specialDiagSceneAlpha.load();
 out.lyricAlphaPct=specialDiagLyricAlpha.load();
 out.anchorDist=specialDiagAnchorDist.load();
 out.chorusPct=specialDiagChorus.load();
 out.material=specialMaterialName(specialDiagMaterial.load());
 out.domainX=specialDiagDomainX.load();out.domainY=specialDiagDomainY.load();
 out.domainZ=specialDiagDomainZ.load();
 out.domainRadius=specialDiagDomainRadius.load();
 out.heroQuads=specialDiagHeroQuads.load();
 out.domainQuads=specialDiagDomainQuads.load();
 out.particleQuads=specialDiagParticleQuads.load();
 out.eyeOffset=specialDiagEyeOffset.load();
 out.eyeCalibrated=specialDiagEyeCalibrated.load();
 out.innerFloorQuads=specialDiagInnerFloorQuads.load();
 out.steppingStoneQuads=specialDiagSteppingStoneQuads.load();
 out.qualityTier=specialDiagQualityTier.load();
 out.effDomainPct=specialDiagEffDomainPct.load();
 out.effHeroPct=specialDiagEffHeroPct.load();
 out.compClusters=specialDiagCompClusters.load();
 out.compSpread=specialDiagCompSpread.load();
 out.compBackShare=specialDiagCompBackShare.load();
 out.compFocus=specialDiagCompFocus.load();
 out.incursionUltraLocked=specialDiagIncursionUltraLocked.load();
 out.effRadiusM=specialDiagEffRadiusM.load();
 out.effHeroM=specialDiagEffHeroM.load();
 out.budget=specialDiagBudget.load();
 out.skyEvent=specialDiagSkyEvent.load();
 out.planetRadius=specialDiagPlanetRadius.load();
 out.planetSeparation=specialDiagPlanetSeparation.load();
 out.impact=specialDiagImpact.load();
 out.angularDiameter=specialDiagAngular.load();
 out.approach=specialDiagApproach.load();
 out.ending=specialDiagEnding.load();
 out.flash=specialDiagFlash.load();
 out.planetQuads=specialDiagPlanetQuads.load();
 out.skyQuads=specialDiagSkyQuads.load();
 out.impactQuads=specialDiagImpactQuads.load();
 out.surroundingsQuads=specialDiagSurroundingsQuads.load();
 return out;
}
inline std::vector<lyra_special::ToastEvent> specialTakeToasts(){
 std::lock_guard lock(specialMutex);
 return specialState.controller.takeToasts();
}
inline bool specialActiveForContext(){
 std::lock_guard lock(specialMutex);
 const auto& c=specialState.controller;
 return c.masterEnabled&&c.active>=0;
}
inline std::atomic<int> ambientDensity{100},ambientRadius{100},ambientAuroraRadius{100},ambientSpread{100},ambientSize{100},ambientGroundRadius{24};
inline std::atomic<int> ambientMusicMode{2},ambientMusicStrength{60},ambientMusicSensitivity{50},ambientMusicSmoothing{75};
inline std::atomic<bool> ambientAtmosphereDirector{true},ambientBeatWaves{true};
inline std::atomic<int> ambientAtmosphereStrength{70};
inline std::array<std::atomic<int>,7> ambientMusicEffect{{100,100,100,100,100,100,100}};
inline std::atomic<int> candidate26703Matches{-1};
inline std::atomic<float> audioEnergy{0.f};
inline std::atomic<bool> ambientStars{true},ambientPetals{true},ambientFireflies{true},ambientAurora{true},ambientDust{true},ambientReactivity{false},ambientGlow{true};
struct CosmeticState{
 std::atomic<bool> enabled{false},equipped{false},reactive{true},particles{false};
 std::atomic<int> scale{100},opacity{100},glow{55},motion{45},offset{0};
};
inline std::array<CosmeticState,4> cosmetics{};
// A temporary selection is rendered only while Cosmetic Studio is open. It is
// never persisted and does not equip the item in the world.
inline std::atomic<int> cosmeticPreview{-1};
inline int cosmeticIndex(std::string_view id){for(size_t i=0;i<lyra_cosmetic::catalog.size();++i)if(lyra_cosmetic::catalog[i].id==id)return int(i);return -1;}
inline bool cosmeticActive(){if(cosmeticPreview.load()>=0)return true;for(auto& c:cosmetics)if(c.enabled.load()&&c.equipped.load()&&c.opacity.load()>0)return true;return false;}
inline bool setCosmetic(std::string_view key,std::string_view value){
 std::string_view id,field;if(!lyra_cosmetic::splitKey(key,id,field)||!lyra_cosmetic::validValue(field,value))return false;
 const int i=cosmeticIndex(id);if(i<0)return false;auto& c=cosmetics[size_t(i)];
 const bool flag=value=="true"||value=="1";int n=0;if(field!="enabled"&&field!="equipped"&&field!="reactive"&&field!="particles")try{n=std::stoi(std::string(value));}catch(...){return false;}
 if(field=="enabled")c.enabled=flag;else if(field=="equipped")c.equipped=flag;else if(field=="reactive")c.reactive=flag;else if(field=="particles")c.particles=flag;
 else if(field=="scale")c.scale=n;else if(field=="opacity")c.opacity=n;else if(field=="glow")c.glow=n;else if(field=="motion")c.motion=n;else if(field=="offset")c.offset=n;else return false;
 return true;
}
inline bool setCosmeticPreview(std::string_view id){
    if(id.empty()){cosmeticPreview=-1;return true;}
    const int item=cosmeticIndex(id);if(item<0)return false;
    cosmeticPreview=item;return true;
}
inline lyra_sky::Composition ambientComposition(){
 return {ambientStyle.load(),ambientIntensity.load(),ambientDensity.load(),int(ambientGround.load()),ambientGroundMix.load(),ambientAuroraBrightness.load(),
 int(ambientNebula.load()),int(ambientMeteor.load()),int(ambientConstellation.load()),int(ambientHalo.load()),int(ambientStream.load()),
 ambientEffectMix[0].load(),ambientEffectMix[1].load(),ambientEffectMix[2].load(),ambientEffectMix[3].load(),ambientEffectMix[4].load()};
}
inline void applyAmbientComposition(const lyra_sky::Composition& c){
 ambientStyle=c[0];ambientIntensity=c[1];ambientDensity=c[2];ambientGround=c[3]!=0;ambientGroundMix=c[4];ambientAuroraBrightness=c[5];
 ambientNebula=c[6]!=0;ambientMeteor=c[7]!=0;ambientConstellation=c[8]!=0;ambientHalo=c[9]!=0;ambientStream=c[10]!=0;
 for(size_t i=0;i<5;++i)ambientEffectMix[i]=c[11+i];
}
inline std::atomic<int64_t> lastDraw{0};
inline std::atomic<int> renderStage{0}; // 0 no callback, 1 no player, 2 no LRC, 3 no material, 4 drawing
inline std::atomic<int> matchingBindings{0}; // largest complete prefix of audited signatures
inline std::atomic<uint64_t> generation{0};
inline std::atomic<int> lyricDistanceTenths{22},lyricScatterFov{60};
inline std::atomic<int> lyricHeightTenths{0};
inline std::atomic<int> lyricVerticalRangeTenths{2},lyricFontPercent{115};
// Global scale multiplies the existing camera-specific typography settings.
inline std::atomic<int> lyricGlobalScale{100}; // retained for legacy presets and Cinematic AFK
inline std::atomic<int> lyricScaleMode{0},lyricScaleAll{135},lyricScaleFirst{135},lyricScaleBack{150},lyricScaleFront{150};
// Beta15 distance from player (tenths): Universal or Per Camera.
// lyricDistanceTenths/otherDistanceTenths stay as legacy mirrors.
inline std::atomic<int> lyricDistanceMode{0},lyricDistanceAll{28},lyricDistanceFirst{28},lyricDistanceBack{28},lyricDistanceFront{28};
inline std::atomic<int> lyricCurrentView{0}; // 0 first, 1 back, 2 front
inline int distanceTenthsFor(int view){
    return lm_lyrics_distance::selected(lyricDistanceMode.load(),lyricDistanceAll.load(),
        lyricDistanceFirst.load(),lyricDistanceBack.load(),lyricDistanceFront.load(),view);
}
inline int distanceTenthsThird(){return distanceTenthsFor(lyricCurrentView.load()==2?2:1);}
// Do not switch rendering contracts before the persisted settings have been restored.
inline std::atomic<bool> lyricScaleReady{false};
inline std::atomic<int> otherDistanceTenths{18},otherHeightTenths{0};
inline std::atomic<int> otherVerticalRangeTenths{4},otherFontPercent{140};
inline std::atomic<int> otherArcSpread{360};
inline std::atomic<int> firstPlacement{0},otherPlacement{2};
inline std::atomic<int> lyricV2Radius{15};
inline std::atomic<bool> lyricV3Enabled{true};
inline std::atomic<int> lyricV3Mode{0};
inline std::atomic<int> lyricV3Sensitivity{70};
inline std::atomic<int> lyricV3Lag{3};
inline std::atomic<bool> lyricV3Prediction{true};
inline std::atomic<int> lyricV3Lead{45};
inline std::atomic<bool> lyricV3Readability{true};
inline std::atomic<bool> lyricV3Budget{true};
inline std::atomic<int> lyricV3Compact{70};
inline std::atomic<int> lyricV4Style{0};
inline std::atomic<bool> lyricV4Forward{true};
inline std::atomic<int> lyricV4TravelTime{4};
inline std::atomic<int> lyricV4Distance{24};
inline std::atomic<int> lyricV4Near{30};
inline std::atomic<int> lyricV4Spread{180};
inline std::atomic<int> lyricV4Stability{75};
inline std::atomic<bool> lyricV5Cone{true};
inline std::atomic<int> lyricSpatialVariation{60},lyricSpatialWordScale{35},lyricSpatialRotation{15},lyricSpatialDepth{40},lyricSpatialSpread{70};
inline std::atomic<bool> lyricSmartLifetime{true};
inline std::atomic<bool> lyricUniversalStabilizer{true};
inline std::atomic<bool> lyricAdaptiveDamping{true};
inline std::atomic<bool> lyricVocalExpression{true};
inline std::atomic<int> lyricExpressionStrength{60};
inline std::atomic<int> lyricReactiveGlow{50};
inline std::atomic<int> lyricReactiveStardust{35};
inline std::atomic<int> lyricReactiveTrail{30};
inline std::atomic<bool> lyricAdaptiveQuality{true},globalAdaptivePerformance{true};
inline std::atomic<int> runtimePressure{0},renderPressure{0};
inline std::atomic<int64_t> renderPressureStamp{0};
inline int effectivePressure(){if(!globalAdaptivePerformance.load())return 0;const auto stamp=renderPressureStamp.load();const auto now=nowMs();return std::max(runtimePressure.load(),stamp&&now>=stamp&&now-stamp<1000?renderPressure.load():0);}
inline std::atomic<int> lyricQualityProfile{0},lyricFrequencyWave{55};
// Beta12: published by LeviMusic from the globalVisualQuality setting;
// Ultra upgrades gate on this (==4), never on the lyric sub-presets, so
// Custom mode with maxed sub-settings does not silently become Ultra.
inline std::atomic<int> globalVisualQuality{3};
inline bool ultraVisuals(){return lyra_ultra::enabled(globalVisualQuality.load());}
inline std::atomic<int> lyricThirdStabilization{85},lyricScreenFraming{80};
inline std::atomic<int> lyricFlightAnimStrength{85},lyricFlightFxStrength{80},lyricContinuityMs{350},lyricDirectorMode{0};
inline std::atomic<int> lyricFlightStabilizer{80},lyricFlightPreset{0};
inline std::atomic<int> lyricFlightVerticalDamping{70},lyricFlightTurnDamping{65},lyricFlightDepthDamping{70},lyricElytraBoost{70};
inline std::atomic<bool> lyricV5Vertical{true};
inline std::atomic<int> lyricV5Glide{0};
inline std::atomic<bool> lyricV5Dynamic{true};
inline std::atomic<int> lyricV5Time{8};
inline std::atomic<int> lyricV5Max{64};
inline std::atomic<int> lyricV5Angle{22};
inline std::atomic<int> lyricV5Depth{60},lyricV5VerticalSpread{100},lyricV5Spacing{50},lyricV5Cinematic{100};
inline std::atomic<int> lyricV5Height{0};
inline std::atomic<bool> lyricV5Guardian{true};
inline std::atomic<bool> lyricV5Scale{true};
inline std::atomic<bool> lyricV5Debug{false};
inline std::atomic<int> lyricV2Words{1};
inline std::atomic<int> lyricV2Chars{3};
inline std::atomic<bool> lyricV2Phrase{false};
inline std::atomic<bool> lyricV2Next{false};
inline std::atomic<int> lyricV2PreviewOpacity{28};
inline std::atomic<int> lyricV2PreviewDistance{22};
inline std::atomic<int> lyricV2PreviousOpacity{100};
inline std::atomic<int> lyricV2Lifetime{0};
inline std::atomic<bool> lyricV2Persistent{false};
inline std::atomic<bool> lyricV2Motion{false};
inline std::atomic<int> lyricV2Entrance{1};
inline std::atomic<int> lyricV2Idle{1};
inline std::atomic<int> lyricV2Exit{1};
inline std::atomic<int> lyricV2EntranceMs{440};
inline std::atomic<int> lyricV2IdleMs{1800};
inline std::atomic<int> lyricV2ExitMs{620};
inline std::atomic<int> lyricV2EntranceStrength{70};
inline std::atomic<int> lyricV2IdleStrength{50};
inline std::atomic<int> lyricV2ExitStrength{60};
inline std::atomic<int> lyricV2HoldMs{0};
inline std::atomic<int> lyricV2WordSize{0};
inline std::atomic<int> lyricV2Rotation{0};
inline std::atomic<int> lyricV2Shake{0};
inline std::atomic<int> lyricV2Pulse{0};
inline std::atomic<bool> lyricV2Echo{false};
inline std::atomic<bool> lyricV2Glitch{false};
inline std::atomic<bool> lyricV2Glow{false};
inline std::atomic<bool> lyricV2Director{false};
inline std::atomic<int> lyricV2Preset{0};
inline std::atomic<bool> lyricTrailFollow{true},experimentalBeats{false};
inline std::atomic<int> lyricAnimationStyle{0},lyricAnimationSpeed{100},lyricMotionStrength{60};
inline std::atomic<bool> lyricIdleMotion{true},lyricExitAnimation{true},lyricSmoothTransition{true};
inline std::atomic<bool> lyricIntro{false},lyricIntroArtist{true},lyricEnding{false};
inline std::atomic<int> lyricIntroStyle{0},lyricIntroSeconds{3},lyricIntroPlacement{0},lyricInstrumentStyle{0},lyricEndingStyle{0},lyricTransitionMs{620};
inline std::atomic<int64_t> lyricPreviewUntil{0};
inline std::atomic<int> lyricLayoutMode{0},lyricTrackingMode{0},lyricSpacing{25},lyricTrackingSmoothness{75},lyricIntensityPreset{5};
inline std::atomic<bool> lyricAntiOverlap{true},lyricSmartDepth{true},lyricHoppingNote{true};
inline std::atomic<int> lyricSkyDarkness{0};
inline std::atomic<int> lyricFocusMode{0},lyricFocusStrength{65};
inline std::atomic<bool> lyricEnvironment{false},lyricAroundPlayer{true};
inline std::atomic<int> lyricFxColorMode{0},lyricFxDirection{0},lyricFxSpeed{100},lyricFxColorA{1},lyricFxColorB{3};
inline std::atomic<int> lyricFxIntensity{60},lyricFxQuality{1};
inline std::atomic<int> lyricTypography{0},lyricOutlineStrength{70};
inline std::atomic<bool> lyricFxGlow{false},lyricFxSplit{false},lyricFxParticles{false},lyricFxTrail{false},lyricFxSmoothColor{true};
inline std::array<std::atomic<uint32_t>,3> lyricCoverColors{0xff435372U,0xff39425aU,0xffa7bbefU};
inline std::atomic<int> lyricPalette{0}; // 0 auto-per-song, 1..9 named palettes
inline std::atomic<uint64_t> paletteSeed{1};
inline void setPaletteSeed(std::string_view value){
    uint64_t hash=1469598103934665603ULL;
    for(unsigned char ch:value){hash^=ch;hash*=1099511628211ULL;}
    paletteSeed=hash?hash:1;
}
inline std::atomic<float> beatStrength{0.f},audioBass{0.f},audioMid{0.f},audioTreble{0.f},audioOnset{0.f},audioBpm{0.f},audioConfidence{0.f};
inline std::atomic<bool> audioSpectrumReady{false};
inline std::mutex audioVisualMutex;
inline lm_lyrics_visualizer::Signal audioVisualSignal;
inline void publishVisualSignal(const lm_lyrics_visualizer::Signal& signal){std::lock_guard lock(audioVisualMutex);audioVisualSignal=signal;}
inline std::atomic<int> audioProfile{1},audioBassSensitivity{75},audioMidSensitivity{50},audioTrebleSensitivity{65},audioBeatStrength{70};
inline std::atomic<bool> audioPulse{true},audioGlow{true},audioBounce{true},audioSplit{false},audioParticles{true},audioTrail{false},audioWave{true};
inline std::atomic<int64_t> beatUpdated{0};
inline std::atomic<uint64_t> beatPulseSerial{0};
inline std::atomic<int64_t> beatPulseTime{0};
inline std::atomic<int> beatState{0}; // 0 off, 1 needs permission, 2 waiting for audio, 3 receiving audio
inline void invalidateSpectrum(){
    lyra_music_signal::shared.clear();
    audioSpectrumReady=false;beatState=2;beatUpdated=0;beatPulseTime=0;beatPulseSerial=0;
    beatStrength=0.f;audioBass=0.f;audioMid=0.f;audioTreble=0.f;audioOnset=0.f;
    audioBpm=0.f;audioConfidence=0.f;audioEnergy=0.f;
    std::lock_guard lock(audioVisualMutex);audioVisualSignal={};
}
inline void publishSpectrum(float bass,float mid,float treble,float onset,float bpm,float confidence,uint64_t count,float energy=-1.f,int sampleAgeMs=0,float futureEnergy=-1.f,int measuredBeatAge=-1){
    const auto now=nowMs();
    const auto stamp=uint64_t(now);
    if(sampleAgeMs<0||sampleAgeMs>350||stamp<uint64_t(sampleAgeMs)){invalidateSpectrum();return;}
    const auto sample=lyra_music_signal::shared.publish(bass,mid,treble,onset,lyra_music::unit(energy<0.f?(.5f*bass+.3f*mid+.2f*treble):energy),bpm,confidence,count,stamp-uint64_t(sampleAgeMs),futureEnergy,measuredBeatAge);
    if(!sample.valid)return;
    audioEnergy=sample.energy;audioBass=sample.bass;audioMid=sample.mid;audioTreble=sample.treble;
    audioOnset=sample.onset;audioBpm=sample.bpm;audioConfidence=sample.confidence;
    const bool wasReady=audioSpectrumReady.exchange(true);beatStrength=std::max({sample.bass,sample.mid,sample.treble,sample.onset});
    const auto previous=beatPulseSerial.exchange(count);
    if(wasReady&&count>previous&&sample.beatAt&&stamp>=sample.beatAt&&stamp-sample.beatAt<=240)beatPulseTime=int64_t(sample.beatAt);
    else if(!wasReady||count<previous||count>previous)beatPulseTime=0;
    beatUpdated=int64_t(sample.stamp);beatState=3;
}

inline void publishAudioEnvelope(float level){
    const bool fromPcm=audioSpectrumReady.exchange(false);
    lyra_music_signal::shared.clear();
    static float average=.05f,previous=0.f;static int64_t lastPulse=0,lastEnvelope=0;
    const auto now=nowMs();level=lyra_music::unit(level);
    if(fromPcm||!lastEnvelope||now-lastEnvelope>350||now<lastEnvelope||beatUpdated.load()==0){average=std::max(.05f,level);previous=level;lastPulse=now;beatPulseTime=0;}
    lastEnvelope=now;
    average=.94f*average+.06f*level;
    beatStrength=std::clamp(level/std::max(.15f,average*1.8f),0.f,1.f);
    if(level>.07f&&level>average*1.25f&&level>previous+.018f&&now-lastPulse>220){
        beatPulseSerial.fetch_add(1);beatPulseTime=now;lastPulse=now;
    }
    previous=level;beatUpdated=now;beatState=3;
}
inline std::atomic<int> cueStartMs{0},cueEndMs{0},cuePositionMs{0};
inline std::atomic<int64_t> cueSampleAt{0};
inline std::atomic<bool> cuePlaying{false};
inline std::mutex lifecycle,lyricsMutex,poseMutex;
inline std::thread installer;
inline const Profile* profile=nullptr;
struct Pose{float pitch=0,yaw=0;uintptr_t player=0,world=0;int64_t time=0;Vec3 position{};
    bool nativeFlight=false,gliding=false,onGround=false,waterKnown=false,inWater=false;
};
// Exact 1.26.66.1 only; independently checked BL targets from the
// Do-A-Barrel-Roll reference and the supplied ELF. No camera/input writes.
using FlightFlagFn=bool(*)(const void*);
inline FlightFlagFn nativeIsGliding=nullptr,nativeOnGround=nullptr;
inline bool nativeCameraVerified=false;
inline size_t nativeCameraForwardOffset=0x1178,nativeCameraUpOffset=0x1184;
inline std::atomic<int64_t> motionDiagnosticStamp{0};
inline std::atomic<int> motionDiagnosticView{-1},motionDiagnosticCamera{0},motionDiagnosticGlide{-1};
inline std::atomic<float> motionDiagnosticSpeed{0.f},motionDiagnosticFrame{0.f};
// Beta13 lyric diagnostics: reserved quads + karaoke word-cache hits.
inline std::atomic<unsigned> lyricDiagnosticQuads{0},lyricDiagnosticCacheHits{0},lyricDiagnosticContourQuads{0},lyricDiagnosticScanSkips{0};
inline thread_local unsigned lyricFrameCacheHits=0; // per-frame, stored once
inline thread_local unsigned lyricFrameScanSkips=0; // Beta15 reserve fast-path hits
inline std::string motionDiagnostics(){
    const auto stamp=motionDiagnosticStamp.load();
    if(!enabled.load())return "3D diagnostics: disabled";
    if(!stamp||nowMs()-stamp>2000)return "3D diagnostics: waiting for world frame";
    const auto camera=motionDiagnosticCamera.load(),glide=motionDiagnosticGlide.load(),view=motionDiagnosticView.load();
    return std::string("Camera: ")+(camera==2?"Native":camera==1?"Fallback (rejected)":"Fallback (unavailable)")+
        " | View: "+(view==0?"First":view==1?"Back":view==2?"Front":"Unknown")+
        " | Elytra: "+(glide==1?"Gliding":glide==0?"Normal":"Estimated")+
        " | "+std::to_string(int(motionDiagnosticSpeed.load()+.5f))+" b/s | "+
        std::to_string(int(motionDiagnosticFrame.load()+.5f))+" ms"+
        " | Lyric quads "+std::to_string(lyricDiagnosticQuads.load())+
        "/32000 contour "+std::to_string(lyricDiagnosticContourQuads.load())+" cache "+std::to_string(lyricDiagnosticCacheHits.load())+" scanSkip "+std::to_string(lyricDiagnosticScanSkips.load());
}
inline std::atomic<int64_t> ambientDiagnosticStamp{0};
inline std::atomic<unsigned> ambientDiagnosticBudget{0};
inline std::atomic<int> ambientDiagnosticSky{-1},ambientDiagnosticScene{0},ambientDiagnosticPhase{0};
inline std::string ambientDiagnostics(){
 const auto special=specialSnapshot();
 const std::string specialLine=std::string(" | Special: ")+
  (special.active?special.envName+(special.preview?" (preview)":special.held?" (held)":" (active)")+
   " phase "+std::string(lyra_special::phase2Name(lyra_special::Phase2(std::clamp(special.phase,0,4))))+
   " "+std::to_string(special.quads)+" quads mat "+special.material+
   " sceneA "+std::to_string(special.sceneAlphaPct)+"% lyricA "+std::to_string(special.lyricAlphaPct)+
   "% anchor "+std::to_string(special.anchorDist)+"m chorus "+std::to_string(special.chorusPct)+"%"+
   " tier "+std::to_string(special.qualityTier)+
   " effR "+std::to_string(int(special.effRadiusM+.5f))+"m effHero "+
   std::to_string(int(special.effHeroM+.5f))+"m budget "+
   std::to_string(special.budget)+
   (special.incursionUltraLocked?" incursionUltraLocked":"")
   :special.master?"idle":"off");
 if(!ambientEnvironment.load()&&!special.active)return "Environment: disabled"+specialLine;
 const auto s=lm_immersive::snapshot();
 std::string out=std::string("Terrain: ")+lyra_terrain::name(s.terrain.kind)+" | BlockSource: "+(lm_immersive::supported.load()?(s.sampled?"sampled":"waiting"):"unsupported");
 out+=" | Ground: "+(s.groundKnown?std::to_string(s.groundY):std::string("fallback"));
 const auto stamp=ambientDiagnosticStamp.load();
 if(stamp&&nowMs()-stamp<1500){const auto b=ambientDiagnosticBudget.load();out+=" | Sky "+std::to_string(ambientDiagnosticSky.load())+"% | "+std::to_string(b&65535U)+"/"+std::to_string(b>>16)+" quads";}
 else out+=" | Waiting for render";
 out+=specialLine;
 if(ambientReactivity.load()&&ambientMusicMode.load()!=0){const int scene=stamp&&nowMs()-stamp<1500?ambientDiagnosticScene.load():0;out+=std::string(" | PCM: ")+(scene==1?"Quiet":scene==2?"Steady":scene==3?"Peak":"waiting");const int phase=stamp&&nowMs()-stamp<1500?ambientDiagnosticPhase.load():0;if(phase)out+=std::string(" | ")+(phase==1?"Intro estimate":phase==2?"Lyric cue":phase==3?"Lyric gap":"Outro estimate");}
 return out;
}
inline Pose pose;
inline std::atomic<int64_t> lastPlayerTick{0};
inline std::atomic<uintptr_t> lastPlayerWorld{0};
// The render thread may outlive a world. Publish a new identity only
// after the corresponding stable pose is available.
inline std::atomic<uintptr_t> lastPlayerActor26703{0};
inline void invalidatePlayer26703(){
    // Reject drawing immediately, but let the existing 1800 ms world
    // monitor timeout debounce loading ticks rather than pausing music
    // because a single native sample was unavailable.
    lastPlayerActor26703=0;lastDraw=0;
}
inline bool currentPose26703(const Pose& view,int64_t now){
    if(!view.world||!view.player||view.time<=0||now<view.time||now-view.time>1000)return false;
    return view.world==lastPlayerWorld.load()&&view.player==lastPlayerActor26703.load();
}
inline std::string currentLine,currentReading;
struct Pixel{float x,y;uint8_t word=0,coverage=255,group=0,edge=1;};
struct GlyphMesh{std::vector<Pixel> pixels,outline;float width=0,scale=.011f;int firstWord=-1,wordCount=0;bool blocky=false;};
// Join independently rasterized tokens. A common pixel scale preserves
// contours and every pixel carries its original local word index.
inline GlyphMesh joinTimedMeshes(std::span<const GlyphMesh> tokens,int firstWord,bool spaced){
    GlyphMesh out;
    if(tokens.empty())return out;
    out.scale=tokens.front().scale;out.firstWord=firstWord;out.wordCount=int(tokens.size());
    const float gap=spaced?.035f/std::max(.0001f,out.scale):0.f;
    out.blocky=true;
    size_t pixels=0,outlines=0;
    for(const auto& token:tokens){
        if(std::abs(token.scale-out.scale)>.00001f)return {};
        out.width+=token.width;out.blocky=out.blocky&&token.blocky;
        pixels+=token.pixels.size();outlines+=token.outline.size();
    }
    out.pixels.reserve(pixels);out.outline.reserve(outlines);
    out.width+=gap*float(tokens.size()-1);
    float cursor=-out.width*.5f;
    for(size_t i=0;i<tokens.size();++i){
        const auto& token=tokens[i];const float shift=cursor+token.width*.5f;
        auto append=[&](auto& target,const auto& source){for(auto px:source){px.x+=shift;px.word=uint8_t(i);target.push_back(px);}};
        append(out.pixels,token.pixels);append(out.outline,token.outline);cursor+=token.width+gap;
    }
    return out;
}
inline std::shared_ptr<const std::vector<GlyphMesh>> currentMeshes,currentNextMeshes;
inline int currentNextStart=0;
inline uint32_t currentStyle=0;
inline std::vector<lm_timing::WordCue> currentWords;
inline uint64_t lyricSerial=0;
inline std::string currentTrack;
inline bool currentInstrumental=false;
inline int currentExperienceStage=0,currentExperienceStyle=0;
inline uint64_t timelineEpoch=0,explicitEpoch=0,seenSeek=0;
inline std::atomic<uint64_t> requestedSeek{0};
inline void notifySeek(){requestedSeek.fetch_add(1,std::memory_order_relaxed);}
using TickFn=void(*)(void*);
using RenderFn=void(*)(void*,void*,void*);
using TessBegin=void(*)(void*,void*,int,int,int);
using TessColor=void(*)(void*,float,float,float,float);
using TessVertex=void(*)(void*,float,float,float);
using RenderMesh=void(*)(void*,void*,void*,char*);
inline TickFn originalTick=nullptr;
inline RenderFn originalRender=nullptr;
inline TessBegin tessBegin=nullptr;
inline TessColor tessColor=nullptr;
inline TessVertex tessVertex=nullptr;
inline RenderMesh renderMesh=nullptr;
inline void* tickTarget=nullptr;
inline void* renderTarget=nullptr;
inline void* materialGroup=nullptr;
inline bool tickHooked=false,renderHooked=false;
// Exact 26.70.3 full renderer. Keep bounded native breadcrumbs and
// fail-closed ABI checks; there is no user-selected recovery stage.
inline std::atomic<bool> native26703Active{false};
inline std::atomic<uint64_t> native26703TraceSeen{0};
inline std::string native26703TracePath;
inline void configureNative26703(std::string dir){
    native26703TracePath=std::move(dir)+"/native-26703-trace.txt";
}
inline void nativeTrace26703(unsigned event,const char* label){
    if(!native26703Active.load(std::memory_order_relaxed)||event>=64)return;
    const uint64_t bit=uint64_t(1)<<event;
    if(native26703TraceSeen.fetch_or(bit,std::memory_order_relaxed)&bit)return;
    __android_log_print(ANDROID_LOG_INFO,"LyraNative26703","event=%s",label);
    if(native26703TracePath.empty())return;
    // Rotate once at exact-profile startup, preserving the preceding trace.
    if(event==0){
        if(auto* old=std::fopen(native26703TracePath.c_str(),"rb")){
            const bool rotate=std::fseek(old,0,SEEK_END)==0&&std::ftell(old)>131072;
            std::fclose(old);
            if(rotate){
                const auto previous=native26703TracePath+".previous";
                std::rename(native26703TracePath.c_str(),previous.c_str());
            }
        }
    }
    if(auto* file=std::fopen(native26703TracePath.c_str(),"a")){
        std::fprintf(file,"pid=%d t=%lld %s\n",int(getpid()),
                     static_cast<long long>(nowMs()),label);
        std::fflush(file);fsync(fileno(file));std::fclose(file);
    }
}
inline bool nativeRenderContext26703(void* renderer,void* ctx){
    static thread_local lyra_probe::ReadableMaps maps;
    if(!maps.ensure(nowMs()))return false;
    uintptr_t rp=0,tess=0,colors=0;
    return maps.read(reinterpret_cast<uintptr_t>(renderer)+lyra_26703::rendererPlayer,rp)&&
        lm_immersive::plausible(rp)&&maps.contains(rp+lyra_26703::camera,sizeof(Vec3))&&
        maps.read(reinterpret_cast<uintptr_t>(ctx)+lyra_26703::tessellator,tess)&&
        lm_immersive::plausible(tess)&&maps.contains(tess,sizeof(void*))&&
        maps.read(reinterpret_cast<uintptr_t>(ctx)+0x30,colors)&&
        lm_immersive::plausible(colors)&&maps.contains(colors,4*sizeof(float),false,true);
}
struct HashedString {
    uint64_t hash=0;std::string value;mutable const HashedString* lastMatch=nullptr;
    explicit HashedString(std::string_view s):value(s){
        if(s.empty())return;
        hash=0xCBF29CE484222325ULL;
        for(unsigned char c:s)hash=static_cast<uint64_t>(c)^(hash*0x100000001B3ULL);
    }
};
using MaterialPtr=std::shared_ptr<void>;
inline MaterialPtr material;
inline int64_t materialRetry=0;
// The old 26.70 ResourceLocation-like constructor is NOT HashedString:
 // it wrote a hash at +0x20, which the real key treats as variant index.
using NativeMaterialKey26703=lyra_material26703::Key;
static_assert(sizeof(MaterialPtr)==0x10);
using NativeMaterialCtor26703=void(*)(void*,const char*,size_t);
using NativeMaterialDelete26703=void(*)(void*);
using NativeMaterialLookup26703=MaterialPtr(*)(void*,const void*);
inline NativeMaterialCtor26703 nativeMaterialCtor26703=nullptr;
inline NativeMaterialDelete26703 nativeMaterialDelete26703=nullptr;
inline uintptr_t nativeMaterialTarget26703=0;
// Probe only existing material entries, under the same std::__ndk1::mutex
// that the native lookup uses. Never hold it across native lookup itself.
inline bool materialEntryReady26703(std::string_view name,lyra_probe::ReadableMaps& maps){
    const auto base=reinterpret_cast<uintptr_t>(materialGroup)-0x20;
    if(!maps.contains(base,0xa0)||!maps.contains(base+0x98,sizeof(std::mutex),false,true))return false;
    std::unique_lock<std::mutex> lock(*reinterpret_cast<std::mutex*>(base+0x98),std::try_to_lock);
    if(!lock.owns_lock())return false;
    uintptr_t node=0;size_t count=0;
    if(!maps.read(base+0x38,node)||!maps.read(base+0x40,count)||count==0||count>16384)return false;
    const auto wanted=lyra_material26703::hash(name);
    for(size_t i=0;node&&i<count;++i){
        uintptr_t next=0;uint64_t hash=0;
        if(!maps.read(node,next)||!maps.read(node+8,hash)||next==node)return false;
        if(hash==wanted){
            NativeMaterialKey26703 key{};
            if(!maps.read(node+0x10,key))return false;
            if(lyra_material26703::matches(key,name,maps)){
                uintptr_t ptr=0,control=0;
                return maps.read(node+0x40,ptr)&&maps.read(node+0x48,control)&&
                    lm_immersive::plausible(ptr)&&lm_immersive::plausible(control)&&
                    maps.contains(ptr,0x48)&&maps.contains(control,0x18);
            }
        }
        node=next;
    }
    return false;
}
inline void resolveMaterial26703(int64_t now){
    if(!nativeMaterialCtor26703||!nativeMaterialDelete26703||!nativeMaterialTarget26703)return;
    static thread_local lyra_probe::ReadableMaps maps;
    uintptr_t table=0,target=0;
    if(!maps.ensure(now)||!maps.read(reinterpret_cast<uintptr_t>(materialGroup),table)||
       !lm_immersive::plausible(table)||!maps.read(table+2*sizeof(void*),target)||
       target!=nativeMaterialTarget26703||!maps.contains(target,8,true))return;
    const auto fn=reinterpret_cast<NativeMaterialLookup26703>(target);
    unsigned index=0;
    for(const char* name:{"name_tag_depth_tested","name_tag_depth_tested_with_backface","selection_box"}){
        const auto candidate=index++;
        const unsigned trace=20+candidate*8;
        // The preflight rejects absent or unready nodes rather than asking
        // the game to create a placeholder. The native lookup re-locks the
        // map and acquires its own shared ownership after the preflight.
        if(!materialEntryReady26703(name,maps)){
            nativeTrace26703(52+candidate,"existing material unavailable; retry");
            continue;
        }
        struct alignas(16) Storage {
            NativeMaterialKey26703 key{};
            std::array<uint8_t,80> tail{};
        };
        auto storage=std::make_unique<Storage>();
        storage->tail.fill(0xa5);
        auto& key=storage->key;
        const auto intact=[&]{return std::all_of(storage->tail.begin(),storage->tail.end(),
            [](uint8_t value){return value==0xa5;});};
        const std::string_view view{name};
        nativeTrace26703(trace,"correct HashedString ctor begin");
        nativeMaterialCtor26703(&key,name,view.size());
        nativeTrace26703(trace+1,"correct HashedString ctor returned");
        uintptr_t heap=0;
        if(key.discriminator==0&&(key.storage[0]&1)){
            std::memcpy(&heap,key.storage.data()+16,8);
            if(!maps.contains(heap,view.size()))maps.refresh(now);
        }
        if(!intact()||!lyra_material26703::constructed(key,view,maps)){
            nativeTrace26703(trace+2,"material key hash/type rejected; disabled this session");
            nativeMaterialCtor26703=nullptr;return;
        }
        nativeTrace26703(55+candidate,"material key hash and variant verified");
        nativeTrace26703(trace+3,"material lookup begin");
        auto result=fn(materialGroup,&key);
        nativeTrace26703(trace+4,"material lookup returned");
        if(!intact()){
            nativeTrace26703(trace+2,"material lookup exceeded key storage; disabled this session");
            nativeMaterialCtor26703=nullptr;return;
        }
        if(heap){
            nativeTrace26703(trace+5,"material delete begin");
            nativeMaterialDelete26703(reinterpret_cast<void*>(heap));
            nativeTrace26703(trace+6,"material delete returned");
        }
        material=std::move(result);
        if(material){specialDiagMaterial=int(candidate);nativeTrace26703(trace+7,"material resolved");break;}
    }
}
inline void resolveMaterial(int64_t now){
    if(material||now<materialRetry||!valid(materialGroup))return;
    materialRetry=now+1000;
    // Never pass the 0x28 legacy key to the 0x30 native ABI.
    if(native26703Active.load(std::memory_order_relaxed)){resolveMaterial26703(now);return;}
    auto** table=read<void**>(materialGroup,0);
    if(!valid(table)||!table[2])return;
    using Fn=MaterialPtr(*)(void*,const HashedString*);
    auto fn=reinterpret_cast<Fn>(table[2]);
    int materialIndex=0;
    for(const char* name:{"name_tag_depth_tested","name_tag_depth_tested_with_backface","selection_box"}){
        HashedString key(name);
        material=fn(materialGroup,&key);
        if(material){specialDiagMaterial=materialIndex;break;}
        ++materialIndex;
    }
}
using Rows=std::array<std::string_view,7>;
// Original minimal 5x7 Latin glyphs; non-Latin characters currently use '?'.
inline Rows bitmap(char c){
    switch(c){
    case 'A':return {" ### ","#   #","#   #","#####","#   #","#   #","#   #"};
    case 'B':return {"#### ","#   #","#   #","#### ","#   #","#   #","#### "};
    case 'C':return {" ####","#    ","#    ","#    ","#    ","#    "," ####"};
    case 'D':return {"#### ","#   #","#   #","#   #","#   #","#   #","#### "};
    case 'E':return {"#####","#    ","#    ","#### ","#    ","#    ","#####"};
    case 'F':return {"#####","#    ","#    ","#### ","#    ","#    ","#    "};
    case 'G':return {" ####","#    ","#    ","# ###","#   #","#   #"," ####"};
    case 'H':return {"#   #","#   #","#   #","#####","#   #","#   #","#   #"};
    case 'I':return {"#####","  #  ","  #  ","  #  ","  #  ","  #  ","#####"};
    case 'J':return {"  ###","   # ","   # ","   # ","#  # ","#  # "," ##  "};
    case 'K':return {"#   #","#  # ","# #  ","##   ","# #  ","#  # ","#   #"};
    case 'L':return {"#    ","#    ","#    ","#    ","#    ","#    ","#####"};
    case 'M':return {"#   #","## ##","# # #","#   #","#   #","#   #","#   #"};
    case 'N':return {"#   #","##  #","# # #","#  ##","#   #","#   #","#   #"};
    case 'O':return {" ### ","#   #","#   #","#   #","#   #","#   #"," ### "};
    case 'P':return {"#### ","#   #","#   #","#### ","#    ","#    ","#    "};
    case 'Q':return {" ### ","#   #","#   #","#   #","# # #","#  ##"," ####"};
    case 'R':return {"#### ","#   #","#   #","#### ","# #  ","#  # ","#   #"};
    case 'S':return {" ####","#    ","#    "," ### ","    #","    #","#### "};
    case 'T':return {"#####","  #  ","  #  ","  #  ","  #  ","  #  ","  #  "};
    case 'U':return {"#   #","#   #","#   #","#   #","#   #","#   #"," ### "};
    case 'V':return {"#   #","#   #","#   #","#   #","#   #"," # # ","  #  "};
    case 'W':return {"#   #","#   #","#   #","# # #","# # #","## ##","#   #"};
    case 'X':return {"#   #","#   #"," # # ","  #  "," # # ","#   #","#   #"};
    case 'Y':return {"#   #","#   #"," # # ","  #  ","  #  ","  #  ","  #  "};
    case 'Z':return {"#####","    #","   # ","  #  "," #   ","#    ","#####"};
    case 'a':return {"     ","     "," ### ","    #"," ####","#   #"," ####"};
    case 'b':return {"#    ","#    ","#### ","#   #","#   #","#   #","#### "};
    case 'c':return {"     ","     "," ####","#    ","#    ","#    "," ####"};
    case 'd':return {"    #","    #"," ####","#   #","#   #","#   #"," ####"};
    case 'e':return {"     ","     "," ### ","#   #","#####","#    "," ####"};
    case 'f':return {"  ###"," #   "," #   ","###  "," #   "," #   "," #   "};
    case 'g':return {"     "," ####","#   #","#   #"," ####","    #"," ### "};
    case 'h':return {"#    ","#    ","#### ","#   #","#   #","#   #","#   #"};
    case 'i':return {"  #  ","     "," ##  ","  #  ","  #  ","  #  "," ### "};
    case 'j':return {"   # ","     ","  ## ","   # ","   # ","#  # "," ##  "};
    case 'k':return {"#    ","#    ","#  # ","# #  ","##   ","# #  ","#  # "};
    case 'l':return {" ##  ","  #  ","  #  ","  #  ","  #  ","  #  "," ### "};
    case 'm':return {"     ","     ","## # ","# # #","# # #","# # #","# # #"};
    case 'n':return {"     ","     ","#### ","#   #","#   #","#   #","#   #"};
    case 'o':return {"     ","     "," ### ","#   #","#   #","#   #"," ### "};
    case 'p':return {"     ","#### ","#   #","#   #","#### ","#    ","#    "};
    case 'q':return {"     "," ####","#   #","#   #"," ####","    #","    #"};
    case 'r':return {"     ","     ","# ###","##   ","#    ","#    ","#    "};
    case 's':return {"     ","     "," ####","#    "," ### ","    #","#### "};
    case 't':return {" #   "," #   ","#### "," #   "," #   "," #   ","  ###"};
    case 'u':return {"     ","     ","#   #","#   #","#   #","#   #"," ####"};
    case 'v':return {"     ","     ","#   #","#   #","#   #"," # # ","  #  "};
    case 'w':return {"     ","     ","#   #","# # #","# # #","# # #"," # # "};
    case 'x':return {"     ","     ","#   #"," # # ","  #  "," # # ","#   #"};
    case 'y':return {"     ","#   #","#   #","#   #"," ####","    #"," ### "};
    case 'z':return {"     ","     ","#####","   # ","  #  "," #   ","#####"};
    case '0':return {" ### ","#  ##","# # #","# # #","##  #","#   #"," ### "};
    case '1':return {"  #  "," ##  ","  #  ","  #  ","  #  ","  #  ","#####"};
    case '2':return {" ### ","#   #","    #","   # ","  #  "," #   ","#####"};
    case '3':return {"#### ","    #","    #"," ### ","    #","    #","#### "};
    case '4':return {"   # ","  ## "," # # ","#  # ","#####","   # ","   # "};
    case '5':return {"#####","#    ","#    ","#### ","    #","    #","#### "};
    case '6':return {" ####","#    ","#    ","#### ","#   #","#   #"," ### "};
    case '7':return {"#####","    #","   # ","  #  "," #   "," #   "," #   "};
    case '8':return {" ### ","#   #","#   #"," ### ","#   #","#   #"," ### "};
    case '9':return {" ### ","#   #","#   #"," ####","    #","    #","#### "};
    case ' ':return {"     ","     ","     ","     ","     ","     ","     "};
    case '.':return {"     ","     ","     ","     ","     "," ### "," ### "};
    case ',':return {"     ","     ","     ","     "," ### ","  ## "," ##  "};
    case '?':return {" ### ","#   #","    #","   # ","  #  ","     ","  #  "};
    case '!':return {"  #  ","  #  ","  #  ","  #  ","  #  ","     ","  #  "};
    case '-':return {"     ","     ","     ","#####","     ","     ","     "};
    case ':':return {"     ","  #  ","  #  ","     ","  #  ","  #  ","     "};
    case '\'':return {"  #  ","  #  "," #   ","     ","     ","     ","     "};
    case '/':return {"    #","    #","   # ","  #  "," #   ","#    ","#    "};
    default:return {" ### ","#   #","    #","   # ","  #  ","     ","  #  "};
    }
}
inline std::string latinDisplay(std::string_view s){
    std::string out;
    for(unsigned char c:s){
        if(out.size()>=96)break;
        // A missing glyph must not become a row of question marks in world space.
        // Romanized text is folded to ASCII before it reaches this bitmap renderer.
        if(c>=128)continue;
        if(c=='\n'||c=='\r'||c=='\t')out+=' ';
        else if(c>=32&&c<127)out+=static_cast<char>(c);
    }
    return out;
}
inline std::vector<Pixel> glyphs(std::string_view text){
    std::vector<Pixel> result;result.reserve(std::min<size_t>(512,text.size())*24);
    // Keep a long word on one mesh; clamp its scale at the panel level.
    for(int row=0;row<1&&!text.empty();++row){
        size_t n=std::min<size_t>(512,text.size());
        const auto slice=text.substr(0,n);
        const float left=-float(slice.size()*6-1)*.5f;
        uint8_t word=0;
        for(size_t k=0;k<slice.size();++k){
            if(slice[k]==' '){++word;continue;}
            auto map=bitmap(slice[k]);
            for(int y=0;y<7;++y)for(int x=0;x<5;++x){
                if(map[y][x]!='#')continue;
                const bool edge=x==0||x==4||y==0||y==6||map[y][x-1]!='#'||map[y][x+1]!='#'||map[y-1][x]!='#'||map[y+1][x]!='#';
                result.push_back({left+float(k*6+x),float(row?-8:2)+float(6-y),word,255,uint8_t(std::min<size_t>(63,k)),uint8_t(edge)});
            }
        }
        text.remove_prefix(n);
        while(!text.empty()&&text.front()==' ')text.remove_prefix(1);
    }
    return result;
}
inline GlyphMesh bitmapMesh(std::string_view text){
    GlyphMesh mesh;
    mesh.pixels=glyphs(text);mesh.width=float(text.size()*6);mesh.scale=.011f;mesh.blocky=true;
    // Beta13: bitmap contour from empty neighbour cells (same rule as
    // rasterMesh) so Soft Shadow/Neon work for Minecraft-font Latin.
    // Cached in the mesh; reserve counts it, stride fallback protects
    // whole-panel admission. Never a backplate.
    std::unordered_set<int64_t> occupied,seen;
    auto key=[](float x,float y){return (int64_t(int(x)+4096)<<32)|uint32_t(int(y)+4096);};
    for(const auto& px:mesh.pixels)occupied.insert(key(px.x,px.y));
    for(const auto& px:mesh.pixels)for(auto [dx,dy]:{std::pair{1.f,0.f},{-1.f,0.f},{0.f,1.f},{0.f,-1.f}}){
        const float x=px.x+dx,y=px.y+dy;const auto k=key(x,y);
        if(occupied.count(k)||!seen.insert(k).second)continue;
        mesh.outline.push_back({x,y,px.word,205,px.group,1});
    }
    return mesh;
}
// Build two separate silhouettes: colored glyph coverage and an outer contour.
// The dark contour only occupies empty cells beside a glyph, never each pixel.
inline GlyphMesh rasterMesh(std::span<const uint8_t> alpha,int width,int height,
                           int baseline,int step=2,std::span<const float> groupEnds={}){
    GlyphMesh mesh;
    if(width<=0||height<=0||step<=0||alpha.size()!=size_t(width)*size_t(height))return mesh;
    const int cols=(width+step-1)/step,rows=(height+step-1)/step;
    mesh.width=float(cols);mesh.scale=.00375f*float(step);
    std::vector<uint8_t> cells(size_t(cols)*size_t(rows));
    for(int cy=0;cy<rows;++cy)for(int cx=0;cx<cols;++cx){
        int sum=0,n=0;
        for(int dy=0;dy<step&&cy*step+dy<height;++dy)
            for(int dx=0;dx<step&&cx*step+dx<width;++dx){
                sum+=alpha[size_t(cy*step+dy)*size_t(width)+size_t(cx*step+dx)];++n;
            }
        cells[size_t(cy)*size_t(cols)+size_t(cx)]=uint8_t(sum/std::max(n,1));
    }
    auto pixel=[&](int x,int y,uint8_t coverage){
        return Pixel{float(x)-float(cols)*.5f,float(baseline)/float(step)-float(y),0,coverage,
            lm_lyrics_glyphs::groupAt(float(x*step)+float(step)*.5f,groupEnds)};
    };
    for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){
        const auto at=size_t(y)*size_t(cols)+size_t(x);
        const uint8_t coverage=cells[at];
        if(coverage>=12)mesh.pixels.push_back(pixel(x,y,coverage));
        if(coverage>=32)continue;
        int near=0,outer=0;
        for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
            int nx=x+dx,ny=y+dy;
            if(nx<0||nx>=cols||ny<0||ny>=rows)continue;
            const int neighbor=cells[size_t(ny)*size_t(cols)+size_t(nx)];
            if(std::abs(dx)<=1&&std::abs(dy)<=1)near=std::max(near,neighbor);
            else outer=std::max(outer,neighbor);
        }
        if(near>=55)mesh.outline.push_back(pixel(x,y,235));
        else if(outer>=70)mesh.outline.push_back(pixel(x,y,165));
    }
    return mesh;
}
inline void publish(std::string_view value,int start=0,int end=0,int position=0,
                    bool playing=false,std::span<const lm_timing::WordCue> words={},
                    std::span<const GlyphMesh> meshes={},uint32_t style=0,
                    std::string_view reading={},std::string_view track={},bool instrumental=false,int experienceStage=0,int experienceStyle=0,
                    std::shared_ptr<const std::vector<GlyphMesh>> nextMeshes={},int nextStart=0,
                    std::shared_ptr<const std::vector<GlyphMesh>> cachedMeshes={}){
    std::lock_guard lock(lyricsMutex);
    const int previousStart=cueStartMs.load();
    const int64_t stamp=nowMs();
    const float predicted=float(cuePositionMs.load())+(cuePlaying.load()?float(std::clamp<int64_t>(stamp-cueSampleAt.load(),0,1200)):0.f);
    const bool changedTrack=currentTrack!=track;
    const bool changedInstrumental=currentInstrumental!=instrumental||currentExperienceStage!=experienceStage||currentExperienceStyle!=experienceStyle;
    const bool jump=cueSampleAt.load()!=0&&lm_lyrics_animation::discontinuity(predicted,float(position));
    const uint64_t seek=requestedSeek.load(std::memory_order_relaxed);
    // A large discontinuity within the same cue is a seek even in Classic mode.
    const bool explicitChange=changedTrack||seek!=seenSeek||(jump&&!changedInstrumental&&previousStart==std::max(0,start));
    seenSeek=seek;
    if(explicitChange)++explicitEpoch;
    if(explicitChange||jump)++timelineEpoch;
    currentTrack=track;currentInstrumental=instrumental;currentExperienceStage=experienceStage;currentExperienceStyle=experienceStyle;
    cueStartMs=std::max(0,start);cueEndMs=std::max(start+1,end);
    cuePositionMs=std::max(0,position);cuePlaying=playing;
    cueSampleAt=stamp;
    currentNextMeshes=std::move(nextMeshes);currentNextStart=nextStart;
    auto bounded=value.substr(0,512);
    auto boundedReading=reading.substr(0,512);
    if(currentLine==bounded&&currentReading==boundedReading&&previousStart==std::max(0,start)&&
       currentWords.size()==words.size()&&currentStyle==style&&!explicitChange&&!changedInstrumental&&!jump&&
       // A recovered raster after a failed allocation must reach the renderer
       // even when text, cue and style are identical.
       bool(currentMeshes)==bool(cachedMeshes||!meshes.empty())&&
       std::equal(currentWords.begin(),currentWords.end(),words.begin(),[](const auto& a,const auto& b){return a.startMs==b.startMs&&a.endMs==b.endMs&&a.text==b.text;}))return;
    currentLine=bounded;
    currentReading=boundedReading;
    currentWords.assign(words.begin(),words.end());
    currentMeshes=cachedMeshes?std::move(cachedMeshes):meshes.empty()?nullptr:
        std::make_shared<const std::vector<GlyphMesh>>(meshes.begin(),meshes.end());
    currentStyle=style;
    ++lyricSerial;lastDraw=0;
}
inline void tickHook(void* player){
    const bool exact26703=native26703Active.load(std::memory_order_relaxed);
    if(exact26703)nativeTrace26703(4,"original tick begin");
    if(originalTick)originalTick(player);
    if(exact26703)nativeTrace26703(5,"original tick returned");
    if(!profile||!valid(player)){if(exact26703)invalidatePlayer26703();return;}
    float pitch=0,yaw=0;Vec3 position{};
    uintptr_t world=0,ecs=0;
    if(exact26703){
        static thread_local lyra_probe::ReadableMaps maps;
        uintptr_t rotation=0,stateVector=0;
        const auto actor=reinterpret_cast<uintptr_t>(player);
        if(!maps.ensure(nowMs())||!maps.read(actor+lyra_26703::rotation,rotation)||
           !lm_immersive::plausible(rotation)||!maps.read(rotation,pitch)||!maps.read(rotation+4,yaw)||
           !maps.read(actor+lyra_26703::stateVector,stateVector)||!lm_immersive::plausible(stateVector)||
           !maps.read(stateVector,position)||!maps.read(actor+lyra_26703::level,world)||
           !maps.read(actor+0x10,ecs)||!lm_immersive::plausible(world)||
           !maps.contains(world,sizeof(void*))||!lm_immersive::plausible(ecs)||
           !maps.contains(ecs,sizeof(void*))||std::abs(position.y)>4096.f){
            invalidatePlayer26703();return;
        }
    }else{
        auto* rotation=read<void*>(player,profile->rotation);
        if(!valid(rotation))return;
        pitch=read<float>(rotation,0);yaw=read<float>(rotation,4);
        auto* stateVector=read<void*>(player,profile->rotation-0x10);
        if(!valid(stateVector))return;
        position=read<Vec3>(stateVector,0);
        world=read<uintptr_t>(player,profile->level);ecs=read<uintptr_t>(player,0x10);
    }
    if(!std::isfinite(pitch)||!std::isfinite(yaw)||std::abs(pitch)>180.f||
       !std::isfinite(position.x)||!std::isfinite(position.y)||!std::isfinite(position.z)||
       magnitude2(position)>1.e14f){if(exact26703)invalidatePlayer26703();return;}
    if(exact26703){
        static thread_local uintptr_t stableActor=0,stableWorld=0;
        static thread_local int stableTicks=0;
        static thread_local bool accepted=false;
        static thread_local int64_t stableSince=0,lastStableTick=0;
        const auto stamp=nowMs();const auto actor=reinterpret_cast<uintptr_t>(player);
        if(actor!=stableActor||world!=stableWorld||stamp-lastStableTick>1000||
           (accepted&&!lastPlayerActor26703.load())){
            stableActor=actor;stableWorld=world;stableTicks=0;stableSince=stamp;accepted=false;
        }
        lastStableTick=stamp;stableTicks=std::min(100,stableTicks+1);
        if(stableTicks<4||stamp-stableSince<750){invalidatePlayer26703();return;}
        accepted=true;
        nativeTrace26703(6,"stable player pose accepted");
    }
    const float normalizedYaw=std::remainder(yaw,360.f);
    if(exact26703&&lyra_camera::cameraNeeded())lyra_camera::observe(player,position.x,position.y,position.z,pitch,normalizedYaw,world);
    // The original profiles keep their prior monitor behavior.
    if(!exact26703){lastPlayerTick=nowMs();lastPlayerWorld=world;}
    const bool actorReady=world&&valid(reinterpret_cast<void*>(ecs));
    const bool ambientProbe=(ambientEnvironment.load()&&ambientPlaying.load()&&(ambientSkyEnvironment.load()||ambientGround.load()||ambientLivingAdaptive.load()))||specialRenderWanted.load();
    const bool cinematicProbe=exact26703&&lyra_camera::cameraNeeded()!=0;
    // A tick-local sample controls query radius; never carry motion across actors/worlds.
    static thread_local uintptr_t terrainActor=0,terrainWorld=0;
    static thread_local Vec3 terrainPosition{};
    static thread_local int64_t terrainTime=0;
    const auto terrainNow=nowMs();const auto terrainDelta=terrainNow-terrainTime;
    const float motionThreshold=float(terrainDelta)*.008f;
    const bool terrainMoving=terrainActor==reinterpret_cast<uintptr_t>(player)&&terrainWorld==world&&terrainDelta>0&&terrainDelta<500&&magnitude2(position-terrainPosition)>motionThreshold*motionThreshold;
    terrainActor=reinterpret_cast<uintptr_t>(player);terrainWorld=world;terrainPosition=position;terrainTime=terrainNow;
    const bool adaptive=globalAdaptivePerformance.load();
    if(exact26703)nativeTrace26703(7,"terrain/water sample begin");
    lm_immersive::observePlayer(player,position.x,position.y,position.z,world,adaptive?effectivePressure():0,ambientProbe||cinematicProbe,terrainMoving,actorReady,terrainNow,ambientProbe&&ambientGround.load()&&ambientAdaptiveGround.load(),cinematicProbe);
    if(exact26703)nativeTrace26703(8,"terrain/water sample returned");
    if(!enabled.load(std::memory_order_relaxed)&&!ambientEnvironment.load(std::memory_order_relaxed)&&!holoEnabled.load()&&!specialRenderWanted.load(std::memory_order_relaxed)){
        if(exact26703){lastPlayerActor26703=reinterpret_cast<uintptr_t>(player);lastPlayerWorld=world;lastPlayerTick=nowMs();}
        return;
    }
    Pose next{pitch,normalizedYaw,reinterpret_cast<uintptr_t>(player),
              world,nowMs(),position};
    // The duration getter terminates if its ECS component is missing.
    // Use only flag/ground getters in the audited tick context.
    if((enabled.load()||ambientPlaying.load())&&world&&nativeIsGliding&&nativeOnGround&&valid(reinterpret_cast<void*>(ecs))){
        next.nativeFlight=true;
        if(exact26703)nativeTrace26703(9,"gliding query begin");
        next.gliding=nativeIsGliding(player);
        if(exact26703)nativeTrace26703(10,"gliding query returned; ground query begin");
        next.onGround=nativeOnGround(static_cast<const char*>(player)+0x8);
        if(exact26703)nativeTrace26703(11,"ground query returned");
    }
    if(actorReady&&((ambientEnvironment.load()&&ambientGround.load()&&ambientGroundHideWater.load())||specialRenderWanted.load())){
        const auto env=lm_immersive::snapshot(next.player,world);next.waterKnown=env.waterKnown;next.inWater=env.inWater;
    }
    std::unique_lock lock(poseMutex,std::try_to_lock);
    if(lock){
        pose=next;
        if(exact26703){lastPlayerActor26703=next.player;lastPlayerWorld=next.world;lastPlayerTick=next.time;}
    }
}
struct Panel{
    lyra_expressive::Motion expressivePose{};
    Vec3 anchor{},right{},facing{};
    Vec3 visualAnchor{};
    Vec3 spawnPlayer{};
    std::vector<Pixel> pixels;
    std::vector<Pixel> outline;
    std::vector<float> transitionWords;
    int64_t born=0;
    int revealPosition=0;
    int64_t appeared=0;
    float appearedPosition=0.f,animationAge=0.f;
    float entryStrength=0.f;
    int partIndex=0,partCount=1;
    int cueStart=0,cueEnd=1;
    float visualLift=0.f;
    int fontPercent=115;
    float pixelScale=.011f;
    int wordCount=1;
    int wordBase=0;
    int sourceWord=-1,directorBand=1;
    bool directorDriven=false;
    bool explicitWordMap=false;
    std::array<float,4> wordCenters{};
    // Beta13: per-word pixel-x bounds cached once at panel build, so
    // Latin karaoke letter fraction uses the word's own span (not the
    // East-Asian-only glyph-group denominator) with no per-frame scan.
    std::array<lm_lyrics_sky::WordBounds,256> wordBounds{};
    unsigned maxLocalWord=0,maxGlyphGroup=0; // Beta13 reserve cache bounds
    size_t edgePixels=0; // Beta15 cached FX edge count (cacheWordBounds)
    bool frameAllVisible=false; // Beta15 reserve fast-path result
    bool reading=false,drawSelected=false,progressiveScript=false,blocky=false;
    unsigned lastGlyphGroup=0;
    float glyphRevealWindow=0.f;
    unsigned fxMask=0,fxStride=1,exitFxMask=0,exitFxStride=1;
    int detailTier=0;unsigned outlineStride=1;
    size_t exitFxParticles=0;
    size_t fxParticles=0,visualSegments=0;unsigned visualLayers=1;
    lm_lyrics_visualizer::Signal visualSignal{};
    Vec3 trailAnchor{},trailPrevious{},trailDelta{},spawnCamera{};
    float spawnYaw=0.f,exitEntryAge=0.f,lastEntryLift=0.f;
    int layoutMode=0,experienceStage=0,experienceStyle=0,layoutPage=0;
    Vec3 cameraLocal{},spawnUp{0,1,0};
    float glyphCenterY=0.f;
    lm_lyrics_layout::Slot motionSlot{};
    lm_flight::FrontSlot motionFront{};
    float apparentScale=1.f,flightWeight=0.f;
    bool apparentScaleKnown=false;
    float motionRawScale=.011f,motionReferenceDepth=2.f,motionScale=1.f;
    bool motionSlotValid=false,motionOffsetValid=false;
    Vec3 motionOffset{},recoveryLocal{},recoveryWorld{};
    float recoveryScale=1.f;bool recovering=false;
    lm_lyrics_motion::AnchorContinuity<Vec3> continuity;
    lm_lyrics_motion::RelativeContinuity<Vec3> relativeContinuity;
    float continuityScale=1.f,screenFit=1.f;
    lm_lyrics_motion::AnchorContinuity<Vec3> screenContinuity;
    lm_lyrics_motion::FinalProjection<Vec3> finalProjection;
    bool screenCandidate=false;
    float lastRenderedScale=1.f;bool renderedScaleKnown=false;
    lm_lyrics_motion::ApproachAnchor<Vec3> approach;
    int motionStyle=-1,motionView=-1;
    float wordEmphasis=0.f,motionHeight=.12f,motionFit=1.f;
    std::array<float,4> wordEmphases{};
    std::array<float,256> frameWordAlpha{};
    std::array<lm_lyrics_animation::GroupMotion,64> frameGroups{};
    bool cameraLocalValid=false,playerSpatial=false,instrumentHandoff=false;
    int64_t trailStamp=0;
    bool trailReady=false;
    float visibleAlpha=0.f,transitionAlpha=0.f;
    size_t letters=0;
    float width=0;
    float cineGlyphHeight=0.f,cineGlyphWidth=0.f,cineGlyphCenterX=0.f,cineGlyphCenterY=0.f;
    Vec3 cineDrawAnchor{},cineWorldAnchor{};float cineDrawWidth=0.f,cineDrawWeight=0.f,cineWorldScale=0.f,cineWorldBlend=0.f,cineWorldDepth=4.f;int cineDrawShot=-1,cinePlacement=-1,cineRequestedMode=-1;int64_t cineDrawStamp=0;bool cineWorldReady=false;lyra_cine_type::AnchorGate cineAnchorGate{};lyra_cine_adaptive::AnchorRecovery cineAnchorRecovery{};
};
inline void cacheWordBounds(Panel& panel){
    panel.wordBounds.fill({});panel.maxLocalWord=0;panel.maxGlyphGroup=0;panel.edgePixels=0;
    for(const auto& px:panel.pixels){
        if(px.edge)++panel.edgePixels;
        auto& b=panel.wordBounds[px.word];
        if(!b.known){b.left=b.right=px.x;b.known=true;}
        else{b.left=std::min(b.left,px.x);b.right=std::max(b.right,px.x);}
        panel.maxLocalWord=std::max(panel.maxLocalWord,unsigned(px.word));
        panel.maxGlyphGroup=std::max(panel.maxGlyphGroup,unsigned(std::min<unsigned>(px.group,63)));
    }
    for(const auto& px:panel.outline){
        panel.maxLocalWord=std::max(panel.maxLocalWord,unsigned(px.word));
        panel.maxGlyphGroup=std::max(panel.maxGlyphGroup,unsigned(std::min<unsigned>(px.group,63)));
    }
}
struct Scene{
    float expressiveBass=0.f,expressiveMid=0.f,expressiveTreble=0.f,expressiveOnset=0.f;
    uint64_t serial=0,generation=0,timelineEpoch=0,explicitEpoch=0;
    uintptr_t world=0,player=0,renderer=0;
    Vec3 origin{};
    Vec3 lastPlayer{};
    Vec3 filteredPlayer{};
    lm_lyrics_motion::MotionState<Vec3> movement;
    lm_native_flight::GlideLatch nativeGlide;
    float movementBlend=0.f,transitionEnvelope=0.f,previousBlend=0.f,previousSpeed=0.f;
    lm_lyrics_motion::PlayerFollow<Vec3> playerFollow,elasticFollow;
    lm_lyrics_motion::RenderFollow<Vec3> renderPlayer,renderElastic;
    lm_lyrics_motion::ProjectionOrigin<Vec3> thirdEye;
    lm_lyrics_motion::Spring<Vec3> trajectoryShift;
    int previousTracking=-1;
    lm_lyrics_motion::VisualPlayer<Vec3> visualPlayer;
    lm_lyrics_motion::RenderPosition<Vec3> continuousPlayer;
    float continuousWeight=0.f;
    Vec3 flightForward{0,0,1},smoothGaze{0,0,1};
    lm_lyrics_motion::CameraMotion<Vec3> cameraMotion;
    int cameraMotionView=-1;
    lm_lyrics_motion::Spring<Vec3> gazeSpring;
    lm_lyrics_motion::RenderAngles renderAngles;
    lm_lyrics_motion::FlightStabilizer<Vec3> stabilizer;
    lm_lyrics_motion::TrajectoryPredictor<Vec3> trajectoryPredictor;
    lm_lyrics_motion::Spring<Vec3> guardianFit[2],thirdGuardianFit[2];
    float stabilizerEffective=0.f,centerJitter=0.f;
    Vec3 previousCenter{};
    lm_lyrics_motion::Spring<Vec3> flightFitSpring;
    float verticalDepthWeight=0.f,reverseDepthWeight=0.f;
    float cameraTurnRate=0.f,rendererCpuMs=0.f;
    int perspective=-1,perspectiveCandidate=-1;
    float perspectiveHold=0.f,forwardSpan=0.f;
    bool movementLatched=false,flightKnown=false,verticalFlight=false;
    lm_flight::Composition<Vec3> flightComposition;
    lm_lyrics_motion::ApproachAnchor<Vec3> flightCenterAnchor;
    uint64_t flightCenterSerial=0;
    int flightCenterView=-1,flightCenterStyle=-1;
    float flightVerticalBias=0.f,flightVerticalWeight=0.f;
    float flightQuality=1.f;
    float lowPosture=0.f;
    int64_t flightLogAt=0;
    int guardianCorrections=0;
    uint64_t lastBeatPulse=0;
    float cueClock=0.f;
    int64_t lastFrame=0,previousFadeStart=0,previousUntil=0;
    int previousStagger=0;
    int animationStyle=-1,layoutMode=-1,layoutSpacing=-1,flightSpacing=-1;
    bool layoutDepth=false,layoutThirdPerson=false,layoutAroundPlayer=true;
    int layoutGlobalScale=100;
    lm_lyrics_scale::LiveScale ordinaryScale;
    int layoutDistance=-1,layoutFont=-1,layoutHeight=-1,layoutArc=-1,layoutRange=-1,layoutRadius=-1,viewSide=-1;
    int currentPage=0;float pageChangedAt=0.f;
    bool layeredMotion=false,directorActive=false;int directorClass=1;
    float waterVisual=0.f,caveVisual=0.f;
    bool wasPlaying=false;
    float frameMs=16.7f;
    float reactiveBass=0.f,reactiveMid=0.f,reactiveTreble=0.f,reactiveOnset=0.f;
    lyra_ultra::Envelope ultraBass{}; // Beta12 enveloped bass for breathing
    float directorEnergy=.35f;
    lm_lyrics_visualizer::Signal lastVisualSignal{};
    std::array<lm_lyrics_fx::Color,3> coverColors{{{.5f,.6f,.9f},{.5f,.6f,.9f},{.7f,.8f,1.f}}};
    std::vector<Panel> panels,previous;
    std::vector<lm_timing::WordCue> words;
    int displayWords=0;
};
inline Scene scene; // render thread only
inline std::vector<std::string> splitLyric(std::string_view text){
    std::vector<std::string> result;
    std::string part;
    size_t at=0;
    while(at<text.size()&&result.size()<16){
        while(at<text.size()&&text[at]==' ')++at;
        size_t end=text.find(' ',at);
        if(end==text.npos)end=text.size();
        if(end==at)break;
        const size_t room=part.empty()?8:(part.size()>=7?0:7-part.size());
        if(!part.empty() && (end-at>room || room==0)){
            result.push_back(std::move(part));part.clear();continue;
        }
        const size_t taken=end-at;
        std::string word(text.substr(at,taken));
        if(!part.empty())part+=' ';
        part+=word;at+=taken;
    }
    if(!part.empty())result.push_back(std::move(part));
    return result;
}
inline std::vector<std::string> splitTimedLyric(std::string_view text){
    std::vector<std::string> parts;
    for(size_t at=0;at<text.size()&&parts.size()<64;){
        while(at<text.size()&&text[at]==' ')++at;
        if(at==text.size())break;
        // Beta5: never drop the tail of a long line; the last panel
        // carries the remainder (cap raised 32 -> 64 as a guard).
        if(parts.size()==63){parts.emplace_back(text.substr(at));break;}
        size_t end=text.find(' ',at);
        if(end==text.npos)end=text.size();
        parts.emplace_back(text.substr(at,end-at));at=end;
    }
    return parts;
}
inline std::vector<std::string> splitUnicodeLyric(std::string_view text,int characters=3){
    characters=std::clamp(characters,1,6);
    std::vector<std::string> parts;
    for(size_t at=0;at<text.size()&&parts.size()<64;){
        while(at<text.size()&&text[at]==' ')++at;
        if(at==text.size())break;
        const size_t end=text.find(' ',at);
        const size_t limit=end==text.npos?text.size():end;
        if(parts.size()==63){parts.emplace_back(text.substr(at));break;}
        if(!lm_lyrics_glyphs::simpleMixedEastAsianRun(text.substr(at,limit-at))){
            parts.emplace_back(text.substr(at,limit-at));at=limit;continue;
        }
        // Keep Latin words intact when adjacent to CJK. Marks stay with their base
        // character; contextual/emoji runs remain intact in the conservative path.
        while(at<limit&&parts.size()<64){
            const size_t begin=at;unsigned count=0;bool cjk=false,latin=false;
            while(at<limit){
                size_t next=at;const auto cp=lm_lyrics_glyphs::nextCodePoint(text,next);
                const bool east=lm_lyrics_glyphs::eastAsian(cp);
                const bool mark=lm_lyrics_glyphs::eastAsianMark(cp);
                const bool punct=lm_lyrics_glyphs::punctuation(cp)&&!east;
                if(!mark&&!punct){
                    if((east&&latin)||(!east&&cjk)||(east&&count>=unsigned(characters)))break;
                    if(east){cjk=true;++count;}else latin=true;
                }
                at=next;
            }
            if(parts.size()==63){at=text.size();parts.emplace_back(text.substr(begin));break;}
            if(at==begin){parts.emplace_back(text.substr(at,limit-at));at=limit;break;}
            parts.emplace_back(text.substr(begin,at-begin));
        }
    }
    return parts;
}
inline std::vector<std::string> unicodeParts(std::string_view text,
                                             std::span<const lm_timing::WordCue> words,int characters=3,int groupWords=1,bool phrase=false){
    const auto groups=timedGroups(text,words,groupWords,phrase);
    if(!groups.empty()){std::vector<std::string> parts;for(const auto& group:groups)parts.push_back(group.text);return parts;}
    if(text.find(' ')==text.npos&&words.size()>1){
        std::vector<lm_timing::WordCue> cues(words.begin(),words.end());
        const auto ends=lm_timing::alignedTokenEnds(text,cues);
        if(ends.size()==words.size()){
            std::vector<std::string> parts;
            parts.reserve(std::min<size_t>(ends.size(),64));
            const size_t chunk=(ends.size()+63)/64;
            size_t previous=0;
            for(size_t i=0;i<ends.size();++i){
                const size_t end=ends[i];
                if(end<=previous||end>text.size())return splitUnicodeLyric(text,characters);
                if((i+1)%chunk==0||i+1==ends.size()){
                    parts.emplace_back(text.substr(previous,end-previous));
                    previous=end;
                }
            }
            return parts;
        }
    }
    auto parts=splitUnicodeLyric(text,characters);
    // Timed tokens are not merged: individual authentic reveal times take
    // priority over the requested visual group length. Line-only phrases
    // may group adjacent complete words, preserving original spacing.
    if(!words.empty()||(groupWords<=1&&!phrase))return parts;
    const int limit=std::clamp(phrase?std::max(groupWords,3):groupWords,1,4);
    std::vector<std::string> grouped;
    size_t cursor=0;int count=0;
    for(const auto& part:parts){
        const size_t at=text.find(part,cursor);
        const bool spaceGap=at!=text.npos&&at>cursor&&text.substr(cursor,at-cursor).find_first_not_of(" \t")==text.npos;
        const bool cjk=lm_lyrics_glyphs::containsEastAsian(part);
        const bool boundary=!grouped.empty()&&lm_lyrics_glyphs::phraseBoundary(grouped.back());
        if(grouped.empty()||count>=limit||cjk||!spaceGap||boundary||lm_lyrics_glyphs::containsEastAsian(grouped.back())){
            grouped.push_back(part);count=1;
        }else{grouped.back().append(text.substr(cursor,at-cursor));grouped.back()+=part;++count;}
        if(at!=text.npos)cursor=at+part.size();
    }
    return grouped;
}
inline uint32_t compositionStyle(int font,int characters,int words,bool phrase){
    return uint32_t(font)*2U|(uint32_t(std::clamp(characters,1,6))<<8)|(uint32_t(std::clamp(words,1,4))<<12)|(phrase?1U<<16:0U);
}
inline float smoothstep(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
inline int panelWordIndex(const Panel& panel,int displayWords,int sourceCount,uint8_t localWord){
    if(panel.explicitWordMap)return panel.sourceWord+std::min(int(localWord),panel.wordCount-1);
    return displayWords==1?panel.sourceWord:lm_timing::sourceWordIndex(panel.wordBase+int(localWord),displayWords,sourceCount);
}
inline float timedWordAlpha(const Panel& panel,std::span<const lm_timing::WordCue> words,
                            int displayWords,float position,int newestWord,uint8_t localWord){
    if(words.empty())return 1.f;
    const int index=panelWordIndex(panel,displayWords,int(words.size()),localWord);
    if(index<0)return 1.f;
    if(size_t(index)>=words.size())return 0.f;
    const auto& word=words[size_t(index)];
    if(position<float(word.startMs))return 0.f;
    const float entry=std::max(.03f,smoothstep((position-float(word.startMs))/160.f));
    float trail=1.f;
    if(lyricSmartLifetime.load()){
        if(index+3<int(words.size())&&newestWord-index>=3&&position>=float(word.endMs)){
            const float linger=std::clamp(float(word.endMs-word.startMs)*.45f,180.f,750.f);
            trail=1.f-smoothstep((position-float(std::max(word.endMs,words[size_t(index+3)].startMs))-linger)/350.f);
        }
    }else if(index+4<int(words.size())&&newestWord-index>=4&&position>=float(word.endMs))
        trail=1.f-smoothstep((position-float(std::max(word.endMs,words[size_t(index+4)].startMs)))/380.f);
    return entry*lm_lyrics_animation::timedWord(position,word.startMs,word.endMs,0,0).settled*trail;
}
inline float cueProgress(float position,int start,int end){
    return std::clamp(float(position-start)/float(std::max(end-start,1)),0.f,1.f);
}
inline float cueFade(float position,int start,int end){
    (void)start;
    return 1.f-smoothstep((position-float(end))/650.f);
}
inline float transitionFade(int64_t now,int64_t start,int index,int stagger){
    const float elapsed=float(now-start-int64_t(index)*stagger);
    if(lyricV2Motion.load())return 1.f-lm_lyrics_animation::smooth(elapsed/float(std::clamp(lyricV2ExitMs.load(),150,1800)));
    return lm_lyrics_experience::transition(elapsed,lyricTransitionMs.load());
}
inline int exitDelay(const Panel& panel,int stagger){return std::min(panel.partIndex,8)*stagger;}
inline float riseForProgress(float progress){
    progress=std::clamp(progress,0.f,1.f);
    return .08f*progress+.54f*progress*progress;
}
inline float advanceCueClock(float current,float observed,float dt,bool playing){
    if(!playing)return observed;
    if(std::abs(observed-current)>1200.f)return observed; // intentional seek
    const float next=current+(playing?dt:0.f);
    return next+std::clamp(observed-next,-dt*.18f,dt*.18f);
}
inline bool shouldReveal(int64_t now,int64_t due,bool beats,bool freshPulse){
    return now>=due&&(!beats||freshPulse||now-due>=240);
}
inline std::array<float,3> lyricTint(int part,int word){
    int palette=lyricPalette.load();
    if(palette==0)palette=1+int(paletteSeed.load()%9ULL);
    static constexpr std::array<std::array<float,3>,6> pastel{{
        {1.f,.83f,.89f},{.78f,.91f,1.f},{.85f,1.f,.86f},
        {1.f,.92f,.72f},{.90f,.83f,1.f},{.80f,1.f,.96f}}};
    static constexpr std::array<std::array<float,3>,6> rainbow{{
        {1.f,.39f,.48f},{1.f,.69f,.35f},{1.f,.94f,.39f},
        {.44f,1.f,.65f},{.44f,.78f,1.f},{.83f,.57f,1.f}}};
    static constexpr std::array<std::array<float,3>,6> neon{{
        {.45f,1.f,.96f},{1.f,.56f,.87f},{.68f,.64f,1.f},
        {1.f,.91f,.42f},{.55f,1.f,.54f},{1.f,.55f,.57f}}};
    static constexpr std::array<std::array<float,3>,6> aurora{{
        {.40f,1.f,.78f},{.34f,.88f,1.f},{.58f,.66f,1.f},
        {.70f,.50f,1.f},{.38f,1.f,.92f},{.72f,1.f,.66f}}};
    static constexpr std::array<std::array<float,3>,6> sunset{{
        {1.f,.42f,.38f},{1.f,.58f,.35f},{1.f,.77f,.43f},
        {1.f,.50f,.66f},{.92f,.48f,1.f},{1.f,.68f,.55f}}};
    static constexpr std::array<std::array<float,3>,6> ocean{{
        {.48f,.93f,1.f},{.36f,.74f,1.f},{.45f,.60f,1.f},
        {.40f,1.f,.93f},{.65f,.87f,1.f},{.54f,.72f,.98f}}};
    static constexpr std::array<std::array<float,3>,6> sakura{{
        {1.f,.72f,.84f},{1.f,.84f,.91f},{.91f,.72f,1.f},
        {1.f,.62f,.76f},{.82f,.74f,1.f},{1.f,.90f,.94f}}};
    static constexpr std::array<std::array<float,3>,6> gold{{
        {1.f,.92f,.60f},{1.f,.78f,.30f},{1.f,.96f,.78f},
        {.92f,.70f,.24f},{1.f,.86f,.48f},{.96f,.94f,.82f}}};
    const auto at=static_cast<size_t>((part*3+word)%6);
    if(palette==2)return pastel[at];
    if(palette==3)return rainbow[at];
    if(palette==4)return neon[at];
    if(palette==5)return aurora[at];
    if(palette==6)return sunset[at];
    if(palette==7)return ocean[at];
    if(palette==8)return sakura[at];
    if(palette==9)return gold[at];
    if((part*3+word)%5!=2)return {1.f,1.f,1.f};
    return pastel[at]; // Pearl with a restrained accent.
}
inline Vec3 lyricAnchor(Pose view,Vec3 cam,uint64_t seed,bool thirdPerson){
    constexpr float deg=.01745329251994f;
    const uint64_t h=(seed*0x9e3779b97f4a7c15ULL)^(seed>>13);
    const float angle=thirdPerson?float(h%3601)/10.f:
        view.yaw+(float(h%1001)/1000.f-.5f)*float(lyricScatterFov.load());
    float yaw=angle*deg;
    Vec3 forward{-std::sin(yaw),0,std::cos(yaw)};
    if(thirdPerson){
        Vec3 toCamera=normalized({cam.x-view.position.x,0,cam.z-view.position.z});
        float dot=forward.x*toCamera.x+forward.z*toCamera.z;
        if(dot<-.85f){yaw+=(h&1?35.f:-35.f)*deg;forward={-std::sin(yaw),0,std::cos(yaw)};}
    }
    float distance=float(thirdPerson?distanceTenthsThird():distanceTenthsFor(0))*.1f;
    const int range=std::clamp(thirdPerson?otherVerticalRangeTenths.load():
        lyricVerticalRangeTenths.load(),0,15);
    const uint64_t vertical=((seed^0xd1b54a32d192ed03ULL)*0x94d049bb133111ebULL)>>24;
    const float offset=range?float(int(vertical%uint64_t(2*range+1))-range)*.1f:0.f;
    const int height=thirdPerson?otherHeightTenths.load():lyricHeightTenths.load();
    return view.position+Vec3{0,float(height)*.1f+offset,0}+forward*distance;
}
// Compare directions on the camera image as well as physical separation: panels
// behind one another are unreadable even when their anchors are far apart.
inline float panelClearance(Vec3 candidate,float width,Vec3 cam,Vec3 otherAnchor,float otherWidth){
    Vec3 a=candidate-cam,b=otherAnchor-cam;
    float da=std::sqrt(magnitude2(a)),db=std::sqrt(magnitude2(b));
    if(da<.01f||db<.01f)return -1.f;
    float horizontal=std::hypot(a.x/da-b.x/db,a.z/da-b.z/db);
    float vertical=std::abs(a.y/da-b.y/db);
    // Compare projected extents, including each word's actual raster width.
    // The vertical allowance covers a full glyph, not only its baseline.
    const float minH=width*.5f/da+otherWidth*.5f/db+.07f;
    const float minV=.22f/da+.22f/db+.035f;
    return std::max(horizontal/minH,vertical/minV);
}
inline float panelClearance(Vec3 candidate,float width,Vec3 cam,const Panel& other){
    return panelClearance(candidate,width,cam,other.anchor,other.width);
}
inline Vec3 layoutAnchor(Vec3 base,Vec3 right,size_t index,size_t count,float step,size_t maxCols=4){
    const size_t cols=std::min(maxCols,count);
    const size_t rows=(count+cols-1)/cols;
    const size_t row=index/cols,col=index%cols;
    const size_t inRow=std::min(cols,count-row*cols);
    return base+right*((float(col)-float(inRow-1)*.5f)*step)
        +Vec3{0,(float(rows-1)*.5f-float(row))*.31f,0};
}
// Non-first-person lyrics travel clockwise around the player. Each line may
// start anywhere in 360 degrees, while its own pieces keep an obvious order.
inline Vec3 orbitAnchor(Pose view,Vec3 base,size_t index,size_t count){
    if(count<=1)return base;
    const float deg=.01745329251994f;
    const float center=std::atan2(-(base.x-view.position.x),base.z-view.position.z);
    const float arc=float(std::min<int>(otherArcSpread.load(),
        std::max<int>(40,int(count-1)*26)))*deg;
    const float fraction=float(index)/float(count-1);
    const float yaw=center+(fraction-.5f)*arc;
    const float distance=float(distanceTenthsThird())*.1f;
    const float baseY=view.position.y+float(otherHeightTenths.load())*.1f;
    const float range=float(std::clamp(otherVerticalRangeTenths.load(),0,15))*.1f;
    const float offset=std::clamp((base.y-baseY)*.35f+(.5f-fraction)*
        std::min(range*1.2f,.9f),-range,range);
    return {view.position.x-std::sin(yaw)*distance,baseY+offset,
            view.position.z+std::cos(yaw)*distance};
}
inline Vec3 scatteredAnchor(Pose view,Vec3 base,size_t index,size_t count,int mode,uint64_t seed){
    if(count<=1)return base;
    constexpr float deg=.01745329251994f;
    const float center=std::atan2(-(base.x-view.position.x),base.z-view.position.z);
    const float fraction=float(index)/float(count);
    // Ordered clockwise positions, but each lyric starts in a new world sector.
    const float jitter=mode==2?std::sin(float(seed%997+index*163)*.71f)*.24f:0.f;
    const float yaw=center+(fraction+(jitter/float(count)))*360.f*deg;
    const float radial=mode==2?std::sin(float(seed%701+index*97)*.83f)*.38f:0.f;
    const float height=view.position.y+float(otherHeightTenths.load())*.1f;
    const float range=float(otherVerticalRangeTenths.load())*.1f;
    const float lift=mode==2?std::sin(float(index)*1.17f+float(seed%37))*
        std::min(range,.55f):(.5f-fraction)*std::min(range*1.3f,.9f);
    const float distance=float(distanceTenthsThird())*.1f+radial;
    return {view.position.x-std::sin(yaw)*distance,height+lift,
            view.position.z+std::cos(yaw)*distance};
}
inline Vec3 firstFanAnchor(Pose view,Vec3 base,size_t index,size_t count){
    if(count<=1)return base;
    constexpr float deg=.01745329251994f;
    const float center=std::atan2(-(base.x-view.position.x),base.z-view.position.z);
    const float arc=float(std::min(lyricScatterFov.load(),int((count-1)*15)))*deg;
    const float fraction=float(index)/float(count-1);
    const float yaw=center+(fraction-.5f)*arc;
    const float distance=float(distanceTenthsFor(0))*.1f;
    return {view.position.x-std::sin(yaw)*distance,
            base.y+(.5f-fraction)*std::min(.7f,float(lyricVerticalRangeTenths.load())*.1f),
            view.position.z+std::cos(yaw)*distance};
}
struct CameraBasis{Vec3 forward,right,up;};
inline CameraBasis cameraBasis(Pose view,Vec3 cam,int forceThird=-1){
    const float yaw=view.yaw*.01745329251994f,pitch=std::clamp(view.pitch,-89.f,89.f)*.01745329251994f;
    Vec3 forward{-std::sin(yaw)*std::cos(pitch),-std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
    const Vec3 eye=view.position+Vec3{0,1.6f,0};
    if(forceThird==1||(forceThird<0&&magnitude2(eye-cam)>6.25f))forward=normalized(eye-cam);
    Vec3 right=cross(forward,Vec3{0,1,0});
    if(magnitude2(right)<.0001f)right={-std::cos(yaw),0,-std::sin(yaw)};
    right=normalized(right);
    return {forward,right,normalized(cross(right,forward))};
}
inline CameraBasis checkedCameraBasis(void* rendererPlayer,CameraBasis fallback,bool& used){
    used=false;
    if(!nativeCameraVerified||!valid(rendererPlayer))return fallback;
    Vec3 f{},u{};
    if(native26703Active.load(std::memory_order_relaxed)){
        static thread_local lyra_probe::ReadableMaps maps;
        const auto rp=reinterpret_cast<uintptr_t>(rendererPlayer);
        if(!maps.ensure(nowMs())||!maps.read(rp+nativeCameraForwardOffset,f)||
           !maps.read(rp+nativeCameraUpOffset,u))return fallback;
    }else{
        f=read<Vec3>(rendererPlayer,nativeCameraForwardOffset);
        u=read<Vec3>(rendererPlayer,nativeCameraUpOffset);
    }
    CameraBasis result{};
    used=lm_native_camera::basis(f,u,fallback.forward,result.forward,result.right,result.up);
    return used?result:fallback;
}
inline Vec3 cameraLocal(CameraBasis b,Vec3 p){return {dot(p,b.right),dot(p,b.up),dot(p,b.forward)};}
inline Vec3 cameraWorld(CameraBasis b,Vec3 p){return b.right*p.x+b.up*p.y+b.forward*p.z;}
// Camera-facing semicircle in WORLD XZ around the player. The camera-plane
// height is solved separately so pitch does not send words above the screen.
inline Vec3 thirdPersonArc(Pose view,Vec3 cam,CameraBasis b,float x,float y,float distance,float radius){
    Vec3 toward=cam-view.position;toward.y=0.f;
    if(magnitude2(toward)<.01f)toward=b.forward*(-1.f),toward.y=0.f;
    if(magnitude2(toward)<.01f)toward={0,0,1};
    toward=normalized(toward);Vec3 side=normalized(cross(toward,Vec3{0,1,0}));
    if(dot(side,b.right)<0.f)side=side*(-1.f);
    const float a=std::clamp(x/.35f,-1.f,1.f)*1.570796327f;
    radius=std::clamp(radius,.35f,std::max(.35f,std::hypot(cam.x-view.position.x,cam.z-view.position.z)*.45f));
    Vec3 p=view.position+(toward*std::cos(a)+side*std::sin(a))*radius;
    p.y=view.position.y+1.15f;
    // Solve dot(p-cam, up) / dot(p-cam, forward) == target vertical angle.
    const float denom=b.up.y-y*b.forward.y;
    if(std::abs(denom)>.15f)p.y+=std::clamp((y*dot(p-cam,b.forward)-dot(p-cam,b.up))/denom,-2.0f,2.0f);
    auto local=cameraLocal(b,p-cam);
    if(local.z<.55f||std::abs(local.x)>local.z*.49f||std::abs(local.y)>local.z*.33f)
        return cam+cameraWorld(b,{std::clamp(x,-.38f,.38f)*distance,std::clamp(y,-.28f,.23f)*distance,distance});
    return p;
}
// Genuine player-space placement. Never project a far-side word onto the
// near-side screen plane. A new cue rotates the world sector deterministically.
inline Vec3 spatialLyricAnchor(Pose view,int mode,size_t index,size_t count,uint64_t seed,float radius,float height,float range,float arc){
    const auto slot=lm_lyrics_placement::spatialSlot(lm_lyrics_placement::layout(mode),index,count,seed,arc);
    const float d=lm_lyrics_placement::boundedRadius(radius,slot.radial);
    return view.position+Vec3{-std::sin(slot.angle)*d,height+range*slot.vertical,std::cos(slot.angle)*d};
}
inline float trackingYaw(Pose view,Vec3 cam){
    const auto offset=view.position+Vec3{0,1.6f,0}-cam;
    if(magnitude2(offset)<=6.25f||offset.x*offset.x+offset.z*offset.z<.0001f)return view.yaw;
    return std::atan2(-offset.x,offset.z)*57.2957795f;
}
inline Vec3 advancedAnchor(Pose view,Vec3 cam,Vec3 base,size_t index,size_t count,float spacing,int mode,uint64_t seed,bool thirdPerson){
    using namespace lm_lyrics_placement;
    const auto selected=layout(mode);
    if(selected==Layout::Legacy)return base;
    auto fitHeight=[&](Vec3 p){
        const float horizontal=std::hypot(p.x-cam.x,p.z-cam.z);
        const float span=std::clamp(horizontal*.30f,.26f,1.15f);
        p.y=std::clamp(p.y,cam.y-span,cam.y+span*.75f);return p;
    };
    const float radians=view.yaw*.01745329251994f;
    const Vec3 forward=thirdPerson?normalized({view.position.x-cam.x,0,view.position.z-cam.z}):Vec3{-std::sin(radians),0,std::cos(radians)};
    const Vec3 right=normalized({forward.z,0,-forward.x});
    const float distance=float(thirdPerson?distanceTenthsThird():distanceTenthsFor(0))*.1f;
    // Orbit is spatially circular, while Arc is restricted to a front-facing fan.
    if(selected==Layout::Orbit){
        const float phase=float(index)/float(std::max<size_t>(1,count))*6.2831853f+radians;
        return fitHeight(view.position+Vec3{std::sin(phase)*distance,float(thirdPerson?otherHeightTenths.load():lyricHeightTenths.load())*.1f+.4f,std::cos(phase)*distance});
    }
    const float fov=float(thirdPerson?std::min(otherArcSpread.load(),140):lyricScatterFov.load());
    const auto o=offset(selected,int(index),int(count),spacing,fov,seed,lyricSmartDepth.load());
    Vec3 center=selected==Layout::Scatter||selected==Layout::Cinematic?base:
        view.position+forward*distance+Vec3{0,float(thirdPerson?otherHeightTenths.load():lyricHeightTenths.load())*.1f+.9f,0};
    if(selected==Layout::Ground)center.y=view.position.y+.04f; // feet-relative, no terrain raycast
    return fitHeight(center+right*o.right+Vec3{0,o.up,0}+forward*o.depth);
}
struct ColorGuard{
    float* holder;std::array<float,4> saved;
    explicit ColorGuard(float* p):holder(p){std::memcpy(saved.data(),p,16);for(int i=0;i<4;++i)p[i]=1.f;}
    ~ColorGuard(){std::memcpy(holder,saved.data(),16);}
};
// Separate local-only pass: no entities, block lookups, shader or world writes.
inline void renderAmbient(void* renderer,void* ctx,const Pose& view,int64_t now){
 // Beta7: a shown/leaving/preview special scene renders even when
 // Ambient Environment is off; the special master toggle is the
 // sole gate for song scenes (preview already bypassed ambient).
 if((!ambientEnvironment.load()&&!specialRenderWanted.load())||!installed.load(std::memory_order_acquire)||!profile||!valid(renderer)||!valid(ctx))return;
 if(!view.world||!view.time||now-view.time>1500)return;
 if(native26703Active.load(std::memory_order_relaxed)&&!currentPose26703(view,now))return;
 auto* rp=read<void*>(renderer,profile->rendererPlayer);auto* tess=read<void*>(ctx,profile->tessellator);auto* colors=read<float*>(ctx,0x30);
 if(!valid(rp)||!valid(tess)||!valid(colors))return;
 const Vec3 cam=read<Vec3>(rp,profile->camera);
 if(!std::isfinite(cam.x)||!std::isfinite(cam.y)||!std::isfinite(cam.z)||magnitude2(cam-view.position)>1024.f)return;
 resolveMaterial(now);if(!material)return;
 struct Field{lyra_ground::Pulses groundPulses{};lyra_ground::Anchor<Vec3> groundAnchor{};std::array<float,4> groundLayerFade{};float groundGlowFade=0;int lastGroundMode=-1;lyra_living::EnvironmentLatch livingEnvironment{};lyra_living::Profile livingProfile{};lyra_music_signal::Sample lastMusic{};lyra_atmosphere::TrackTransition trackTransition{};lyra_atmosphere::ShotBlend shotBlend{};lyra_atmosphere::TravelDetail travelDetail{};lyra_atmosphere::Director atmosphere;float atmosphereBuild=0.f,groundClock=0.f,trailPhase=0.f,trailMix=0.f;int atmospherePosition=-1;lyra_atmosphere::Waves beatWaves;lyra_music::Response reactive;lyra_music::SceneDirector musicDirector;std::array<lyra_ambient::Particle,760> p{};std::array<lyra_ambient::Particle,1440> newEnvP{};float lightningAge=9.f,lightningWait=3.f,intensitySmooth=-1.f;std::array<lm_lyrics_fx::Color,3> colors{};lyra_sky::Transition palette{};lyra_sky::Palette rawPalette=lyra_sky::fallback,gradedPalette=lyra_sky::fallback;std::array<int,4> paletteSettings{-1,-1,-1,-1};std::array<lyra_sky::Palette,7> effectPalettes{};lyra_sky::Palette particlePalette{};std::array<float,5> celestialFade{},celestialCount{},celestialClock{};std::array<float,6> nebulaVisibility{};std::array<lyra_sky::Placement,5> placement{};float cineAmbientGain=1.f,skyGain=1.f,waveTime=0.f,skyHeight=1.f,auroraBase=18.f;float beat=0,mid=0,groundBeat=0,detailBlend=0,countBlend=0,flightShape=0,autoDwell=0;int pendingAuto=7;lyra_ambient::FramePressure framePressure;lyra_ambient::SpatialMotion<Vec3> motion;lyra_ambient::RibbonAnchor<Vec3> ribbon;lyra_ambient::AuroraFollow<Vec3> auroraFollow;lyra_ambient::GroundGate gate;lm_native_flight::GlideLatch glideLatch;lyra_sky::AtmosphereDirector director;lyra_sky::GroundFollow groundFollow;uintptr_t world=0,player=0,renderer=0;uint64_t epoch=0;int64_t last=0,poseTime=0;Vec3 prev{},lastPose{},velocity{},targetVelocity{};float t=0,frame=16.7f,alpha=0,energy=0,bass=0,treble=0,onset=0,recovery=0,groundAlpha=1;int count=0,tier=0,style=7,autoStyle=7;float styleFade=1.f,radius=0,height=0,auroraField=0,vocalGain=1.f;lyra_cine_lyrics::SeasonFade seasonFade;Vec3 fieldCenter{},lastSkyTarget{};std::array<float,12> bands{};lyra_special::AnchorState spAnchorShown{},spAnchorLeaving{};int spAnchorShownIdx=-2,spAnchorLeavingIdx=-2;};
 static thread_local Field f;
 const uint64_t ep=ambientEpoch.load();
 const bool stabilize=ambientEnvironmentStable.load()!=0;
 const bool reset=f.world!=view.world||f.player!=view.player||f.epoch!=ep||now<f.last||now-f.last>5000||(!stabilize&&(f.renderer!=reinterpret_cast<uintptr_t>(rp)||now-f.last>1500||lyra_ambient::poseJump(view.position-f.prev,view.time-f.poseTime)));
 const bool motionReset=reset||(stabilize?lyra_ambient::visualDiscontinuity(view.position-f.prev,view.time-f.poseTime):lyra_ambient::poseJump(view.position-f.prev,view.time-f.poseTime))||now-f.last>1500;
 const float dt=reset?0.f:std::clamp(float(now-f.last)*.001f,0.f,.2f);
 if(reset){f=Field{};f.world=view.world;f.player=view.player;f.renderer=reinterpret_cast<uintptr_t>(rp);f.epoch=ep;{std::unique_lock lock(ambientPaletteMutex,std::try_to_lock);if(lock)f.rawPalette=ambientTargetPalette;f.gradedPalette=lyra_sky::grade(f.rawPalette,ambientColorMode.load(),ambientVibrancy.load()*.01f,ambientSaturation.load()*.01f,ambientBrightness.load()*.01f);f.palette.update(f.gradedPalette,0.f,4.f);f.colors=f.palette.current;}}
 if(motionReset&&!reset){
  f.motion={};f.count=0;f.groundFollow={};f.gate={};f.groundAnchor={};f.groundPulses={};
  // Re-anchor only translation on an actual discontinuity. Retain the fixed
  // sky altitude, clock, palette and existing fade state for the same world.
  const float anchorY=f.auroraFollow.ready?f.auroraFollow.center.y:view.position.y;
  f.auroraFollow.center={view.position.x,anchorY,view.position.z};f.auroraFollow.ready=true;
  f.ribbon.current=f.ribbon.previous=f.auroraFollow.center;f.ribbon.blend=1.f;f.ribbon.ready=true;
 }
 f.renderer=reinterpret_cast<uintptr_t>(rp);
 f.motion.update(view.position,view.time,now,dt,motionReset);
 f.velocity=f.motion.velocity;f.fieldCenter=ambientMotionStabilizer.load()?f.motion.center:view.position;
 f.last=now;f.prev=view.position;f.poseTime=view.time;f.t+=dt;
 if(dt>0)f.frame+=(dt*1000.f-f.frame)*lyra_ambient::response(dt,.5f);
 // Keep a brief confirmed glide through transient false ticks; landing
 // and stale/unknown native state still release the latch immediately.
 const bool flightKnown=view.nativeFlight&&now>=view.time&&now-view.time<=350;
 const bool glide=f.glideLatch.update(flightKnown,view.gliding,view.onGround,view.time,now);
 const bool water=view.waterKnown&&view.inWater;
 if(reset&&((water&&ambientGroundHideWater.load())||(glide&&ambientGroundHideGlide.load()))){f.gate.hidden=true;f.gate.alpha=0.f;}
 f.groundAlpha=f.gate.update(water,glide,view.nativeFlight&&view.onGround,view.nativeFlight,f.velocity.y,std::sqrt(magnitude2(f.velocity)),ambientGroundHideWater.load(),ambientGroundHideGlide.load(),ambientGroundHideFlight.load(),ambientFlightAura.load(),dt);
 const bool flight=glide||f.gate.air>1.15f;
 f.flightShape=lyra_ambient::approach(f.flightShape,flight&&ambientFlightAura.load()?1.f:0.f,dt,.55f);
 f.alpha=lyra_ambient::visibility(f.alpha,ambientPlaying.load(),dt);
 if(f.alpha<.005f&&!ambientPlaying.load()&&!specialRenderWanted.load()){f.count=0;lyra_newenv::activeParticles=0;return;}
 const int musicMode=ambientMusicMode.load();
 const bool trackChanged=f.trackTransition.changed(ambientTrackKey.load());
 if(trackChanged){f.reactive={};f.musicDirector={};f.groundBeat=0.f;f.bands={};}
 lyra_music_signal::shared.tryRead(f.lastMusic);
 const auto music=f.lastMusic;
 const bool fresh=ambientReactivity.load()&&musicMode!=0&&ambientPlaying.load()&&audioSpectrumReady.load()&&music.fresh(uint64_t(now));
 const float smoothing=lyra_ambient::response(dt,.12f);
 f.reactive.update({music.bass,music.mid,music.treble,music.onset,music.energy,music.serial,fresh},dt,musicMode,ambientMusicStrength.load(),ambientMusicSensitivity.load(),ambientMusicSmoothing.load());
 f.bass=f.reactive.bass;f.mid=f.reactive.mid;f.treble=f.reactive.treble;f.onset=f.reactive.onset;f.energy=f.reactive.energy;f.beat=f.reactive.beat;
 std::array<float,7> reaction{};std::array<int,7> effectControls{};
 for(size_t i=0;i<reaction.size();++i){effectControls[i]=std::clamp(ambientMusicEffect[i].load(),0,100);reaction[i]=f.reactive.effect(unsigned(i),effectControls[i],musicMode);}
 f.groundBeat+=(std::clamp((.54f*f.beat+.36f*f.bass+.10f*f.mid)*ambientMusicEffect[6].load()*.01f,0.f,1.f)-f.groundBeat)*lyra_ambient::response(dt,.085f);
 const float bass=f.bass,treble=f.treble;
 f.musicDirector.update(fresh,f.reactive.analysisEnergy,dt,musicMode);
 const float directorGain=1.f+(f.musicDirector.gain-1.f)*ambientMusicStrength.load()*.01f;
 {std::unique_lock lock(audioVisualMutex,std::try_to_lock);if(!fresh){for(auto& b:f.bands)b+=(0.f-b)*smoothing;}else if(lock){for(size_t i=0;i<f.bands.size();++i)f.bands[i]+=((audioVisualSignal.valid?std::clamp(audioVisualSignal.bands[i]*ambientMusicStrength.load()*.01f*ambientMusicEffect[6].load()*.01f,0.f,1.f):0.f)-f.bands[i])*smoothing;}}
 const auto cinematic=lyra_camera::view();

 const bool sharedCinematic=cinematic.valid&&lyra_camera::get("cineVisualSync");
 lyra_cine_smart::Cue atmosphereCue=sharedCinematic?cinematic.cue:lyra_cine_smart::Cue{};
 const int atmosphereVocal=ambientVocal.load();
 if(!sharedCinematic){
  atmosphereCue.elapsed=ambientSongPosition.load();atmosphereCue.trackDuration=ambientSongDuration.load();
  atmosphereCue.timed=atmosphereVocal>=0;atmosphereCue.vocal=atmosphereVocal==1;
  atmosphereCue.audioValid=fresh;atmosphereCue.energy=fresh?music.energy:0.f;atmosphereCue.onset=fresh?music.onset:0.f;
  atmosphereCue.futureEnergy=fresh?music.futureEnergy:-1.f;
 }else if(!fresh){atmosphereCue.audioValid=false;atmosphereCue.energy=atmosphereCue.onset=0.f;atmosphereCue.futureEnergy=-1.f;}
 const bool atmosphereEnabled=ambientAtmosphereDirector.load()&&ambientReactivity.load()&&musicMode!=0&&ambientPlaying.load()&&(fresh||atmosphereCue.timed);
 const int atmosphereStrength=std::clamp(ambientAtmosphereStrength.load()*ambientMusicStrength.load()/100,0,200);
 const bool timelineReset=reset||trackChanged||lyra_atmosphere::timelineJump(f.atmospherePosition,atmosphereCue.elapsed);
 const float trackGain=f.trackTransition.update(dt);
 f.atmospherePosition=atmosphereCue.elapsed;
 const auto look=f.atmosphere.update(atmosphereCue,atmosphereStrength,atmosphereEnabled,dt,timelineReset,trackChanged);
 const float auroraGain=lyra_atmosphere::effectGain(look.aurora,effectControls[0]),nebulaGain=lyra_atmosphere::effectGain(look.nebula,effectControls[1]);
 const float groundGain=lyra_atmosphere::effectGain(look.ground,effectControls[6]);
 const float buildTarget=atmosphereEnabled?lyra_atmosphere::anticipation(atmosphereCue)*atmosphereStrength*.01f:0.f;
 f.atmosphereBuild=timelineReset?0.f:f.atmosphereBuild+(buildTarget-f.atmosphereBuild)*lyra_ambient::response(dt,.40f);
 const int selected=ambientStyle.load();
 const auto cover=f.colors[2];
 const int coverChoice=lyra_ambient::coverStyle(cover[0],cover[1],cover[2],.4f);
 f.autoStyle=lyra_music::autoStyle(f.autoStyle,coverChoice,f.reactive.analysisEnergy,fresh&&ambientMusicStrength.load()>0);
 // Auto needs a sustained choice before changing, not one frame of color/beat noise.
 if(reset){f.pendingAuto=f.autoStyle;f.autoDwell=.4f;}
 if(f.pendingAuto!=f.autoStyle){f.pendingAuto=f.autoStyle;f.autoDwell=0.f;}else f.autoDwell=std::min(.4f,f.autoDwell+dt);
 const int wantedStyle=selected==0?(f.autoDwell>=.4f?f.pendingAuto:f.style):lyra_ambient::style(selected,f.energy);
 if(reset){f.style=wantedStyle;f.styleFade=1.f;}
 if(f.style!=wantedStyle){f.styleFade=std::max(0.f,f.styleFade-dt*3.f);if(f.styleFade<=0.f)f.style=wantedStyle;}else f.styleFade=std::min(1.f,f.styleFade+dt*2.5f);
 const int style=f.style;
 const int quality=lm_lyrics_fx::qualityTier(lyricQualityProfile.load(),lyricFxQuality.load());
 const bool adaptiveBudget=globalAdaptivePerformance.load();
 const int framePenalty=f.framePressure.update(f.frame,quality,dt,adaptiveBudget);
 const auto target=lyra_ambient::budget(quality,adaptiveBudget?effectivePressure():0,framePenalty?43.f:0.f);
 const int wanted=target.count==560?3:target.count==400?2:target.count==160?1:0;
 f.tier=reset||!ambientSmoothQuality.load()?wanted:lyra_ambient::adaptiveTier(f.tier,wanted,f.recovery,dt);
 f.detailBlend=reset?std::min(1.f,float(f.tier)/2.f):lyra_ambient::approach(f.detailBlend,std::min(1.f,float(f.tier)/2.f),dt,.65f);
 auto budget=lyra_ambient::budget(f.tier,0,0.f);
 budget.count=std::max(1,budget.count*std::clamp(ambientDensity.load(),10,100)/100);
 // Beta12 Ultra environment: higher particle budget, trimmed first by
 // the frame-pressure guard (before any lyric quality is touched).
 const bool ultraEnv=ultraVisuals();
 const auto ultraGuard=lyra_ultra::guard(ultraEnv,std::max(effectivePressure(),framePenalty),f.frame);
 if(ultraEnv)budget.count=lyra_ultra::ambientParticleWant(budget.count,true,ultraGuard,int(f.p.size()));
 f.countBlend=reset?float(budget.count):lyra_ambient::recoverCount(f.countBlend,budget.count,dt,ambientSmoothQuality.load());
 budget.count=std::max(1,int(f.countBlend));
 budget.radius*=std::clamp(ambientRadius.load(),25,100)*.01f;budget.height*=std::clamp(ambientSpread.load(),25,100)*.01f;
 // Never expand past quality limits; ease expansion and immediately honor pressure reductions.
 f.radius=reset?budget.radius:std::min(budget.radius,f.radius+(budget.radius-f.radius)*lyra_ambient::response(dt,.7f));
 f.height=reset?budget.height:std::min(budget.height,f.height+(budget.height-f.height)*lyra_ambient::response(dt,.7f));
 budget.radius=std::max(.1f,f.radius);budget.height=std::max(.1f,f.height);
 {
  bool dirty=false;
  {std::unique_lock lock(ambientPaletteMutex,std::try_to_lock);if(lock&&f.rawPalette!=ambientTargetPalette){f.rawPalette=ambientTargetPalette;dirty=true;}}
  const std::array<int,4> settings{ambientColorMode.load(),ambientVibrancy.load(),ambientSaturation.load(),ambientBrightness.load()};
  if(dirty||f.paletteSettings!=settings){
   f.paletteSettings=settings;
   f.gradedPalette=lyra_sky::grade(f.rawPalette,settings[0],settings[1]*.01f,settings[2]*.01f,settings[3]*.01f);
  }
  f.palette.update(f.gradedPalette,dt,float(ambientColorSeconds.load()));f.colors=f.palette.current;
 }
 // Calendar state is sampled infrequently and never persists user preferences.
 const auto calendar=seasonClock();
 f.seasonFade.update(calendar.kind,dt);
 const int seasonal=f.seasonFade.kind;
 constexpr lyra_sky::Palette winter{{{.16f,.79f,.47f},{1.f,.31f,.24f},{.84f,.95f,1.f}}};
 constexpr lyra_sky::Palette celebration{{{1.f,.68f,.18f},{.42f,.68f,1.f},{.90f,.52f,.85f}}};
 for(size_t i=0;i<f.effectPalettes.size();++i){
  const int colorMode=ambientEffectColor[i].load();
  auto palette=lyra_sky::effectPalette(f.colors,colorMode);
  if(colorMode==0&&ambientColorMode.load()==0)palette=lyra_sky::harmonicPalette(palette,unsigned(i),lyra_atmosphere::effectAmount(look.palette,effectControls[i]),f.atmosphereBuild);
  if(i==0&&seasonal)for(size_t k=0;k<palette.size();++k)palette[k]=lyra_sky::blend(palette[k],(seasonal==1?winter:celebration)[k],.72f*f.seasonFade.mix);
  lyra_sky::smoothEffectPalette(f.effectPalettes[i],palette,dt,reset);
 }
 const auto particlePalette=ambientColorMode.load()==0?lyra_sky::harmonicPalette(f.colors,7,look.palette,f.atmosphereBuild):f.colors;
 lyra_sky::smoothEffectPalette(f.particlePalette,particlePalette,dt,reset);
 bool native=false;auto basis=checkedCameraBasis(rp,cameraBasis(view,cam),native);(void)native;
 Vec3 visualCam=cam;
 if(cinematic.valid){
  const Vec3 p{cinematic.x,cinematic.y,cinematic.z},fwd{cinematic.fx,cinematic.fy,cinematic.fz},up{cinematic.ux,cinematic.uy,cinematic.uz};
  if(magnitude2(p-cam)<100.f&&magnitude2(fwd)>.9f&&magnitude2(fwd)<1.1f&&magnitude2(up)>.9f&&magnitude2(up)<1.1f&&std::abs(dot(fwd,up))<.05f){visualCam=p;basis={fwd,normalized(cross(fwd,up)),up};}
 }
 struct Quad{Vec3 a,b,c,d;lm_lyrics_fx::Color rgb,rgbTop;std::array<float,4> alpha;};
 static thread_local std::array<Quad,3600> quads{};size_t count=0;
 // Beta14 diagnostics: cache totals snapshot; deltas + quad/culled counts are
 // published once at the ambientDiagnosticBudget store below.
 const auto beta14CacheStart=lyra_newenv::renderCacheStats();int beta14Culled=0;
 const bool auraStyle=ambientAuroraEnabled.load()&&(style==4||style==7||(style==8&&ambientAurora.load()));
 const bool stable=ambientAuroraStabilizer.load(),continuity=stable&&ambientAuroraContinuity.load();
 // Aurora radius is independent from particle radius and runtime pressure.
 const float wantedField=50.f*std::clamp(ambientAuroraRadius.load(),25,400)*.01f;
 f.auroraField=reset?wantedField:f.auroraField+(wantedField-f.auroraField)*lyra_ambient::response(dt,.8f);
 const float horizontalSpeed=std::hypot(f.velocity.x,f.velocity.z);
 const float lead=std::min(.24f,f.auroraField*.22f/std::max(1.f,horizontalSpeed));
 const Vec3 skyTarget=f.fieldCenter+Vec3{f.velocity.x*lead,0,f.velocity.z*lead};
 Vec3 skyCenter=f.auroraFollow.update(skyTarget,dt,ambientAuroraStabilizer.load()?horizontalSpeed:0.f);
 if(!ambientSkyAltitude.load())skyCenter.y=f.fieldCenter.y;
 f.waveTime+=dt*ambientAuroraSpeed.load()*.01f*(1.f+.45f*reaction[0])*lyra_atmosphere::effectGain(look.flow,effectControls[0]);
 f.auroraBase=reset?float(ambientAuroraAltitude.load()):f.auroraBase+(ambientAuroraAltitude.load()-f.auroraBase)*lyra_ambient::response(dt,.65f);
 f.skyHeight=reset?ambientAuroraHeight.load()*.01f:f.skyHeight+(ambientAuroraHeight.load()*.01f-f.skyHeight)*lyra_ambient::response(dt,.65f);
 const std::array<lyra_sky::Placement,5> desiredPlacement{lyra_sky::placement(ambientNebulaHeight.load(),ambientNebulaRadius.load(),ambientNebulaSize.load()),lyra_sky::placement(ambientMeteorHeight.load(),ambientMeteorRadius.load(),ambientMeteorSize.load()),lyra_sky::placement(ambientConstellationHeight.load(),ambientConstellationRadius.load(),ambientConstellationSize.load()),lyra_sky::placement(ambientHaloHeight.load(),ambientHaloRadius.load(),ambientHaloSize.load()),lyra_sky::placement(ambientStreamHeight.load(),ambientStreamRadius.load(),ambientStreamSize.load())};
 for(size_t i=0;i<desiredPlacement.size();++i)f.placement[i]=lyra_sky::smoothPlacement(f.placement[i],desiredPlacement[i],dt,reset);
 const auto environment=lm_immersive::snapshot(view.player,view.world);
 const bool livingAdaptive=ambientLivingAdaptive.load();
 const int livingKind=f.livingEnvironment.update(int(environment.terrain.kind),water||(environment.waterKnown&&environment.inWater),livingAdaptive,dt,reset);
 f.livingProfile=lyra_living::blend(f.livingProfile,lyra_living::target(livingKind,false,livingAdaptive),dt,reset);
 f.skyGain=f.director.update(int(environment.terrain.kind),water||(environment.waterKnown&&environment.inWater),ambientSkyEnvironment.load(),dt);
 const std::array<bool,5> enabledSky{ambientNebula.load(),ambientMeteor.load(),ambientConstellation.load(),ambientHalo.load(),ambientStream.load()};
 unsigned skyMask=0;for(size_t i=0;i<enabledSky.size();++i){f.celestialClock[i]=lyra_sky::advanceClock(f.celestialClock[i],dt*lyra_atmosphere::effectClock(unsigned(i),look,reaction[i+1],f.atmosphereBuild,atmosphereEnabled?atmosphereStrength*.01f*ambientMusicEffect[i+1].load()*.01f:0.f),ambientEffectSpeed[i].load());f.celestialFade[i]=lyra_ambient::approach(f.celestialFade[i],enabledSky[i]?std::clamp(ambientEffectMix[i].load(),0,100)*.01f:0.f,dt,.8f);if(f.celestialFade[i]>.008f)skyMask|=1U<<i;}
 f.ribbon.update(skyCenter,f.auroraField*3.f,dt,horizontalSpeed);
 const float ribbonMix=continuity?lyra_ambient::fade(f.ribbon.blend):1.f;
 const auto curtain=lyra_ambient::curtainPlan(f.tier,ambientAuroraMode.load()==1&&continuity&&ribbonMix<.99f,ambientGlow.load());
 const size_t seasonReserve=f.seasonFade.mix>.008f?std::min(curtain.cap/4,size_t(24+f.tier*24)):0;
 const size_t cap=std::min(quads.size(),curtain.cap-seasonReserve);
 const int groundMode=ambientGroundStyle.load();
 const bool groundEnabled=ambientGround.load()&&ambientGroundMix.load()>0;
 const float pulseStrength=std::clamp(ambientGroundBeat.load()*.01f*ambientMusicEffect[6].load()*.01f*ambientMusicStrength.load()*.01f,0.f,1.f);
 f.groundPulses.update(music.onset,pulseStrength,music.serial,dt,timelineReset||motionReset||!groundEnabled||groundMode!=17,fresh);
 if(!groundEnabled||!lyra_ground::modern(groundMode))f.groundAnchor={};
 if(!groundEnabled||f.lastGroundMode!=groundMode){f.groundLayerFade={};f.groundGlowFade=0;f.lastGroundMode=groundMode;}
 const int groundLayers=groundMode==17?std::min(ambientGroundLayers.load(),f.groundPulses.active()):ambientGroundLayers.load();
 size_t groundReserve=0;
 if(groundEnabled&&f.groundAlpha>.008f){
  if(lyra_ground::modern(groundMode)){
   if(groundLayers>0)groundReserve=size_t(lyra_ground::cost(lyra_ground::plan(f.tier,budget.segments,int(cap/2),groundLayers,ambientGroundGlow.load()>0,groundMode)));
  }else groundReserve=std::min(cap/2,size_t(budget.segments)*6);
 }
 const bool realisticAurora=ambientAuroraMode.load()==0;
 size_t ribbonReserve=auraStyle&&f.skyGain>.008f?(realisticAurora?std::min(cap/2,std::max(curtain.reserve,cap/3)):curtain.reserve*size_t(std::clamp(ambientAuroraLayers.load(),1,3))/3):0;
 const bool waveEnabled=ambientBeatWaves.load()&&fresh&&!trackChanged&&ambientMusicStrength.load()>0&&ambientMusicEffect[6].load()>0&&!flight&&!water&&f.groundAlpha>.05f;
 const bool waveGroundKnown=environment.groundKnown&&std::abs(view.position.x-(environment.groundOrigin.x+.5f))<=1.f&&std::abs(view.position.z-(environment.groundOrigin.z+.5f))<=1.f;
 const float waveY=lyra_atmosphere::waveGroundY(f.fieldCenter.y,float(environment.groundY),waveGroundKnown);
 f.beatWaves.update(music.serial,waveEnabled,music.onset,f.fieldCenter.x,waveY,f.fieldCenter.z,dt,timelineReset);
 size_t waveReserve=std::min(cap/5,lyra_atmosphere::activeWaveReserve(f.tier,f.beatWaves));
 f.trailMix=lyra_ambient::approach(f.trailMix,ambientMusicalTrails.load()?1.f:0.f,dt,.8f);
 size_t trailReserve=f.trailMix>.008f?std::min(cap/12,size_t(12+f.tier*18)):0;
 const bool astronomical=(skyMask&4U)&&ambientAstronomyMode.load()==0;
 const auto fairReserve=lyra_astronomy::protectCatalog(cap,{groundReserve,ribbonReserve,waveReserve,trailReserve},astronomical);
 groundReserve=fairReserve.ground;ribbonReserve=fairReserve.ribbon;waveReserve=fairReserve.wave;trailReserve=fairReserve.trail;
 const size_t freeSky=cap-std::min(cap,groundReserve+ribbonReserve+waveReserve+trailReserve);
 const size_t skyReserve=astronomical?lyra_astronomy::skyBudget(f.tier,skyMask,freeSky,true):lyra_sky::celestialReserve(f.tier,skyMask,freeSky);
 size_t limit=cap-std::min(cap,groundReserve+ribbonReserve+skyReserve+waveReserve+trailReserve);
 unsigned observedSky=0;
 struct Cue{float x,y,r,alpha;};std::array<Cue,12> cues{};size_t nCues=0;float visibleCue=0.f;
 if(ambientLyricsProtection.load()&&enabled.load()&&playbackVisualAlpha.load()>.05f&&scene.world==view.world&&scene.player==view.player&&now-lastDraw.load()<250){
  for(const auto& p:scene.panels){if(nCues>=cues.size())break;if(!p.appeared||p.visibleAlpha<.08f)continue;const bool cine=cinematic.valid&&lyra_camera::get("cineLyrics");if(cine&&(p.cineDrawShot!=cinematic.shot||now-p.cineDrawStamp>250||!p.cineDrawStamp))continue;const Vec3 rel=(cine?p.cineDrawAnchor:p.visualAnchor)-visualCam;const float z=dot(rel,basis.forward);if(z>.5f){const float alpha=lyra_music::unit(p.visibleAlpha)*lyra_music::unit(playbackVisualAlpha.load());cues[nCues++]={dot(rel,basis.right)/z,dot(rel,basis.up)/z,std::clamp((cine?p.cineDrawWidth:p.width)/std::max(z,1.f)*.62f,.045f,.48f),alpha};visibleCue=std::max(visibleCue,alpha);}}
 }
 auto protect=[&](Vec3 p){if(!nCues)return 1.f;const Vec3 rel=p-visualCam;const float z=dot(rel,basis.forward);if(z<.5f)return 1.f;const float x=dot(rel,basis.right)/z,y=dot(rel,basis.up)/z;float gain=1;for(size_t i=0;i<nCues;++i){const auto& c=cues[i];const float dx=x-c.x,dy=y-c.y;gain=std::min(gain,lyra_ambient::lyricClearance(std::sqrt(dx*dx+dy*dy),c.r,c.alpha));}return gain;};
 auto emitGradient=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d,lm_lyrics_fx::Color rgb,std::array<float,4> alpha,lm_lyrics_fx::Color rgbTop={-1.f,-1.f,-1.f},bool relative=false,bool faceViewer=false){
  if(count>=limit||count>=quads.size()||*std::max_element(alpha.begin(),alpha.end())<=.008f)return;
   const auto finite=[](Vec3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);};
   if(!finite(a)||!finite(b)||!finite(c)||!finite(d))return;
   for(float v:alpha)if(!std::isfinite(v))return;
  // Reject only quads completely behind the known camera plane. Crossing
  // geometry and the near plane remain for the native renderer to clip.
  const Vec3 eye=relative?visualCam-cam:visualCam;
  if(dot(a-eye,basis.forward)<-.25f&&dot(b-eye,basis.forward)<-.25f&&dot(c-eye,basis.forward)<-.25f&&dot(d-eye,basis.forward)<-.25f)return;
  for(auto& v:alpha)v=std::clamp(v,0.f,1.f);
  // Reverse only winding, not gradient rows. Both viewing sides use one quad.
  if(faceViewer&&lyra_cosmos::reverseForEye(a,b,c,d,eye)){std::swap(a,b);std::swap(c,d);std::swap(alpha[0],alpha[1]);std::swap(alpha[2],alpha[3]);}
  const Vec3 origin=relative?Vec3{}:cam;
  quads[count++]={a-origin,b-origin,c-origin,d-origin,rgb,rgbTop[0]<0.f?rgb:rgbTop,alpha};
 };
 auto emit=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d,lm_lyrics_fx::Color rgb,float alpha){emitGradient(a,b,c,d,rgb,{alpha,alpha,alpha,alpha});};
 auto billboard=[&](Vec3 pos,float size,float aspect,lm_lyrics_fx::Color rgb,float a){const Vec3 r=basis.right*size,u=basis.up*(size*aspect);emit(pos-r-u,pos+r-u,pos+r+u,pos-r+u,rgb,a);};

 // 1.9.9 Beta1 Special Environment. When a catalog song (or studio
 // preview) owns the scene, render ONLY the special scene(s): every
 // other environment (particles, new environments, sky, ground, auto
 // theme, waves, seasonal) is suppressed for this frame without
 // touching stored settings. Lyrics/HUD/hologram are separate passes.
 // Preview renders even when music is stopped (alpha bypass above and
 // in renderHook); a paused catalog song stays held. During restore
 // (leaving only) the fading scene is drawn first and the normal pass
 // continues underneath it, so the previous environment crossfades in.
 {
  lyra_special::Controller ctrl;lyra_special::Settings spSettings;
  bool spPlaying=false;float spProgress=0.f;int spMatched=-1;
  {std::lock_guard lock(specialMutex);
   ctrl=specialState.controller;spSettings=specialState.settings;
   spPlaying=specialState.playing;spProgress=specialState.progress;
   spMatched=specialState.matched;
   if(ctrl.anyShown()||ctrl.forceOffOthers){
    const bool preview=ctrl.preview>=0;
    // Beta10: duration feeds the leaving-freeze snapshot; it is
    // captured only for the shown scene, so a leaving-only frame
    // with the next song's duration cannot overwrite the freeze.
    // Beta11: ordinary preview reads phase/energy from the
    // scrubbed progress; Incursion preview stays .5/floored exact.
    const bool previewOrdinary=preview&&
        !lyra_special::isIncursion(specialState.controller.preview);
    const float previewProg=specialState.controller.previewProgress;
    specialState.controller.update(dt,
        preview?(previewOrdinary?previewProg:.5f):spProgress,
        preview?(previewOrdinary
            ?lyra_special::previewEnergyForProgress(previewProg)
            :std::max(f.energy,.55f)):f.energy,
        preview||spPlaying,
        preview?0.f:float(ambientSongDuration.load())/1000.f);
    ctrl=specialState.controller;specialPublishWantedLocked();
   }
  }
  if(ctrl.shown>=0||ctrl.leaving>=0){
   const bool preview=ctrl.preview>=0;
   const bool both=ctrl.shown>=0&&ctrl.leaving>=0;
   const int sceneBudget=lyra_special::lp::sceneQuadBudget(f.tier);
   // Beta7 Incursion Ultra lock (caller side): shown/leaving/preview
   // Incursion always gets the Ultra cap/budget 3600, never f.tier.
   // Crossfade pool stays <=3600 total special quads (Incursion
   // 2700 + other 900); a leaving-only Incursion shares 1800/1800
   // with the resuming ambient pass, or the full 3600 when Ambient
   // Environment is off (nothing resumes underneath). The 3600
   // tess array bound is preserved by spCap + per-scene emit quota
   // below, even though renderScene also forces 3600 internally.
   const bool incShown=lyra_special::isIncursion(ctrl.shown);
   const bool incLeaving=lyra_special::isIncursion(ctrl.leaving);
   const bool anyIncursion=incShown||incLeaving;
   const bool ambientOn=ambientEnvironment.load();
   const size_t spCap=anyIncursion?size_t(3600):cap;
   const size_t normalLimit=limit;
   int shownBudget=0,leavingBudget=0;
   if(both){
    const int pool=anyIncursion?3600:sceneBudget;
    if(incShown&&!incLeaving){shownBudget=2700;leavingBudget=pool-2700;}
    else if(incLeaving&&!incShown){leavingBudget=2700;shownBudget=pool-2700;}
    else{shownBudget=pool/2;leavingBudget=pool-pool/2;}
   }else if(ctrl.shown>=0){
    shownBudget=incShown?3600:sceneBudget;
   }else{
    leavingBudget=incLeaving?(ambientOn?1800:3600):sceneBudget;
   }
   // Shown scene owns the whole cap; a leaving-only scene shares it
   // with the resuming normal pass (reserves stay mostly intact).
   limit=ctrl.shown>=0?spCap:
       std::max(limit,std::min(spCap,count+size_t(
           incLeaving?leavingBudget:sceneBudget/2)));
   lyra_special::Variant variant=lyra_special::Variant::Normal;
   if(water||(environment.waterKnown&&environment.inWater)||
      environment.terrain.kind==lyra_terrain::Kind::Underwater)
    variant=lyra_special::Variant::Underwater;
   else if(environment.enclosed||
           environment.terrain.kind==lyra_terrain::Kind::Cave)
    variant=lyra_special::Variant::Cave;
   // Beta2 anchor slots: shown/leaving each own a world-locked anchor.
   // On special-to-special transition the leaving scene keeps its anchor
   // and the new scene glides from the old anchor (crossfade + re-anchor).
   if(reset){f.spAnchorShown.reset();f.spAnchorLeaving.reset();
    f.spAnchorShownIdx=f.spAnchorLeavingIdx=-2;}
   if(ctrl.shown!=f.spAnchorShownIdx){
    if(f.spAnchorShownIdx>=0&&ctrl.leaving==f.spAnchorShownIdx){
     f.spAnchorLeaving=f.spAnchorShown;f.spAnchorLeavingIdx=ctrl.leaving;
    }
    if(ctrl.shown>=0&&f.spAnchorShown.ready){
     // keep old anchor pose as glide start; index change re-anchors
    }else if(ctrl.shown<0){f.spAnchorShown.reset();}
    f.spAnchorShownIdx=ctrl.shown;
   }
   if(ctrl.leaving!=f.spAnchorLeavingIdx){
    if(ctrl.leaving<0)f.spAnchorLeaving.reset();
    f.spAnchorLeavingIdx=ctrl.leaving;
   }
   const float spLyricDistance=float(distanceTenthsFor(lyricCurrentView.load()))*.1f;
   // Beta2 lyric+instrument protection in emitSpecial: stronger than the
   // ambient protect() -- wider radius, ~0.18 alpha floor in the lyric
   // area, screen-centre dim, near-plane fade for geometry closer than
   // the lyric plane overlapping a cue. Cues include instrument panels.
   // Beta10: ordinary scenes use the lower lyric floor + HUD-zone
   // dim; Incursion keeps the legacy floors byte-exact.
   bool spProtectOrdinary=false;
   auto protectSpecial=[&](Vec3 p){
    const Vec3 rel=p-visualCam;const float z=dot(rel,basis.forward);
    if(z<.5f)return spProtectOrdinary?.07f:.18f;
    const float x=dot(rel,basis.right)/z,y=dot(rel,basis.up)/z;
    float gain=spProtectOrdinary?lyra_ambient::specialCenterDimOrdinary(x,y)
                                :lyra_ambient::specialCenterDim(x,y);
    float overlap=0.f;
    for(size_t i=0;i<nCues;++i){const auto& c=cues[i];
     const float dx=x-c.x,dy=y-c.y;
     const float d=std::sqrt(dx*dx+dy*dy);
     gain=std::min(gain,spProtectOrdinary
        ?lyra_ambient::specialLyricClearanceOrdinary(d,c.r,c.alpha)
        :lyra_ambient::specialLyricClearance(d,c.r,c.alpha));
     overlap=std::max(overlap,c.alpha*(1.f-lyra_ambient::fade((d-c.r)/std::max(.04f,c.r))));
    }
    gain*=spProtectOrdinary
        ?lyra_ambient::specialNearPlaneFadeOrdinary(z,spLyricDistance,overlap)
        :lyra_ambient::specialNearPlaneFade(z,spLyricDistance,overlap);
    if(spProtectOrdinary)gain*=lyra_ambient::specialHudZoneDim(y);
    if(visibleCue>.05f)gain*=.92f;
    return std::clamp(gain,spProtectOrdinary?.06f:.15f,1.f);
   };
   // Per-scene emit quota: renderScene(Incursion) forces budget
   // 3600 internally, so the caller quota is what guarantees the
   // crossfade split and total special emission <=3600.
   int spQuota=0,spQuotaUsed=0;
   lyra_lowpoly::EmitFn emitSpecial=
    [&](const std::array<lyra_lowpoly::Vec,4>& p,lyra_lowpoly::Color rgb,
        const std::array<float,4>& alpha){
     if(spQuotaUsed>=spQuota)return;
     ++spQuotaUsed;
     // Per-corner gain: large quads crossing the lyric area fade across
     // their surface instead of only by centroid.
     std::array<float,4> guarded{};
     for(size_t i=0;i<4;++i)
      guarded[i]=alpha[i]*protectSpecial({p[i].x,p[i].y,p[i].z});
     emitGradient({p[0].x,p[0].y,p[0].z},{p[1].x,p[1].y,p[1].z},
                  {p[2].x,p[2].y,p[2].z},{p[3].x,p[3].y,p[3].z},
                  {rgb[0],rgb[1],rgb[2]},guarded,rgb,false,true);
    };
   lyra_special::SceneReport spReport;
   auto renderSpecial=[&](int index,float fade,lyra_special::AnchorState& anchorState,
                          int budget,lyra_special::SceneReport* out=nullptr,
                          bool leavingScene=false){
    if(index<0||fade<=.004f)return 0;
    // Beta10 transition freeze: the leaving scene renders with the
    // progress/duration/energy/phase/playing/preview it was last
    // shown with (Controller leaving* snapshot), never the next
    // song's inputs -- skipping near Incursion's ending used to
    // snap its planets back to the tiny intro pair during the
    // 0.6s fade-out. Explicit flag, not index matching: the same
    // scene can be shown and leaving at once on a quick restart.
    const bool frozen=leavingScene&&ctrl.leaving==index;
    const bool scenePreview=frozen?ctrl.leavingPreview:preview;
    lyra_special::SceneParams params;
    params.index=index;params.time=f.t;
    params.beat=scenePreview&&!spPlaying?0.f:f.beat;
    const bool sceneOrdinary=!lyra_special::isIncursion(index);
    params.energy=frozen?ctrl.leavingEnergy:
        preview?(sceneOrdinary
            ?lyra_special::previewEnergyForProgress(ctrl.previewProgress)
            :std::max(f.energy,.55f)):f.energy;
    params.fade=fade;
    params.phaseScale=frozen?ctrl.leavingPhaseScale:ctrl.phaseScaleSmooth;
    // Incursion is Ultra-locked at the caller too, not only inside
    // renderScene: tier 3 regardless of the ambient quality tier.
    params.tier=lyra_special::isIncursion(index)?3:f.tier;
    params.settings=spSettings[index];
    params.eye={visualCam.x,visualCam.y,visualCam.z};
    params.anchor={view.position.x,view.position.y,view.position.z};
    // Beta5: raw camera (not the cinematic visualCam) calibrates the
    // eye offset for the special domain anchor only; view.position
    // itself is never modified.
    params.camera={cam.x,cam.y,cam.z};params.hasCamera=true;
    params.forward={basis.forward.x,basis.forward.y,basis.forward.z};
    params.variant=variant;
    params.budgetOverride=budget;
    params.global=specialGlobalSettings();
    params.anchorState=&anchorState;
    params.dt=dt;
    params.playing=frozen?ctrl.leavingPlaying:spPlaying;
    params.preview=scenePreview;
    params.previewVerse=scenePreview&&
        (frozen?ctrl.leavingPreviewVerse:ctrl.previewVerse);
    // Beta11 scrub progress (ordinary preview only; frozen leaving
    // preview keeps its captured progress, Incursion stays legacy).
    params.previewProgress=scenePreview&&sceneOrdinary
        ?(frozen?ctrl.leavingProgress:ctrl.previewProgress):-1.f;
    spProtectOrdinary=!lyra_special::isIncursion(index);
    params.worldReset=reset;
    params.progress=frozen?ctrl.leavingProgress:
        preview?(sceneOrdinary?ctrl.previewProgress:.5f):spProgress;
    // Beta9: fixed-duration Incursion ending flash. Beta10: the
    // leaving scene keeps its own song's duration, so the flash
    // envelope cannot jump when the next track is shorter/longer.
    params.durationSec=frozen?ctrl.leavingDurationSec:
        preview?0.f:float(ambientSongDuration.load())/1000.f;
    params.bass=f.bass;params.mid=f.mid;params.treble=f.treble;
    params.lyricDistance=spLyricDistance;
    {const float bpm=audioBpm.load();const int64_t pulseAt=beatPulseTime.load();
     if(bpm>30.f&&bpm<240.f&&pulseAt>0&&now>=pulseAt){
      const float period=60000.f/bpm;
      params.beatPhase=std::fmod(float(now-pulseAt),period)/period;
     }}
    {const auto cover=lm_lyrics_fx::fromArgb(lyricCoverColors[2].load());
     params.coverAccent={cover[0],cover[1],cover[2]};params.hasCover=true;}
    spQuota=budget;spQuotaUsed=0;
    spReport=lyra_special::renderScene(params,emitSpecial);
    if(out)*out=spReport;
    return spReport.emitted;
   };
   lyra_special::SceneReport shownReport;bool shownRendered=false;
   int emitted=renderSpecial(ctrl.leaving,ctrl.leavingFade,f.spAnchorLeaving,
                             leavingBudget,nullptr,true);
   if(ctrl.shown>=0&&ctrl.shownFade>.004f){
    emitted+=renderSpecial(ctrl.shown,ctrl.shownFade,f.spAnchorShown,
                           shownBudget,&shownReport);
    shownRendered=true;
   }
   specialDiagIndex=ctrl.shown>=0?ctrl.shown:ctrl.leaving;
   specialDiagQuads=emitted;specialDiagPhase=int(spReport.phase);
   specialDiagSceneAlpha=int(spReport.sceneAlpha*100.f+.5f);
   specialDiagLyricAlpha=int(visibleCue*100.f+.5f);
   specialDiagAnchorDist=int(spReport.playerDistance+.5f);
   specialDiagAnchorX=spReport.anchorPos.x;specialDiagAnchorY=spReport.anchorPos.y;
   specialDiagAnchorZ=spReport.anchorPos.z;
   specialDiagChorus=int(spReport.chorus*100.f+.5f);
   specialDiagDomainX=spReport.domainCenter.x;
   specialDiagDomainY=spReport.domainCenter.y;
   specialDiagDomainZ=spReport.domainCenter.z;
   specialDiagDomainRadius=spReport.domainRadius;
   specialDiagHeroQuads=spReport.heroQuads;
   specialDiagDomainQuads=spReport.domainQuads;
   specialDiagParticleQuads=spReport.particleQuads;
   specialDiagEyeOffset=spReport.eyeOffset;
   specialDiagEyeCalibrated=spReport.eyeCalibrated;
   specialDiagInnerFloorQuads=spReport.innerFloorQuads;
   specialDiagSteppingStoneQuads=spReport.steppingStoneQuads;
   specialDiagQualityTier=spReport.qualityTier;
   specialDiagEffDomainPct=spReport.effectiveDomainRadiusPct;
   specialDiagEffHeroPct=spReport.effectiveHeroDistancePct;
   specialDiagCompClusters=spReport.compositionClusters;
   specialDiagCompSpread=spReport.compositionSpread;
   specialDiagCompBackShare=spReport.compositionBackShare;
   specialDiagCompFocus=spReport.compositionFocus;
   specialDiagHeld=ctrl.shown>=0&&!preview&&!spPlaying&&spMatched>=0;
   // Beta7 diagnostics + cinematic focus. Focus publishes only for
   // a SHOWN song scene (not preview, not leaving-only); anything
   // else publishes inactive so the AFK director eases to neutral.
   {const auto& diagReport=shownRendered?shownReport:spReport;
    specialDiagIncursionUltraLocked=anyIncursion;
    specialDiagEffRadiusM=diagReport.domainRadius;
    specialDiagEffHeroM=diagReport.playerDistance;
    specialDiagBudget=shownBudget+leavingBudget;
    specialDiagSkyEvent=diagReport.skyEvent;
    specialDiagPlanetRadius=diagReport.planetRadius;
    specialDiagPlanetSeparation=diagReport.planetSeparation;
    specialDiagImpact=diagReport.impact;
    specialDiagAngular=diagReport.angularDiameter;
    specialDiagApproach=diagReport.approach;
    specialDiagEnding=diagReport.ending;
    specialDiagFlash=diagReport.flash;
    specialDiagPlanetQuads=diagReport.planetQuads;
    specialDiagSkyQuads=diagReport.skyQuads;
    specialDiagImpactQuads=diagReport.impactQuads;
    specialDiagSurroundingsQuads=diagReport.surroundingsQuads;
    if(shownRendered&&!preview){
     lyra_camera::SpecialFocus focus;
     focus.active=true;focus.incursion=incShown;focus.index=ctrl.shown;
     focus.phase=int(shownReport.phase);
     focus.centerX=shownReport.domainCenter.x;
     focus.centerY=shownReport.domainCenter.y;
     focus.centerZ=shownReport.domainCenter.z;
     focus.heroX=shownReport.anchorPos.x;
     focus.heroY=shownReport.anchorPos.y;
     focus.heroZ=shownReport.anchorPos.z;
     focus.bearing=std::atan2(focus.heroX-focus.centerX,
                              focus.heroZ-focus.centerZ);
     // 1.9.10: the monument sits ON the mega bearing, and the AFK
     // shot table adds that bearing as azimuthOffset -- publish
     // the locked world bearing so it is not counted twice.
     if(!incShown&&ctrl.shown>=0&&ctrl.shown<30)
      focus.bearing-=lyra_special::worldDescriptor(ctrl.shown).bearing;
     focus.heroDistance=shownReport.playerDistance;
     focus.domainRadius=shownReport.domainRadius;
     focus.chorus=shownReport.chorus;
     // Beta9 Incursion AFK: frame the dynamic collision/wreck point
     // (anchorPos follows the timeline: far planets -> chorus
     // contact -> ending wreck approaching the player); other scenes
     // keep the hero point. progress/approach/ending/flash drive the
     // dramatic choreography in specialFraming.
     focus.progress=std::clamp(spProgress,0.f,1.f);
     focus.approach=shownReport.approach;
     focus.ending=shownReport.ending;
     focus.flash=shownReport.flash;
     if(incShown){
      focus.collisionX=focus.heroX;
      focus.collisionY=focus.heroY;
      focus.collisionZ=focus.heroZ;
      const float phaseBase=focus.phase==2?.55f:focus.phase==1?.18f:
          focus.phase==3?.12f:focus.phase==4?.05f:.08f;
      focus.impact=std::clamp(std::max(shownReport.impact,phaseBase)+shownReport.chorus*.45f+
          std::clamp(f.beat,0.f,1.f)*.15f+
          (focus.phase==2?std::clamp(spProgress,0.f,1.f)*.10f:0.f),
          0.f,1.f);
     }else{
      focus.collisionX=focus.heroX;focus.collisionY=focus.heroY;
      focus.collisionZ=focus.heroZ;
      focus.impact=std::clamp(shownReport.chorus,0.f,1.f);
     }
     lyra_camera::publishSpecialFocus(focus);
    }else lyra_camera::publishSpecialFocus({});
   }
   if(ctrl.shown>=0||!ambientOn){
    // Ambient off + leaving-only also flushes here: no normal pass
    // resumes underneath, the master toggle is the sole gate.
    // Older environments: ease their fades/reactions down while
    // suppressed so restore crossfades in from silence instead of
    // popping back with a stale beat ring (bounded 1.9.9 improvement).
    for(int e=0;e<lyra_newenv::kCount;++e){
     lyra_newenv::fadeStep(e,false,dt);lyra_newenv::reactionDecay(e,dt);
    }
    lyra_newenv::activeParticles=0;
    ambientDiagnosticBudget=(unsigned(spCap)<<16)|unsigned(count);
    ambientDiagnosticSky=0;ambientDiagnosticScene=int(f.musicDirector.current);
    ambientDiagnosticStamp=now;
    if(!count)return;
    ColorGuard guard(colors);
    nativeTrace26703(44,"tessellator begin");tessBegin(tess,nullptr,1,int(count*4),0);nativeTrace26703(45,"tessellator returned");
    {float lastAlpha=-1.f;lm_lyrics_fx::Color lastRgb{-1.f,-1.f,-1.f};
    for(size_t i=0;i<count;++i){const auto& q=quads[i];const std::array<Vec3,4> points{q.a,q.b,q.c,q.d};for(size_t j=0;j<4;++j){const auto& rgb=j<2?q.rgb:q.rgbTop;if(q.alpha[j]!=lastAlpha||rgb!=lastRgb){lastAlpha=q.alpha[j];lastRgb=rgb;tessColor(tess,rgb[0],rgb[1],rgb[2],lastAlpha);}const auto& v=points[j];tessVertex(tess,v.x,v.y,v.z);}}}
    alignas(8) char texture[0x58]{};nativeTrace26703(46,"mesh begin");renderMesh(ctx,tess,&material,texture);nativeTrace26703(47,"mesh returned");
    return;
   }
   // Leaving only (ambient on): normal pass resumes, but only up
   // to its own pre-special limit -- the Incursion 1800 share must
   // not let a low-tier ambient pass fill the tess array. When the
   // leaving scene already exceeds that limit, ambient waits out
   // the short fade instead of popping over the cap.
   if(anyIncursion)limit=std::max(normalLimit,std::min(spCap,count));
  }else{
   // Beta10: reset EVERY scene-derived diagnostic, including the
   // Beta9 Incursion sky-event fields this branch used to miss
   // (skyEvent/flash/planet* kept the stale banner alive until
   // the next special scene). Material + eye calibration persist:
   // they are renderer state, not scene state, and the snapshot
   // gate hides diagnostics entirely while no scene is live.
   specialDiagIndex=-1;specialDiagQuads=0;specialDiagHeld=false;
   specialDiagPhase=0;specialDiagSceneAlpha=0;specialDiagLyricAlpha=0;
   specialDiagAnchorDist=0;specialDiagChorus=0;
   specialDiagAnchorX=0.f;specialDiagAnchorY=0.f;specialDiagAnchorZ=0.f;
   specialDiagDomainX=0.f;specialDiagDomainY=0.f;specialDiagDomainZ=0.f;
   specialDiagDomainRadius=0.f;specialDiagHeroQuads=0;
   specialDiagDomainQuads=0;specialDiagParticleQuads=0;
   specialDiagInnerFloorQuads=0;specialDiagSteppingStoneQuads=0;
   specialDiagQualityTier=0;specialDiagEffDomainPct=100;
   specialDiagEffHeroPct=100;
   specialDiagCompClusters=0;specialDiagCompSpread=0.f;
   specialDiagCompBackShare=0.f;specialDiagCompFocus=0.f;
   specialDiagIncursionUltraLocked=false;specialDiagEffRadiusM=0.f;
   specialDiagEffHeroM=0.f;specialDiagBudget=0;
   specialDiagSkyEvent=false;specialDiagPlanetRadius=0.f;
   specialDiagPlanetSeparation=0.f;specialDiagImpact=0.f;
   specialDiagAngular=0.f;specialDiagApproach=0.f;
   specialDiagEnding=0.f;specialDiagFlash=0.f;
   specialDiagPlanetQuads=0;specialDiagSkyQuads=0;
   specialDiagImpactQuads=0;specialDiagSurroundingsQuads=0;
   lyra_camera::publishSpecialFocus({});
  }
 }
 const int vocal=ambientVocal.load();
 const auto phase=lyra_music::songPhase(ambientSongPosition.load(),ambientSongDuration.load(),vocal,ambientPlaying.load());
 const float phaseTarget=lyra_music::phaseGain(phase,fresh?musicMode:0,ambientMusicStrength.load());
 f.vocalGain+=(lyra_music::vocalProtection(phaseTarget,vocal==1&&ambientLyricsProtection.load(),visibleCue)-f.vocalGain)*lyra_ambient::response(dt,.65f);
 const float playbackGain=lyra_ambient::fade(f.alpha);
 const float cineAmbientTarget=cinematic.valid&&lyra_camera::get("cineEnvironmentAware")?(lyra_camera::get("cineVisualSync")&&lyra_camera::get("cineInstrumentDirector")?lyra_cine_type::ambientGain(lyra_cine_type::target(cinematic.cue),visibleCue):1.f-.30f*visibleCue):1.f;
 const float shotStrength=atmosphereEnabled&&cinematic.valid&&lyra_camera::get("cineEnvironmentAware")?atmosphereStrength*.01f:0.f;
 auto shotTarget=lyra_atmosphere::shotLook(cinematic.valid?cinematic.shot:-1,visibleCue,lyra_cine_smart::density(atmosphereCue)/5.f,shotStrength);
 if(shotStrength>0.f&&sharedCinematic&&lyra_camera::get("cineOrchestrate")&&lyra_camera::get("cineDirector")&&lyra_camera::get("cineStyle")==0&&lyra_camera::get("cineAudioAware")){
  // Only visible lyrics (including enabled letterbox text) compete for composition.
  const bool bars=lyra_camera::get("cineBars")!=0;
  const bool lyricSurface=atmosphereCue.hudLyrics&&(bars?lyra_camera::get("cineLetterLyrics")!=0:lyra_camera::get("cineHideHud")==0);
  const auto focus=lyra_cine_adaptive::focus(atmosphereCue,std::max(visibleCue,lyricSurface?.7f:0.f));
  const int adaptivePressure=f.tier==0?2:f.tier==1?1:0;
  const auto style=lyra_cine_adaptive::style(lyra_camera::get("cineMoodStyle"));
  const auto look=lyra_cine_adaptive::target(focus,0.f,lyra_cine_adaptive::scaleStrength(int(shotStrength*100.f),style.environment),adaptivePressure);
  shotTarget.sky*=look.sky;shotTarget.particles*=look.particles;shotTarget.ground*=look.ground;
 }
 const auto shotLook=f.shotBlend.update(shotTarget,dt,reset);
  f.cineAmbientGain+=(cineAmbientTarget-f.cineAmbientGain)*lyra_ambient::response(dt,.6f);
  // Beta7: ease composition intensity (auto-theme/manual preset swaps) over
  // ~0.8s instead of stepping; playbackGain already fades separately.
  {const float want=std::clamp(ambientIntensity.load()*.01f,0.f,1.f);
   f.intensitySmooth=f.intensitySmooth<0.f?want:f.intensitySmooth+(want-f.intensitySmooth)*lyra_ambient::response(dt,.8f);}
  const float baseIntensity=f.intensitySmooth*playbackGain*f.cineAmbientGain*(1.f+(trackGain-1.f)*(ambientAtmosphereDirector.load()&&ambientReactivity.load()&&musicMode!=0?atmosphereStrength*.01f:0.f));
 const float intensity=baseIntensity*f.styleFade*f.vocalGain*directorGain;
 const float speed=std::sqrt(magnitude2(f.velocity));
 // A minimum fade avoids popping on fast particle recycling during glide.
 const float entry=std::clamp(.65f-speed*.009f,.28f,.65f);
 const unsigned custom=(ambientStars.load()?1U:0U)|(ambientPetals.load()?2U:0U)|(ambientFireflies.load()?4U:0U)|(ambientAurora.load()?8U:0U)|(ambientDust.load()?16U:0U)|(ambientSpiritLights.load()?32U:0U);
 const float sizeScale=std::clamp(ambientSize.load(),50,200)*.01f;
 const float motionDetail=f.travelDetail.update(speed,glide,ambientMotionStabilizer.load(),dt,reset);
 const float secondary=lyra_atmosphere::secondaryDetail(motionDetail,f.detailBlend);
 std::array<std::array<lm_lyrics_fx::Color,21>,10> particleColors{};
 std::array<std::array<bool,21>,10> particleColorReady{};
 const float particleSpeed=ambientParticleSpeed.load()*.01f,particleLifetime=ambientParticleLifetime.load()*.01f;
 const bool particleTrails=ambientTrails.load(),particleGlow=ambientGlow.load();
 const auto wind=lyra_living::wind(f.t,f.energy,ambientLivingWind.load()*.01f,f.livingProfile);
 const float livingBeat=std::clamp(ambientLivingBeatGain.load(),.4f,1.5f);
 const std::array<float,10> livingIntensity{1.f,1.f,ambientPetalIntensity.load()*.01f,std::min(1.5f,ambientFireflyIntensity.load()*.01f*livingBeat),1.f,1.f,std::min(1.5f,ambientStardustIntensity.load()*.01f*livingBeat),1.f,1.f,ambientSpiritIntensity.load()*.01f};
 const bool livingStable=ambientMotionStabilizer.load();
 const lyra_living::Motion travelVelocity{f.velocity.x,f.velocity.y,f.velocity.z};
 struct LivingFx{Vec3 pos,h,v,tail;lm_lyrics_fx::Color rgb;float glow=0.f,trail=0.f;int style=0;};
 // Fixed bounded scratch, no heap allocations; base silhouettes get first pass.
 std::array<LivingFx,128> livingFx;
 size_t livingFxCount=0,livingDemand=0;
 const Vec3 particleTail=speed>4.f?normalized(f.velocity)*std::min(4.f,speed*.085f):Vec3{};
 // Beta14: per-index variation is deterministic; table holds Beta13 values.
 static const std::array<float,760> variationTable=[]{
  std::array<float,760> t{};for(size_t k=0;k<t.size();++k)t[k]=lyra_ambient::rand01(uint32_t(k+98));return t;}();
 for(int i=0;i<budget.count;++i){
  const int s=lyra_living::species(style,custom,unsigned(i));
  const bool living=lyra_living::living(s);
  auto& p=f.p[size_t(i)];const float dx=p.x-f.fieldCenter.x,dz=p.z-f.fieldCenter.z;
  if(i>=f.count||p.age>=p.life||dx*dx+dz*dz>budget.radius*budget.radius*1.12f||std::abs(p.y-f.fieldCenter.y)>budget.height+2.f){
   const uint32_t seed=uint32_t(i+1)*73471U;
   // Fireflies in the same group share a spawn neighborhood, but drift,
   // phase, and lifespan vary independently.
   const uint32_t group=s==3?uint32_t(i/(style==3?4:16)+1)*73471U:seed;
   lyra_ambient::spawn(p,group,f.fieldCenter.x,f.fieldCenter.y,f.fieldCenter.z,budget);
   p.life*=particleLifetime*(s==9?1.5f:s==2?1.2f:1.f);
   if(living){
    lyra_living::Motion offset{p.x-f.fieldCenter.x,p.y-f.fieldCenter.y,p.z-f.fieldCenter.z};
    if(s==3){
     const auto jitter=lyra_living::clusterOffset(lyra_ambient::rand01(seed+p.serial),lyra_ambient::rand01(seed+13),lyra_ambient::rand01(seed+17));
     offset.x+=jitter.x;offset.y+=jitter.y;offset.z+=jitter.z;
     p.phase=lyra_living::tau*lyra_ambient::rand01(seed+p.serial*41U);
     p.life*=.78f+.44f*lyra_ambient::rand01(seed+29);
    }
    offset=lyra_living::spawnOffset(offset,travelVelocity,budget.radius,budget.height,livingStable);
    p.x=f.fieldCenter.x+offset.x;p.y=f.fieldCenter.y+offset.y;p.z=f.fieldCenter.z+offset.z;
   }else if(particleTrails)lyra_ambient::leadSpawn(p,f.fieldCenter.x,f.fieldCenter.z,f.velocity.x,f.velocity.z,budget.radius);
  }
  p.age+=dt;
  if(!s)continue;
  const float variation=variationTable[size_t(i)];
  lyra_living::Motion driftVector{};
  if(living){
   driftVector=lyra_living::motion(s,f.t,p.phase,variation,wind,f.livingProfile,f.energy);
   const float flow=particleSpeed*look.flow;
   p.x+=dt*flow*driftVector.x;p.y+=dt*flow*driftVector.y;p.z+=dt*flow*driftVector.z;
  }else{
   const float drift=(s==5?.17f:.08f)*particleSpeed*look.flow;
   p.x+=std::cos(p.phase+f.t*.21f)*dt*drift;p.z+=std::sin(p.phase+f.t*.23f)*dt*drift;
   p.y+=dt*particleSpeed*(.035f+(atmosphereEnabled?lyra_atmosphere::particleLift(p.phase,f.t,treble,f.beat)*atmosphereStrength*.01f:0.f));
  }
  // Advance every particle's lifetime/position, but stop expensive geometry
  // and visibility calculations when the pass has exhausted its quota.
  if(count>=limit||(s==9&&style!=10&&lyra_ambient::rand01(uint32_t(i+561U))>.34f))continue;
  const int ultraLayer=ultraEnv?lyra_ultra::depthLayer(i):1;
  const Vec3 pos=Vec3{p.x,p.y+.15f*std::sin(f.t*.8f+p.phase),p.z}+(ultraEnv?basis.forward*lyra_ultra::layerDepth(ultraLayer):Vec3{});
  const Vec3 rel=pos-visualCam;const float depth=dot(rel,basis.forward);
  const float visibility=lyra_ambient::softView(depth,dot(rel,basis.right),dot(rel,basis.up))*lyra_ambient::fade((std::sqrt(magnitude2(rel))-.65f)/.85f);
  if(visibility<=.001f)continue;
  const float d=std::hypot(pos.x-f.fieldCenter.x,pos.z-f.fieldCenter.z);
  const float twinkle=living?0.f:.58f+.30f*std::sin(f.t*(s==5?3.f:1.2f+.6f*lyra_ambient::rand01(uint32_t(i+777)))+p.phase)+.12f*std::sin(f.t*.73f+p.phase*1.7f);
  const float speciesGain=living?lyra_living::gain(f.livingProfile,s)*livingIntensity[size_t(s)]*lyra_living::pulse(s,f.t,p.phase,f.energy,treble)*lyra_ambient::fade((budget.radius*f.livingProfile.local-d)/std::max(1.f,budget.radius*.20f)):(.4f+.4f*twinkle+.2f*treble);
  const float exitGain=living&&livingStable&&speed>4.f?lyra_living::travelFade({pos.x-f.fieldCenter.x,pos.y-f.fieldCenter.y,pos.z-f.fieldCenter.z},travelVelocity,budget.radius,budget.height,1.f):1.f;
  const float a=intensity*shotLook.particles*look.particles*lyra_ambient::opacity(p,d,budget.radius,entry)*speciesGain*visibility*exitGain*lyra_ambient::verticalFade(pos.y-f.fieldCenter.y,budget.height)*protect(pos)*(ultraEnv?lyra_ultra::layerAlpha(ultraLayer):1.f);
  if(a<=.008f)continue;
  const float size=sizeScale*(.035f+.07f*variation)*(living?lyra_living::size(s,variation,bass):1.f+.45f*bass)*(1.f+std::min(d/50.f,1.f)*.65f)*(ultraEnv?lyra_ultra::layerScale(ultraLayer):1.f);
  const size_t colorStyle=size_t(std::clamp(s,0,9)),colorSlot=size_t(i%21);
  if(!particleColorReady[colorStyle][colorSlot]){particleColors[colorStyle][colorSlot]=lyra_sky::particle(f.particlePalette,s,unsigned(i));particleColorReady[colorStyle][colorSlot]=true;}
  const auto rgb=particleColors[colorStyle][colorSlot];
  // Distinct silhouettes; far particles stay single-quad for mobile fill-rate.
  const float nearGain=lyra_ambient::nearDetail(d,depth);
  const bool detail=f.tier>0&&nearGain>.01f;
  if(living){
   const auto coreStart=count;
   const Vec3 h=basis.right*size,v=basis.up*size;
   if(s==2){
    // A rotating, double-sided petal with a tapered silhouette.
    const float angle=p.phase+lyra_living::phase(f.t,.55f+variation*.35f);
    const Vec3 u=Vec3{std::cos(angle),.42f*std::sin(angle+p.phase),std::sin(angle)}*size*1.75f;
    const Vec3 w=normalized(Vec3{-.32f*std::sin(angle),1.f,.32f*std::cos(angle)})*size*.65f;
    emitGradient(pos-u,pos-w,pos+u,pos+w,rgb,{a*.60f,a,a*.60f,a},rgb,false,true);
   }else{
    // Small diamond core and optional feathered aura, no new texture/material.
    const auto core=lyra_sky::blend(rgb,{1.f,1.f,1.f},s==9?.50f:.3f);
    emitGradient(pos-h,pos-v,pos+h,pos+v,core,{a*.65f,a,a*.65f,a},core,false,true);
   }
   if(count>coreStart&&livingFxCount<livingFx.size()&&detail&&s!=2){
    const float g=particleGlow?a*nearGain*secondary*(s==9?.40f:.23f):0.f;
    const float trail=particleTrails&&f.tier>=2&&i%3==0?a*nearGain*secondary*.4f:0.f;
    if(g>.012f||trail>.008f){
     const Vec3 tail=Vec3{driftVector.x,driftVector.y,driftVector.z}*(s==9?1.9f:1.15f);
     livingFx[livingFxCount++]={pos,h,v,tail,rgb,g,trail,s};
     livingDemand+=(g>.012f?4:0)+(trail>.008f?1:0);
    }
   }
   continue;
  }
  if(s==5){const float angle=p.phase+f.t*1.4f;const Vec3 u=Vec3{std::cos(angle),.28f*std::sin(f.t+p.phase),std::sin(angle)}*size,v=Vec3{-.25f*std::sin(angle),1.f,.25f*std::cos(angle)}*size;emit(pos-u,pos-v,pos+u,pos+v,rgb,a);if(detail&&s==5&&a*.65f*nearGain*secondary>.008f){const Vec3 z=normalized(cross(u,v))*size;emit(pos-u,pos-z,pos+u,pos+z,rgb,a*.65f*nearGain*secondary);emit(pos-v,pos-z,pos+v,pos+z,rgb,a*.5f*nearGain*secondary);}}
  else if(s==4){billboard(pos,size*.45f,3.f,rgb,a*.65f);}
  else {billboard(pos,size,1.f,rgb,a);if(detail&&(s==1||s==7)&&lyra_living::extras(count,limit,size_t(budget.count-i-1),2)&&a*.65f*nearGain*secondary>.008f){billboard(pos,size*.25f,3.f,rgb,a*.65f*nearGain*secondary);billboard(pos,size*1.8f,.14f,rgb,a*.55f*nearGain*secondary);}}
  if(detail&&particleGlow&&(s==1||s==3||s==7)){
   const float glowAlpha=a*.14f*f.detailBlend*nearGain*motionDetail;
   if(glowAlpha>.002f)billboard(pos,size*1.8f,1.f,rgb,glowAlpha);
   if(f.tier==3){const float outer=a*.06f*nearGain*lyra_ambient::fade((motionDetail-.55f)/.45f);
    if(outer>.002f)billboard(pos,size*2.7f,1.f,rgb,outer);}

  }
  if(detail&&particleTrails&&speed>4.f&&i%5==0){const float trailAlpha=a*(.34f+.30f*f.onset)*nearGain*motionDetail*lyra_ambient::fade((speed-4.f)/5.f);if(trailAlpha>.002f){const Vec3 tail=particleTail,side=basis.right*(size*.4f);emit(pos-side,pos+side,pos-tail+side*.2f,pos-tail-side*.2f,rgb,trailAlpha);}}
 }
 // Render complete auras only after base particles; stable pass order gives
 // sparse Spirit Lights first access without borrowing celestial reserves.
 const float fxBudgetGain=lyra_living::detailGain(limit-count,livingDemand);
 for(int priority=0;priority<2;++priority)for(size_t j=0;j<livingFxCount&&count<limit;++j){
  const auto& e=livingFx[j];
  if((e.style==9)!=(priority==0))continue;
  const float g=e.glow*fxBudgetGain,trail=e.trail*fxBudgetGain;
  if(g>.012f&&limit-count>=4){
   const float radius=e.style==9?2.6f:e.style==3?2.3f:1.8f;
   const std::array<Vec3,4> outer{e.pos-e.h*radius,e.pos-e.v*radius,e.pos+e.h*radius,e.pos+e.v*radius};
   for(int k=0;k<4;++k)emitGradient(outer[k],outer[(k+1)%4],e.pos,e.pos,e.rgb,{0.f,0.f,g,g},e.rgb,false,true);
  }
  if(trail>.008f&&count<limit){
   const Vec3 side=e.h*.36f;
   emitGradient(e.pos-side,e.pos+side,e.pos-e.tail+side*.2f,e.pos-e.tail-side*.2f,e.rgb,{trail,trail,0.f,0.f},e.rgb,false,true);
  }
 }

 // Beta6/Beta10 new environments: bounded particle pass on primitives.
 // Beta10 auto-theme (opt-in atomics, default off): Sculk in deep cave,
 // Fireflies on the night surface. No in-game time signal exists, so night
 // uses the cached local clock hour (seasonClock, pinned noon in tests).
 {const auto kind=environment.terrain.kind;
  lyra_newenv::updateAutoTheme({environment.enclosed,
   kind==lyra_terrain::Kind::Open||kind==lyra_terrain::Kind::Covered,
   environment.waterKnown&&environment.inWater,view.position.y,calendar.hour});}
 int newEnvRendered=0;
 // Beta11: decay reaction envelopes of fully-off environments so re-enabling
 // attacks from silence instead of a stale value.
 for(int e=0;e<lyra_newenv::kCount;++e)
  if(!lyra_newenv::enabled(e)&&!lyra_newenv::fading(e))lyra_newenv::reactionDecay(e,dt);
 if(lyra_newenv::anyVisible()&&count<limit){
  const float groundY=f.fieldCenter.y-budget.height*.55f;
  float diagReactionMax=0.f,diagFogMax=0.f;
  bool ultraFogDone=false; // Beta12: one extra slow fog layer per pass
  // Beta11 soft radial disc: centre-fan quads, full alpha at centre, 0 at an
  // irregular rotated rim. Replaces axis-aligned diamonds (plus-sign read).
  // Bounded: discSegments(tier)=5..8 quads per particle.
  // Beta14: rim points come from the seed cache (bit-identical to Beta13's
  // per-frame discPoint/discVertexRadius evaluation); alpha at/below
  // emitGradient's .008 rejection threshold emits nothing, so skip early.
  // Quad count per disc is unchanged: merging fan quads would alter the
  // radial alpha gradient, so it is deliberately not done.
  auto softDiscAxes=[&](Vec3 pos,Vec3 u,Vec3 w,lm_lyrics_fx::Color rgb,float alpha,uint32_t seed){
   if(alpha<=.008f){++beta14Culled;return;}
   const int seg=lyra_newenv::discSegments(f.tier);
   const auto& pts=lyra_newenv::discLocalPoints(seed,seg);
   Vec3 rim[8];
   for(int k=0;k<seg;++k)rim[k]=pos+u*pts[size_t(k)].x+w*pts[size_t(k)].y;
   for(int k=0;k<seg&&count<limit;++k)
    emitGradient(rim[k],rim[(k+1)%seg],pos,pos,rgb,{0.f,0.f,alpha,alpha},rgb,false,true);
  };
  auto softDisc=[&](Vec3 pos,float radius,lm_lyrics_fx::Color rgb,float alpha,uint32_t seed){
   softDiscAxes(pos,basis.right*radius,basis.up*radius,rgb,alpha,seed);
  };
  // Rotated irregular ground patch (never an axis-aligned rectangle).
  auto groundPatch=[&](Vec3 c,float rx,float rz,lm_lyrics_fx::Color rgb,float alpha,uint32_t seed){
   if(alpha<=.008f){++beta14Culled;return;}
   const auto g=lyra_newenv::patchGeometry(seed); // cached Beta13 values
   const Vec3 u{g.cosRot*rx*g.scale1,0.f,g.sinRot*rx*g.scale1};
   const Vec3 w{-g.sinRot*rz*g.scale2,0.f,g.cosRot*rz*g.scale2};
   // Beta14 early cull: rim radius <1.18, so if the centre depth plus that
   // bound is behind emitGradient's plane every fan quad would be rejected.
   if(lyra_newenv::behindPlane(dot(c-visualCam,basis.forward),
       1.18f*(std::abs(dot(u,basis.forward))+std::abs(dot(w,basis.forward))))){
    ++beta14Culled;return;
   }
   softDiscAxes(c,u,w,rgb,alpha,seed);
  };
  // Beta11 layered gradient fog: elliptical disc sized by fogExtent() for the
  // worst-case viewport (no FOV/aspect signal exists in this pass), alpha
  // profile reaching exactly 0 at a rim beyond the screen on every side.
  // Bounded: fogSegments*fogRings <= 24*4=96 quads at the top tier.
  // Beta14: shared ring vertices/alphas are evaluated once per disc instead
  // of per quad corner (unit-circle + profile caches hold Beta13 values).
  // Same quad count/order/alphas: merging fog quads would change the chord
  // geometry and gradient interpolation, so it is deliberately not done.
  auto emitFog=[&](float distance,float upOffset,lm_lyrics_fx::Color rgb,float peak,bool vignette){
   diagFogMax=std::max(diagFogMax,
    lyra_newenv::fogCoverage(distance,lyra_newenv::kFogDesignAspect));
   // Profile peaks at 1, so peak<=.008 means every quad is alpha-rejected.
   if(peak<=.008f){++beta14Culled;return;}
   const auto ext=lyra_newenv::fogExtent(distance);
   const Vec3 center=visualCam+basis.forward*distance+basis.up*upOffset;
   const int seg=lyra_newenv::fogSegments(f.tier),rings=lyra_newenv::fogRings(f.tier);
   const auto& circle=lyra_newenv::unitCircle(seg);
   const auto& profile=lyra_newenv::fogRingProfile(f.tier,vignette);
   Vec3 grid[4][25]; // grid[j-1][k] = ring j vertex k, j in 1..rings
   for(int j=1;j<=rings;++j){
    const float r=float(j)/float(rings);
    for(int k=0;k<=seg;++k)
     grid[j-1][k]=center+basis.right*(ext.halfW*r*circle[size_t(k)].x)
      +basis.up*(ext.halfH*r*circle[size_t(k)].y);
   }
   for(int k=0;k<seg&&count<limit;++k)
    emitGradient(grid[0][k],grid[0][k+1],center,center,rgb,
     {peak*profile[1],peak*profile[1],peak*profile[0],peak*profile[0]},rgb,false,true);
   for(int j=1;j<rings;++j)
    for(int k=0;k<seg&&count<limit;++k)
     emitGradient(grid[j-1][k],grid[j-1][k+1],grid[j][k+1],grid[j][k],rgb,
      {peak*profile[size_t(j)],peak*profile[size_t(j)],
       peak*profile[size_t(j+1)],peak*profile[size_t(j+1)]},rgb,false,true);
  };
  // Beta14: per-(env,index) variation is deterministic; Beta13 values.
  static const std::array<std::array<float,160>,lyra_newenv::kCount> envVariation=[]{
   std::array<std::array<float,160>,lyra_newenv::kCount> t{};
   for(int e=0;e<lyra_newenv::kCount;++e)
    for(int i=0;i<160;++i)t[size_t(e)][size_t(i)]=lyra_newenv::rand01(uint32_t(e*500+i+98));
   return t;}();
  for(int env=0;env<lyra_newenv::kCount&&count<limit;++env){
   const float envFade=lyra_newenv::fadeStep(env,lyra_newenv::enabled(env),dt);
   if(envFade<=.004f)continue;
   const float densityGain=lyra_newenv::reactionStep(env,dt,f.energy,bass,f.onset,f.mid,treble);
   diagReactionMax=std::max(diagReactionMax,lyra_newenv::reactionValue(env));
   const int want=lyra_ultra::envParticleWant(lyra_newenv::particleCount(env,f.tier),ultraEnv,ultraGuard,160);
   const float sizeMul=lyra_newenv::get(env,lyra_newenv::kSize)*.01f;
   const float speedMul=lyra_newenv::get(env,lyra_newenv::kSpeed)*.01f;
   const bool extra=lyra_newenv::get(env,lyra_newenv::kExtra)!=0;
   const auto& reaction=lyra_newenv::reactionState()[size_t(env)];
   const float colorStrength=lyra_newenv::colorReactStrength(env)*lyra_ultra::colorGain(ultraEnv);
   auto shifted=[&](lyra_newenv::Rgb c){
    const auto out=lyra_newenv::reactColor(env,c,reaction.bass.value,
     reaction.mid.value,reaction.treble.value,colorStrength);
    return lm_lyrics_fx::Color{out.r,out.g,out.b};
   };
   const lm_lyrics_fx::Color rgb=shifted(
    lyra_newenv::color(env,lyra_newenv::get(env,lyra_newenv::kColor)));
   const float envAlpha=intensity*.85f*densityGain*envFade;
   if(envAlpha<=.004f)continue;
   // Beta14 hoists: settings/clamps/layer values Beta13 re-read or recomputed
   // per particle; snapshot once per environment per frame (same values).
   const bool reactiveOn=lyra_newenv::get(env,lyra_newenv::kReactive)!=0;
   const float bassReactive=reactiveOn?bass:0.f,midReactive=reactiveOn?f.mid:0.f;
   const float sizeClamp=std::clamp(sizeMul,.25f,2.5f);
   const float alphaMaxMul=lyra_newenv::maxAlphaMultiplier(env,sizeClamp);
   const Vec3 rainDir=normalized(Vec3{(sizeMul-1.f)*.45f,-1.f,0.f});
   std::array<Vec3,3> layerOffset{};std::array<float,3> layerAlphaV{1.f,1.f,1.f},layerScaleV{1.f,1.f,1.f};
   if(ultraEnv)for(int l=0;l<3;++l){
    layerOffset[size_t(l)]=basis.forward*lyra_ultra::layerDepth(l);
    layerAlphaV[size_t(l)]=lyra_ultra::layerAlpha(l);
    layerScaleV[size_t(l)]=lyra_ultra::layerScale(l);
   }
   // Beta12 Ultra: second, slower fog layer behind the Beta11 fog discs.
   // The guard removes it before any lyric quality is reduced.
   if(ultraEnv&&!ultraFogDone&&ultraGuard.fogLayers>0&&count<limit){
    ultraFogDone=true;
    emitFog(6.5f,std::sin(f.t*.07f+float(env)*1.3f)*.35f,rgb,envAlpha*.055f,false);
   }
   // Ground / atmosphere dressing first (few quads, setting-driven).
   if(env==0&&extra){ // Sakura ground petal layer
    for(int i=0;i<14&&count<limit;++i){
     const float a=lyra_newenv::rand01(uint32_t(i*31+7))*6.283f,r=budget.radius*(.25f+.65f*lyra_newenv::rand01(uint32_t(i*17+3)));
     const auto sc=lyra_newenv::angleSinCos(a);
     const Vec3 c{f.fieldCenter.x+sc.c*r,groundY+.03f,f.fieldCenter.z+sc.s*r};
     const float sz=.5f+.5f*lyra_newenv::rand01(uint32_t(i*13+5));
     groundPatch(c,sz,sz*.4f,rgb,envAlpha*.34f,uint32_t(i*31+7));
    }
   }else if(env==1){ // Ocean caustic bands (+ optional blue tint)
    const float caustic=std::clamp(sizeMul,0.f,2.5f);
    for(int i=0;i<10&&count<limit;++i){
     const float ph=f.t*(.25f+.2f*speedMul)+float(i)*1.7f;
     const float r=budget.radius*(.2f+.07f*float(i));
     const Vec3 c{f.fieldCenter.x+std::cos(ph)*r*.6f,groundY+.05f,f.fieldCenter.z+std::sin(ph*1.3f)*r*.6f};
     const float sz=1.2f+1.6f*lyra_newenv::rand01(uint32_t(i*19+2));
     groundPatch(c,sz,sz*.25f,rgb,envAlpha*.28f*caustic*(.8f+.35f*std::sin(ph*2.3f+float(i)*1.9f)),uint32_t(i*19+2)); // Beta10 shimmer
    }
    if(extra&&count<limit)emitFog(3.5f,0.f,rgb,envAlpha*.09f,false); // blue tint
   }else if(env==2){ // Ember ground crack glow (size field = glow intensity)
    const float glow=std::clamp(sizeMul,0.f,2.5f);
    for(int i=0;i<12&&count<limit;++i){
     const float a=lyra_newenv::rand01(uint32_t(i*23+11))*6.283f,r=budget.radius*(.15f+.7f*lyra_newenv::rand01(uint32_t(i*29+4)));
     const auto sc=lyra_newenv::angleSinCos(a);
     const Vec3 c{f.fieldCenter.x+sc.c*r,groundY+.04f,f.fieldCenter.z+sc.s*r};
     const float len=.8f+1.8f*lyra_newenv::rand01(uint32_t(i*7+1)),pulse=.6f+.4f*std::sin(f.t*2.2f+float(i)*2.4f);
     const float crackAlpha=envAlpha*.35f*glow*pulse;
     if(crackAlpha<=.008f){++beta14Culled;continue;}
     const float ww=.06f*lyra_newenv::patchScale(uint32_t(i*23+11),3);
     const auto dc=lyra_newenv::angleSinCos(a+1.2f);
     const Vec3 d{dc.c*len,0.f,dc.s*len},w{-d.z*ww,0.f,d.x*ww};
     if(lyra_newenv::behindPlane(dot(c-visualCam,basis.forward),
         std::abs(dot(d,basis.forward))+std::abs(dot(w,basis.forward)))){
      ++beta14Culled;continue;
     }
     emit(c-d-w,c+d-w,c+d+w,c-d+w,rgb,crackAlpha);
    }
   }else if(env==4&&extra){ // Snow frost vignette: layered rim gradient
    emitFog(2.6f,0.f,rgb,envAlpha*.22f,true);
   }else if(env==6){ // Sculk sensor patches alternating + optional dark fog
    const float glow=std::clamp(sizeMul,0.f,2.5f);
    for(int i=0;i<10&&count<limit;++i){
     const float a=lyra_newenv::rand01(uint32_t(i*37+3))*6.283f,r=budget.radius*(.15f+.7f*lyra_newenv::rand01(uint32_t(i*41+6)));
     const auto sc=lyra_newenv::angleSinCos(a);
     const Vec3 c{f.fieldCenter.x+sc.c*r,groundY+.04f,f.fieldCenter.z+sc.s*r};
     const float sz=.7f+1.1f*lyra_newenv::rand01(uint32_t(i*43+1));
     const float g=lyra_newenv::sensorGlow(f.t,i,speedMul,bassReactive);
     groundPatch(c,sz,sz*.45f,rgb,envAlpha*(.12f+.55f*g)*glow,uint32_t(i*37+3));
    }
    if(extra&&count<limit)emitFog(3.5f,0.f,shifted({.02f,.09f,.10f}),envAlpha*.16f,false); // dark fog
   }else if(env==7){ // End distant stars + optional void fog
    const int stars=f.tier<=0?8:f.tier==1?14:f.tier==2?20:26;
    for(int i=0;i<stars&&count<limit;++i){
     const float a=lyra_newenv::rand01(uint32_t(i*53+9))*6.283f;
     const auto sc=lyra_newenv::angleSinCos(a);
     const Vec3 c{f.fieldCenter.x+sc.c*budget.radius*1.35f,
      f.fieldCenter.y+budget.height*(.1f+.9f*lyra_newenv::rand01(uint32_t(i*59+4))),
      f.fieldCenter.z+sc.s*budget.radius*1.35f};
     const float starSize=.14f*sizeClamp*(0.7f+.6f*lyra_newenv::rand01(uint32_t(i*61+2)));
     const float starAlpha=envAlpha*.55f*lyra_newenv::voidTwinkle(f.t,float(i)*2.39f);
     if(starAlpha<=.008f||lyra_newenv::behindPlane(dot(c-visualCam,basis.forward),
         starSize*(std::abs(dot(basis.right,basis.forward))+std::abs(dot(basis.up,basis.forward))))){
      ++beta14Culled;continue;
     }
     billboard(c,starSize,1.f,lm_lyrics_fx::Color{.92f,.9f,1.f},starAlpha);
    }
    if(extra&&count<limit)emitFog(3.5f,0.f,shifted({.10f,.05f,.18f}),envAlpha*.15f,false); // void fog
   }else if(env==8&&extra){ // Mangrove swamp fog: low wide bands
    for(int i=0;i<6&&count<limit;++i){
     const float ph=f.t*(.06f+.05f*speedMul)+float(i)*2.1f;
     const Vec3 c{f.fieldCenter.x+std::cos(ph)*budget.radius*.45f,groundY+.35f+.25f*float(i%3),f.fieldCenter.z+std::sin(ph*1.2f)*budget.radius*.45f};
     const float sz=2.2f+1.6f*lyra_newenv::rand01(uint32_t(i*67+5));
     groundPatch(c,sz,sz*.3f,shifted({.35f,.75f,.55f}),envAlpha*.15f,uint32_t(i*67+5));
    }
   }else if(env==5&&extra){ // Rain lightning, optionally onset-driven
    f.lightningAge+=dt;f.lightningWait-=dt*(.35f+speedMul);
    const bool strike=f.lightningWait<=0.f||(lyra_newenv::get(env,lyra_newenv::kReactive)&&f.onset>.82f&&f.lightningAge>1.4f);
    if(strike){f.lightningAge=0.f;f.lightningWait=2.5f+5.f*lyra_newenv::rand01(uint32_t(f.t*10.f)+uint32_t(count));}
    const float flash=lyra_newenv::lightning(f.lightningAge);
    if(flash>.01f&&count<limit)
     emitFog(4.f,lyra_newenv::fogExtent(4.f).halfH*.22f,
      shifted({.85f,.9f,1.f}),envAlpha*.42f*flash,false);
   }
   // Beta11 beat ring (Sculk/Ember, Reactive + ColorReact>0): one bounded
   // expanding ground ring per strong bass hit, <=24 quads.
   if(lyra_newenv::beatRingEnv(env)&&reaction.ringAge<lyra_newenv::kRingLife&&count<limit){
    const float q=reaction.ringAge/lyra_newenv::kRingLife;
    const float rr=budget.radius*(.15f+.55f*q),width=(.18f+.30f*q)*lyra_ultra::ringGain(ultraEnv);
    const float ringAlpha=envAlpha*.5f*(1.f-q)*lyra_ultra::ringGain(ultraEnv);
    const int seg=lyra_newenv::fogSegments(f.tier);
    // Beta14: cached unit circle shared by main+echo rings (Beta13 trig per
    // corner per ring); segments wholly behind the camera plane are culled
    // with the exact emitGradient condition, and a ring alpha at/below the
    // .008 threshold (echo is .38x) emits nothing. Same visible quads.
    if(ringAlpha<=.008f){++beta14Culled;}
    else{
     const auto& circle=lyra_newenv::unitCircle(seg);
     auto ring=[&](float radius,float w,float y,float alpha){
      if(alpha<=.008f){++beta14Culled;return;}
      for(int k=0;k<seg&&count<limit;++k){
       const Vec3 c0{f.fieldCenter.x+circle[size_t(k)].x*radius,y,f.fieldCenter.z+circle[size_t(k)].y*radius};
       const Vec3 c1{f.fieldCenter.x+circle[size_t(k+1)].x*radius,y,f.fieldCenter.z+circle[size_t(k+1)].y*radius};
       const Vec3 o0{f.fieldCenter.x+circle[size_t(k)].x*(radius+w),y,f.fieldCenter.z+circle[size_t(k)].y*(radius+w)};
       const Vec3 o1{f.fieldCenter.x+circle[size_t(k+1)].x*(radius+w),y,f.fieldCenter.z+circle[size_t(k+1)].y*(radius+w)};
       if(dot(c0-visualCam,basis.forward)<-.25f&&dot(c1-visualCam,basis.forward)<-.25f
          &&dot(o1-visualCam,basis.forward)<-.25f&&dot(o0-visualCam,basis.forward)<-.25f){
        ++beta14Culled;continue;
       }
       emitGradient(c0,c1,o1,o0,rgb,{alpha,alpha,0.f,0.f},rgb,false,true);
      }
     };
     ring(rr,width,groundY+.06f,ringAlpha);
     // Beta12 Ultra echo ring trailing the main beat ring.
     if(ultraEnv&&ultraGuard.companion&&count<limit)
      ring(rr*.82f,width*.6f,groundY+.05f,ringAlpha*.38f);
    }
   }
   for(int i=0;i<want&&count<limit;++i){
    auto& p=f.newEnvP[size_t(env*160+i)];
    const float dx=p.x-f.fieldCenter.x,dz=p.z-f.fieldCenter.z;
    if(p.age>=p.life||dx*dx+dz*dz>budget.radius*budget.radius*1.15f||std::abs(p.y-f.fieldCenter.y)>budget.height+3.f){
     const uint32_t seed=uint32_t(env*1000+i+1)*73471U;
     lyra_ambient::spawn(p,seed,f.fieldCenter.x,f.fieldCenter.y,f.fieldCenter.z,budget);
     if(env==0||env==4)p.y=f.fieldCenter.y+budget.height*(.4f+.6f*lyra_newenv::rand01(seed+9)); // fall from above
     if(env==1||env==2)p.y=groundY+budget.height*.2f*lyra_newenv::rand01(seed+9); // rise from below
     if(env==5)p.y=f.fieldCenter.y+budget.height*(.6f+.5f*lyra_newenv::rand01(seed+9));
     if(env==6)p.y=groundY+budget.height*.15f*lyra_newenv::rand01(seed+9); // souls rise from sculk
     if(env==8)p.y=groundY+budget.height*(.15f+.55f*lyra_newenv::rand01(seed+9)); // low swamp layer
    }
    p.age+=dt;
    // Beta7 cull: particle well behind camera plane -> skip motion trig,
    // softView/opacity/protect and emit; age still advances so it recycles.
    if((p.x-visualCam.x)*basis.forward.x+(p.y-visualCam.y)*basis.forward.y+(p.z-visualCam.z)*basis.forward.z<-3.f)continue;
    const float variation=envVariation[size_t(env)][size_t(i)];
    // Beta14: gust (sin) is only consumed by Sakura/Snow; Beta13 computed it
    // for every environment. Pure function, so lazy evaluation is identical.
    const float gust=(env==0||env==4)?lyra_newenv::gust(f.t,p.phase):0.f;
    switch(env){
     case 0: // Sakura: rotating fall + gusts
      {const auto sc=lyra_newenv::angleSinCos(p.phase*.3f);
       p.x+=dt*(.25f+1.5f*speedMul*gust)*sc.c;
       p.z+=dt*(.25f+1.5f*speedMul*gust)*sc.s;}
      p.y-=dt*(.35f+.4f*variation)*(0.5f+speedMul*.5f);
      break;
     case 1: // Ocean: bubbles rise with wobble
      p.y+=dt*(.5f+.8f*variation)*(.3f+speedMul);
      p.x+=dt*.18f*std::sin(f.t*2.f+p.phase);
      p.z+=dt*.18f*std::cos(f.t*1.7f+p.phase);
      break;
     case 2: // Ember: rise fast, ash drifts (every 3rd)
      if(i%3==2){p.y+=dt*.22f;p.x+=dt*.5f*std::sin(f.t*.6f+p.phase);}
      else{p.y+=dt*(.8f+1.1f*variation)*(.3f+speedMul);p.x+=dt*.3f*std::sin(f.t*3.f+p.phase);}
      break;
     case 3: // Crystal: slow float; drips (every 5th) fall when extra on
      if(extra&&i%5==4)p.y-=dt*1.6f;
      else{p.y+=dt*.12f*std::sin(f.t*.5f+p.phase);p.x+=dt*.08f*std::cos(f.t*.4f+p.phase);}
      break;
     case 4: // Snow: sway fall
      p.y-=dt*(.45f+.55f*variation)*(.4f+speedMul*.6f);
      p.x+=dt*(.6f*std::sin(f.t*.9f+p.phase)+speedMul*gust*.8f);
      p.z+=dt*.4f*std::cos(f.t*.7f+p.phase);
      break;
     case 5: // Rain: fast slanted fall; size field = angle
      p.y-=dt*(7.f+5.f*variation);
      p.x+=dt*(sizeMul-1.f)*3.2f;
      break;
     case 6: // Sculk souls rise, bass pulse lifts them
      p.y+=dt*(.35f+.5f*variation)*(.3f+speedMul)*(1.f+.8f*bassReactive);
      p.x+=dt*.22f*std::sin(f.t*1.3f+p.phase);
      p.z+=dt*.22f*std::cos(f.t*1.1f+p.phase);
      break;
     case 7: // Void chorus: very slow drift, gentle sway
      {const auto sc=lyra_newenv::angleSinCos(p.phase*.4f);
       p.x+=dt*(.10f+.16f*variation)*(.2f+speedMul)*sc.c;
       p.z+=dt*(.10f+.16f*variation)*(.2f+speedMul)*sc.s;}
      p.y+=dt*.10f*std::sin(f.t*.35f+p.phase);
      break;
     default: // Fireflies wander; melody lifts/bobs them when reactive
      {const float mel=midReactive;
       p.x+=dt*(.35f+.4f*variation)*(.3f+speedMul)*std::sin(f.t*.7f+p.phase*2.f);
       p.z+=dt*(.35f+.4f*variation)*(.3f+speedMul)*std::cos(f.t*.6f+p.phase*1.7f);
       p.y+=dt*(.30f*std::sin(f.t*(1.f+mel*1.6f)+p.phase)+.35f*mel*std::sin(f.t*2.2f+p.phase));}
      break;
    }
    if(p.y<groundY-.2f||p.y>f.fieldCenter.y+budget.height+3.f){p.age=p.life;continue;}
    // Beta14: ash/drip toggles were checked after protect()/opacity in
    // Beta13; checking here (motion already advanced) emits identically.
    if((env==2&&i%3==2&&!extra)||(env==3&&i%5==4&&!extra)){++beta14Culled;continue;}
    const int ultraLayer=ultraEnv?lyra_ultra::depthLayer(i):1;
    const Vec3 pos=Vec3{p.x,p.y,p.z}+layerOffset[size_t(ultraLayer)];
    const Vec3 rel=pos-visualCam;const float depth=dot(rel,basis.forward);
    const float side=dot(rel,basis.right),up=dot(rel,basis.up);
    if(lyra_newenv::softViewExactlyZero(depth,side,up)){++beta14Culled;continue;}
    const float vis=lyra_ambient::softView(depth,side,up);
    if(vis<=.001f)continue;
    const float d=std::hypot(dx,dz);
    const float opacity=lyra_ambient::opacity(p,d,budget.radius,entry);
    // Beta14: protect()<=1, so this bounds `a`; below the emit threshold
    // every quad of this particle would be alpha-rejected (see header).
    if(lyra_newenv::alphaBelowEmitThreshold(
        envAlpha*vis*opacity*layerAlphaV[size_t(ultraLayer)],alphaMaxMul)){
     ++beta14Culled;continue;
    }
    float a=envAlpha*vis*opacity*protect(pos)*layerAlphaV[size_t(ultraLayer)];
    const float sz=(.045f+.075f*variation)*(env==5?1.f:sizeClamp)*layerScaleV[size_t(ultraLayer)];
    const uint32_t discSeed=uint32_t(env*100003+i*97+13);
    const size_t quadsBefore=count;
    if(env==0){ // rotating petal silhouette
     const float angle=p.phase+f.t*(1.2f+variation);
     const Vec3 u=Vec3{std::cos(angle),.45f*std::sin(angle),std::sin(angle)}*sz*1.8f;
     const Vec3 w=normalized(Vec3{-.3f*std::sin(angle),1.f,.3f*std::cos(angle)})*sz*.7f;
     softDiscAxes(pos,u,w,rgb,a*1.25f,discSeed);
    }else if(env==1){ // bubble: soft radial disc + highlight
     const Vec3 h=basis.right*sz,v=basis.up*sz;
     softDiscAxes(pos,h,v,rgb,a*.95f,discSeed);
     if(f.tier>0&&count<limit)billboard(pos+h*.35f+v*.35f,sz*.28f*(1.f+.18f*std::sin(f.t*2.4f+p.phase)),1.f,lm_lyrics_fx::Color{1.f,1.f,1.f},a*.8f); // Beta10 breathe
    }else if(env==2){ // ember diamond, ash gray
     const bool ash=i%3==2;
     const lm_lyrics_fx::Color c=ash?lm_lyrics_fx::Color{.55f,.52f,.5f}:rgb;
     const float pulse=ash?.5f:.65f+.35f*std::sin(f.t*6.f+p.phase*3.f);
     softDisc(pos,sz*(ash?.7f:1.f),c,a*pulse*1.2f,discSeed);
    }else if(env==3){ // crystal shard: elongated rotating diamond / drip streak
     if(i%5==4){billboard(pos,sz*.35f,3.2f,rgb,a*.9f);}
     else{
      const float angle=p.phase+f.t*(.3f+speedMul*.8f);
      const Vec3 u=Vec3{std::cos(angle),.8f,std::sin(angle)}*sz*2.2f;
      const Vec3 w=basis.right*sz*.55f;
      const float glint=.55f+.45f*std::sin(f.t*2.6f+p.phase*4.f);
      softDiscAxes(pos,u,w,rgb,a*glint*sizeClamp,discSeed);
      if(f.tier>=2&&i%4==0&&count<limit)softDisc(pos,sz*2.6f,rgb,a*.20f*glint,discSeed+5); // Beta10 glint halo
     }
    }else if(env==4){ // snowflake soft dot
     softDisc(pos,sz,rgb,a*1.05f,discSeed);
     if(f.tier>=2&&i%4==0&&count<limit)softDisc(pos,sz*2.1f,rgb,a*.26f,discSeed+5);
    }else if(env==6){ // soul: teal diamond + pale core, bass pulse scale
     const float pulse=1.f+.55f*bassReactive;
     const Vec3 h=basis.right*sz*.8f*pulse,v=basis.up*sz*1.5f*pulse;
     softDiscAxes(pos,h,v,rgb,a*1.2f,discSeed);
     if(f.tier>0&&count<limit)billboard(pos,sz*.4f*pulse,1.f,lm_lyrics_fx::Color{.9f,1.f,.97f},a*.75f);
    }else if(env==7){ // chorus mote: elongated violet diamond, slow turn
     const float angle=p.phase+f.t*(.15f+speedMul*.3f);
     const Vec3 u=Vec3{std::cos(angle),.55f,std::sin(angle)}*sz*1.9f;
     const Vec3 w=basis.right*sz*.5f;
     softDiscAxes(pos,u,w,rgb,a*1.1f,discSeed);
    }else if(env==8){ // firefly: blinking core + soft halo (size = glow)
     const float blink=lyra_newenv::fireflyBlink(f.t,p.phase*3.f,midReactive);
     softDisc(pos,sz*.55f,rgb,a*(.30f+.90f*blink),discSeed);
     if(f.tier>0&&count<limit)softDisc(pos,sz*2.4f*sizeClamp,rgb,a*.24f*blink,discSeed+9);
    }else{ // rain streak
     const Vec3 side=basis.right*sz*.16f;
     emit(pos-side,pos+side,pos+rainDir*.55f+side,pos+rainDir*.55f-side,rgb,a*.55f);
    }
    if(count>quadsBefore)++newEnvRendered;
   }
  }
  lyra_newenv::diagReaction=diagReactionMax;
  lyra_newenv::diagFogCoverage=diagFogMax;
 }
 lyra_newenv::activeParticles=newEnvRendered;
 f.count=budget.count;
 // Exact quota preserves the ground pass; unused curtain capacity is harmless.
 limit=std::min(cap-std::min(cap,groundReserve+skyReserve+waveReserve+trailReserve),count+ribbonReserve);
 Vec3 cosmicTarget{};float cosmicScore=0.f;
 const bool observeCosmos=lyra_camera::get("cineEnabled")&&lyra_camera::get("cineEnvironmentAware");
 if(motionReset||!observeCosmos)f.lastSkyTarget={};
 auto observeRenderedSky=[&](size_t start,unsigned flag){
  if(!observeCosmos||!flag||count<=start)return;
  const auto eye=visualCam-cam;
  const size_t stride=std::max<size_t>(1,(count-start+31)/32);
  for(size_t i=start;i<count;i+=stride){
   const auto& q=quads[i];const Vec3 delta=(q.a+q.b+q.c+q.d)*.25f-eye;
   if(magnitude2(delta)<.01f)continue;
   const Vec3 dir=normalized(delta);
   const float facing=dot(dir,basis.forward);
   if(facing<.25f||dir.y<-.04f)continue;
   const float a=*std::max_element(q.alpha.begin(),q.alpha.end());
   observedSky|=flag;
   const float continuity=magnitude2(f.lastSkyTarget)>.5f?1.f+.18f*std::max(0.f,dot(dir,f.lastSkyTarget)):1.f;
   const float score=lyra_cosmos_director::targetPriority(flag)*a*(.65f+.35f*facing)*continuity;
   if(score>cosmicScore){cosmicScore=score;cosmicTarget=dir;}
  }
 };
 const size_t beforeAurora=count;
  if(auraStyle&&f.skyGain>.008f&&ambientAuroraMode.load()==0&&ribbonReserve){
  const lyra_cosmos::Config cfg{ambientRealAuroraSeed.load(),ambientRealAuroraDistance.load(),
      ambientRealAuroraAltitude.load(),ambientRealAuroraHeight.load(),ambientRealAuroraDensity.load(),
      std::clamp(ambientRealAuroraLayers.load(),1,3),ambientRealAuroraLength.load(),ambientRealAuroraWidth.load(),ambientRealAuroraRays.load(),ambientRealAuroraIntensity.load()};
  static thread_local lyra_cosmos::ChunkCache skyCache;
  static thread_local int64_t lastSkyPrefetch=0;
  auto chunks=lyra_cosmos::nearby(visualCam.x,visualCam.z,cfg);
  
  const auto eye=visualCam-cam;
  // Conservative chunk-level visibility test; folds or tips crossing the plane survive.
  auto visibleEnd=std::remove_if(chunks.entries.begin(),chunks.entries.begin()+chunks.count,[&](const lyra_cosmos::Chunk& chunk){
   const Vec3 center{float((double(chunk.x)+.5)*lyra_cosmos::tile-visualCam.x),float(double(cfg.altitude)+cfg.height*.5-visualCam.y),float(double(chunk.lane)*lyra_cosmos::laneSpacing(cfg)-visualCam.z)};
   const float extent=64.f*std::abs(basis.forward.x)+(cfg.height*.65f+24.f)*std::abs(basis.forward.y)+220.f*std::abs(basis.forward.z);
   return dot(center,basis.forward)+extent<-.25f;
  });
  chunks.count=size_t(visibleEnd-chunks.entries.begin());
  if(now<lastSkyPrefetch||now-lastSkyPrefetch>=300){
   lastSkyPrefetch=now;
   skyCache.prefetch(visualCam.x,visualCam.z,f.velocity.x,f.velocity.z,cfg);
  }
  static thread_local lyra_cosmos::WaveClock waveClock;
  const double phase=waveClock.update(now,ambientRealAuroraSpeed.load());
  const bool volume=ambientRealAuroraVolume.load()!=0;
  const int extra=volume?3:0;
  const auto plan=lyra_cosmos::drawPlan(f.tier,curtain.bands,std::max<size_t>(1,chunks.count),size_t(double(limit-count)*curtain.bands/(curtain.bands+extra)));
  static thread_local lyra_cosmos::LodMorph lod;
  if(reset)lod={};
  lod.update(plan.segments,dt);
  const int segments=lod.level,bands=plan.bands;
  const float reactive=f.reactive.effect(0,unsigned(std::clamp(ambientRealAuroraMusic.load(),0,100)),musicMode);
  const float strength=intensity*shotLook.sky*f.skyGain*cfg.intensity*.01f*ambientRealAuroraOpacity.load()*.01f*(.90f+.18f*reactive);
  const double halfWidth=lyra_cosmos::thickness(ambientRealAuroraThickness.load());
  const int auroraColorMode=ambientRealAuroraColor.load();
  const double auroraWave=ambientRealAuroraWave.load()*.01;
  const float auroraGlow=std::clamp(ambientRealAuroraGlow.load()*.01f,0.f,2.f);
  const lm_lyrics_fx::Color auroraBaseColor=auroraColorMode==3?lm_lyrics_fx::Color{.24f,.64f,1.f}:lyra_sky::blend({.18f,.91f,.49f},f.colors[0],auroraColorMode==0?0.f:auroraColorMode==2?1.f:.25f);
  std::array<float,6> bandOpacity{};
  for(int j=0;j<=bands;++j)bandOpacity[j]=float(lyra_cosmos::opacity(double(j)/bands));
  // Complete the main curtain before spending its remaining quota on translucent layers.
  const size_t chunkCost=size_t(segments)*size_t(bands+extra);
  static thread_local lyra_cosmos::StableSelection stableTiles;
  if(motionReset)stableTiles={};
  stableTiles.update(chunks,(limit-count)/chunkCost,visualCam.x,visualCam.z,cfg,dt);
  for(int k=0;k<cfg.layers&&count<limit;++k){
   std::array<lm_lyrics_fx::Color,6> bandColors{};
   for(int j=0;j<=bands;++j){
    const float v=float(j)/bands;
    if(auroraColorMode==2)bandColors[j]=lyra_sky::shade(f.colors,k,v);
    else if(auroraColorMode==3)bandColors[j]=lyra_sky::blend({.18f,.55f,1.f},{.78f,.25f,.95f},v);
    else {
     const auto natural=lyra_sky::blend({.17f,.91f,.49f},{.56f,.29f,.88f},float(lyra_cosmos::smooth((v-.35f)/.65f)));
     bandColors[j]=auroraColorMode==0?natural:lyra_sky::blend(natural,lyra_sky::shade(f.colors,k,v),.20f+.22f*reactive);
    }
   }
   const size_t selected=std::min(chunks.count,(limit-count)/chunkCost);
   for(size_t i=0;i<selected;++i){
    const auto& chunk=chunks.entries[i];
    const auto& samples=skyCache.get(chunk,cfg);
    auto edge=[&](int j){return lyra_cosmos::animated(lod.sample(samples,j),chunk.lane,k,cfg,phase,reactive,auroraWave);};
    auto point=[&](const lyra_cosmos::Edge& e,float v,double side=0.){const auto p=lyra_cosmos::volumePoint(e,v,side,halfWidth,cam.x,cam.y,cam.z);return Vec3{p.x,p.y,p.z};};
    auto opacity=[&](const lyra_cosmos::Edge& e){return float(e.alpha*lyra_cosmos::distanceFade(e,visualCam.x,visualCam.z,cfg.distance))*strength*protect(point(e,.5f)+cam);};
    double previous=0.,next=0.;
    const double tileGain=stableTiles.gain(chunk);
    for(size_t n=0;n<selected;++n){const auto& other=chunks.entries[n];if(other.lane!=chunk.lane)continue;if(other.x==chunk.x-1)previous=stableTiles.gain(other);if(other.x==chunk.x+1)next=stableTiles.gain(other);}
    auto edgeGain=[&](int j){const double t=double(j)/segments;const double a=std::lerp(std::min(tileGain,previous),tileGain,lyra_cosmos::smooth(t/.35));const double z=std::lerp(std::min(tileGain,next),tileGain,lyra_cosmos::smooth((1.-t)/.35));return float(std::min(a,z));};
    auto a=edge(0);
    float aa=opacity(a)*edgeGain(0);
    for(int j=0;j<segments;++j){
     auto b=edge(j+1);
     const float ab=opacity(b)*edgeGain(j+1);
     if(std::max(aa,ab)>.012f){
      const auto pa=point(a,0),pb=point(b,0),ta=point(a,1),tb=point(b,1);
      if(std::max({dot(pa-eye,basis.forward),dot(pb-eye,basis.forward),dot(ta-eye,basis.forward),dot(tb-eye,basis.forward)})>=-.25f){
       for(int band=0;band<bands&&count<limit;++band){
        const float lo=float(band)/bands,hi=float(band+1)/bands;
        const float low=bandOpacity[band],high=bandOpacity[band+1];
        emitGradient(point(a,lo,volume?-.32:0.),point(b,lo,volume?-.32:0.),point(b,hi,volume?-.32:0.),point(a,hi,volume?-.32:0.),bandColors[band],{aa*low,ab*low,ab*high,aa*high},bandColors[band+1],true,true);
       }
       if(volume){
        const float glow=auroraGlow;
        const auto& baseColor=auroraBaseColor;
        const float ga=aa*.29f*glow,gb=ab*.29f*glow;
        // Soft sloping underside: a nonzero horizontal projected area even at nadir.
        emitGradient(point(a,.06f,-1.),point(b,.06f,-1.),point(b,.12f,0.),point(a,.12f,0.),baseColor,{0.f,0.f,gb,ga},baseColor,true,true);
        emitGradient(point(a,.12f,0.),point(b,.12f,0.),point(b,.06f,1.),point(a,.06f,1.),baseColor,{ga,gb,0.f,0.f},baseColor,true,true);
        // A second angled curtain gives depth without an opaque box or roof.
        emitGradient(point(a,.13f,.42),point(b,.13f,.42),point(b,.84f,.12),point(a,.84f,.12),baseColor,{aa*.38f,ab*.38f,0.f,0.f},baseColor,true,true);
       }
      }
     }
     a=b;aa=ab;
    }
   }
  }
 } else if(auraStyle&&f.skyGain>.008f&&ambientAuroraMode.load()==1){
  const int segments=curtain.segments,bands=curtain.bands;
  for(int k=std::clamp(ambientAuroraLayers.load(),1,3)-1;k>=0;--k)for(int layer=0;layer<2;++layer){
   const float gain=layer==0?1.f-ribbonMix:ribbonMix;if(gain<.01f)continue;
   const Vec3 center=stable?(continuity?(layer==0?f.ribbon.previous:f.ribbon.current):skyCenter):Vec3{f.fieldCenter.x,skyCenter.y,f.fieldCenter.z};
   const float radius=lyra_ambient::auroraRadius(f.auroraField,k);
   const float h=lyra_sky::curtainHeight(lyra_ambient::auroraRadius(50.f,k),k,f.skyHeight),height=lyra_sky::auroraBase(f.auroraBase,k);
   struct Edge{Vec3 base;float rise,alpha;};
   auto edge=[&](float ang){
    const float rr=radius*(1.f+lyra_sky::curtainFold(ang,f.waveTime,k,segments)*(1.f+.4f*reaction[0])*std::clamp(auroraGain,.85f,1.2f)+(atmosphereEnabled?lyra_atmosphere::auroraFold(ang,f.waveTime,k,segments,reaction[0],f.atmosphereBuild)*atmosphereStrength*.01f*effectControls[0]*.01f:0.f));
    const float y=height+std::min(radius,90.f)*lyra_sky::curtainLift(ang,f.waveTime,k,segments);
    const Vec3 base=center+Vec3{std::cos(ang)*rr,y,std::sin(ang)*rr};
    const float rise=h*(.80f+.16f*std::sin(ang*(segments>=24?5.f:2.f)+f.waveTime*.24f)+.04f*std::sin(ang*2.f-f.waveTime*.13f+k))*(1.f+.10f*reaction[0])*std::clamp(auroraGain,.85f,1.2f);
    auto visible=[&](Vec3 pos){const Vec3 rel=pos-visualCam;return lyra_ambient::softView(dot(rel,basis.forward),dot(rel,basis.right),dot(rel,basis.up));};
    const Vec3 mid=base+Vec3{0,rise*.5f,0};
    const float margin=std::min(24.f,radius*3.14159265f/segments);
    const Vec3 rel=mid-visualCam;const float vx=dot(rel,basis.right),vy=dot(rel,basis.up);
    const float segmentVis=lyra_ambient::softView(dot(rel,basis.forward)+margin*.25f,
     std::copysign(std::max(0.f,std::abs(vx)-margin),vx),std::copysign(std::max(0.f,std::abs(vy)-margin),vy));
    const float vis=std::max({visible(base),visible(mid),visible(base+Vec3{0,rise,0}),segmentVis});
    const float ripple=lyra_ambient::curtainRipple(ang,f.waveTime,k,segments);
    const float alpha=intensity*shotLook.sky*auroraGain*f.skyGain*ambientAuroraBrightness.load()*.01f*std::clamp(ambientLivingBeatGain.load(),.4f,1.5f)*gain*vis*protect(mid)*lyra_ambient::curtainEnvelope(ang,k)*ripple*(.54f+.30f*reaction[0]+.10f*ripple);
    return Edge{base,rise,alpha};
   };
   const float phase=f.waveTime*.06f+k*2.1f;
   Edge a=edge(phase);
   for(int j=0;j<segments;++j){
    const Edge b=edge(6.2831853f*(j+1)/segments+phase);
    if(std::max(a.alpha,b.alpha)>.008f){
     auto point=[](const Edge& e,float v){return e.base+Vec3{0,e.rise*v,0};};
     for(int band=0;band<bands;++band){
      const float lo=float(band)/bands,hi=float(band+1)/bands;
      const float low=lyra_sky::auroraBand(lo),high=lyra_sky::auroraBand(hi);
      auto shade=[&](float v){return lyra_sky::shade(f.effectPalettes[0],k,v);};
      emitGradient(point(a,lo),point(b,lo),point(b,hi),point(a,hi),shade(lo),{a.alpha*low,b.alpha*low,b.alpha*high,a.alpha*high},shade(hi),false,true);
     }
     if(curtain.glow)emitGradient(point(a,.12f),point(b,.12f),point(b,.85f),point(a,.85f),f.effectPalettes[0][size_t(k)%3],{a.alpha*.12f,b.alpha*.12f,0.f,0.f},f.effectPalettes[0][size_t(k)%3],false,true);
    }
    a=b;
   }
  }
 }
 observeRenderedSky(beforeAurora,lyra_cosmos_director::Aurora);
 // Celestial objects share the fixed sky anchor and a strict per-effect quota.
 if(skyMask&&skyReserve&&f.skyGain>.008f){
  const size_t skyEnd=std::min(cap-std::min(cap,groundReserve+waveReserve+trailReserve),count+skyReserve);
  const Vec3 anchor=skyCenter;
  auto polarSky=[&](float angle,float r,float y){return anchor+Vec3{std::cos(angle)*r,y,std::sin(angle)*r};};
  auto visibilityAt=[&](Vec3 p){const Vec3 rel=p-visualCam;return lyra_ambient::softView(dot(rel,basis.forward),dot(rel,basis.right),dot(rel,basis.up))*protect(p);};
  auto line=[&](Vec3 p,Vec3 q,float width,lm_lyrics_fx::Color rgb,float alpha){const Vec3 side=normalized(cross(q-p,normalized((p+q)*.5f-visualCam)))*width;emitGradient(p-side,q-side,q+side,p+side,rgb,{alpha,alpha,alpha,alpha},rgb,false,true);};
  // Beta9: endpoint-alpha line so constellation links taper into their stars.
  auto lineFade=[&](Vec3 p,Vec3 q,float width,lm_lyrics_fx::Color rgb,float alphaP,float alphaQ){const Vec3 side=normalized(cross(q-p,normalized((p+q)*.5f-visualCam)))*width;emitGradient(p-side,q-side,q+side,p+side,rgb,{alphaP,alphaQ,alphaQ,alphaP},rgb,false,true);};
  for(unsigned effect=0;effect<5;++effect){
   if(!(skyMask&(1U<<effect)))continue;
   const size_t share=astronomical?lyra_astronomy::starShare(skyReserve,skyMask,effect):lyra_sky::weightedQuota(skyReserve,skyMask,effect);
   if(!share)continue;
    const size_t beforeEffect=count;
    const float clock=f.celestialClock[effect];
   limit=std::min(skyEnd,count+share);
   const float effectStrength=atmosphereEnabled?atmosphereStrength*.01f*ambientMusicEffect[effect+1].load()*.01f:0.f;
   const auto celestialPose=lyra_atmosphere::celestialPose(effect,reaction[effect+1],f.atmosphereBuild,effectStrength);
   const float power=intensity*shotLook.sky*(effect==0?nebulaGain:lyra_atmosphere::effectGain(look.celestial,effectControls[effect+1]))*celestialPose.glow*f.skyGain*lyra_sky::ease(f.celestialFade[effect])*ambientCelestialIntensity.load()*.01f*(1.f+.28f*reaction[effect+1]);
   const float radius=f.placement[effect].radius,altitude=f.placement[effect].altitude,size=f.placement[effect].size;
   const int n=std::clamp(int(share),1,72);
   const float targetSlots=lyra_sky::densitySlots(effect==0?6.f:effect==1?float(std::clamp(n/3,1,24)):effect==2?float(std::clamp(n/9,1,8)):float(n),ambientEffectDensity[effect].load());
   f.celestialCount[effect]=reset?targetSlots:lyra_sky::qualityCount(f.celestialCount[effect],targetSlots,dt);
   if(effect==0&&ambientDeepSpaceMode.load()==0){
    const auto clouds=lyra_cosmos::cloudsNear(visualCam.x,visualCam.z,std::clamp(int(radius*3.f),128,660),int(altitude),ambientRealAuroraSeed.load(),ambientEffectDensity[effect].load());
    const int wedges=f.tier>=2?8:6;
    const float sz=std::clamp(radius*.24f*size*(1.f+.075f*reaction[1]),5.f,80.f);
    const Vec3 eye=visualCam-cam;
    // Select visible whole clouds before allocating slices. Keep the
    // conservative bound for clouds intersecting the near plane.
    std::array<size_t,6> selectedClouds{};
    size_t maxClouds=0;
    const size_t slots=std::min(size_t(6),share/size_t(wedges));
    for(size_t i=0;i<clouds.count&&maxClouds<slots;++i){
     const auto& cl=clouds.items[i];
     const Vec3 rel{float(cl.x-visualCam.x),float(cl.y-visualCam.y),float(cl.z-visualCam.z)};
     if(dot(rel,basis.forward)>=-sz*2.f)selectedClouds[maxClouds++]=i;
    }
    const int layers=maxClouds?std::clamp(int(share/(maxClouds*size_t(wedges))),1,f.tier>=2?3:2):0;
    // Draw the selected nearest cells back to front. Their geometry is fixed
    // in world coordinates; only the soft emission changes over time.
    for(size_t ci=maxClouds;ci>0;--ci){
     const auto& cl=clouds.items[selectedClouds[ci-1]];
     if(limit-count<size_t(layers*wedges))break;
     const Vec3 center{float(cl.x-cam.x),float(cl.y-cam.y),float(cl.z-cam.z)};
     const Vec3 rel=center-eye;
     if(dot(rel,basis.forward)<-sz*2.f)continue;
     const float edgeFade=lyra_ambient::fade((dot(rel,basis.forward)+sz*2.f)/std::max(1.f,sz));
     const float gain=power*float(cl.fade)*edgeFade*protect(center+cam);
     const float phi=float(cl.phase);
     const Vec3 axis{std::cos(phi),0,std::sin(phi)},side{-std::sin(phi),0,std::cos(phi)};
     const float depth=sz*ambientNebulaDepth.load()*.01f;
     for(int layer=0;layer<layers;++layer){
      const float q=layers==1?0.f:2.f*layer/float(layers-1)-1.f;
      const Vec3 p=center+axis*(q*depth*.45f)+side*(sz*.23f*std::sin(phi+q*2.f))+Vec3{0,sz*.20f*q,0};
      // Crossed fixed planes, not camera-facing shells; visible from below too.
      const Vec3 u=normalized(axis*std::cos(q*1.4f)+side*std::sin(q*1.4f)),v=normalized(Vec3{0,1,0}+side*(.48f+.22f*q));
      const auto rgb=lyra_sky::blend(lyra_sky::blend(f.effectPalettes[effect+1][0],f.effectPalettes[effect+1][2],.5f+.4f*std::sin(phi+q)),f.effectPalettes[effect+1][1],lyra_sky::nebulaColorMix(q,phi));
      const float a=lyra_sky::volumeAlpha(gain*lyra_celestial::cloudBreath(clock,phi,reaction[1]),layers)*(.75f-.15f*std::abs(q))*lyra_sky::nebulaDepthGain(q);
      auto rim=[&](float angle){const float rr=sz*lyra_celestial::cloudRim(angle,phi,q,clock,reaction[1])*lyra_celestial::cloudBreath(clock,phi,reaction[1]);return p+u*(rr*1.5f*std::cos(angle))+v*(rr*.7f*std::sin(angle));};
      for(int k=0;k<wedges;++k){
       const Vec3 a0=rim(lyra_sky::tau*k/wedges),b0=rim(lyra_sky::tau*(k+1)/wedges);
       emitGradient(p+(a0-p)*.04f,p+(b0-p)*.04f,b0,a0,rgb,{a,a,0.f,0.f},rgb,true,true);
      }
     }
    }
   }else if(effect==0){ // Classic pseudo-volume: multiple soft, offset world-space ellipsoidal slices.
    const int clouds=std::clamp(int(std::ceil(f.celestialCount[effect])),1,6);
    const int slices=f.tier==0?1:f.tier==1?2:f.tier==2?3:5;
    const int wedges=share<16?4:share<48?6:8;
    struct Cloud{Vec3 p;float angle,dist,visibility;int slot;};
    std::array<Cloud,6> cloud{};
    for(int j=0;j<clouds;++j){
     const float ang=lyra_sky::slotAngle(unsigned(j))+.012f*clock;
     const Vec3 p=polarSky(ang,radius,altitude+3.f*std::sin(ang*3));
     cloud[j]={p,ang,magnitude2(p-visualCam),0.f,j};
    }
    // Render far-to-near within this effect; skip invisible clouds before spending quota.
    std::sort(cloud.begin(),cloud.begin()+clouds,[](const Cloud& a,const Cloud& b){return a.dist>b.dist;});
    const float sz=std::max(3.f,radius*.25f*size*(1.f+.14f*reaction[1])*std::clamp(nebulaGain,.9f,1.15f)),depth=sz*ambientNebulaDepth.load()*.01f;
    int visibleClouds=0;
    for(int ci=0;ci<clouds;++ci){
     auto& cl=cloud[ci];const Vec3 p=cl.p,rel=p-visualCam;const float z=dot(rel,basis.forward);
     const float margin=sz*1.5f+depth*.45f;
     const float side=dot(rel,basis.right),up=dot(rel,basis.up);
     const float v=lyra_ambient::softView(z+margin*.4f,std::copysign(std::max(0.f,std::abs(side)-margin),side),std::copysign(std::max(0.f,std::abs(up)-margin),up))*protect(p);
     const float previous=f.nebulaVisibility[size_t(cl.slot)];
     const float smoothed=reset?v:previous+(v-previous)*lyra_ambient::response(dt,v<previous?.28f:.12f);
     f.nebulaVisibility[size_t(cl.slot)]=smoothed;
     cl.visibility=smoothed*lyra_sky::slotFade(unsigned(cl.slot),f.celestialCount[effect]);if(cl.visibility>=.015f)++visibleClouds;
    }
    const auto volume=lyra_sky::nebulaPlan(limit>count?limit-count:0,visibleClouds,slices,wedges,f.tier>=2&&atmosphereEnabled);
    int skip=visibleClouds-volume.clouds;
    const int usable=volume.layers;
    for(int ci=0;ci<clouds;++ci){
     const auto& cl=cloud[ci];const float v=cl.visibility;
     if(v<.015f||count>=limit)continue;
     if(skip>0){--skip;continue;}
     if(!usable||limit-count<size_t(usable*wedges*volume.rings))break;
     const Vec3 p=cl.p,rel=p-visualCam;
     const Vec3 normal=magnitude2(rel)>.001f?normalized(rel):basis.forward;
     const Vec3 horizontal=std::abs(normal.y)>.96f?basis.right:normalized(cross(Vec3{0,1,0},normal)),vertical=normalized(cross(normal,horizontal));
     const Vec3 depthAxis{std::cos(cl.angle),0.f,std::sin(cl.angle)},tangent{-std::sin(cl.angle),0.f,std::cos(cl.angle)};
     const float order=dot(rel,depthAxis)>=0.f?1.f:-1.f;
     for(int layer=0;layer<usable;++layer){
      const float q=usable==1?0.f:order*(1.f-2.f*layer/float(usable-1));
      const Vec3 center=p+depthAxis*(q*depth*.45f)+tangent*(std::sin(cl.angle*5+q*2.f)*sz*.24f)+Vec3{0,std::cos(cl.angle*3+q)*sz*.12f,0};
      const float extent=sz*(.78f+.22f*std::sqrt(std::max(0.f,1.f-q*q)))*(1.f+.055f*std::sin(clock*.21f+cl.angle*2.f+q*2.f))*(1.f+(lyra_atmosphere::nebulaPulse(clock,cl.angle+q,reaction[1],f.atmosphereBuild)-1.f)*effectStrength);
      const auto color=lyra_sky::blend(lyra_sky::blend(f.effectPalettes[effect+1][0],f.effectPalettes[effect+1][2],.5f+.45f*std::sin(cl.angle+q)),f.effectPalettes[effect+1][1],lyra_sky::nebulaColorMix(q,cl.angle));
      const float alpha=lyra_sky::volumeAlpha(power*v*(.72f+.18f*reaction[1]),usable)*lyra_sky::nebulaDensity(0,q)*lyra_sky::nebulaDepthGain(q);
      for(int k=0;k<wedges;++k){
       const float x=lyra_sky::tau*k/wedges,y=lyra_sky::tau*(k+1)/wedges;
       auto rim=[&](float a){const float r=extent*lyra_celestial::cloudRim(a,cl.angle,q,clock,reaction[1]);return center+horizontal*(std::cos(a)*r*1.5f)+vertical*(std::sin(a)*r*.65f);};
       const Vec3 a=rim(x),b=rim(y);
       // Real nondegenerate quad with inner and outer radii, soft edge and bright core.
       const Vec3 innerA=center+(a-center)*.06f,innerB=center+(b-center)*.06f;
       if(volume.rings==2){
        const Vec3 midA=center+(a-center)*.48f,midB=center+(b-center)*.48f;
        const auto core=lyra_sky::blend(color,f.effectPalettes[effect+1][1],.24f);
        emitGradient(innerA,innerB,midB,midA,core,{alpha,alpha,alpha*.45f,alpha*.45f},color);
        emitGradient(midA,midB,b,a,color,{alpha*.45f,alpha*.45f,0.f,0.f});
       }else emitGradient(innerA,innerB,b,a,color,{alpha,alpha,0.f,0.f});
      }
     }
    }
   }else if(effect==1&&ambientMeteorMode.load()==0){
    // Fixed event identity: chunk and time, not camera or moving sky anchor.
    const int range=std::clamp(int(radius*3.f),128,768);
    static thread_local lyra_cosmos::EventClock meteorClock;
    const auto eventTime=meteorClock.update(now,std::clamp(int(std::lround(ambientEffectSpeed[effect].load()*(1.f+.30f*reaction[2]))),0,200));
    const auto meteors=lyra_cosmos::nearbyMeteors(visualCam.x,visualCam.z,eventTime,range,ambientEffectDensity[effect].load(),int(altitude));
    for(size_t j=0;j<meteors.count&&limit-count>=3;++j){
     const auto& m=meteors.items[j];
     const Vec3 p{float(m.x-cam.x),float(m.y-cam.y),float(m.z-cam.z)},d{float(m.dx),float(m.dy),float(m.dz)};
     const Vec3 eye=visualCam-cam;
     const Vec3 tail=p-d*float(m.length*1.35*celestialPose.arc*std::min(1.,m.progress*3.));
     const float w=(m.fireball?.82f:.24f)*size;
     const auto rgb=lyra_sky::shade(f.effectPalettes[effect+1],int(m.id%3),.7f);
     const float gain=power*float(m.alpha)*protect(p+cam);
     if(gain<.008f)continue;
     Vec3 crossAxis=cross(d,p-eye);
     if(magnitude2(crossAxis)<.001f)crossAxis=cross(d,Vec3{0,1,0});
     const Vec3 side=normalized(crossAxis)*w;
     const Vec3 side2=normalized(cross(d,side))*w*.65f;
     emitGradient(tail-side*.05f,p-side,p+side,tail+side*.05f,rgb,{0.f,gain,gain,0.f},lyra_sky::blend(rgb,{.92f,.96f,1.f},.25f),true,true);
     emitGradient(tail-side2*.05f,p-side2,p+side2,tail+side2*.05f,rgb,{0.f,gain*.65f,gain*.65f,0.f},rgb,true,true);
     const Vec3 h=basis.right*w*1.3f,v=basis.up*w*1.3f;
     emitGradient(p-h-v,p+h-v,p+h+v,p-h+v,{.92f,.96f,1.f},{gain,gain,gain,gain},{.92f,.96f,1.f},true);
    }
   }else if(effect==1){ // Classic deterministic repeating meteors with a tapered trail.
    const int meteors=std::max(1,int(std::ceil(f.celestialCount[effect])));
    for(int j=0;j<meteors;++j){const float seed=lyra_ambient::rand01(991U+unsigned(j)*19U),phase=lyra_sky::periodic(clock+seed*23.f,9.f+seed*8.f);if(phase>.28f)continue;const float q=phase/.28f,ang=lyra_sky::tau*seed;const float heading=ang+lyra_sky::tau*lyra_ambient::rand01(1733U+unsigned(j)*47U);const Vec3 direction{std::cos(heading),-.48f-.25f*seed,std::sin(heading)};const Vec3 travel=direction*(radius*.28f*size);const Vec3 p=polarSky(ang,radius,altitude)+travel*q;const Vec3 tail=p-travel*((.44f+.24f*seed)*celestialPose.arc);const float gain=power*lyra_sky::meteorEnvelope(q)*visibilityAt(p)*lyra_sky::slotFade(unsigned(j),f.celestialCount[effect]);const auto rgb=lyra_sky::shade(f.effectPalettes[effect+1],j%3,.7f);const Vec3 side=normalized(cross(direction,normalized(p-visualCam)))*(radius*.003f*size);emitGradient(tail-side*.08f,p-side,p+side,tail+side*.08f,rgb,{0.f,gain,gain,0.f});billboard(p,radius*.004f*size*celestialPose.size,1.f,rgb,gain);}
   }else if(effect==2&&ambientAstronomyMode.load()==0){
    // Directions on the celestial sphere are translation invariant. No native time hook.
    const int timeMode=ambientAstronomyTime.load();
    const double lst=timeMode==1?lyra_astronomy::sidereal(std::time(nullptr),ambientAstronomyLongitude.load()):
       lyra_astronomy::wrap(lyra_astronomy::pi*.5+ambientAstronomyLongitude.load()*lyra_astronomy::rad+(timeMode==2?double(clock)*.007:0.));
    const int latitude=ambientAstronomyLatitude.load();
    const lyra_astronomy::Observer observer(latitude,lst);
    // Sky coordinates only depend on latitude and sidereal angle, not
    // player movement. Cache projections in fixed and real-time modes.
    struct LineProjection{lyra_astronomy::V a,b;};
    static thread_local std::array<LineProjection,lyra_astronomy::lines.size()> projectedLines{};
    static thread_local double projectedLst=100.;
    static thread_local int projectedLatitude=1000;
    const int lineOpacity=ambientAstronomyLineOpacity.load();
    const bool lineOn=ambientAstronomyLines.load()!=0&&lineOpacity>0;
    if(lineOn&&(reset||projectedLatitude!=latitude||std::abs(lyra_astronomy::wrap(lst-projectedLst))>.0002)){
     projectedLatitude=latitude;projectedLst=lst;
     for(size_t i=0;i<projectedLines.size();++i){
      const auto& seg=lyra_astronomy::lines[i];
      projectedLines[i]={observer.project(seg.a),observer.project(seg.b)};
     }
    }
    const Vec3 eye=visualCam-cam;
    // Nearer celestial sphere limits clipping in the native world pass.
    const float skyRadius=std::clamp(radius,24.f,96.f);
    const float brightness=power*ambientAstronomyBrightness.load()*.01f;
    auto direction=[&](lyra_astronomy::V v){const auto p=observer.project(v);return Vec3{p.x,p.y,p.z};};
    auto visible=[&](Vec3 p){return p.y>-.015f&&dot(p,basis.forward)>0.f&&lyra_astronomy::angularCoverage(dot(p,basis.forward),dot(p,basis.right),dot(p,basis.up))>.01f;};
    // Galactic longitude zero points at the actual galactic center, with a
    // soft, artistically modeled dust band instead of a player-centered halo.
    if(ambientAstronomyMilkyWay.load()&&limit-count>=48){
     const size_t bandEnd=count+std::min((limit-count)/5,size_t(144));
     const int segments=f.tier>=2?48:24;
     auto point=[&](double l,double b){return eye+direction(lyra_astronomy::galactic(l,b))*skyRadius;};
     for(int j=0;j<segments&&count+2<=bandEnd;++j){
      const double a=2.*lyra_astronomy::pi*j/segments,b=2.*lyra_astronomy::pi*(j+1)/segments;
      const auto da=direction(lyra_astronomy::galactic(a,0.)),db=direction(lyra_astronomy::galactic(b,0.));
      if((da.y<-.10f&&db.y<-.10f)||(dot(da,basis.forward)<-.10f&&dot(db,basis.forward)<-.10f))continue;
      const double width=.075+.028*std::sin(a*7.)+.012*std::sin(a*13.+.7);
      const float ga=brightness*.16f*lyra_astronomy::galacticGlow(a),gb=brightness*.16f*lyra_astronomy::galacticGlow(b);
      const lm_lyrics_fx::Color col{.65f,.72f,.92f};
      emitGradient(point(a,-width),point(b,-width),point(b,0.),point(a,0.),col,{0.f,0.f,gb,ga},col,true,true);
      emitGradient(point(a,0.),point(b,0.),point(b,width),point(a,width),col,{ga,gb,0.f,0.f},col,true,true);
     }
    }
    // Reserve at most one readable label, using existing bitmap glyphs.
    const lyra_astronomy::Name* label=nullptr;float labelScore=.86f;
    if(ambientAstronomyNames.load()&&limit-count>=120){
     for(const auto& name:lyra_astronomy::names){auto d=direction(name.v);float score=dot(d,basis.forward);if(visible(d)&&score>labelScore){label=&name;labelScore=score;}}
    }
    static thread_local const lyra_astronomy::Name* lastName=nullptr;
    static thread_local std::vector<Pixel> namePixels;
    if(reset){lastName=nullptr;std::vector<Pixel>{}.swap(namePixels);}
    if(label&&lastName){const auto d=direction(lastName->v);if(visible(d)&&dot(d,basis.forward)>.83f&&dot(d,basis.forward)+.035f>=labelScore)label=lastName;}
    if(label&&label!=lastName){namePixels=glyphs(label->name);lastName=label;}
    const size_t labelReserve=label&&namePixels.size()<=(limit-count)/2?namePixels.size():0;
    const size_t lineReserve=lyra_astronomy::lineBudget(limit-count-labelReserve,lineOn,lineOpacity);
    const size_t starLimit=limit-lineReserve-labelReserve;
    const float magLimit=2.0f+4.0f*std::clamp(ambientEffectDensity[effect].load(),10,100)*.01f;
    for(size_t j=0;j<lyra_astronomy::stars.size()&&count<starLimit;++j){
     const auto& star=lyra_astronomy::stars[j];
     if(star.mag>magLimit)break;
     const Vec3 dir=direction(star.v);if(!visible(dir))continue;
     const Vec3 p=eye+dir*skyRadius;
     const auto col=lyra_astronomy::starColor(star.bv);
     const float w=skyRadius*.0026f*lyra_astronomy::magnitudeSize(star.mag)*size;
     const float gain=brightness*1.35f*lyra_astronomy::magnitudeAlpha(star.mag)*(.91f+.09f*std::sin(clock*.9f+float(j%97)))*protect(p+cam);
     const Vec3 h=basis.right*w,v=basis.up*w;
     emitGradient(p-h-v,p+h-v,p+h+v,p-h+v,{col.x,col.y,col.z},{gain,gain,gain,gain},{col.x,col.y,col.z},true);
    }
    if(lineReserve){
     // Rank visible segments before submission. Stable catalog order breaks ties;
     // segments outside the screen cannot consume the entire line budget.
     struct Candidate{Vec3 a,b;float score;size_t id;};
     static thread_local std::array<Candidate,lyra_astronomy::lines.size()> candidates{};
     static thread_local std::array<bool,lyra_astronomy::lines.size()> retained{};
     if(reset||motionReset)retained.fill(false);
     size_t n=0;
     for(size_t id=0;id<lyra_astronomy::lines.size();++id){
      auto av=projectedLines[id].a,bv=projectedLines[id].b;
      if(!lyra_astronomy::clipHorizon(av,bv)||!lyra_astronomy::clipForward(av,bv,{basis.forward.x,basis.forward.y,basis.forward.z},.015f))continue;
      const Vec3 a{av.x,av.y,av.z},b{bv.x,bv.y,bv.z};
      const float score=lyra_astronomy::segmentCoverage(av,bv,{basis.forward.x,basis.forward.y,basis.forward.z},{basis.right.x,basis.right.y,basis.right.z},{basis.up.x,basis.up.y,basis.up.z});
      if(score<=0.f)continue;
      candidates[n++]={a,b,lyra_astronomy::linePriority(score,retained[id]),id};
     }
     const size_t quota=std::min(n,limit-count-labelReserve);
     if(quota<n)std::partial_sort(candidates.begin(),candidates.begin()+quota,candidates.begin()+n,[](const Candidate& a,const Candidate& b){
      // Quantized coverage avoids small rotation changing the priority of
      // equally visible lines; native clipping handles the screen edges.
      const int x=int(a.score*32.f),y=int(b.score*32.f);
      return x==y?a.id<b.id:x>y;
     });
     retained.fill(false);
     const float halfWidth=lyra_astronomy::lineHalfWidth(skyRadius,ambientAstronomyLineThickness.load());
     const float gain=brightness*lyra_astronomy::lineOpacity(lineOpacity);
     for(size_t i=0;i<quota;++i){
      const auto& c=candidates[i];const Vec3 a=c.a,b=c.b;
      retained[c.id]=true;
      const Vec3 p=eye+a*skyRadius,q=eye+b*skyRadius,axis=cross(q-p,a+b);
      if(magnitude2(axis)<.000001f)continue;
      const Vec3 side=normalized(axis)*halfWidth;
      const float ga=gain*protect(p+cam)*lyra_sky::constellationHorizonFade(a.y),gb=gain*protect(q+cam)*lyra_sky::constellationHorizonFade(b.y);
      emitGradient(p-side,q-side,q+side,p+side,{.68f,.79f,1.f},{ga,gb,gb,ga},{.68f,.79f,1.f},true,true);
     }
    }
    if(labelReserve&&label){
     const Vec3 p=eye+direction(label->v)*skyRadius;
     const float unit=skyRadius*.0019f;
     const lm_lyrics_fx::Color col{.77f,.85f,1.f};
     for(const auto& pixel:namePixels){
      const Vec3 a=p+basis.right*(pixel.x*unit)+basis.up*((pixel.y-17.f)*unit);
      const Vec3 h=basis.right*(unit*.85f),v=basis.up*(unit*.85f);
      const float gain=brightness*.65f*(.45f+.55f*lyra_sky::ease((labelScore-.83f)/.17f));
      emitGradient(a,a+h,a+h+v,a+v,col,{gain,gain,gain,gain},col,true);
     }
    }
   }else if(effect==2){ // Classic small linked star figures on a world-space arc.
    const int clusters=std::max(1,int(std::ceil(f.celestialCount[effect])));
    for(int j=0;j<clusters;++j){const float a=lyra_sky::slotAngle(unsigned(j))+.01f*clock;const Vec3 center=polarSky(a,radius,altitude);std::array<Vec3,5> stars{};const Vec3 tangent{-std::sin(a),0,std::cos(a)};for(int k=0;k<5;++k){const float q=lyra_sky::tau*k/5.f+float(j)*.73f;const float r=(.075f+.025f*lyra_ambient::rand01(123U+unsigned(j)*11U+unsigned(k)))*radius*size;stars[k]=center+tangent*(std::cos(q)*r)+Vec3{0,std::sin(q)*r*.75f*celestialPose.arc,0};}const auto rgb=lyra_sky::shade(f.effectPalettes[effect+1],j%3,.6f);std::array<float,5> starGain{};for(int k=0;k<5;++k){const float v=power*visibilityAt(stars[k])*lyra_sky::slotFade(unsigned(j),f.celestialCount[effect]);starGain[size_t(k)]=v;const float starSize=radius*.0035f*size*celestialPose.size*(.75f+.55f*lyra_ambient::rand01(421U+unsigned(j)*17U+unsigned(k)*7U));billboard(stars[k],starSize,1.f,rgb,v*.85f);billboard(stars[k],starSize*.38f,1.f,lyra_sky::blend(rgb,{1.f,1.f,1.f},.55f),v*.7f);}for(int k=0;k<4;++k)lineFade(stars[k],stars[k+1],radius*.0008f*size,rgb,starGain[size_t(k)]*.30f,starGain[size_t(k+1)]*.30f);}
   }else if((effect==3&&ambientHaloMode.load()==1)||(effect==4&&ambientStreamMode.load()==1)){
    const bool halo=effect==3;
    const int layers=halo?ambientHaloLayers.load():ambientStreamLayers.load();
    const float width=std::clamp(float(halo?ambientHaloWidth.load():ambientStreamWidth.load())*.01f*(halo?1.f:1.18f),.25f,2.5f);
    const auto plan=lyra_celestial::plan(limit-count,f.tier,layers,ambientEffectDensity[effect].load());
    const float widthBase=std::clamp(radius*(halo?.012f:.024f)*std::clamp(size,.25f,2.5f)*width*celestialPose.size,.04f,halo?6.f:10.f);
    auto point=[&](float u,int layer){
     const auto p=halo?lyra_celestial::halo(u*lyra_sky::tau,clock,layer,radius,altitude,reaction[4],f.bass,size):lyra_celestial::stream(u,clock,layer,radius,altitude,f.mid,f.treble,size);
     return anchor+Vec3{p.x,p.y,p.z};
    };
    auto glow=[&](float u,int layer){return halo?lyra_celestial::haloLight(u*lyra_sky::tau,clock,layer):lyra_celestial::streamLight(u,clock,layer);};
    const auto& pal=f.effectPalettes[effect+1];
    // Each neighbouring quad shares its actual edge and endpoint opacity.
    auto ribbonSide=[&](const Vec3& p){
     const Vec3 radial=normalized(Vec3{p.x-anchor.x,0.f,p.z-anchor.z});
     return normalized(radial*(halo?1.f:.45f)+Vec3{0.f,halo?.30f:1.f,0.f})*widthBase;
    };
    for(int layer=0;layer<plan.layers;++layer){
     const float gain=power*(1.f-.16f*layer);
     Vec3 p=point(0.f,layer),ps=ribbonSide(p);
     float aa=gain*visibilityAt(p)*glow(0.f,layer);
     for(int j=0;j<plan.segments;++j){
      const float u=float(j)/plan.segments,v=float(j+1)/plan.segments;
      const Vec3 q=point(v,layer),qs=ribbonSide(q);
      const float ab=gain*visibilityAt(q)*glow(v,layer);
      if(magnitude2(q-p)>.0001f){
       const auto rgb=lyra_sky::blend(pal[size_t(layer)%3],pal[size_t(layer+1)%3],.5f+.5f*std::sin(u*lyra_sky::tau));
       const auto core=lyra_sky::blend(rgb,pal[1],.25f);
       if(plan.bands==2){
        emitGradient(p-ps,q-qs,q,p,rgb,{0.f,0.f,ab,aa},core,false,true);
        emitGradient(p,q,q+qs,p+ps,core,{aa,ab,0.f,0.f},rgb,false,true);
       }else emitGradient(p-ps*.50f,q-qs*.50f,q+qs*.50f,p+ps*.50f,rgb,{aa*.8f,ab*.8f,ab*.65f,aa*.65f},core,false,true);
      }
      p=q;ps=qs;aa=ab;
     }
    }
    for(int i=0;i<plan.sparks&&count<limit;++i){
     const float u=lyra_sky::wrap(.31f*i+lyra_celestial::phase(clock,.085f+.012f*i)/lyra_sky::tau);
     const Vec3 p=point(u,i);
     billboard(p,widthBase*.65f,1.f,pal[size_t(i)%3],power*visibilityAt(p)*glow(u,i)*.85f);
    }
   }else if(effect==3){ // Tilted astral halo, sparse inner arc on higher tiers.
    const int segments=std::max(6,int(f.celestialCount[effect])/2);const float rot=clock*.035f;
    for(int j=0;j<segments;++j){const float a=lyra_sky::tau*j/segments+rot,b=lyra_sky::tau*(j+1)/segments+rot;auto point=[&](float x){return polarSky(x,radius,altitude+std::sin(x)*std::min(12.f,radius*.13f)*size*celestialPose.arc);};const Vec3 p=point(a),q=point(b);const float v=std::max(visibilityAt(p),visibilityAt(q));const auto rgb=lyra_sky::blend(f.effectPalettes[effect+1][0],f.effectPalettes[effect+1][2],.5f+.5f*std::sin(a));line(p,q,radius*(.0018f+.0012f*reaction[4])*size*celestialPose.size,rgb,power*v*.6f);}
   }else if(effect==4&&ambientDeepSpaceMode.load()==0){
    const double range=std::clamp(double(radius)*3.,128.,660.);
    const int step=std::clamp(1600/std::max(10,ambientEffectDensity[effect].load()),16,160);const auto tx=std::int64_t(std::floor(double(visualCam.x)/step)),tz=std::int64_t(std::floor(double(visualCam.z)/256.));
    const int nx=int(std::ceil(range/step)),nz=int(std::ceil(range/256.));
    const double phase=std::remainder(double(clock)*.05,2.*lyra_cosmos::pi);
    const Vec3 eye=visualCam-cam;
    for(int offset=0;offset<=nx&&count<limit;++offset)for(int sign=0;sign<(offset?2:1)&&count<limit;++sign)for(int lane=-nz;lane<=nz&&count<limit;++lane){
     const double x=double(tx+(sign?-offset:offset))*step+std::fmod(double(clock)*4.,double(step));
     auto p0=lyra_cosmos::streamPoint(x,tz+lane,altitude,phase,ambientRealAuroraSeed.load());
     const double d=std::hypot(p0.x-visualCam.x,p0.z-visualCam.z);if(d>=range)continue;
     const Vec3 p{float(p0.x-cam.x),float(p0.y-cam.y),float(p0.z-cam.z)};
     if(dot(p-eye,basis.forward)<0.f)continue;
     const float alpha=power*float(p0.fade*(1.-lyra_cosmos::smooth((d-range*.65)/(range*.35))))*protect(p+cam);
     const auto rgb=lyra_sky::blend(f.effectPalettes[effect+1][0],f.effectPalettes[effect+1][2],float(p0.fade));
     const float w=std::clamp(size*.30f,.08f,1.2f);
     const Vec3 h=basis.right*w,v=basis.up*w;
     emitGradient(p-h-v,p+h-v,p+h+v,p-h+v,rgb,{alpha,alpha,alpha,alpha},rgb,true);
    }
   }else{ // Classic celestial stream: coherent ribbon of travelling, tapered sparks.
    for(int j=0;j<int(std::ceil(f.celestialCount[effect]));++j){const float q=lyra_sky::periodic(lyra_sky::slotAngle(unsigned(j))/lyra_sky::tau+clock*.035f,1.f),ang=q*lyra_sky::tau;const Vec3 p=polarSky(ang,radius+radius*.10f*size*std::sin(ang*3)*celestialPose.arc,altitude+std::min(10.f,radius*.12f)*size*std::sin(ang*2+clock*.1f));const auto rgb=lyra_sky::blend(f.effectPalettes[effect+1][0],f.effectPalettes[effect+1][2],.5f+.5f*std::sin(ang));const float v=visibilityAt(p)*(.45f+.45f*std::sin(ang*3+clock)*std::sin(ang*3+clock));billboard(p,radius*(.003f+.0015f*reaction[5])*size*celestialPose.size,.65f,rgb,power*v*lyra_sky::slotFade(unsigned(j),f.celestialCount[effect]));}
   }
    constexpr unsigned flags[]{lyra_cosmos_director::Clouds,lyra_cosmos_director::Meteor,lyra_cosmos_director::Constellation,0,lyra_cosmos_director::Stream};observeRenderedSky(beforeEffect,flags[effect]);
   }
  }
  f.lastSkyTarget=cosmicTarget;
  lyra_camera::publishCosmos(observedSky,cosmicTarget.x,cosmicTarget.y,cosmicTarget.z);
  // Reserve a small independent trail pass; no history buffers or per-frame allocations.
  if(trailReserve){
   limit=std::min(cap-std::min(cap,groundReserve+waveReserve),count+trailReserve);
   f.trailPhase=std::remainder(f.trailPhase+dt*.52f*ambientTrailSpeed.load()*.01f*(1.f+.55f*reaction[5]),6.2831853f);
   const int lanes=std::clamp(ambientTrailCount.load(),1,6),segments=std::min(14,int((limit-count)/size_t(lanes)));
   const float radius=float(ambientTrailRadius.load()),length=ambientTrailLength.load()*.01f;
   const float gain=intensity*f.trailMix*ambientTrailIntensity.load()*.01f;
   if(segments>=2)for(int lane=0;lane<lanes;++lane){
    auto point=[&](float t){const auto p=lyra_cosmos_director::trail(f.trailPhase,t*length,lane,radius,1.4f+lane*.45f);return f.fieldCenter+Vec3{p.x,p.y,p.z};};
    const auto rgb=f.colors[size_t(lane)%3];
    std::array<Vec3,15> centers{},sides{};
    std::array<float,15> alphas{};
    const float thickness=.045f*ambientTrailSize.load()*.01f;
    for(int j=0;j<=segments;++j)centers[j]=point(float(j)/segments);
    for(int j=0;j<=segments;++j){
     const float t=float(j)/segments;
     const Vec3 tangent=centers[std::min(j+1,segments)]-centers[std::max(0,j-1)];
     const Vec3 axis=cross(tangent,centers[j]-visualCam);
     const Vec3 side=magnitude2(axis)>.000001f?normalized(axis):basis.right;
     sides[j]=side*(thickness*lyra_cosmos_director::trailWidth(t,f.beat));
     alphas[j]=gain*lyra_cosmos_director::trailAlpha(t,reaction[5])*protect(centers[j]);
    }
    for(int j=0;j<segments;++j){
     const auto p=centers[j],q=centers[j+1],a=sides[j],z=sides[j+1];
     emitGradient(p-a,q-z,q+z,p+a,rgb,{alphas[j],alphas[j+1],alphas[j+1],alphas[j]});
    }
   }
  }
  const float groundStrength=atmosphereEnabled?atmosphereStrength*.01f*ambientMusicEffect[6].load()*.01f:0.f;
 const auto groundLook=lyra_atmosphere::groundLook(look,f.bass,f.mid,f.beat,groundStrength);
 f.groundClock=lyra_atmosphere::clockStep(f.groundClock,dt,.24f*ambientGroundRotation.load()*.01f*groundLook.rotation);
 limit=cap-waveReserve;
 if(groundEnabled&&baseIntensity>.01f&&f.groundAlpha>.008f){
  const float beat=std::clamp(f.groundBeat*ambientGroundBeat.load()*.01f,0.f,1.5f);
  const float fixedY=f.fieldCenter.y+.06f+ambientGroundOffset.load()*.1f;
  const bool adaptiveGround=ambientAdaptiveGround.load()&&environment.groundKnown&&!flight&&!water&&std::abs(view.position.x-(environment.groundOrigin.x+.5f))<=1.f&&std::abs(view.position.z-(environment.groundOrigin.z+.5f))<=1.f&&std::abs(view.position.y-environment.groundY)<=2.f;
  if(f.groundFollow.ready&&std::abs(f.groundFollow.y-fixedY)>8.f)f.groundFollow={};
  const float trackedY=f.groundFollow.update(fixedY,float(environment.groundY)+.06f,adaptiveGround,dt);
  const float y=ambientAdaptiveGround.load()?trackedY:fixedY,r=ambientGroundRadius.load()*.1f*(1.f+.13f*beat)*(1.f-.18f*f.flightShape)*groundLook.radius;
  const int mode=groundMode,rings=mode==6||mode==5?3:mode==3?2:1;
  const float height=ambientGroundHeight.load()*.01f*(1.f-.30f*f.flightShape)*groundLook.height,thick=ambientGroundThickness.load()*.01f*groundLook.width,rot=f.groundClock;
  const float groundResponse=musicMode==0?0.f:ambientMusicEffect[6].load()*.01f;
  const float groundOpacity=baseIntensity*shotLook.ground*groundGain*f.groundAlpha*ambientGroundMix.load()*.01f*(.43f+.20f*beat+.05f*treble*groundResponse);
  auto polar=[&](float ang,float radius,float lift){return Vec3{f.fieldCenter.x+std::cos(ang)*radius,y+lift,f.fieldCenter.z+std::sin(ang)*radius};};
  if(lyra_ground::modern(mode)){
   const auto anchor=f.groundAnchor.update(Vec3{f.fieldCenter.x,y,f.fieldCenter.z},ambientGroundRadius.load()*.1f*ambientGroundFadeDistance.load()*.01f,ambientGroundPlacement.load()==1,dt,motionReset);
   const float opacity=groundOpacity*lyra_sky::ease(f.groundAnchor.alpha); // Beta9 smoother distance fade
   const float glow=ambientGroundGlow.load()*.01f;
   const auto mesh=groundLayers>0?lyra_ground::plan(f.tier,budget.segments,int(std::min(groundReserve,limit>count?limit-count:0U)),groundLayers,glow>.01f,mode):lyra_ground::Plan{};
   const int n=mesh.segments;
   for(size_t i=0;i<f.groundLayerFade.size();++i)f.groundLayerFade[i]=lyra_ambient::approach(f.groundLayerFade[i],int(i)<mesh.layers?1.f:0.f,dt,.30f);
   f.groundGlowFade=lyra_ambient::approach(f.groundGlowFade,mesh.glow?glow:0.f,dt,.40f);
   const float groundGlow=f.groundGlowFade;
   if(n>=8){
    const float step=lyra_ground::tau/n,width=std::max(.015f,.045f*thick);
    auto gp=[&](float a,float rad,float h){return Vec3{anchor.x+std::cos(a)*rad,anchor.y+h,anchor.z+std::sin(a)*rad};};
    auto sample=[&](int j){return lyra_ambient::band(f.bands,lyra_ground::spectrumPosition(j,n));};
    auto strip=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d,const lm_lyrics_fx::Color& rgb,float alpha){
     emitGradient(a,b,c,d,rgb,{alpha*.75f,alpha*.75f,alpha,alpha},rgb,false,true);
    };
    for(int k=0;k<mesh.layers;++k){
     const float layer=float(k)/3.f,rad=r*(1.f-.15f*k);
     const auto& pulse=f.groundPulses.values[(f.groundPulses.cursor+3U-unsigned(k))%4U];
     const float rippleAlpha=lyra_ground::Pulses::fade(pulse);
     if(mode==17&&rippleAlpha<.005f)continue;
     for(int j=0;j<n;++j){
      const float a=rot+j*step,b=a+step,band=sample(j),next=sample(j+1);
      const auto rgb=lyra_sky::blend(f.effectPalettes[6][size_t(k%3)],f.effectPalettes[6][size_t((k+1)%3)],.5f+.5f*std::sin(a));
      const float gain=opacity*(1.f-.34f*layer)*(mode==17?1.f:f.groundLayerFade[size_t(k)]);
      if(mode==16){
       const float hh=height*(.08f+.90f*band+.28f*beat),nn=height*(.08f+.90f*next+.28f*beat);
       const float gap=step*.14f;
       const Vec3 p=gp(a+gap,rad,0),q=gp(b-gap,rad,0);
       strip(p,q,gp(b-gap,rad,nn),gp(a+gap,rad,hh),rgb,gain);
       if(mesh.glow)strip(gp(a+gap,rad-width,hh),gp(b-gap,rad-width,nn),gp(b-gap,rad+width,nn),gp(a+gap,rad+width,hh),rgb,gain*groundGlow*.6f);
      }else if(mode==17){
       const float rr=r*lyra_ground::Pulses::radius(pulse),w=width*(1.f+beat+band);
       const float h=height*.075f*band;
       strip(gp(a,rr,h),gp(b,rr,h),gp(b,rr+w,h),gp(a,rr+w,h),rgb,gain*rippleAlpha);
       if(mesh.glow)emitGradient(gp(a,std::max(.01f,rr-w*2),h),gp(b,std::max(.01f,rr-w*2),h),gp(b,rr,h),gp(a,rr,h),rgb,{0.f,0.f,gain*rippleAlpha*groundGlow,gain*rippleAlpha*groundGlow},rgb,false,true);
      }else if(mode==18){
       // Hexagonal cells: planar polygon rings with radial seams, lifted by spectrum.
       const auto hex=[&](float angle,float rr,float lift){
        const float corrected=lyra_ground::hexRadius(angle-rot,rr);
        return gp(angle,corrected,lift);
       };
       const float h=height*(.035f+.22f*band+.12f*beat);
       strip(hex(a,rad-width,h),hex(b,rad-width,h),hex(b,rad+width,h),hex(a,rad+width,h),rgb,gain);
       if(mesh.glow&&j%2==0)strip(hex(a,rad*.7f,0),hex(a+step*.16f,rad*.7f,0),hex(a+step*.16f,rad,h),hex(a,rad,h),rgb,gain*groundGlow*.65f);
      }else{
       // Beta9: Harmonic Waves gains a standing-wave interference pattern.
       const float node=lyra_ground::interference(a,f.groundClock,layer),node2=lyra_ground::interference(b,f.groundClock,layer);
       const float h=height*lyra_ground::wave(a,f.groundClock,band,f.mid*groundResponse,layer*3.2f)*(.55f+.75f*node);
       const float h2=height*lyra_ground::wave(b,f.groundClock,next,f.mid*groundResponse,layer*3.2f)*(.55f+.75f*node2);
       strip(gp(a,rad-width,h),gp(b,rad-width,h2),gp(b,rad+width,h2),gp(a,rad+width,h),rgb,gain*(.45f+.75f*node));
       if(mesh.glow)emitGradient(gp(a,rad-width*3,h),gp(b,rad-width*3,h2),gp(b,rad-width,h2),gp(a,rad-width,h),rgb,{0.f,0.f,gain*groundGlow*.75f,gain*groundGlow*.75f},rgb,false,true);
      }
     }
    }
   }
  }else if(mode>=13){
   // At most three quads per segment; preserve the existing ground quota.
   const int n=budget.segments;const float step=lyra_sky::tau/n;
   for(int j=0;j<n;++j){
    const float a=j*step+rot,z=a+step;
    const float band=lyra_ambient::band(f.bands,float(j)/std::max(1,n-1));
    const auto rgb=f.effectPalettes[6][size_t(j*3/n)%3];
    const float width=std::max(.015f,thick*.065f);
    if(mode==13){
     for(int k=0;k<2;++k){const float radius=r*(k==0?.75f:1.f);
      auto point=[&](float ang,int index){const float sample=lyra_ambient::band(f.bands,float(index%n)/std::max(1,n-1));return polar(ang,radius,height*(.15f+sample*.85f+.20f*beat+.08f*std::sin(ang*4.f-f.t*1.2f+k*3.14f)));};
      const Vec3 p=point(a,j),q=point(z,j+1);emit(p,q,q+Vec3{0,width,0},p+Vec3{0,width,0},rgb,groundOpacity*(k==0?.65f:1.f));
     }
    }else if(mode==14){
     const float inner=r*.22f,outer=r*(.55f+.35f*band+.10f*std::min(beat,1.f));
     emitGradient(polar(a,inner,0),polar(z,inner,0),polar(z,outer,height*.15f*band),polar(a,outer,height*.15f*band),rgb,{0.f,0.f,groundOpacity*.85f,groundOpacity*.85f});
    }else{
     for(int k=0;k<3;++k){const float phase=lyra_sky::periodic(f.t*.75f+k/3.f,1.f);
      const float radius=r*(.15f+.85f*phase),gain=(1.f-phase)*(.35f+.65f*beat);
      emit(polar(a,radius,0),polar(z,radius,0),polar(z,radius+width*(1.f+band),0),polar(a,radius+width*(1.f+band),0),rgb,groundOpacity*gain);
     }
    }
   }
  }else if(mode>=7){
   const int n=budget.segments;const float step=6.2831853f/n;
   for(int j=0;j<n;++j){const float a=j*step+rot,z=a+step;const float band=lyra_ambient::band(f.bands,float(j)/std::max(1,n-1));const auto rgb=f.effectPalettes[6][size_t(j*3/n)%3];const float width=(.05f+.10f*beat)*thick;
    if(mode==7||mode==8){if(mode==8&&j%4!=0)continue;const float hh=height*(mode==7?.10f+1.4f*band+.32f*beat:.22f+1.1f*beat+.7f*band);const float b=a+step*.6f;const Vec3 p=polar(a,r,0),q=polar(b,r,0),u=polar(a,r+width,0),v=polar(b,r+width,0),dy{0,hh,0};emit(p,q,q+dy,p+dy,rgb,groundOpacity);emit(u,u+dy,v+dy,v,rgb,groundOpacity*.65f);if(f.tier>0){emit(p,p+dy,u+dy,u,rgb,groundOpacity*.55f);emit(q,v,v+dy,q+dy,rgb,groundOpacity*.55f);emit(p+dy,q+dy,v+dy,u+dy,rgb,groundOpacity*.85f);}}
    else if(mode==9){const int levels=f.tier==0?2:4;for(int k=0;k<levels;++k){const float e=float(k)*1.5707963f/levels;const float rad=r*std::cos(e),hh=height*r*std::sin(e)*(.65f+.2f*beat);emit(polar(a,rad,hh),polar(z,rad,hh),polar(z,rad,hh+width),polar(a,rad,hh+width),rgb,groundOpacity*.45f);if(j%4==0){const float next=float(k+1)*1.5707963f/levels;emit(polar(a,rad,hh),polar(a+.025f,rad,hh),polar(a+.025f,r*std::cos(next),height*r*std::sin(next)*(.65f+.2f*beat)),polar(a,r*std::cos(next),height*r*std::sin(next)*(.65f+.2f*beat)),rgb,groundOpacity*.45f);}}}
    else {const int layers=mode==10?2:1;for(int k=0;k<layers;++k){auto point=[&](float x,float fraction){const float rr=mode==10?r*(.8f+.18f*fraction):mode==12?r*(.8f+.2f*std::cos(x*6.f)):r;const float hh=mode==10?height*(.1f+2.f*fraction+.2f*beat):mode==12?height*(.1f+.85f*std::pow(.5f+.5f*std::cos(x*6.f),2.f)*(1.f+beat)):height*(.35f+.25f*std::sin(x*4.f-f.t*2.f)+.6f*band+.25f*beat);return polar(x+k*3.14159265f,rr,hh);};const auto p=point(a,float(j)/n),q=point(z,float(j+1)/n);emit(p,q,q+Vec3{0,width*2.f,0},p+Vec3{0,width*2.f,0},rgb,groundOpacity);if(f.tier>0)emit(p,q,q+Vec3{width,0,0},p+Vec3{width,0,0},rgb,groundOpacity*.65f);}}
   }
  }else for(int ring=0;ring<rings;++ring)for(int j=0;j<budget.segments;++j){
   const float rotation=rot*(mode==3||mode==6?1.f:.3f),a=6.2831853f*j/budget.segments+rotation,z=6.2831853f*(j+1)/budget.segments+rotation;
   const float rr=r+ring*.38f+(mode==5?std::fmod(f.t*.7f+ring*.45f,1.f):0.f);
   const float band=lyra_ambient::band(f.bands,float(j)/std::max(1,budget.segments-1));
   const float width=thick*(mode==1?.08f+1.1f*band:mode==4?.07f+.36f*std::pow(.5f+.5f*std::cos(a*6.f),3.f):.055f+beat*.085f);
   const float lift=mode==2?(.10f+.16f*f.mid*groundResponse)*std::sin(a*4.f+f.t*1.8f):0.f;
   auto v=[&](float angle,float dist){return Vec3{f.fieldCenter.x+std::cos(angle)*dist,y+lift,f.fieldCenter.z+std::sin(angle)*dist};};
   if(mode==3&&j%4==3)continue;
   const float fadeRing=mode==5?1.f-std::fmod(f.t*.7f+ring*.45f,1.f):1.f;
   emit(v(a,rr),v(z,rr),v(z,rr+width),v(a,rr+width),lyra_sky::blend(f.effectPalettes[6][size_t(j*3/budget.segments)%3],f.effectPalettes[6][size_t((j*3/budget.segments+1)%3)],.5f+.5f*std::sin(a)),groundOpacity*fadeRing);
  }
 }
 if(waveReserve&&waveEnabled){
  limit=cap;
  const int segments=std::min(lyra_atmosphere::waveSegments(f.tier),int(waveReserve/std::max<size_t>(1,lyra_atmosphere::activeWaves(f.beatWaves))));
  if(segments>=4)for(const auto& wave:f.beatWaves.waves){
   const float opacity=lyra_atmosphere::Waves::opacity(wave)*baseIntensity*shotLook.ground*f.groundAlpha*ambientMusicStrength.load()*.01f*ambientMusicEffect[6].load()*.01f;
   if(opacity<.008f)continue;
   const float radius=lyra_atmosphere::Waves::radius(wave,std::min(12.f,budget.radius*.55f));
   const float width=.10f+.14f*wave.energy;
   auto point=[&](float a,float r){return Vec3{wave.x+std::cos(a)*r,wave.y,wave.z+std::sin(a)*r};};
   for(int j=0;j<segments&&count<limit;++j){
    const float a=lyra_sky::tau*j/segments,z=lyra_sky::tau*(j+1)/segments;
    const float gain=opacity*protect(point((a+z)*.5f,radius));
    emitGradient(point(a,radius),point(z,radius),point(z,radius+width),point(a,radius+width),f.effectPalettes[6][size_t(j*3/segments)%3],{0.f,0.f,gain,gain});
   }
  }
 }
 if(seasonal&&seasonReserve&&baseIntensity>.008f){
  limit=std::min(curtain.cap,count+seasonReserve);
  const float opacity=baseIntensity*f.skyGain*f.seasonFade.mix;
  const Vec3 center=f.fieldCenter;
  auto unit=[](uint32_t seed){return lyra_ambient::rand01(seed);};
  if(seasonal==1){
   for(size_t i=0;i<seasonReserve;++i){
    const uint32_t seed=uint32_t(i)*73471U+17U;
    const float angle=unit(seed)*lyra_sky::tau;
    const float r=3.f+unit(seed+1)*std::min(22.f,budget.radius);
    const float phase=lyra_sky::periodic(unit(seed+2)+f.t*(.045f+.035f*unit(seed+3)),1.f);
    const Vec3 p=center+Vec3{std::cos(angle)*r+.4f*std::sin(f.t*.6f+angle),11.f-phase*15.f,std::sin(angle)*r};
    const float fade=lyra_ambient::fade(phase*8.f)*lyra_ambient::fade((1.f-phase)*8.f);
    billboard(p,.035f+.025f*unit(seed+4),1.f,{.82f,.92f,1.f},opacity*.72f*fade*protect(p));
   }
  }else{
   constexpr std::array<lm_lyrics_fx::Color,4> colors{{{1.f,.72f,.22f},{.45f,.81f,1.f},{1.f,.42f,.65f},{.88f,.84f,1.f}}};
   const int bursts=1+f.tier, sparks=16;
   const float celebrationGain=calendar.midnight?1.f:.75f;
   const float period=calendar.midnight?3.2f:4.8f;
   for(int j=0;j<bursts;++j){
    const float cycle=f.t/period+float(j)/bursts;
    const float age=lyra_sky::periodic(cycle,1.f);
    const uint32_t seed=uint32_t(std::floor(cycle))*977U+uint32_t(j)*101U+31U;
    const float a=unit(seed)*lyra_sky::tau;
    const Vec3 origin=center+Vec3{std::cos(a)*18.f,13.f+unit(seed+1)*10.f,std::sin(a)*18.f};
    const float progress=std::clamp((age-.18f)/.72f,0.f,1.f);
    const float radius=(2.1f+1.4f*unit(seed+2))*progress;
    const float alpha=opacity*celebrationGain*lyra_ambient::fade(progress*8.f)*lyra_ambient::fade((1.f-progress)*3.f);
    for(int k=0;k<sparks;++k){
     const float y=1.f-2.f*(float(k)+.5f)/sparks,ring=std::sqrt(std::max(0.f,1.f-y*y)),phi=float(k)*2.3999632f;
     const float shape=seed%3U==0?1.f:seed%3U==1?.50f:1.25f;
     const Vec3 p=origin+Vec3{std::cos(phi)*ring*radius,y*radius*shape-progress*progress*1.2f,std::sin(phi)*ring*radius};
     billboard(p,.075f*(1.f-.6f*progress),1.f,colors[(seed+uint32_t(k))%colors.size()],alpha*protect(p));
    }
   }
   // Use only the remaining seasonal quota for falling confetti.
   const size_t used=size_t(bursts*sparks);
   const size_t confetti=std::min(seasonReserve>used?seasonReserve-used:0U,limit-count);
   for(size_t i=0;i<confetti;++i){
    const uint32_t seed=uint32_t(i)*13751U+501U;
    const float a=unit(seed)*lyra_sky::tau,r=3.f+unit(seed+1)*std::min(15.f,budget.radius);
    const float q=lyra_sky::periodic(unit(seed+2)+f.t*.09f,1.f);
    const Vec3 p=center+Vec3{std::cos(a)*r,8.f-q*10.f,std::sin(a)*r};
    const float spin=f.t*(1.f+unit(seed+3))+a;
    const Vec3 u=(basis.right*std::cos(spin)+basis.up*std::sin(spin))*.06f,v=(basis.up*std::cos(spin)-basis.right*std::sin(spin))*.025f;
    emit(p-u-v,p+u-v,p+u+v,p-u+v,colors[seed%colors.size()],opacity*.58f*lyra_ambient::fade(q*8.f)*lyra_ambient::fade((1.f-q)*8.f)*protect(p));
   }
  }
 }
 {const auto cs=lyra_newenv::renderCacheStats();
  lyra_newenv::diagQuadsPerFrame=int(count);
  lyra_newenv::diagCacheHitsPerFrame=int(cs.hits-beta14CacheStart.hits);
  lyra_newenv::diagCacheMissesPerFrame=int(cs.misses-beta14CacheStart.misses);
  lyra_newenv::diagCulledPerFrame=beta14Culled;}
 ambientDiagnosticBudget=(unsigned(curtain.cap)<<16)|unsigned(count);ambientDiagnosticSky=int(f.skyGain*100.f+.5f);ambientDiagnosticScene=int(f.musicDirector.current);ambientDiagnosticPhase=int(phase);ambientDiagnosticStamp=now;
 if(!count)return;
 ColorGuard guard(colors);
 nativeTrace26703(44,"tessellator begin");tessBegin(tess,nullptr,1,int(count*4),0);nativeTrace26703(45,"tessellator returned");
 {float lastAlpha=-1.f;lm_lyrics_fx::Color lastRgb{-1.f,-1.f,-1.f};
 for(size_t i=0;i<count;++i){const auto& q=quads[i];const std::array<Vec3,4> points{q.a,q.b,q.c,q.d};for(size_t j=0;j<4;++j){const auto& rgb=j<2?q.rgb:q.rgbTop;if(q.alpha[j]!=lastAlpha||rgb!=lastRgb){lastAlpha=q.alpha[j];lastRgb=rgb;tessColor(tess,rgb[0],rgb[1],rgb[2],lastAlpha);}const auto& v=points[j];tessVertex(tess,v.x,v.y,v.z);}}}
 alignas(8) char texture[0x58]{};nativeTrace26703(46,"mesh begin");renderMesh(ctx,tess,&material,texture);nativeTrace26703(47,"mesh returned");
}


// Lightweight player-attached cosmetic pass. It uses the already verified
// colored-quad renderer and never takes camera ownership.
inline void renderCosmetics(void* renderer,void* ctx,const Pose& view,int64_t now){
 if(!cosmeticActive()||!installed.load(std::memory_order_acquire)||!profile||!valid(renderer)||!valid(ctx))return;
 if(!view.world||!view.time||now-view.time>1500)return;
 auto* rp=read<void*>(renderer,profile->rendererPlayer);auto* tess=read<void*>(ctx,profile->tessellator);auto* holder=read<float*>(ctx,0x30);
 if(!valid(rp)||!valid(tess)||!valid(holder))return;
 const Vec3 cam=read<Vec3>(rp,profile->camera);if(!std::isfinite(cam.x)||!std::isfinite(cam.y)||!std::isfinite(cam.z)||magnitude2(cam-view.position)>1024.f)return;
 resolveMaterial(now);if(!material)return;
 static thread_local lyra_cosmetic::Anchor anchor;static thread_local std::array<lyra_cosmetic::Visibility,4> visibility{};static thread_local uintptr_t world=0,actor=0;static thread_local int64_t last=0;static thread_local float clock=0;
 const float dt=world==view.world&&actor==view.player&&last&&now>=last?std::clamp(float(now-last)*.001f,0.f,.1f):0.f;
 if(!dt){anchor={};clock=0;}world=view.world;actor=view.player;last=now;clock+=dt;
 anchor.update({view.position.x,view.position.y,view.position.z},view.yaw,dt,18.f);
 const Vec3 base{anchor.value.x,anchor.value.y,anchor.value.z};
 const float sy=std::sin(anchor.yaw),cy=std::cos(anchor.yaw);const Vec3 forward{sy,0,cy},right{cy,0,-sy},up{0,1,0};
 bool native=false;const auto basis=checkedCameraBasis(rp,cameraBasis(view,cam),native);(void)native;
 const auto signal=lyra_music_signal::shared.read();const float energy=signal.fresh(uint64_t(now))?std::clamp(signal.energy+.55f*signal.onset,0.f,1.4f):0.f;
 struct Quad{Vec3 a,b,c,d;lm_lyrics_fx::Color rgb;float alpha;};std::array<Quad,176> quads{};size_t count=0;
 auto emit=[&](Vec3 a,Vec3 b,Vec3 c,Vec3 d,lm_lyrics_fx::Color rgb,float alpha){
  if(count+1>=quads.size()||alpha<=.008f)return;
  const float opacity=std::clamp(alpha,0.f,1.f);
  quads[count++]={a-cam,b-cam,c-cam,d-cam,rgb,opacity};
  quads[count++]={d-cam,c-cam,b-cam,a-cam,rgb,opacity};
 };
 auto ring=[&](Vec3 center,float radius,float width,float alpha,lm_lyrics_fx::Color color,int segments){
  for(int i=0;i<segments&&count<quads.size();++i){const float a=6.2831853f*i/segments,z=6.2831853f*(i+1)/segments;auto p=[&](float t,float r){return center+right*(std::cos(t)*r)+forward*(std::sin(t)*r);};emit(p(a,radius-width),p(z,radius-width),p(z,radius+width),p(a,radius+width),color,alpha);}
 };
 auto billboard=[&](Vec3 p,float size,lm_lyrics_fx::Color color,float alpha){const Vec3 r=basis.right*size,u=basis.up*size;emit(p-r-u,p+r-u,p+r+u,p-r+u,color,alpha);};
 const auto poseKind=lyra_cosmetic::posture(view.gliding,view.inWater);
 const float posture=lyra_cosmetic::bodyHeight(poseKind);
 const int preview=cosmeticPreview.load();
 for(size_t i=0;i<cosmetics.size();++i){
  auto& c=cosmetics[i];const bool selected=int(i)==preview;
  const float reveal=visibility[i].update(selected||(c.enabled.load()&&c.equipped.load()),dt);
  if(reveal<.008f)continue;
  const float scale=c.scale.load()*.01f,opacity=c.opacity.load()*.01f*reveal*(selected&&(!c.enabled.load()||!c.equipped.load())?.72f:1.f),react=c.reactive.load()?energy:0.f;
  const float pulse=1.f+react*.10f,glow=.55f+.45f*c.glow.load()*.01f;
  const float offset=c.offset.load()*.006f,motion=c.motion.load()*.01f;
  if(i==0){
   const Vec3 center=base+up*(posture-.12f+offset);ring(center,.27f*scale*pulse,.022f*scale,opacity*glow,{.72f,.75f,1.f},20);
   for(int k=0;k<6;++k){const float a=6.2831853f*k/6.f;const Vec3 p=center+right*(std::cos(a)*.24f*scale)+forward*(std::sin(a)*.24f*scale),tip=p+up*(.14f*scale);emit(p-right*.021f,p+right*.021f,tip+right*.010f,tip-right*.010f,{.92f,.82f,1.f},opacity*.75f);}
  }else if(i==1){
   const Vec3 center=base+up*(posture*.57f+offset)-forward*(.10f*scale);const float flap=std::sin(clock*(1.3f+motion*1.7f))*.09f*motion*(poseKind==lyra_cosmetic::Posture::Standing?1.f:.45f);
   for(int side=-1;side<=1;side+=2){const Vec3 s=right*float(side),root=center+s*.05f,inner=root+s*(.25f*scale),outer=root+s*((.68f+flap)*scale),low=center+s*(.43f*scale)-up*(.54f*scale),high=center+s*(.49f*scale)+up*(.45f*scale);emit(root,inner,high,outer,{.50f,.82f,1.f},opacity*.55f*glow);emit(root,outer,low,center-up*(.15f*scale),{.68f,.55f,1.f},opacity*.45f*glow);}
  }else if(i==2){
   const Vec3 center=base+up*(.055f+offset);ring(center,(.48f+.04f*react)*scale,.020f*scale,opacity*glow,{.35f,.88f,1.f},24);ring(center,(.31f+.06f*react)*scale,.012f*scale,opacity*.62f,{.75f,.55f,1.f},20);
  }else{
   const float orbit=.65f+motion*.35f;const float a=clock*orbit+.8f;const Vec3 p=base+right*((.55f+.08f*react)*scale)+up*(posture*.62f+offset+.07f*std::sin(a*1.7f))+forward*(.16f*std::cos(a));
   billboard(p,.17f*scale*pulse,{.95f,.82f,.52f},opacity*.48f*glow);billboard(p+right*.05f,.09f*scale,{1.f,.95f,.78f},opacity*.82f);
   if(c.particles.load())for(int k=0;k<6;++k){const float q=a+6.2831853f*k/6.f;billboard(p+right*(std::cos(q)*.28f)+up*(std::sin(q)*.18f),.025f*scale,{.75f,.82f,1.f},opacity*.45f);}
  }
 }
 if(!count)return;
 ColorGuard guard(holder);
 tessBegin(tess,nullptr,1,int(count*4),0);
 for(size_t i=0;i<count;++i){const auto& q=quads[i];tessColor(tess,q.rgb[0],q.rgb[1],q.rgb[2],q.alpha);for(const auto& v:std::array<Vec3,4>{q.a,q.b,q.c,q.d})tessVertex(tess,v.x,v.y,v.z);}
 alignas(8) char texture[0x58]{};renderMesh(ctx,tess,&material,texture);
}

// Independent native colored-quad card; no undocumented texture binding.
inline void renderHolo(void* renderer,void* ctx,const Pose& view,int64_t now){
    if(!installed.load()||!profile||!valid(renderer)||!valid(ctx))return;
    if(native26703Active.load()&&!currentPose26703(view,now))return;
    struct State{lyra_world_music::Reveal reveal;lyra_world_music::Detail detail;lyra_world_music::CoverBlend coverBlend;lyra_world_music::BlendedCover blendCache;lyra_cine_v2::CardPresence presence;lyra_cine_v2::VocalEnvelope vocal;lyra_cine_v2::CardLayoutBlend layoutBlend;HoloCue cue;std::shared_ptr<const HoloCover> cover;std::vector<Pixel> title,artist;Vec3 anchor{};CameraBasis orientation{};uintptr_t world=0,actor=0;int64_t last=0;bool anchored=false;float vocalMix=0.f,coverMix=0.f;lm_lyrics_fx::Color primary{},accent{};bool paletteReady=false;std::array<float,3> band{};};
    static thread_local State st;
    if(!holoEnabled.load()){if(st.last)st=State{};return;}
    auto* rp=read<void*>(renderer,profile->rendererPlayer);auto* tess=read<void*>(ctx,profile->tessellator);auto* colors=read<float*>(ctx,0x30);
    if(!valid(rp)||!valid(tess)||!valid(colors))return;
    const Vec3 cam=read<Vec3>(rp,profile->camera);
    if(!std::isfinite(cam.x)||!std::isfinite(cam.y)||!std::isfinite(cam.z)||magnitude2(cam-view.position)>1024.f)return;
    bool reset=st.world!=view.world||st.actor!=view.player||!st.last||now<st.last||now-st.last>1500;
    if(reset){st=State{};st.world=view.world;st.actor=view.player;}
    const float dt=reset?.016f:std::clamp(float(now-st.last)*.001f,0.f,.2f);st.last=now;
    {std::unique_lock lock(holoMutex,std::try_to_lock);if(lock){
        if(st.cue.track!=holoCue.track||st.cue.title!=holoCue.title||st.cue.artist!=holoCue.artist){
            auto title=latinDisplay(holoCue.title),artist=latinDisplay(holoCue.artist);
            title=title.substr(0,26);artist=artist.substr(0,20);
            st.vocal={};st.layoutBlend={};st.title=glyphs(title.empty()?"NOW PLAYING":title);st.artist=glyphs(artist);st.anchored=false;
        }
        if(st.cue.art!=holoCue.art){st.cover.reset();st.coverMix=0.f;st.coverBlend={};st.blendCache={};}
        if(holoCue.art&&!st.cover)for(const auto& entry:holoCovers)if(entry.first==holoCue.art){st.cover=entry.second;break;}
        st.cue=holoCue;
    }}
    const bool fresh=st.cue.time&&now>=st.cue.time&&now-st.cue.time<1800;
    float alpha=st.reveal.update(st.cue.track,fresh&&st.cue.playing,holoAlways.load(),holoIntro.load(),st.cue.vocal,st.cue.elapsed,st.cue.total,holoDuration.load(),dt);
    if(alpha<.005f){st.anchored=false;st.vocal={};st.layoutBlend={};return;}
    if(lyra_camera::trackTransitionVisible()){st.presence.alpha=0.f;st.anchored=false;return;}
    alpha*=holoOpacity.load()*.01f;
    // During vocals a persistent card moves away from the lyric lane and dims.
    st.vocalMix=st.vocal.update(fresh&&st.cue.vocal,dt);
    alpha*=1.f-.38f*st.vocalMix;
    const int wanted=std::max(0,std::clamp(st.cue.tier,0,3)-effectivePressure());
    const int resolution=st.detail.update(wanted,dt);
    st.coverBlend.update(resolution,dt);
    const int tier=std::clamp(holoStyle.load(),0,3);
    st.coverMix=lyra_world_music::approach(st.coverMix,st.cover?1.f:0.f,dt,7.f);
    bool native=false;auto basis=checkedCameraBasis(rp,cameraBasis(view,cam),native);
    const float dist=holoDistance.load()*.1f;float scale=holoSize.load()*.01f*dist*.25f;
    Vec3 visualCam=cam;
    const auto cinematic=lyra_camera::view();
    bool cineBasis=false;
    if(cinematic.valid){
        const Vec3 p{cinematic.x,cinematic.y,cinematic.z},fwd{cinematic.fx,cinematic.fy,cinematic.fz},up{cinematic.ux,cinematic.uy,cinematic.uz};
        if(magnitude2(p-cam)<100.f&&magnitude2(fwd)>.9f&&magnitude2(fwd)<1.1f&&magnitude2(up)>.9f&&magnitude2(up)<1.1f&&std::abs(dot(fwd,up))<.05f){visualCam=p;basis={fwd,normalized(cross(fwd,up)),up};cineBasis=true;}
    }
    const bool autoCine=cinematic.valid;
    const bool opening=st.cue.elapsed>=0&&st.cue.elapsed<holoDuration.load()*1000;
    const bool ending=st.cue.total>0&&st.cue.total-st.cue.elapsed<=1800;
    if(st.presence.updateMode(autoCine)){st.layoutBlend={};st.anchored=false;}
    // The validated cinematic basis is mandatory; a stale or incompatible
    // camera snapshot must not accidentally render a full-size normal card.
    if(autoCine&&(!cineBasis||holoCinematicMode.load()==2)){st.presence.alpha=0.f;st.anchored=false;return;}
    const bool show=!autoCine||lyra_cine_v2::cardVisible(holoCinematicMode.load(),cinematic.shot,cinematic.shotProgress,st.cue.vocal||st.vocalMix>.25f,opening,ending);
    alpha*=st.presence.update(show,dt);
    if(alpha<.005f){st.anchored=false;return;}
    const auto layout=st.layoutBlend.update(lyra_cine_v2::cardLayout(st.vocalMix,cinematic.shot,cinematic.shotProgress,autoCine),dt,autoCine);
    if(autoCine)scale=lyra_cine_v2::cardScale(scale,dist,layout.size);
    const Vec3 desired=visualCam+basis.forward*dist+basis.up*((autoCine?0.f:holoHeight.load()*.1f)+layout.y*dist)+basis.right*(autoCine?layout.x*dist:st.vocalMix*dist*.26f);
    if(!st.anchored||!holoStay.load()||autoCine){
        // Camera-relative tracking avoids tick-rate jitter; never interpolate across teleports.
        st.anchor=desired;if(!st.anchored)st.orientation=basis;st.anchored=true;
    }
    const float d2=magnitude2(st.anchor-visualCam);if(d2>36.f*36.f||dot(st.anchor-visualCam,basis.forward)<.3f)return;
    alpha*=1.f-lyra_world_music::unit((std::sqrt(d2)-24.f)/12.f);
    if(alpha<.005f)return;
    if(!holoFacing.load()&&!autoCine)basis=st.orientation;
    // Beta9 smoother entry: card settles from slightly smaller/lower.
    const float entry=st.reveal.progress*st.reveal.progress*(3.f-2.f*st.reveal.progress);
    scale*=.965f+.035f*entry;
    const Vec3 center=st.anchor-cam-basis.up*((1.f-entry)*.05f*scale);
    resolveMaterial(now);if(!material)return;
    struct Quad{float x,y,w,h,z;lm_lyrics_fx::Color color;float a;};
    static thread_local std::array<Quad,lyra_world_music::quadBudget> quads{};size_t count=0;
    auto rect=[&](float x,float y,float w,float h,float z,lm_lyrics_fx::Color c,float a){const float opacity=a*alpha;if(count<quads.size()&&opacity>.002f&&w>0.f&&h>0.f)quads[count++]={x,y,w,h,z,c,opacity};};
    const auto wantAccent=lm_lyrics_fx::fromArgb(lyricCoverColors[2].load());
    const auto wantPrimary=lm_lyrics_fx::fromArgb(lyricCoverColors[0].load());
    if(!st.paletteReady){st.accent=wantAccent;st.primary=wantPrimary;st.paletteReady=true;}
    else for(size_t i=0;i<3;++i){st.accent[i]=lyra_world_music::approach(st.accent[i],wantAccent[i],dt,3.f);st.primary[i]=lyra_world_music::approach(st.primary[i],wantPrimary[i],dt,3.f);}
    const auto accent=st.accent,primary=st.primary;
    const float glow=holoGlow.load()*.01f;
    const float width=2.0f,height=tier==0?.45f:.95f;
    rect(-width*.5f,-height*.5f,width,height,.018f,{.025f,.04f,.07f},.77f);
    rect(-width*.5f,height*.5f,width,.012f,.012f,accent,.86f);
    rect(-width*.5f,-height*.5f,width,.012f,.012f,accent,.8f);
    if(glow>.01f){rect(-1.025f,height*.5f,2.05f,.035f,.022f,primary,glow*.35f);rect(-1.025f,-height*.5f-.025f,2.05f,.035f,.022f,primary,glow*.35f);}
    const int grid=tier?lyra_world_music::resolutionGrid(resolution):0;
    if(grid){rect(-.94f,-.33f,.70f,.70f,.004f,primary,.5f*(1.f-st.coverMix));rect(-.72f,-.12f,.26f,.26f,-.005f,accent,.75f*(1.f-st.coverMix));}
    if(grid&&st.cover){
        const auto& level=st.cover->levels[size_t(resolution)];
        const float step=.70f/float(grid);
        if(level.grid==grid){
            const auto& old=st.cover->levels[size_t(st.coverBlend.previous)];
            const auto& displayed=st.coverBlend.mix<1.f?st.blendCache.get(old,level,st.coverBlend.previous,resolution,st.coverBlend.mix):level;
            for(const auto& run:displayed.runs)
                rect(-.94f+run.x*step,.37f-(run.y+run.height)*step,step*run.length,step*run.height,0.f,lm_lyrics_fx::fromArgb(run.argb),float(run.argb>>24)/255.f*st.coverMix);
        }
    }
    // Text geometry is regenerated on track changes only. Fit each line to its available width.
    auto text=[&](const std::vector<Pixel>& pixels,const HoloTextPtr& shaped,float x,float y,float available,float maxScale,lm_lyrics_fx::Color color){
        if(shaped&&!shaped->runs.empty()){
            const float unitScale=std::min(available/std::max(1.f,shaped->width),maxScale*7.f/std::max(1.f,shaped->height));
            for(const auto& run:shaped->runs)rect(x+(run.x-shaped->width*.5f)*unitScale,y+(run.y-shaped->height*.5f)*unitScale,run.w*unitScale,run.h*unitScale,-.006f,color,float(run.coverage)/255.f);
            return;
        }
        float extent=1.f;for(auto& p:pixels)extent=std::max(extent,std::abs(p.x)+1.f);
        const float px=std::min(maxScale,available/(2.f*extent));
        for(auto& p:pixels)rect(x+p.x*px,y+(p.y-5.f)*px,px*.94f,px*.94f,-.006f,color,float(p.coverage)/255.f);
    };
    const float tx=grid?.34f:0.f,tw=grid?1.08f:1.8f;
    text(st.title,st.cue.titleMesh,tx,tier==0?.08f:.22f,tw,.022f,{.93f,.97f,1.f});
    text(st.artist,st.cue.artistMesh,tx,tier==0?-.04f:.06f,tw,.016f,accent);
    const int ageMs=st.cue.playing&&fresh?int(std::clamp<int64_t>(now-st.cue.time,0,500)):0;
    float progress=lyra_world_music::progress(int(std::clamp<int64_t>(int64_t(st.cue.elapsed)+ageMs,0,INT32_MAX)),st.cue.total);
    rect(-.88f,-height*.5f+.055f,1.76f,.028f,0.f,accent,.2f);
    rect(-.88f,-height*.5f+.055f,1.76f*progress,.028f,-.006f,accent,.95f);
    const auto signal=lyra_music_signal::shared.read();const bool reactive=holoReactive.load()&&signal.fresh(uint64_t(now));
    for(size_t i=0;i<3;++i){
        const float target=reactive?lyra_world_music::unit(i==0?signal.bass:i==1?signal.mid:signal.treble):.08f;
        st.band[i]=lyra_world_music::approach(st.band[i],target,dt,target>st.band[i]?16.f:7.f);
    }
    if(tier==3){
        // Beta9 Cinematic card style: corner brackets + slow scanline sweep.
        const float bw=.16f,bh=.09f,bt=.014f;
        for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2){
            const float cx=sx>0?width*.5f-bw:-width*.5f,cy=sy>0?height*.5f-bt:-height*.5f;
            rect(cx,cy,bw,bt,-.014f,accent,.9f);
            rect(sx>0?width*.5f-bt:-width*.5f,sy>0?height*.5f-bh:-height*.5f,bt,bh,-.014f,accent,.9f);
        }
        const float sweep=-height*.5f+height*lyra_world_music::unit(float(now%5200)/5200.f);
        rect(-width*.5f,sweep,width,.010f,-.013f,primary,.16f+.20f*glow);
        float pulse=reactive?lyra_world_music::unit(signal.onset):0.f;
        for(int i=0;i<12;++i){
            const float phase=float(now%7000)*.0008975979f+i*.52359878f;
            float x=std::cos(phase)*(1.12f+.12f*pulse),y=std::sin(phase)*(.56f+.07f*pulse);
            rect(x,y,.018f+.018f*pulse,.018f+.018f*pulse,-.012f,accent,.4f+.45f*pulse);
        }
    }
    const int bars=lyra_world_music::spectrumBars(tier,resolution);
    for(int i=0;i<bars;++i){float f=float(i)/float(std::max(1,bars-1));float e=st.band[f<.33f?0:f<.67f?1:2];
        float h=.025f+.19f*lyra_world_music::unit(e)*(.75f+.25f*std::sin(float(i)*2.f));
        rect(-.13f+float(i)*1.02f/float(bars),-.30f, .68f/float(bars),h,-.006f,accent,.85f);}
    ColorGuard guard(colors);
    for(size_t start=0;start<count;start+=lyra_world_music::batchBudget){
        const size_t end=std::min(count,start+lyra_world_music::batchBudget);
        tessBegin(tess,nullptr,1,int((end-start)*4),0);
        for(size_t i=start;i<end;++i){const auto& q=quads[i];Vec3 p=center+basis.right*(q.x*scale)+basis.up*(q.y*scale)+basis.forward*(q.z*scale);auto r=basis.right*(q.w*scale),u=basis.up*(q.h*scale);
            tessColor(tess,q.color[0],q.color[1],q.color[2],q.a);
            for(auto v:{p,p+r,p+r+u,p+u})tessVertex(tess,v.x,v.y,v.z);
        }
        alignas(8) char texture[0x58]{};renderMesh(ctx,tess,&material,texture);
    }
}

inline void renderHook(void* renderer,void* ctx,void* arg){
    const bool exact26703=native26703Active.load(std::memory_order_relaxed);
    if(exact26703)nativeTrace26703(12,"original render begin");
    if(exact26703&&lyra_camera::cameraNeeded()){lyra_perf::Scope timing(lyra_perf::Camera);lyra_camera::beforeRender(renderer);}
    if(originalRender)originalRender(renderer,ctx,arg);
    if(!enabled.load(std::memory_order_relaxed)){
        // Scene owns the expanded CPU geometry; retire it on the render thread,
        // not from the UI/worker that toggled the feature.
        if(!scene.panels.empty()||!scene.previous.empty()||!scene.words.empty())scene=Scene{};
        if(!ambientEnvironment.load(std::memory_order_relaxed)&&!holoEnabled.load()&&!cosmeticActive()&&!specialRenderWanted.load(std::memory_order_relaxed))return;
    }
    if(exact26703){
        nativeTrace26703(13,"original render returned");
        const auto tick=lastPlayerTick.load();
        const auto guardNow=nowMs();
        if(!installed.load(std::memory_order_acquire)||!lastPlayerWorld.load()||
           !tick||guardNow<tick||guardNow-tick>1000)return;
        if(!enabled.load()&&!ambientEnvironment.load()&&!holoEnabled.load()&&!cosmeticActive()&&!specialRenderWanted.load())return;
        // Do not resolve materials just because a loading/world frame ran.
        if(!material&&!cuePlaying.load()&&!ambientPlaying.load()&&!holoEnabled.load()&&!cosmeticActive()&&!specialRenderWanted.load())return;
        if(!valid(renderer)||!valid(ctx)||!nativeRenderContext26703(renderer,ctx))return;
    }
    // Both render passes consume one coherent pose. For the exact native
    // profile a briefly contended pose lock may reuse only a recent snapshot
    // whose actor/world are still validated by the original identity guard.
    static thread_local Pose cachedPose{};
    Pose view;
    {std::unique_lock lock(poseMutex,std::try_to_lock);
     if(lock){view=pose;cachedPose=view;}
     else if(exact26703){const auto cachedNow=nowMs();if(cachedNow<cachedPose.time||cachedNow-cachedPose.time>100||!currentPose26703(cachedPose,cachedNow))return;view=cachedPose;}
     else return;}
    // Read render time after the snapshot; a tick published between the
    // initial guard and this lock must not be treated as a future pose.
    const int64_t now=nowMs();
    if(!view.world||!view.time||now-view.time>1500)return;
    if(exact26703){if(!currentPose26703(view,now))return;nativeTrace26703(14,"render context accepted");}
    static thread_local lyra_pressure::RenderFilter frameFilter;
    static thread_local int64_t lastPressureFrame=0;static thread_local uintptr_t pressureWorld=0;
    const bool visualActive=globalAdaptivePerformance.load()&&(cuePlaying.load()||ambientPlaying.load()||holoEnabled.load()||cosmeticActive());
    if(!visualActive||pressureWorld!=view.world){frameFilter={};lastPressureFrame=0;pressureWorld=view.world;renderPressure=0;renderPressureStamp=0;}
    if(visualActive&&(!lastPressureFrame||now-lastPressureFrame>=5)){const float interval=lastPressureFrame?float(now-lastPressureFrame):0.f;lastPressureFrame=now;renderPressure=frameFilter.update(interval,true);renderPressureStamp=now;}
    if(ambientEnvironment.load()||specialRenderWanted.load()){lyra_perf::Scope timing(lyra_perf::Environment);renderAmbient(renderer,ctx,view,now);}
    // Beta5: player cosmetics removed; Cosmetic Studio now manages Environment Visuals.
    renderHolo(renderer,ctx,view,now);
    if(!enabled.load(std::memory_order_relaxed)||!installed.load(std::memory_order_acquire)
       ||!profile||!valid(renderer)||!valid(ctx))return;
    static thread_local float cardReveal=1.f;
    static thread_local uintptr_t cardWorld=0,cardActor=0;
    static thread_local int64_t cardFrame=0;
    if(cardWorld!=view.world||cardActor!=view.player||now<cardFrame||now-cardFrame>1500){cardReveal=1.f;cardFrame=now;cardWorld=view.world;cardActor=view.player;}
    const bool cardCovered=lyra_camera::trackTransitionVisible();
    cardReveal=lyra_cine_lyrics::revealAfterCard(cardReveal,float(now-cardFrame),cardCovered);
    cardFrame=now;
    if(cardCovered){lyra_camera::publishLyricVisibility(0.f);lastDraw=0;return;}
    lyra_perf::Scope timing(lyra_perf::Lyrics);
    const auto cpuStart=Clock::now();
    renderStage=1;
    if(exact26703&&!currentPose26703(view,nowMs()))return;
    // Immutable cue payload is copied only when publish changes its serial.
    // Clock/playing/preview state is still sampled under the lock every frame.
    struct CueSnapshot {uint64_t serial=0;bool known=false;std::string text,reading;std::vector<lm_timing::WordCue> words;};
    static thread_local CueSnapshot snapshot;
    const auto& text=snapshot.text;const auto& reading=snapshot.reading;const auto& words=snapshot.words;
    std::shared_ptr<const std::vector<GlyphMesh>> meshes,nextMeshes;uint64_t serial,epoch,explicitChangeEpoch;
    uint32_t publishedStyle=0;int nextStart=0;
    int start,end,sampledPosition,experienceStage,experienceStyle;int64_t sampledAt;bool playing;
    {std::unique_lock lock(lyricsMutex,std::try_to_lock);if(!lock)return;
     serial=lyricSerial;
     if(!snapshot.known||snapshot.serial!=serial){snapshot.text=currentLine;snapshot.reading=currentReading;snapshot.words=currentWords;snapshot.serial=serial;snapshot.known=true;}
     meshes=currentMeshes;nextMeshes=currentNextMeshes;nextStart=currentNextStart;publishedStyle=currentStyle;epoch=timelineEpoch;explicitChangeEpoch=explicitEpoch;
     experienceStage=currentExperienceStage;experienceStyle=currentExperienceStyle;start=cueStartMs.load();end=cueEndMs.load();sampledPosition=cuePositionMs.load();sampledAt=cueSampleAt.load();playing=cuePlaying.load();}
    const float playbackOpacity=(experienceStage==4?1.f:std::clamp(playbackVisualAlpha.load(),0.f,1.f))*cardReveal;
    if(playbackOpacity<=.001f){
        if(!playing&&(!scene.panels.empty()||!scene.previous.empty()||!scene.words.empty()))scene=Scene{};
        lastDraw=0;return;
    }
    if(text.empty())renderStage=2;
    auto* rp=read<void*>(renderer,profile->rendererPlayer);
    auto* tess=read<void*>(ctx,profile->tessellator);
    auto* colors=read<float*>(ctx,0x30);
    if(!valid(rp)||!valid(tess)||!valid(colors))return;
    Vec3 cam=read<Vec3>(rp,profile->camera);
    if(!std::isfinite(cam.x)||!std::isfinite(cam.y)||!std::isfinite(cam.z)
       ||magnitude2(cam-view.position)>1024.f)return;
    resolveMaterial(now);
    if(!material){renderStage=3;return;}
    const uint64_t gen=generation.load();
    const auto cinematicView=lyra_camera::view();
    const bool cinematicLyrics=cinematicView.valid&&lyra_camera::get("cineLyrics");
    static thread_local bool lastCinematicLyrics=false;
    const bool cinematicChanged=cinematicLyrics!=lastCinematicLyrics;lastCinematicLyrics=cinematicLyrics;
    const bool identityReset=cinematicChanged||scene.generation!=gen||scene.world!=view.world||scene.player!=view.player
        ||scene.renderer!=reinterpret_cast<uintptr_t>(rp)||now-scene.lastFrame>1500;
    if(identityReset){scene.nativeGlide={};scene.movement={};scene.movementBlend=0.f;scene.movementLatched=false;scene.visualPlayer={};scene.continuousPlayer={};scene.continuousWeight=0.f;scene.flightKnown=false;scene.perspective=-1;scene.perspectiveHold=0.f;scene.forwardSpan=0.f;scene.lowPosture=0.f;scene.verticalFlight=false;scene.flightComposition={};scene.flightCenterAnchor={};scene.flightCenterView=-1;scene.flightVerticalBias=0.f;scene.flightVerticalWeight=0.f;scene.flightQuality=1.f;}
    scene.movement.observe(view.position,view.time);
    const float speed=scene.movement.freshSpeed(now);
    const int selectedTracking=lyricTrackingMode.load();
    const bool ordinaryScaling=lyricScaleReady.load()&&!cinematicView.valid;
    const int requestedLayout=ordinaryScaling?lm_lyrics_scale::placement(lyricLayoutMode.load()):lyricLayoutMode.load();
    const bool adaptiveAllowed=lyricV3Enabled.load()&&lm_lyrics_motion::supportedLayout(requestedLayout)&&
        selectedTracking!=int(lm_lyrics_placement::Tracking::World)&&
        (selectedTracking!=int(lm_lyrics_placement::Tracking::Legacy)||lyricTrailFollow.load());
    const float frameDelta=identityReset?0.f:std::clamp(float(now-scene.lastFrame),0.f,200.f);
    const Vec3 velocity=scene.movement.speed>.001f?scene.movement.velocity*(speed/scene.movement.speed):Vec3{};
    scene.verticalFlight=lyricV5Vertical.load()&&lm_flight::vertical(velocity,scene.verticalFlight);
    const float targetBlend=adaptiveAllowed?lm_flight::activation(velocity,speed,lyricV3Sensitivity.load(),lyricV3Mode.load(),scene.movementLatched,lyricV5Vertical.load()):0.f;
    scene.movementLatched=targetBlend>0.f;
    if(!adaptiveAllowed||scene.movement.teleport)scene.movementBlend=0.f;
    else scene.movementBlend=lm_lyrics_motion::blendStep(scene.movementBlend,targetBlend,frameDelta);
    const float adaptive=scene.movementBlend;
    const bool cameraFlight=selectedTracking==int(lm_lyrics_placement::Tracking::Camera);
    const int continuityMs=lyricContinuityMs.load();
    const float speedEnvelope=std::clamp(std::abs(speed-scene.previousSpeed)*.12f,0.f,1.f);
    scene.transitionEnvelope=identityReset||scene.movement.teleport?0.f:std::max(speedEnvelope,lm_lyrics_motion::transitionWeight(adaptive,scene.previousBlend,scene.transitionEnvelope,frameDelta,continuityMs));
    scene.previousBlend=adaptive;scene.previousSpeed=speed;
    const float readability=lyricV3Readability.load()?adaptive:0.f;
    const float fxAdapt=lyricV3Budget.load()?adaptive:0.f;
    const float stability=float(lyricV4Stability.load())*.01f;
    const Vec3 rawPrediction=adaptiveAllowed&&lyricV3Prediction.load()?
        scene.movement.renderPrediction(now,lyricV3Lead.load()):Vec3{};
    const bool continuousReset=identityReset||scene.movement.teleport;
    const Vec3 continuous=scene.continuousPlayer.update(view.position+rawPrediction,velocity,frameDelta,continuousReset,.85f);
    const float continuousTarget=adaptiveAllowed&&lyricV3Prediction.load()&&lyricUniversalStabilizer.load()?lm_lyrics_motion::glideStability(speed,scene.lowPosture,6.f,16.f):0.f;
    if(continuousReset)scene.continuousWeight=continuousTarget;
    else scene.continuousWeight+=(continuousTarget-scene.continuousWeight)*lm_lyrics_motion::response(frameDelta,180.f);
    // Never hard-switch between sampled and continuous player origin.
    const Vec3 predicted=lm_lyrics_motion::mix(rawPrediction,continuous-view.position,scene.continuousWeight);
    const Vec3 visualPlayer=scene.visualPlayer.update(cam,view.position,predicted,frameDelta,
        identityReset||scene.movement.teleport,stability);
    Pose visualView=view;visualView.position=visualPlayer;
    const bool reset=identityReset||scene.movement.teleport;
    const auto animationStyle=lm_lyrics_animation::styleFromInt(lyricAnimationStyle.load());
    const bool layered=lyricV2Motion.load();
    const bool classic=!layered&&animationStyle==lm_lyrics_animation::Style::Classic;
    const bool typing=!layered&&animationStyle==lm_lyrics_animation::Style::Typewriter;
    const bool hardReset=reset||scene.explicitEpoch!=explicitChangeEpoch||(!classic&&scene.timelineEpoch!=epoch);
    if(hardReset){scene.lastVisualSignal={};scene.reactiveBass=scene.reactiveMid=scene.reactiveTreble=scene.reactiveOnset=0.f;scene.lastBeatPulse=beatPulseSerial.load();scene.directorEnergy=.35f;}
    const int64_t sampleAge=std::clamp<int64_t>(now-sampledAt,0,1200);
    const float observed=float(sampledPosition)+(playing?float(sampleAge):0.f);
    float position=observed;
    const float yawRadians=view.yaw*.01745329251994f,pitchRadians=std::clamp(view.pitch,-89.f,89.f)*.01745329251994f;
    const Vec3 playerForward{-std::sin(yawRadians)*std::cos(pitchRadians),-std::sin(pitchRadians),std::cos(yawRadians)*std::cos(pitchRadians)};
    const int glideMode=lyricV5Glide.load();
    const bool nativeFlightKnown=view.nativeFlight&&now>=view.time&&now-view.time<=350;
    const bool nativeGliding=scene.nativeGlide.update(nativeFlightKnown,view.gliding,view.onGround,view.time,now);
    const float fallbackPosture=lm_flight::lowPosture(velocity,cam-visualPlayer,glideMode);
    const float posture=adaptiveAllowed?lm_native_flight::posture(glideMode,nativeFlightKnown,nativeGliding,fallbackPosture):0.f;
    if(reset)scene.lowPosture=posture;
    else scene.lowPosture+=(posture-scene.lowPosture)*lm_lyrics_motion::response(frameDelta,180.f);
    const float eyeHeight=1.6f-1.15f*scene.lowPosture;
    // Preserve the original standing-camera classifier for non-adaptive layouts.
    int detectedView=0;
    if(adaptiveAllowed&&(adaptive>.012f||targetBlend>0.f)){
        detectedView=lm_flight::perspective(cam,view.position,view.position+predicted,playerForward,scene.lowPosture,scene.perspective);
    }else{
        const float distance=std::sqrt(magnitude2(cam-(view.position+Vec3{0,1.6f,0})));
        if(distance>2.5f)detectedView=dot(cam-view.position,Vec3{-std::sin(yawRadians),0,std::cos(yawRadians)})>0.f?2:1;
    }
    // Debounce ambiguous perspective classification across cue boundaries and tracking modes.
    const bool fixedLegacy=selectedTracking==int(lm_lyrics_placement::Tracking::Legacy)&&!lyricTrailFollow.load();
    const bool stablePerspective=lyricUniversalStabilizer.load()&&!fixedLegacy&&selectedTracking!=int(lm_lyrics_placement::Tracking::World)&&(scene.perspective>0||detectedView>0);
    const float eyeDistance=std::sqrt(magnitude2(cam-(view.position+Vec3{0,eyeHeight,0})));
    // A clear camera switch at a new, stationary cue should select its font immediately;
    // ambiguous threshold crossings and active flight continue to use debounce.
    const bool clearNewView=scene.serial!=serial&&adaptive<.015f&&targetBlend==0.f&&
        ((detectedView==0&&eyeDistance<1.35f)||(detectedView>0&&eyeDistance>3.5f));
    if(reset||scene.perspective<0||clearNewView||(!stablePerspective&&(!adaptiveAllowed||(adaptive<.015f&&targetBlend==0.f&&scene.transitionEnvelope<.02f)))){scene.perspective=detectedView;scene.perspectiveCandidate=detectedView;scene.perspectiveHold=0.f;}
    else if(detectedView!=scene.perspective){
        if(scene.perspectiveCandidate!=detectedView){scene.perspectiveCandidate=detectedView;scene.perspectiveHold=0.f;}
        scene.perspectiveHold+=frameDelta;
        if(scene.perspectiveHold>=(stablePerspective?150.f:180.f)){scene.perspective=detectedView;scene.perspectiveHold=0.f;scene.flightKnown=false;}
    }else scene.perspectiveHold=0.f;
    const int viewSide=scene.perspective;
    lyricCurrentView=viewSide;
    const bool thirdView=viewSide!=0;
    const int chosenLayout=experienceStage==1&&lyricIntroPlacement.load()==0?7:requestedLayout;
    const int ordinaryPercent=lm_lyrics_scale::selected(lyricScaleMode.load(),lyricScaleAll.load(),lyricScaleFirst.load(),lyricScaleBack.load(),lyricScaleFront.load(),viewSide);
    const float ordinaryFactor=lm_lyrics_scale::ordinaryFactor(!ordinaryScaling,scene.ordinaryScale.update(viewSide,ordinaryPercent,frameDelta,identityReset));
    const int chosenDistance=distanceTenthsFor(viewSide);
    const int globalScale=ordinaryScaling?100:lyricGlobalScale.load();
    // Pack ordinary glyphs at a stable reference size; the final user scale is
    // applied after automatic fitting, so the fit cannot cancel a size edit.
    const int chosenFont=ordinaryScaling?100:std::clamp((thirdView?otherFontPercent.load():lyricFontPercent.load())*globalScale/100,30,400);
    const int chosenHeight=thirdView?otherHeightTenths.load():lyricHeightTenths.load();
    const int chosenArc=thirdView?otherArcSpread.load():lyricScatterFov.load();
    const int chosenRadius=lyricV2Radius.load();
    const int chosenRange=thirdView?otherVerticalRangeTenths.load():lyricVerticalRangeTenths.load();
    const bool sizeChanged=scene.layoutGlobalScale!=globalScale;
    const bool keepFixedSizeAnchors=scene.layoutMode==chosenLayout&&sizeChanged&&
        (!chosenLayout||fixedLegacy||selectedTracking==int(lm_lyrics_placement::Tracking::World));
    const bool relayout=scene.serial==serial&&!hardReset&&(scene.layoutMode!=chosenLayout||sizeChanged||
        (chosenLayout&&selectedTracking!=int(lm_lyrics_placement::Tracking::World)&&(scene.layoutSpacing!=lyricSpacing.load()||scene.flightSpacing!=lyricV5Spacing.load()||scene.layoutDepth!=lyricSmartDepth.load()||scene.layoutThirdPerson!=thirdView||scene.viewSide!=viewSide||scene.layoutAroundPlayer!=lyricAroundPlayer.load()||scene.layoutDistance!=chosenDistance||scene.layoutFont!=chosenFont||scene.layoutHeight!=chosenHeight||scene.layoutArc!=chosenArc||scene.layoutRange!=chosenRange||scene.layoutRadius!=chosenRadius)));
    if(relayout)scene.transitionEnvelope=std::max(scene.transitionEnvelope,.85f);
    const bool newCue=scene.serial!=serial||hardReset||relayout;
    const bool changedStyle=scene.animationStyle!=int(animationStyle)||scene.layeredMotion!=layered;
    // Never revive an outgoing cue after its effect is disabled or style changes.
    if(changedStyle||(!classic&&(!lyricExitAnimation.load()||!lyricSmoothTransition.load()))||
       (!classic&&scene.previousUntil>0&&now>=scene.previousUntil&&scene.wasPlaying)) {
        scene.previous.clear();scene.previousUntil=0;
    }
    // For the new styles, freeze the outgoing transition while paused. Classic
    // deliberately keeps the established wall-clock behavior.
    if(!classic&&!newCue&&!changedStyle&&!scene.previous.empty()&&
       !scene.wasPlaying&&scene.lastFrame>0){
        const int64_t pausedDelta=std::max<int64_t>(0,now-scene.lastFrame);
        scene.previousFadeStart+=pausedDelta;scene.previousUntil+=pausedDelta;
    }
    if(changedStyle&&!newCue&&!classic)for(auto& panel:scene.panels){
        if(panel.appeared){panel.appearedPosition=observed;panel.animationAge=0.f;}
    }
    scene.animationStyle=int(animationStyle);scene.layeredMotion=layered;scene.wasPlaying=playing;
    if(newCue){
        const float retainedClock=scene.cueClock,retainedPageChangedAt=scene.pageChangedAt;
        const int retainedPage=scene.currentPage;
        if(!relayout){
            const int director=lyricDirectorMode.load();
            const bool signal=experimentalBeats.load()&&now-beatUpdated.load()<700;
            scene.directorClass=director>0?director-1:signal?lm_lyrics_animation::directorBand(scene.directorEnergy,scene.directorClass):1;
            scene.directorActive=lyricV2Director.load();
        }
        if(hardReset||(relayout&&adaptive<=.012f)||(!classic&&(changedStyle||!lyricSmoothTransition.load()||!lyricExitAnimation.load()))){scene.previous.clear();scene.previousUntil=0;}
        else if(scene.serial!=serial){
            int latest=-1;
            for(size_t i=0;i<scene.words.size();++i)
                if(scene.cueClock>=float(scene.words[i].startMs))latest=int(i);
            for(auto& old:scene.panels){
                old.exitEntryAge=old.layoutMode?old.animationAge:std::max(0.f,float(scene.lastFrame-old.appeared));
                old.exitFxMask=old.fxMask;old.exitFxStride=old.fxStride;old.exitFxParticles=old.fxParticles;
                old.transitionWords.resize(size_t(std::max(old.wordCount,1)));
                for(size_t i=0;i<old.transitionWords.size();++i)
                    old.transitionWords[i]=timedWordAlpha(old,scene.words,
                        scene.displayWords,scene.cueClock,latest,uint8_t(i));
            }
            scene.previous=std::move(scene.panels);
            // Beta5: toggling 3D romanization off mid-cue removes the
            // reading panel immediately instead of exit-fading it.
            if(currentReading.empty())
                std::erase_if(scene.previous,[](const Panel& panel){return panel.reading;});
            scene.thirdGuardianFit[1]=scene.thirdGuardianFit[0];
            scene.thirdGuardianFit[0]={};
        }
        std::vector<Panel> relayoutHistory;
        if(relayout)relayoutHistory=std::move(scene.panels);
        scene.panels.clear();
        if(!relayout)scene.thirdGuardianFit[0]={};
        const bool thirdPerson=thirdView;
        const bool fromInstrument=!hardReset&&!relayout&&experienceStage==0&&std::any_of(scene.previous.begin(),scene.previous.end(),[](const Panel& p){return p.experienceStage==2&&p.appeared;});
        const std::string display=meshes?text:latinDisplay(text);
        scene.words=words;
        const int characters=(publishedStyle>>8)&15,groupWords=(publishedStyle>>12)&15;
        const bool phrase=(publishedStyle&(1U<<16))!=0;
        const auto parts=meshes?unicodeParts(display,scene.words,characters?characters:3,groupWords?groupWords:1,phrase):
            scene.words.empty()?splitLyric(display):splitTimedLyric(display);
        std::vector<int> wordAt(display.size());
        int wordIndex=-1;bool inside=false;
        for(size_t k=0;k<display.size();++k){
            if(display[k]==' '){inside=false;continue;}
            if(!inside){++wordIndex;inside=true;}
            wordAt[k]=wordIndex;
        }
        scene.displayWords=wordIndex+1;
        const int fontPercent=chosenFont;
        const int advancedMode=chosenLayout;
        scene.layoutMode=advancedMode;scene.layoutSpacing=lyricSpacing.load();scene.flightSpacing=lyricV5Spacing.load();scene.layoutDepth=lyricSmartDepth.load();scene.layoutThirdPerson=thirdPerson;scene.layoutAroundPlayer=lyricAroundPlayer.load();scene.layoutDistance=chosenDistance;scene.layoutFont=chosenFont;scene.layoutGlobalScale=globalScale;scene.layoutHeight=chosenHeight;scene.layoutArc=chosenArc;scene.layoutRange=chosenRange;scene.layoutRadius=chosenRadius;scene.viewSide=viewSide;scene.currentPage=0;scene.pageChangedAt=observed;
        // Legacy (mode 0) anchors are a world grid: spacing scales the
        // grid step (identity at the default 25). Advanced modes use
        // the pack spread below; their historical step factor is kept
        // untouched so old values render exactly as before.
        float step=(.2f+float(fontPercent)*.01f*.66f)*(advancedMode?(.70f+float(lyricSpacing.load())*.009f)
            :lm_lyrics_layout::spacingSpread(lyricSpacing.load()));
        if(advancedMode&&lyricAntiOverlap.load()&&meshes)for(const auto& mesh:*meshes)
            step=std::max(step,std::min(2.0f,mesh.width*mesh.scale*float(fontPercent)*.01f+.15f));
        const size_t columns=lyricScatterFov.load()<50?2:fontPercent>145?3:4;
        const int mode=thirdPerson?otherPlacement.load():firstPlacement.load();
        const uint64_t layoutSeed=serial*733;
        const float spatialVariation=lyricSpatialVariation.load()*.01f,spatialDepth=lyricSpatialDepth.load()*.01f;
        bool nativeSpawnBasis=false;
        const auto basis=checkedCameraBasis(rp,cameraBasis(view,cam,thirdPerson?1:0),nativeSpawnBasis);
        const float configuredDistance=float(thirdPerson?distanceTenthsThird():distanceTenthsFor(0))*.1f;
        const float camDistance=thirdPerson?std::sqrt(magnitude2(view.position+Vec3{0,1.6f,0}-cam)):0.f;
        const float visibleDistance=thirdPerson?std::clamp(std::min(configuredDistance,camDistance*.78f),1.4f,4.f):std::clamp(configuredDistance,1.4f,3.1f);
        std::vector<float> widths,heights,centers; widths.reserve(parts.size());heights.reserve(parts.size());centers.reserve(parts.size());
        for(size_t i=0;i<parts.size();++i){
            const bool raster=meshes&&i<meshes->size()&&!(*meshes)[i].pixels.empty();
            const float pxScale=(raster?(*meshes)[i].scale:.011f)*float(fontPercent)*.01f;
            const float w=(raster?(*meshes)[i].width:float(lm_timing::utf8Length(parts[i]))*6.f)*pxScale;
            float low=2.f,high=9.f;
            if(raster){low=1e6f;high=-1e6f;auto extent=[&](const auto& px){for(const auto& p:px){low=std::min(low,p.y-1.f);high=std::max(high,p.y);}};
                extent((*meshes)[i].pixels);extent((*meshes)[i].outline);}
            const float shrink=w>2.25f?2.25f/w:1.f;
            widths.push_back(std::min(w,2.25f)/visibleDistance);
            heights.push_back(std::max(1.f,high-low)*pxScale*shrink/visibleDistance);
            centers.push_back((low+high)*.5f);
        }
        const int pageSize=advancedMode==4?5:advancedMode==10?std::max(1,int(widths.size())):8; // Line: whole line one page
        std::vector<lm_lyrics_layout::Slot> slots;
        for(size_t first=0;first<widths.size();first+=size_t(pageSize)){
            const size_t last=std::min(widths.size(),first+size_t(pageSize));
            const std::vector<float> page(widths.begin()+first,widths.begin()+last);
            const std::vector<float> pageHeights(heights.begin()+first,heights.begin()+last);
            const auto packed=lm_lyrics_layout::pack(advancedMode,page,lm_lyrics_layout::spacingGap(lyricSpacing.load()),lyricSmartDepth.load(),pageHeights,layoutSeed+first,spatialVariation,spatialDepth,lm_lyrics_layout::spacingSpread(lyricSpacing.load()));
            slots.insert(slots.end(),packed.begin(),packed.end());
        }
        // Preserve the screen-packed layout before projecting onto a world ring.
        // No per-frame layout search is needed for high-speed composition.
        auto motionSlots=slots;
        std::vector<lm_flight::FrontSlot> frontSlots;
        for(size_t first=0;first<widths.size();first+=size_t(pageSize)){
            const size_t last=std::min(widths.size(),first+size_t(pageSize));
            if(advancedMode==10){
                // Line: one cached pack serves screen, flight-motion and
                // front-view slots identically. Re-packing with different
                // gaps made the three paths disagree on scale and rows.
                for(size_t i=first;i<last;++i)
                    frontSlots.push_back({slots[i].x,slots[i].y,slots[i].scale});
                continue;
            }
            const std::vector<float> pageWidths(widths.begin()+first,widths.begin()+last),pageHeights(heights.begin()+first,heights.begin()+last);
            const float motionGap=(.025f+.00075f*float(lyricV5Spacing.load()))
                *lm_lyrics_layout::spacingRatio(lyricSpacing.load());
            const auto spaced=lm_lyrics_layout::pack(advancedMode,pageWidths,motionGap,lyricSmartDepth.load(),pageHeights,layoutSeed+first,spatialVariation,spatialDepth,lm_lyrics_layout::spacingSpread(lyricSpacing.load()));
            std::copy(spaced.begin(),spaced.end(),motionSlots.begin()+first);
            const auto packed=lm_flight::packFront(pageWidths,pageHeights,advancedMode,layoutSeed+first,lyricV5Spacing.load(),lm_lyrics_layout::spacingSpread(lyricSpacing.load()),lm_lyrics_layout::spacingRatio(lyricSpacing.load()));
            frontSlots.insert(frontSlots.end(),packed.begin(),packed.end());
        }
        // Scatter / Orbit / Arc / Cinematic now occupy actual world sectors,
        // including the far side of the player. Ground/Stack/Front stay readable.
        const bool playerArc=thirdPerson&&lyricAroundPlayer.load()&&(advancedMode==1||advancedMode==2||advancedMode==3||advancedMode==6||advancedMode==8||advancedMode==9);
        // Line third-person frame, computed once for the whole composition
        // (primary rows plus the reading row below them): row separation
        // is preserved and the composition shifts as one piece instead of
        // each word being compressed/clamped into the same band.
        float lineThirdBase=0.f,lineThirdShift=0.f,lineDepth=std::clamp(configuredDistance,1.2f,12.f); // Beta21: reading row shares primary depth
        if(advancedMode==10&&thirdPerson&&!slots.empty()){
            const float bodyHeight=.55f+float(chosenHeight)*.1f;
            const auto center=cameraLocal(basis,view.position+Vec3{0,bodyHeight,0}-cam);
            lineThirdBase=center.y/std::max(.55f,center.z);
            lineDepth=std::max(1.1f,center.z*.88f)+std::max(0.f,configuredDistance-4.f); // Beta21: mirror primary third-person depth
            float minY=slots[0].y,maxY=slots[0].y;
            for(const auto& s:slots){minY=std::min(minY,s.y);maxY=std::max(maxY,s.y);}
            if(!reading.empty())minY-=.13f; // reserve the reading row
            lineThirdShift=lm_lyrics_layout::lineThirdShift(lineThirdBase,minY,maxY);
        }
        std::vector<Vec3> advancedPositions;
        if(advancedMode){
            advancedPositions.reserve(slots.size());
            for(size_t i=0;i<slots.size();++i){
                auto& s=slots[i];const float z=std::clamp(configuredDistance,1.2f,12.f)*(1.f+s.z); // Beta20: anchor depth follows slider to 12 blocks
                 if(!thirdPerson&&(advancedMode==1||advancedMode==2||advancedMode==3||advancedMode==6||advancedMode==8)){
                     const float spread=std::clamp(float(chosenArc)/60.f,.70f,1.18f);
                     const float variation=.045f*std::sin(float(serial%97)*2.39996f);
                     s.x=std::clamp(s.x*spread+variation,-.43f,.43f);
                 }
                // The default height is torso-level in world coordinates,
                // not eye-level or a fraction of the camera pitch.
                const float bodyHeight=.55f+float(chosenHeight)*.1f;
                const float radius=std::clamp(float(chosenRadius)*.1f,.8f,4.f)+std::max(0.f,configuredDistance-4.f); // Beta21: ring follows distance past 4 blocks
                Vec3 point;
                if(playerArc){
                    const size_t first=i/size_t(pageSize)*size_t(pageSize);
                    const size_t count=std::min(size_t(pageSize),slots.size()-first);
                    point=spatialLyricAnchor(view,advancedMode,i-first,count,serial+first*17,radius,bodyHeight,
                        std::clamp(float(chosenRange)*.1f,0.f,.65f),float(chosenArc));
                     // Start each page toward the viewing side, whether the
                     // camera is behind or in front of the avatar. Rotate the
                     // entire topology, preserving its 360-degree coverage.
                     const Vec3 firstPoint=spatialLyricAnchor(view,advancedMode,0,count,serial+first*17,radius,bodyHeight,
                         std::clamp(float(chosenRange)*.1f,0.f,.65f),float(chosenArc));
                     const Vec3 delta=point-view.position,firstDelta=firstPoint-view.position;
                     const Vec3 cameraDelta=cam-view.position;
                     const float a=std::atan2(cameraDelta.x,cameraDelta.z)-std::atan2(firstDelta.x,firstDelta.z)
                         +.95f*std::sin(float((serial+first*17)%251)*2.39996f);
                     point=view.position+Vec3{delta.x*std::cos(a)+delta.z*std::sin(a),delta.y,-delta.x*std::sin(a)+delta.z*std::cos(a)};
                    // A farther word must not be enlarged simply because it is behind the avatar.
                    s.scale=std::clamp(s.scale,.32f,1.f);
                }else if(thirdPerson){
                    const Vec3 torso=view.position+Vec3{0,bodyHeight,0};
                    auto center=cameraLocal(basis,torso-cam);
                    const float depth=std::max(1.1f,center.z*.88f)*(1.f+s.z*.45f)+std::max(0.f,configuredDistance-4.f);
                    const float y=advancedMode==10
                        ?lm_lyrics_layout::lineThirdY(lineThirdBase,s.y)+lineThirdShift
                        :std::clamp(center.y/std::max(.55f,center.z)+s.y*.57f,-.42f,.16f);
                    point=cam+cameraWorld(basis,{s.x*depth,y*depth,depth});
                    if(advancedMode==5)point.y=std::min(point.y,view.position.y+.16f+float(chosenHeight)*.1f);
                }else point=cam+cameraWorld(basis,{s.x*z,s.y*z,z});
                auto loc=cameraLocal(basis,point-cam);
                const float depth=std::max(.55f,loc.z);
                s.z=depth/visibleDistance-1.f;
                s.x=loc.x/depth;s.y=loc.y/depth;
                // Offscreen spatial words keep their real position and size;
                // rotating the camera can reveal them instead of teleporting them.
                if(!playerArc){
                    // Line extents already reserve lineDrawHeadroom; using
                    // the larger generic headroom here would shrink the
                    // whole row a second time for no safety gain.
                    const float fitHeadroom=advancedMode==10?lm_lyrics_layout::lineDrawHeadroom:lm_lyrics_layout::motionHeadroom;
                    s.scale=std::min({s.scale,std::max(.001f,(.49f-std::abs(s.x))*2.f/(fitHeadroom*std::max(advancedMode==10?.015f:.045f,widths[i]))),
                        std::max(.001f,(.43f-std::abs(s.y))*2.f/(fitHeadroom*std::max(advancedMode==10?.02f:.035f,heights[i])))});
                }
                advancedPositions.push_back(point);
            }
            // Refit measured glyph bounds after projecting the actual world arc.
            if(lyricAntiOverlap.load()&&advancedMode!=10)for(size_t i=0;i<slots.size();++i)for(size_t j=(i/size_t(pageSize))*size_t(pageSize);j<i;++j){
                auto& a=slots[i];auto& b=slots[j];
                if(playerArc&&(cameraLocal(basis,advancedPositions[i]-cam).z<.55f||cameraLocal(basis,advancedPositions[j]-cam).z<.55f))continue;
                const float dx=std::abs(a.x-b.x),dy=std::abs(a.y-b.y);
                const float ex=.5f*lm_lyrics_layout::motionHeadroom*(widths[i]*a.scale+widths[j]*b.scale);
                const float ey=.5f*lm_lyrics_layout::motionHeadroom*(heights[i]*a.scale+heights[j]*b.scale);
                const float clear=lm_lyrics_layout::spacingRatio(lyricSpacing.load());
                const float factor=std::clamp(std::max((dx-std::min(.025f*clear,dx*.20f))/std::max(.0001f,ex),(dy-std::min(.018f*clear,dy*.20f))/std::max(.0001f,ey)),.001f,1.f);
                a.scale*=factor;b.scale*=factor;
                if(playerArc){a.scale=std::max(.20f,a.scale);b.scale=std::max(.20f,b.scale);}
            }
            if(advancedMode==4||advancedMode==10)for(size_t first=0;first<slots.size();first+=size_t(pageSize)){
                const size_t last=std::min(slots.size(),first+size_t(pageSize));float common=1.f;
                for(size_t i=first;i<last;++i)common=std::min(common,slots[i].scale);
                for(size_t i=first;i<last;++i)slots[i].scale=common;
            }
        }
        auto place=[&](Vec3 candidate,Vec3 right,size_t index){
            if(advancedMode)return advancedPositions[index];
            if(thirdPerson)return mode==0?orbitAnchor(view,candidate,index,parts.size()):
                scatteredAnchor(view,candidate,index,parts.size(),mode,layoutSeed);
            if(mode==1)return firstFanAnchor(view,candidate,index,parts.size());
            if(mode==2){
                const size_t row=index/columns;
                auto center=layoutAnchor(candidate,right,index,parts.size(),step,columns);
                return center+right*(row%2==0?.17f:-.17f)*step+
                    Vec3{0,std::sin(float(layoutSeed%101+row*31)*.47f)*.09f,0};
            }
            return layoutAnchor(candidate,right,index,parts.size(),step,columns);
        };
        Vec3 base{};float best=-1.f;
        const size_t placementAttempts=!advancedMode&&lyricAntiOverlap.load()?40U:1U;
        for(size_t attempt=0;attempt<placementAttempts&&!parts.empty();++attempt){
            Vec3 candidate=lyricAnchor(view,cam,serial*733+attempt*137,thirdPerson);
            Vec3 facing=normalized(cam-candidate);
            Vec3 right=normalized({facing.z,0,-facing.x});
            float score=100.f;
            if(lyricAntiOverlap.load()&&!scene.previous.empty())for(size_t i=0;i<parts.size();++i){
                Vec3 point=place(candidate,right,i);
                float width=(meshes&&i<meshes->size()?(*meshes)[i].width*(*meshes)[i].scale:
                    float(parts[i].size())*6.f*.011f)*float(fontPercent)*.01f;
                for(const auto& old:scene.previous){
                    Vec3 occupied=old.visualAnchor;
                    if(lyricTrailFollow.load()){
                        occupied=occupied+Vec3{0,old.visualLift,0};
                    }
                    score=std::min(score,panelClearance(point,width,cam,occupied,old.width));
                }
            }
            if(score>best){best=score;base=candidate;}
            if(score>=1.15f)break;
        }
        Vec3 facing=normalized(cam-base);
        Vec3 right=normalized({facing.z,0,-facing.x});
        int duration=std::clamp(end-start,600,12000);
        int spacing=std::clamp(duration/int(std::max<size_t>(1,parts.size()+1)),55,230);
        size_t partCursor=0;
        for(size_t i=0;i<parts.size();++i){
            Panel panel;
            panel.partIndex=int(i);panel.partCount=int(parts.size());panel.directorBand=scene.directorClass;panel.directorDriven=scene.directorActive;
            panel.layoutMode=advancedMode;panel.layoutPage=advancedMode?int(i)/pageSize:0;panel.experienceStage=experienceStage;panel.experienceStyle=experienceStyle;panel.spawnCamera=cam;panel.spawnYaw=trackingYaw(view,cam);
            panel.cueStart=start;panel.cueEnd=end;
            panel.fontPercent=fontPercent;
            panel.letters=lm_timing::utf8Length(parts[i]);
            panel.progressiveScript=lm_lyrics_glyphs::containsEastAsian(parts[i]);
            panel.wordCount=int(std::count(parts[i].begin(),parts[i].end(),' '))+1;
            const size_t partAt=display.find(parts[i],partCursor);
            if(partAt!=display.npos){
                panel.wordBase=wordAt[partAt];
                partCursor=partAt+parts[i].size();
            }
            if(!scene.words.empty())
                panel.sourceWord=lm_timing::sourceWordIndex(panel.wordBase,
                    scene.displayWords,int(scene.words.size()));
            if(scene.displayWords==1&&scene.words.size()>1&&parts.size()>1){
                const auto ends=lm_timing::alignedTokenEnds(display,scene.words);
                if(ends.size()==scene.words.size()&&partAt!=display.npos)
                    panel.sourceWord=int(std::lower_bound(ends.begin(),ends.end(),
                        partAt+parts[i].size())-ends.begin());
                else panel.sourceWord=std::min(int(scene.words.size())-1,
                    int(i*scene.words.size()/parts.size()));
            }
            const bool raster=meshes&&i<meshes->size()&&!(*meshes)[i].pixels.empty();
            if(raster&&(*meshes)[i].firstWord>=0){panel.explicitWordMap=true;panel.sourceWord=(*meshes)[i].firstWord;panel.wordCount=(*meshes)[i].wordCount;}
            panel.pixelScale=raster?(*meshes)[i].scale:.011f;
            panel.width=(raster?(*meshes)[i].width:
                float(panel.letters)*6.f)*panel.pixelScale*float(fontPercent)*.01f;
            if(panel.width>2.25f){panel.pixelScale*=2.25f/panel.width;panel.width=2.25f;}
            panel.anchor=place(base,right,i);
            if(lm_lyrics_motion::supportedLayout(advancedMode)){
                panel.motionSlot=motionSlots[i];panel.motionFront=frontSlots[i];panel.motionSlotValid=true;
                panel.motionRawScale=panel.pixelScale;panel.motionReferenceDepth=visibleDistance;
            }
            if(advancedMode){const float s=slots[i].scale*(playerArc?1.f:std::clamp(1.f+slots[i].z,.45f,2.4f));panel.pixelScale*=s;panel.width*=s;panel.glyphCenterY=centers[i];}
            panel.playerSpatial=playerArc;
            if(panel.motionSlotValid)panel.motionHeight=heights[i]*visibleDistance*panel.pixelScale/std::max(.0001f,panel.motionRawScale);
            panel.cameraLocal=cameraLocal(basis,panel.anchor-cam);panel.cameraLocalValid=true;panel.spawnUp=advancedMode?basis.up:Vec3{0,1,0};
            panel.visualAnchor=panel.anchor;
            panel.spawnPlayer=view.position;
            panel.facing=advancedMode?basis.forward*(-1.f):normalized(cam-panel.anchor);
            panel.right=advancedMode?basis.right:normalized({panel.facing.z,0,-panel.facing.x});
            panel.blocky=!raster||(*meshes)[i].blocky;
            if(raster){panel.pixels=(*meshes)[i].pixels;panel.outline=(*meshes)[i].outline;}
            else{auto mesh=bitmapMesh(parts[i]);panel.pixels=std::move(mesh.pixels);panel.outline=std::move(mesh.outline);} // Beta21: contour for non-raster primary
            cacheWordBounds(panel);
            if(panel.explicitWordMap){
                std::array<float,4> left{1e9f,1e9f,1e9f,1e9f},right{-1e9f,-1e9f,-1e9f,-1e9f};
                for(const auto& px:panel.pixels){const size_t w=std::min<size_t>(3,px.word);left[w]=std::min(left[w],px.x);right[w]=std::max(right[w],px.x);}
                for(size_t w=0;w<4;++w)if(left[w]<=right[w])panel.wordCenters[w]=(left[w]+right[w])*.5f;
            }
            if(panel.progressiveScript){
                for(const auto& pixel:panel.pixels)panel.lastGlyphGroup=std::max(panel.lastGlyphGroup,unsigned(pixel.group));
                panel.glyphRevealWindow=std::min(300.f,float(std::max(1,end-start))*.35f);
                if(panel.sourceWord>=0&&size_t(panel.sourceWord)<scene.words.size()){
                    const auto& word=scene.words[size_t(panel.sourceWord)];
                    panel.glyphRevealWindow=std::min(300.f,float(std::max(1,word.endMs-word.startMs))*.50f);
                }
            }
            panel.born=scene.words.empty()?now+int64_t(i)*spacing-(relayout?int64_t(std::max(0.f,observed-float(start))):0):now;
            panel.revealPosition=start+(scene.words.empty()?int(i)*(typing?std::min(std::max(spacing,210),std::max(55,duration/int(std::max<size_t>(1,parts.size())))):spacing):0);
            if(panel.progressiveScript){
                if(scene.words.empty()){
                    // Distribute line-only text visually over the available
                    // time; never fabricate word timestamps.
                    const int available=std::max(0,end-start-180);
                    panel.revealPosition=start+int(float(available)*.72f*float(i)/float(std::max<size_t>(1,parts.size()-1)));
                }else if(scene.words.size()==1&&parts.size()>1){
                    const auto& word=scene.words.front();
                    const int available=std::max(0,std::min(end,word.endMs)-word.startMs-100);
                    panel.revealPosition=word.startMs+int(float(available)*.72f*float(i)/float(parts.size()-1));
                }else if(panel.sourceWord>=0&&size_t(panel.sourceWord)<scene.words.size())panel.revealPosition=scene.words[size_t(panel.sourceWord)].startMs;
                panel.born=now;
            }
            panel.instrumentHandoff=fromInstrument;
            scene.panels.push_back(std::move(panel));
        }
        // Original script stays primary; romanization is a smaller subtitle.
        if(!reading.empty()&&!scene.panels.empty()){
            const auto readings=splitLyric(latinDisplay(reading));
            const size_t primaryCount=scene.panels.size();
            // Line romanization is its own sequential measured row below
            // the primary row(s), at the primary common scale. The old
            // per-parent anchor stacked every reading word that mapped to
            // the same parent at one x, at unscaled subtitle size, so a
            // long primary line shrank while its romanization overlapped.
            // Beta10: Front View / Vertical Stack / Arc get the same
            // measured reading row as Line; Scatter/Orbit keep parent
            // anchors with per-parent de-overlap below.
            const bool lineReading=(advancedMode==10||advancedMode==7||advancedMode==4||advancedMode==3)&&!slots.empty()&&!motionSlots.empty();
            std::vector<lm_lyrics_layout::Slot> readingSlots;
            std::vector<float> readingHeights;
            float readingY=0.f;
            if(lineReading){
                const int readingFont=std::max(18,fontPercent*62/100);
                std::vector<float> readingWidths;readingWidths.reserve(readings.size());
                for(const auto& word:readings){
                    readingWidths.push_back(float(lm_timing::utf8Length(word))*6.f*.011f*
                        float(readingFont)*.01f/visibleDistance);
                    readingHeights.push_back(8.f*.011f*float(readingFont)*.01f/visibleDistance);
                }
                float primaryMaxH=.02f,bottomY=motionSlots[0].y;
                for(float h:heights)primaryMaxH=std::max(primaryMaxH,h);
                for(const auto& s:motionSlots)bottomY=std::min(bottomY,s.y);
                readingSlots=lm_lyrics_layout::packLineRow(readingWidths,readingHeights,
                    lm_lyrics_layout::spacingGap(lyricSpacing.load()),slots[0].scale,0.f);
                float readingMaxH=.02f;
                for(float h:readingHeights)readingMaxH=std::max(readingMaxH,h);
                readingY=lm_lyrics_layout::lineReadingY(bottomY,primaryMaxH,slots[0].scale,
                    readingMaxH,readingSlots.empty()?slots[0].scale:readingSlots[0].scale);
                for(auto& s:readingSlots)s.y=readingY;
            }
            std::vector<int> readingPerParent(primaryCount,0);
            for(size_t i=0;i<readings.size();++i){
                const size_t parent=std::min(primaryCount-1,
                    i*primaryCount/std::max<size_t>(1,readings.size()));
                const int readingOccurrence=readingPerParent[parent]++;
                const Panel& basePanel=scene.panels[parent]; // Beta21: no panel copy
                Panel panel;
                panel.reading=true;panel.partIndex=basePanel.partIndex;panel.experienceStage=basePanel.experienceStage;panel.experienceStyle=basePanel.experienceStyle;
                panel.playerSpatial=basePanel.playerSpatial;
                if(lineReading&&i<readingSlots.size()){
                    panel.motionSlot=readingSlots[i];
                    panel.motionFront={readingSlots[i].x,readingSlots[i].y,readingSlots[i].scale};
                    panel.motionSlotValid=true;
                }else{
                    panel.motionSlot=basePanel.motionSlot;panel.motionSlot.y-=.075f+float(readingOccurrence)*.055f;panel.motionFront=basePanel.motionFront;panel.motionFront.y-=.055f+float(readingOccurrence)*.045f;panel.motionSlotValid=basePanel.motionSlotValid;
                }
                panel.motionReferenceDepth=basePanel.motionReferenceDepth;panel.motionRawScale=.011f;panel.motionHeight=.10f;
                panel.directorDriven=basePanel.directorDriven;panel.directorBand=basePanel.directorBand;
                panel.layoutMode=basePanel.layoutMode;panel.layoutPage=basePanel.layoutPage;panel.spawnCamera=cam;panel.spawnYaw=trackingYaw(view,cam);
                panel.partCount=basePanel.partCount;panel.cueStart=start;panel.cueEnd=end;
                panel.fontPercent=std::max(18,fontPercent*62/100);
                panel.letters=lm_timing::utf8Length(readings[i]);panel.wordCount=1;
                panel.sourceWord=basePanel.sourceWord;
                if(lineReading&&i<readingSlots.size()){
                    // Same scale/depth wiring as a primary panel: glyph
                    // size, flight apparent scale and draw bounds all
                    // derive from this pixelScale and the slot scale.
                    const float depthFactor=std::clamp(1.f+slots[parent].z,.45f,2.4f);
                    panel.pixelScale=.011f*readingSlots[i].scale*depthFactor;
                    panel.width=float(panel.letters)*6.f*panel.pixelScale*
                        float(panel.fontPercent)*.01f;
                    panel.motionHeight=readingHeights[i]*visibleDistance*
                        readingSlots[i].scale*depthFactor;
                    panel.anchor=thirdPerson
                        ?cam+cameraWorld(basis,{readingSlots[i].x*lineDepth,
                            (advancedMode==10?lm_lyrics_layout::lineThirdY(lineThirdBase,readingY)+lineThirdShift:readingY)*lineDepth,
                            lineDepth})
                        :cam+cameraWorld(basis,{readingSlots[i].x*lineDepth,
                            readingY*lineDepth,lineDepth});
                }else{
                    panel.pixelScale=.011f;panel.width=float(panel.letters)*6.f*panel.pixelScale*
                        float(panel.fontPercent)*.01f;
                    panel.anchor=basePanel.anchor+Vec3{0,(-.30f-float(readingOccurrence)*.22f)*float(globalScale)*.01f,0};
                }
                panel.visualAnchor=panel.anchor;panel.spawnPlayer=view.position;
                panel.cameraLocal=cameraLocal(basis,panel.anchor-cam);panel.cameraLocalValid=true;panel.spawnUp=basePanel.spawnUp;
                panel.facing=basePanel.facing;panel.right=basePanel.right;
                auto readingMesh=bitmapMesh(readings[i]);panel.pixels=std::move(readingMesh.pixels);panel.outline=std::move(readingMesh.outline);panel.blocky=true;panel.born=basePanel.born;cacheWordBounds(panel); // Beta21: romanization contour
                panel.revealPosition=basePanel.revealPosition;
                scene.panels.push_back(std::move(panel));
            }
        }
        if(relayout&&!relayoutHistory.empty())for(auto& panel:scene.panels){
            auto old=std::find_if(relayoutHistory.begin(),relayoutHistory.end(),[&](const Panel& p){return p.partIndex==panel.partIndex&&p.reading==panel.reading&&p.sourceWord==panel.sourceWord;});
            if(old!=relayoutHistory.end()&&keepFixedSizeAnchors){panel.anchor=old->anchor;panel.spawnPlayer=old->spawnPlayer;panel.spawnCamera=old->spawnCamera;panel.spawnYaw=old->spawnYaw;panel.cameraLocal=old->cameraLocal;panel.cameraLocalValid=old->cameraLocalValid;panel.facing=old->facing;panel.right=old->right;panel.spawnUp=old->spawnUp;panel.visualAnchor=old->visualAnchor;panel.visualLift=old->visualLift;}
            if(old!=relayoutHistory.end()&&old->appeared){
                // A size-only edit must not move an already fixed world anchor.
                panel.appeared=old->appeared;panel.appearedPosition=old->appearedPosition;panel.animationAge=old->animationAge;panel.visibleAlpha=old->visibleAlpha;panel.wordEmphasis=old->wordEmphasis;panel.wordEmphases=old->wordEmphases;panel.expressivePose=old->expressivePose;
                panel.visualAnchor=old->visualAnchor;panel.continuity=old->continuity;panel.relativeContinuity=old->relativeContinuity;panel.continuityScale=old->continuityScale;panel.screenContinuity=old->screenContinuity;panel.finalProjection=old->finalProjection;panel.screenFit=old->screenFit;panel.lastRenderedScale=old->lastRenderedScale;panel.renderedScaleKnown=old->renderedScaleKnown;
                panel.directorBand=old->directorBand;panel.directorDriven=old->directorDriven;panel.entryStrength=old->entryStrength;panel.instrumentHandoff=old->instrumentHandoff;
                if(keepFixedSizeAnchors){panel.cinePlacement=old->cinePlacement;panel.cineWorldAnchor=old->cineWorldAnchor;panel.cineWorldBlend=old->cineWorldBlend;panel.cineWorldReady=old->cineWorldReady;panel.cineWorldScale=old->cineWorldScale;panel.cineWorldDepth=old->cineWorldDepth;panel.cineRequestedMode=old->cineRequestedMode;panel.cineAnchorGate=old->cineAnchorGate;panel.cineAnchorRecovery=old->cineAnchorRecovery;}
                panel.recoveryLocal=old->recoveryLocal;panel.recoveryWorld=old->recoveryWorld;panel.recoveryScale=old->recoveryScale;panel.recovering=old->recovering;
                panel.trailAnchor=old->trailAnchor;panel.trailPrevious=old->trailPrevious;panel.trailStamp=old->trailStamp;panel.trailReady=old->trailReady;
                if(old->motionOffsetValid){panel.motionOffset=old->motionOffset;panel.motionOffsetValid=true;panel.apparentScale=old->apparentScale;panel.apparentScaleKnown=old->apparentScaleKnown;panel.motionScale=old->motionScale;panel.flightWeight=old->flightWeight;}
            }
        }
        scene.origin=view.position;
        scene.lastPlayer=view.position;
        if(reset)scene.filteredPlayer=view.position;
        scene.cueClock=relayout?retainedClock:observed;
        if(relayout){scene.currentPage=retainedPage;scene.pageChangedAt=retainedPageChangedAt;}
        scene.serial=serial;scene.generation=gen;scene.timelineEpoch=epoch;scene.explicitEpoch=explicitChangeEpoch;scene.world=view.world;
        scene.player=view.player;scene.renderer=reinterpret_cast<uintptr_t>(rp);
        if(!relayout&&!scene.previous.empty()){
            const int firstWordDelay=scene.words.empty()?0:
                std::clamp(scene.words.front().startMs-start,0,700);
            // Hold the outgoing cue until the incoming cue has visibly begun.
            // This removes the one-frame/early-word blank that looked like a blink.
            scene.previousFadeStart=now+(text.empty()?0:fromInstrument?std::min(700,firstWordDelay):requestedLayout?0:std::min(240,firstWordDelay+100));
            if(!text.empty())scene.previousFadeStart+=int64_t(float(std::max(layered?std::clamp(lyricV2HoldMs.load(),0,1200):0,std::clamp(lyricV2Lifetime.load(),0,1800)))*(1.f-.75f*adaptive));
            scene.previousStagger=std::clamp(160/int(scene.previous.size()),12,32);
            int64_t lastWord=0;
            for(auto& old:scene.previous){
                old.transitionAlpha=old.visibleAlpha;
                lastWord=std::max(lastWord,int64_t(exitDelay(old,scene.previousStagger)));
            }
            scene.previousUntil=scene.previousFadeStart+lastWord+(layered?std::clamp(lyricV2ExitMs.load(),150,1800):std::clamp(lyricTransitionMs.load(),250,1200));
        }
    }
    const float dt=std::clamp(float(now-scene.lastFrame),0.f,200.f);
    if(!reset&&dt>0.f)scene.frameMs+=(dt-scene.frameMs)*lm_lyrics_motion::response(dt,150.f+220.f*lyricFlightDepthDamping.load()*.01f);
    if(!newCue||relayout)scene.cueClock=advanceCueClock(scene.cueClock,observed,dt,playing);
    position=scene.cueClock;
    if(magnitude2(view.position-scene.filteredPlayer)<64.f){
        const float weight=1.f-std::exp(-dt/175.f);
        scene.filteredPlayer=scene.filteredPlayer+(view.position-scene.filteredPlayer)*weight;
    }else if(reset)scene.filteredPlayer=view.position;
    else scene.filteredPlayer=lm_lyrics_motion::softFollow(scene.filteredPlayer,view.position,dt,.65f,2.f);
    scene.lastFrame=now;
    scene.lastPlayer=view.position;
    const bool beats=experimentalBeats.load()&&playing&&now-beatUpdated.load()<700;
    const float beat=beats?std::clamp(beatStrength.load(),0.f,1.f):0.f;
    const auto music=lyra_music_signal::shared.read();
    const bool spectrum=beats&&audioSpectrumReady.load()&&music.fresh(uint64_t(now));
    const int selectedProfile=audioProfile.load();
    const float energy=spectrum?std::clamp(.46f*music.bass+.29f*music.mid+.15f*music.treble+.10f*music.onset,0.f,1.f):beats?beat:.35f;
    scene.directorEnergy+=(energy-scene.directorEnergy)*(1.f-std::exp(-dt/(energy>scene.directorEnergy?420.f:1100.f)));
    const float reactProfile=selectedProfile==0?.55f:selectedProfile==2?1.35f:selectedProfile==3?.55f+.80f*scene.directorEnergy:1.f;
    const float reactiveWeight=1.f-std::exp(-dt/85.f);
    auto response=[&](float& current,float value){current+=(value-current)*reactiveWeight;};
    response(scene.reactiveBass,spectrum?std::clamp(music.bass*float(audioBassSensitivity.load())*.02f*reactProfile,0.f,1.f):0.f);
    response(scene.reactiveMid,spectrum?std::clamp(music.mid*float(audioMidSensitivity.load())*.02f*reactProfile,0.f,1.f):0.f);
    response(scene.reactiveTreble,spectrum?std::clamp(music.treble*float(audioTrebleSensitivity.load())*.02f*reactProfile,0.f,1.f):0.f);
    response(scene.reactiveOnset,spectrum?music.onset:0.f);
    const float rb=scene.reactiveBass,rm=scene.reactiveMid,rt=scene.reactiveTreble,ro=scene.reactiveOnset;
    // Beta12: Beta11-style enveloped bass (attack/release + slew limit)
    // drives Ultra lyric breathing; raw rb would flicker.
    scene.ultraBass.step(spectrum?rb:0.f,dt*.001f);
    const bool expressSignal=lyricExpressiveStyle.load()>0&&lyricExpressiveReactive.load()&&playing&&music.fresh(uint64_t(now));
    response(scene.expressiveBass,expressSignal?music.bass:0.f);
    response(scene.expressiveMid,expressSignal?music.mid:0.f);
    response(scene.expressiveTreble,expressSignal?music.treble:0.f);
    response(scene.expressiveOnset,expressSignal?music.onset:0.f);
    if(spectrum&&audioWave.load()){
        std::unique_lock lock(audioVisualMutex,std::try_to_lock);
        if(lock){
            if(!audioVisualSignal.valid||!scene.lastVisualSignal.valid)scene.lastVisualSignal=audioVisualSignal;
            else {
                const float blend=1.f-std::exp(-dt/65.f);
                for(size_t i=0;i<scene.lastVisualSignal.bands.size();++i)scene.lastVisualSignal.bands[i]+=(audioVisualSignal.bands[i]-scene.lastVisualSignal.bands[i])*blend;
                for(size_t i=0;i<scene.lastVisualSignal.trace.size();++i)scene.lastVisualSignal.trace[i]+=(audioVisualSignal.trace[i]-scene.lastVisualSignal.trace[i])*blend;
            }
        }
    }else scene.lastVisualSignal={};
    const auto& liveSignal=scene.lastVisualSignal;
    const auto environment=lyricEnvironment.load()?lm_immersive::current(view.player,view.world):lm_immersive::Environment::Open;
    const float envWeight=1.f-std::exp(-dt/380.f);
    scene.waterVisual+=((environment==lm_immersive::Environment::Underwater?1.f:0.f)-scene.waterVisual)*envWeight;
    scene.caveVisual+=((environment==lm_immersive::Environment::Cave?1.f:0.f)-scene.caveVisual)*envWeight;
    const uint64_t pulse=beatPulseSerial.load();
    bool freshPulse=beats&&pulse!=scene.lastBeatPulse&&now-beatPulseTime.load()<240;
    if(pulse!=scene.lastBeatPulse&&!freshPulse)scene.lastBeatPulse=pulse;
    const float followDt=1.f-std::exp(-dt*.001f*7.f);
    const float liftDt=1.f-std::exp(-dt/135.f);
    int newestWord=-1;
    // Word cues are normally sorted; reverse scan preserves the prior last-match semantics.
    for(size_t i=scene.words.size();i>0;--i)if(position>=float(scene.words[i-1].startMs)){newestWord=int(i-1);break;}
    const auto tracking=lm_lyrics_placement::tracking(lyricTrackingMode.load());
    const bool trackingChanged=scene.previousTracking!=selectedTracking;scene.previousTracking=selectedTracking;
    // Avoid a raw/predicted pose switch as movement crosses a threshold.
    Pose basisView=visualView;
    basisView.position.y+=(eyeHeight-1.6f)*adaptive;
    const float boost=lyricElytraBoost.load()*.01f*std::clamp((speed-10.f)/24.f,0.f,1.f)*std::max(.25f,scene.lowPosture);
    const float baseStabilizer=lm_lyrics_motion::stabilizerLevel(lyricFlightPreset.load(),lyricFlightStabilizer.load(),speed,scene.lowPosture);
    const float thirdStrength=thirdView&&selectedTracking!=int(lm_lyrics_placement::Tracking::World)&&lyricUniversalStabilizer.load()?lyricThirdStabilization.load()*.01f:0.f;
    const float targetStabilizer=std::clamp(std::max(baseStabilizer+(1.f-baseStabilizer)*boost,thirdStrength),0.f,1.f);
    if(reset)scene.stabilizerEffective=targetStabilizer;
    else scene.stabilizerEffective+=(targetStabilizer-scene.stabilizerEffective)*lm_lyrics_motion::response(dt,260.f);
    const float stabilizerStrength=scene.stabilizerEffective;
    const float turnStrength=std::clamp(stabilizerStrength*.65f+lyricFlightTurnDamping.load()*.0035f,0.f,1.f);
    scene.renderAngles.update(view.yaw,view.pitch,view.time,now,dt,reset,turnStrength);
    basisView.yaw=scene.renderAngles.yaw;basisView.pitch=scene.renderAngles.pitch;
    bool nativeBasisUsed=false;
    Pose projectionView=basisView;
    if(thirdView&&!cameraFlight&&selectedTracking!=int(lm_lyrics_placement::Tracking::World)&&lyricUniversalStabilizer.load()){
        projectionView.position=scene.thirdEye.update(view.position+predicted,velocity,dt,lyricThirdStabilization.load()*.01f,reset||trackingChanged||scene.cameraMotionView==0);
        projectionView.position.y+=(eyeHeight-1.6f)*adaptive;
    }
    else scene.thirdEye={};
    const auto rawBasis=checkedCameraBasis(rp,cameraBasis(projectionView,cam,thirdView?1:0),nativeBasisUsed);
    if(now-motionDiagnosticStamp.load()>=250){
        motionDiagnosticView=viewSide;motionDiagnosticCamera=nativeBasisUsed?2:nativeCameraVerified?1:0;
        motionDiagnosticGlide=nativeFlightKnown?int(nativeGliding):-1;
        motionDiagnosticSpeed=std::isfinite(speed)?std::clamp(speed,0.f,100.f):0.f;
        motionDiagnosticFrame=std::isfinite(scene.frameMs)?std::clamp(scene.frameMs,0.f,500.f):0.f;
        motionDiagnosticStamp=now;
    }
    const bool cameraReset=reset||scene.cameraMotionView!=viewSide;
    scene.cameraMotionView=viewSide;
    scene.cameraMotion.update(rawBasis.forward,rawBasis.right,trackingYaw(basisView,cam),dt,stability,cameraReset);
    scene.smoothGaze=scene.cameraMotion.gaze;
    if(!scene.flightKnown||cameraReset){scene.flightForward=scene.smoothGaze;scene.flightKnown=true;}
    Vec3 smoothRight=cross(scene.smoothGaze,nativeBasisUsed?rawBasis.up:Vec3{0,1,0});
    if(magnitude2(smoothRight)<.0001f)smoothRight=rawBasis.right-scene.smoothGaze*dot(rawBasis.right,scene.smoothGaze);
    smoothRight=normalized(smoothRight);
    const CameraBasis liveBasis{scene.smoothGaze,smoothRight,normalized(cross(smoothRight,scene.smoothGaze))};
    const Vec3 desiredParallax=lm_lyrics_motion::cameraParallax(scene.smoothGaze,rawBasis.forward,rawBasis.right,rawBasis.up);
    const Vec3 gazeParallax=scene.gazeSpring.update(desiredParallax,dt,230.f+180.f*turnStrength,cameraReset);
    const float angularError=std::acos(std::clamp(dot(scene.smoothGaze,rawBasis.forward),-1.f,1.f))*57.2957795f;
    scene.cameraTurnRate=angularError;
    const float smoothTrackingYaw=scene.cameraMotion.yaw;
    Vec3 trajectory=scene.trajectoryPredictor.update(velocity,view.time,dt,stabilizerStrength,cameraReset);
    if(!lyricV5Vertical.load()&&lm_flight::vertical(velocity))trajectory={velocity.x,0.f,velocity.z};
    scene.flightForward=lm_flight::travelDirection(trajectory,liveBasis.forward,scene.flightForward,dt,std::max(stability,stabilizerStrength));
    const float nearDistance=float(lyricV4Near.load())*.1f;
    const float predictedSpeed=lm_lyrics_motion::length(trajectory);
    float desiredDistance=lyricV5Dynamic.load()?lm_flight::distance(predictedSpeed,lyricV5Time.load(),lyricV5Max.load(),nearDistance):lm_lyrics_motion::forwardDistance(speed,lyricV4TravelTime.load(),lyricV4Distance.load(),nearDistance);
    // Beta20: at rest the composition returns to the chosen distance,
    // not the flight floor, so stopping never leaves it small/far.
    if(predictedSpeed<2.f)desiredDistance=std::clamp(float(chosenDistance)*.1f,1.35f,12.f);
    if(reset||scene.forwardSpan<=0.f)scene.forwardSpan=desiredDistance;
    else scene.forwardSpan+=(desiredDistance-scene.forwardSpan)*lm_lyrics_motion::response(dt,desiredDistance<scene.forwardSpan?120.f:220.f);
    const bool forwardEnabled=lyricV4Forward.load();
    const int flightStyle=std::clamp(lyricV4Style.load(),0,3);
    const bool guardFlight=cameraFlight&&lyricV5Guardian.load()&&adaptive>.012f;
    scene.guardianCorrections=0;
    const float screenHeight=float(lyricV5Height.load())*.01f;
    // Composition is solved ONCE per frame, not independently for every word.
    const float alignment=dot(scene.flightForward,rawBasis.forward);
    const bool verticalPlacement=scene.verticalFlight&&std::abs(alignment)<.65f;
    // Effective stabilization is shared by position, depth, orientation and effects.
    const bool frontView=viewSide==2;
    const float baseDistance=std::clamp(float(chosenDistance)*.1f,1.35f,12.f);
    const float forwardDistance=forwardEnabled?scene.forwardSpan:baseDistance;
    const float avatarDepth=std::max(1.f,dot(visualPlayer-cam,rawBasis.forward));
    const float nearFlight=std::max(nearDistance,std::min(forwardDistance*.70f,speed*.30f+nearDistance));
    const float targetVertical=verticalPlacement?std::copysign(.11f,velocity.y):0.f;
    scene.flightVerticalWeight+=(float(verticalPlacement)-scene.flightVerticalWeight)*lm_lyrics_motion::response(dt,180.f);
    const int qualityProfile=lyricQualityProfile.load();
    const int pressure=globalAdaptivePerformance.load()?std::clamp(effectivePressure(),0,2):0;
    const float targetQuality=std::min(lm_lyrics_fx::qualityGain(qualityProfile,lyricAdaptiveQuality.load()&&globalAdaptivePerformance.load(),scene.frameMs),pressure==2?.45f:pressure==1?.75f:1.f);
    scene.flightQuality+=(targetQuality-scene.flightQuality)*lm_lyrics_motion::response(dt,targetQuality<scene.flightQuality?180.f:650.f);
    scene.flightVerticalBias+=(targetVertical-scene.flightVerticalBias)*lm_lyrics_motion::response(dt,90.f+260.f*lyricFlightVerticalDamping.load()*.01f);
    float desiredDepth=forwardDistance;
    if(cameraReset){scene.verticalDepthWeight=float(verticalPlacement);scene.reverseDepthWeight=float(alignment<.2f);}
    else{scene.verticalDepthWeight+=(float(verticalPlacement)-scene.verticalDepthWeight)*lm_lyrics_motion::response(dt,250.f);
        const float reverse=std::clamp((.32f-alignment)/.30f,0.f,1.f);
        scene.reverseDepthWeight+=(reverse-scene.reverseDepthWeight)*lm_lyrics_motion::response(dt,260.f);}
    if(frontView)desiredDepth=std::max(1.5f,avatarDepth*.86f);
    else{desiredDepth+=(std::clamp(forwardDistance*.60f,nearDistance,std::max(nearDistance,18.f))-desiredDepth)*scene.reverseDepthWeight;
        desiredDepth+=(std::clamp(forwardDistance*.65f,std::min(nearDistance,11.f),11.f)-desiredDepth)*scene.verticalDepthWeight;}
    const bool reseed=scene.flightCenterView!=viewSide||scene.flightCenterStyle!=flightStyle||reset;
    scene.flightCenterSerial=serial;scene.flightCenterView=viewSide;scene.flightCenterStyle=flightStyle;
    const float angularX=frontView?0.f:std::clamp(dot(scene.flightForward,rawBasis.right)*.14f,-.08f,.08f);
    const float angularY=std::clamp(screenHeight*.45f+scene.flightVerticalBias-.035f*scene.lowPosture-lm_flight::thirdPersonLowering(viewSide,predictedSpeed,scene.lowPosture)-(thirdView?.025f*scene.lowPosture:0.f)+(!verticalPlacement&&!frontView?std::clamp(dot(scene.flightForward,rawBasis.up)*.09f,-.055f,.055f):0.f),-.15f,.15f);
    // Approach retains one shared world anchor. The depth floor grows with
    // speed, so the composition is never squeezed at the near plane.
    if(adaptive>.012f&&forwardEnabled&&flightStyle!=1&&!frontView&&!verticalPlacement&&alignment>.35f){
        const Vec3 desired=cam+cameraWorld(rawBasis,{angularX*desiredDepth,angularY*desiredDepth,desiredDepth});
        const Vec3 world=scene.flightCenterAnchor.update(cam,desired,rawBasis.forward,nearFlight,dt,true,reseed);
        const float approachDepth=std::clamp(dot(world-cam,rawBasis.forward),nearFlight,std::max(nearFlight,forwardDistance));
        // High-speed approach repeatedly hits its near plane. Blend toward a
        // stable depth during fast glide while retaining approach at walking speed.
        const float glideDepth=lyricUniversalStabilizer.load()?lm_lyrics_motion::glideStability(speed,scene.lowPosture,10.f,22.f):0.f;
        desiredDepth=approachDepth+(desiredDepth-approachDepth)*glideDepth;
        if(thirdView)desiredDepth=std::max(desiredDepth,forwardDistance*.76f);
    }else scene.flightCenterAnchor={};
    const Vec3 composedCenter=scene.flightComposition.update({angularX,angularY,desiredDepth},dt,cameraReset||!scene.flightComposition.known,stability);
    const Vec3 flightCenter=scene.stabilizer.update(composedCenter,dt,stabilizerStrength,cameraReset);
    if(cameraReset)scene.centerJitter=0.f;
    else scene.centerJitter+=(std::hypot(flightCenter.x-scene.previousCenter.x,flightCenter.y-scene.previousCenter.y)*1000.f/std::max(1.f,dt)-scene.centerJitter)*lm_lyrics_motion::response(dt,250.f);
    scene.previousCenter=flightCenter;
    const float radius=std::clamp(float(chosenRadius)*.1f,.8f,4.f);
    const float baseSpread=std::clamp(float(lyricV4Spread.load())*.01f,1.f,3.f);
    const float spread=std::clamp(baseSpread+adaptive*lyricSpatialSpread.load()*.006f,1.f,3.f);
    const float angle=std::tan(float(lyricV5Angle.load())*.00872664626f);
    const bool coneEnabled=lyricV5Cone.load()&&forwardEnabled;
    auto desiredFit=lm_flight::spatialFit(flightCenter,spread,coneEnabled?angle:0.f,radius,scene.flightVerticalWeight,float(lyricV3Compact.load())*.01f,viewSide,predictedSpeed,scene.lowPosture,lyricV5VerticalSpread.load());
    // A vertical-only flight should keep the entire page on the travel side
    // of the crosshair. Preserve the proven vertical fit smoothly.
    if(viewSide==0&&scene.flightVerticalWeight>.001f){
        const float oldSpread=coneEnabled?std::clamp(std::min(angle*3.8f,radius*spread/std::max(1.f,flightCenter.z)*3.8f),.55f,1.f):.92f;
        const auto old=lm_flight::compositionFit(flightCenter,oldSpread,scene.flightVerticalWeight,float(lyricV3Compact.load())*.01f,false);
        const float v=scene.flightVerticalWeight;
        desiredFit.y+=(old.y-desiredFit.y)*v;
        desiredFit.scale+=(old.scale-desiredFit.scale)*v;
    }
    const auto fitVector=scene.flightFitSpring.update(Vec3{desiredFit.x,desiredFit.y,desiredFit.scale},dt,180.f+220.f*stabilizerStrength,cameraReset);
    const lm_flight::PackedFit flightFit{fitVector.x,fitVector.y,fitVector.z};
    const float depthIntensity=coneEnabled?float(lyricV5Depth.load())*.01f*float(lyricV5Cinematic.load())*.01f:0.f;
    const float variation=depthIntensity*.78f;
    const float spreadPreference=std::clamp((spread-1.f)*.5f,0.f,1.f);
    const Vec3 playerTarget=view.position+predicted;
    const bool universal=lyricUniversalStabilizer.load()&&selectedTracking!=int(lm_lyrics_placement::Tracking::Camera);
    const bool sharedFollow=universal&&(tracking==lm_lyrics_placement::Tracking::Player||tracking==lm_lyrics_placement::Tracking::Elastic||(tracking==lm_lyrics_placement::Tracking::Legacy&&lyricTrailFollow.load()));
    const Vec3 playerOrigin=sharedFollow?scene.renderPlayer.updateView(cam,visualPlayer,playerTarget,trajectory,dt,stabilizerStrength,continuityMs,false,lyricAdaptiveDamping.load(),thirdView,reset||trackingChanged):scene.playerFollow.update(playerTarget,dt,speed,stabilizerStrength,false,reset);
    const Vec3 elasticOrigin=sharedFollow?scene.renderElastic.updateView(cam,visualPlayer,playerTarget,trajectory,dt,stabilizerStrength,continuityMs,true,lyricAdaptiveDamping.load(),thirdView,reset||trackingChanged):scene.elasticFollow.update(playerTarget,dt,speed,stabilizerStrength,true,reset);
    // Preserve layout offsets in world coordinates. Flight only adds a shared,
    // bounded trajectory lead for player-relative modes; no camera repacking.
    const Vec3 shiftTarget=forwardEnabled?lm_lyrics_motion::limit(trajectory*.085f,2.8f)*adaptive:Vec3{};
    const Vec3 worldShift=scene.trajectoryShift.update(shiftTarget,dt,220.f+170.f*stabilizerStrength,reset);
    auto follow=[&](std::vector<Panel>& panels,bool outgoing=false){for(auto& panel:panels){
        if(tracking==lm_lyrics_placement::Tracking::World){
            if(!outgoing){panel.visualAnchor=panel.anchor;panel.visualLift=0.f;panel.motionScale=panel.motionFit=1.f;panel.flightWeight=0.f;panel.motionOffsetValid=false;panel.recovering=false;panel.continuity={};}
            continue;
        }
        if(cameraFlight&&(adaptive>0.f||(outgoing&&adaptiveAllowed&&panel.motionOffsetValid))&&panel.motionSlotValid){
            if(!outgoing||!panel.motionOffsetValid)panel.flightWeight=adaptive;
            panel.recovering=false;
            const auto& slot=panel.motionSlot;
            float sx=slot.x,sy=slot.y,sz=slot.z,packedScale=slot.scale;
            if(frontView){
                sx=panel.motionFront.x;sy=panel.motionFront.y;sz=0.f;packedScale=panel.motionFront.scale;
            }else if(flightStyle==2&&panel.layoutMode!=10){
                sz+=panel.partIndex%2?.09f:-.09f;
            }else if(flightStyle==3&&panel.layoutMode!=10){
                sz+=.08f*std::sin(float(panel.partIndex)*1.7f);
            }
            if(!panel.reading&&panel.experienceStage==0&&panel.layoutMode!=4&&panel.layoutMode!=5&&panel.layoutMode!=10)
                sz=lm_flight::spatialDepth(panel.partIndex,viewSide,depthIntensity,sz);
            Vec3 local=lm_flight::composedLocal(flightCenter,sx,sy,sz,flightFit,variation);
            if(panel.experienceStage==2){
                local={0.f,flightCenter.y*flightCenter.z,std::clamp(flightCenter.z,1.5f,22.f)};
                local.y=flightCenter.y*local.z;
            }
            const Vec3 fast=cam+cameraWorld(rawBasis,local);
            Vec3 normal=panel.anchor+(visualPlayer-panel.spawnPlayer);
            if(tracking==lm_lyrics_placement::Tracking::Camera){
                if(panel.playerSpatial){const float a=lm_lyrics_motion::wrapDegrees(smoothTrackingYaw-panel.spawnYaw)*.01745329252f;const Vec3 d=panel.anchor-panel.spawnPlayer;
                    normal=visualPlayer+Vec3{d.x*std::cos(a)+d.z*std::sin(a),d.y,-d.x*std::sin(a)+d.z*std::cos(a)};
                }else if(panel.cameraLocalValid)normal=cam+cameraWorld(liveBasis,panel.cameraLocal);
            }
            const Vec3 normalLocal=cameraLocal(rawBasis,normal-cam);
            const float normalZ=std::max(1.f,normalLocal.z);
            Vec3 normalAngular{normalLocal.x/normalZ,normalLocal.y/normalZ,normalZ};
            const Vec3 fastLocal=cameraLocal(rawBasis,fast-cam);
            const float fastZ=std::max(1.f,fastLocal.z);
            const Vec3 fastAngular{fastLocal.x/fastZ,fastLocal.y/fastZ,fastZ};
            bool corrected=false;
            if(normalLocal.z<=.8f&&guardFlight){normalAngular=fastAngular;corrected=true;}
            if(guardFlight&&adaptive<.22f){
                const auto safe=lm_flight::safeLocal(Vec3{normalAngular.x*normalAngular.z,normalAngular.y*normalAngular.z,normalAngular.z},1.f,82.f,.08f,.10f);
                corrected|=magnitude2(safe-Vec3{normalAngular.x*normalAngular.z,normalAngular.y*normalAngular.z,normalAngular.z})>.0001f;
                normalAngular=lm_lyrics_motion::mix(normalAngular,Vec3{safe.x/safe.z,safe.y/safe.z,safe.z},1.f-smoothstep(adaptive/.22f));
            }
            // Blend screen positions and depth independently. Mixing world
            // points first makes near words race across the screen.
            Vec3 angular=outgoing&&panel.motionOffsetValid?panel.motionOffset:lm_lyrics_motion::mix(normalAngular,fastAngular,adaptive);
            if(guardFlight&&adaptive<.22f){
                const Vec3 targetLocal{angular.x*angular.z,angular.y*angular.z,angular.z};
                const auto safe=lm_flight::safeLocal(targetLocal,1.f,82.f,.08f,.10f);
                corrected|=magnitude2(safe-targetLocal)>.0001f;
                angular=lm_lyrics_motion::mix(angular,Vec3{safe.x/safe.z,safe.y/safe.z,safe.z},1.f-smoothstep(adaptive/.22f));
                if(corrected)++scene.guardianCorrections;
            }
            const float lag=float(lyricV3Lag.load())*.1f;
            if(!panel.motionOffsetValid){
                // Preserve the last visible position on entry to adaptation,
                // but preposition unrevealed panels at their target.
                const auto old=cameraLocal(rawBasis,panel.visualAnchor-cam);
                if(panel.appeared&&old.z>.8f&&std::abs(old.x/old.z)<.43f&&std::abs(old.y/old.z)<.27f)
                    panel.motionOffset={old.x/old.z,old.y/old.z,old.z};
                else panel.motionOffset=angular;
                panel.motionOffsetValid=true;
            }
            panel.motionOffset=lm_flight::smoothAngular(panel.motionOffset,angular,dt,std::max(stability,stabilizerStrength),lag);
            const Vec3 solved{panel.motionOffset.x*panel.motionOffset.z,panel.motionOffset.y*panel.motionOffset.z,panel.motionOffset.z};
            // Apply the same bounded gaze inertia to every panel after
            // the angular solver. Do not feed it into the vocal/slot state.
            const float parallaxWeight=std::clamp(panel.flightWeight,0.f,1.f)*(frontView?.65f:1.f);
            const Vec3 inertial=solved+gazeParallax*(solved.z*parallaxWeight);
            panel.visualAnchor=cam+cameraWorld(rawBasis,inertial);
            // One scale solver in angular space. Geometry is projected once
            // during draw; front slots and compressed pages share the same fit.
            const float raw=std::max(.0001f,panel.pixelScale);
            const float wanted=std::clamp(panel.motionRawScale*std::max(.0001f,packedScale)*flightFit.scale/raw,.0001f,5.f);
            if(!panel.apparentScaleKnown){panel.apparentScale=wanted;panel.apparentScaleKnown=true;}
            else if(!outgoing)panel.apparentScale+=(wanted-panel.apparentScale)*lm_lyrics_motion::response(dt,160.f);
            panel.motionScale=1.f+(panel.apparentScale-1.f)*panel.flightWeight;
            panel.motionFit=1.f;
            panel.visualLift*=std::exp(-dt*.01f*adaptive);
            panel.facing=rawBasis.forward*(-1.f);panel.right=rawBasis.right;panel.spawnUp=rawBasis.up;
            continue;
        }
        const bool recoveringNow=panel.motionOffsetValid&&!outgoing;
        const Vec3 lastVisual=panel.visualAnchor;
        const float lastScale=panel.renderedScaleKnown?panel.lastRenderedScale:panel.motionScale*panel.motionFit;
        panel.motionOffsetValid=false;panel.approach={};panel.motionFit=1.f;panel.apparentScaleKnown=false;panel.flightWeight=0.f;
        if(outgoing)continue;
        // Calculate the normal target without a previous recovery offset.
        if(panel.recovering)panel.visualAnchor=panel.visualAnchor-panel.recoveryWorld;
        auto recover=[&](){
            if(recoveringNow){
                panel.recoveryLocal=cameraLocal(rawBasis,lastVisual-panel.visualAnchor);
                panel.recoveryScale=lastScale;panel.recovering=true;
            }
            if(panel.recovering){
                const float w=lm_lyrics_motion::continuityResponse(dt,lyricContinuityMs.load());
                panel.recoveryLocal=panel.recoveryLocal*(1.f-w);
                panel.recoveryScale+=(1.f-panel.recoveryScale)*w;
                panel.recoveryWorld=cameraWorld(rawBasis,panel.recoveryLocal);
                panel.visualAnchor=panel.visualAnchor+panel.recoveryWorld;
                panel.motionScale=panel.recoveryScale;
                if(magnitude2(panel.recoveryLocal)<.000004f&&std::abs(panel.recoveryScale-1.f)<.002f){panel.recovering=false;panel.recoveryLocal={};panel.motionScale=1.f;}
            }else panel.motionScale=1.f;
        };
        if(panel.playerSpatial){
            using lm_lyrics_placement::Tracking;
            Vec3 target=panel.anchor;
            if(tracking!=Tracking::World&&(tracking!=Tracking::Legacy||lyricTrailFollow.load())){
                const Vec3 origin=tracking==Tracking::Elastic?elasticOrigin:tracking==Tracking::Player||(sharedFollow&&tracking==Tracking::Legacy)?playerOrigin:visualPlayer;
                target=panel.anchor+(origin-panel.spawnPlayer);
                if(tracking==Tracking::Player||tracking==Tracking::Elastic){
                    const Vec3 offset=panel.anchor-panel.spawnPlayer;
                    target=origin+lm_flight::spreadPlayerOffset(offset,adaptive,spreadPreference)+worldShift;
                }
                // Camera-follow rotates the *world ring* around the player in yaw,
                // not pitch. The body-relative height never drifts upwards.
                if(tracking==Tracking::Camera){
                    const float a=lm_lyrics_motion::wrapDegrees(smoothTrackingYaw-panel.spawnYaw)*.01745329252f;
                    const Vec3 d=panel.anchor-panel.spawnPlayer;
                    target=origin+Vec3{d.x*std::cos(a)+d.z*std::sin(a),d.y,-d.x*std::sin(a)+d.z*std::cos(a)};
                }
            }
            const float w=lm_lyrics_placement::followWeight(dt,lyricTrackingSmoothness.load(),tracking==Tracking::Elastic);
            panel.visualAnchor=(tracking==Tracking::Player||tracking==Tracking::Elastic||sharedFollow)?target:panel.visualAnchor+(target-panel.visualAnchor)*w;
            panel.visualLift=0.f;panel.facing=liveBasis.forward*(-1.f);panel.right=liveBasis.right;panel.spawnUp=liveBasis.up;recover();continue;
        }
        if(tracking!=lm_lyrics_placement::Tracking::Legacy){
            using lm_lyrics_placement::Tracking;
            if(tracking==Tracking::World){panel.visualAnchor=panel.anchor;panel.visualLift=0.f;recover();continue;}
            const bool elastic=tracking==Tracking::Elastic;
            Vec3 target=panel.anchor+(playerOrigin-panel.spawnPlayer)+worldShift;
            if(tracking==Tracking::Camera){
                if(!panel.cameraLocalValid){panel.cameraLocal=cameraLocal(liveBasis,panel.visualAnchor-cam);panel.cameraLocalValid=true;}
                target=cam+cameraWorld(liveBasis,panel.cameraLocal);
                // Bounded shared inertia, no second independent per-word spring.
                const float depth=std::max(.8f,dot(target-cam,rawBasis.forward));
                target=target+cameraWorld(rawBasis,gazeParallax*(depth*.32f));
            }else if(elastic)target=panel.anchor+(elasticOrigin-panel.spawnPlayer)+worldShift;
            const float weight=lm_lyrics_placement::followWeight(dt,lyricTrackingSmoothness.load(),elastic);
            if(tracking==Tracking::Camera){
                // Smooth in camera-local coordinates; never interpolate an old world target across a camera tilt.
                panel.visualAnchor=target;
            }else panel.visualAnchor=target;
            const float age=cueProgress(position,panel.cueStart,panel.cueEnd);
            const float targetLift=elastic&&!panel.layoutMode?riseForProgress(age):0.f;
            panel.visualLift+=(targetLift-panel.visualLift)*weight;
            if(tracking==Tracking::Camera){
                panel.facing=liveBasis.forward*(-1.f);panel.right=liveBasis.right;panel.spawnUp=liveBasis.up;
            }
        }else if(lyricTrailFollow.load()){
            const float age=cueProgress(position,panel.cueStart,panel.cueEnd);
            // The target follows the player. Older lyrics have a weaker spring
            // and a lower target gain, so they visibly trail without jitter.
            const float gain=panel.layoutMode?1.f:1.f-.32f*age;
            const Vec3 target=sharedFollow?panel.anchor+(playerOrigin-panel.spawnPlayer)+worldShift*.45f-lm_lyrics_motion::limit(trajectory*(.045f*(1.f-gain)),.75f):panel.anchor+(scene.filteredPlayer-panel.spawnPlayer)*gain+worldShift*.45f;
            panel.visualAnchor=sharedFollow?target:panel.visualAnchor+(target-panel.visualAnchor)*
                (followDt*(panel.layoutMode?1.f:1.f-.48f*age));
            const float targetLift=panel.layoutMode?0.f:riseForProgress(age);
            panel.visualLift+=(targetLift-panel.visualLift)*liftDt;
        }else{panel.visualAnchor=panel.anchor;panel.visualLift=0.f;}
        recover();
    }};
    follow(scene.panels);
    if(adaptiveAllowed&&(adaptive>0.f||!scene.previous.empty()))follow(scene.previous,true);
    // Fit the entire composition once. Apply only to the visual transform,
    // not the persistent motion offsets, so corrections cannot accumulate.
    auto guardGroup=[&](std::vector<Panel>& panels,int lane){
        float minX=10.f,maxX=-10.f,minY=10.f,maxY=-10.f;bool any=false;
        int visiblePage=-1;for(const auto& panel:panels)if(panel.appeared&&!panel.reading)visiblePage=std::max(visiblePage,panel.layoutPage);
        for(const auto& panel:panels)if(panel.motionOffsetValid&&panel.layoutPage==std::max(0,visiblePage)){
            const Vec3 local=cameraLocal(rawBasis,panel.visualAnchor-cam);
            const float z=std::max(.8f,local.z),x=local.x/z,y=local.y/z;
            minX=std::min(minX,x);maxX=std::max(maxX,x);minY=std::min(minY,y);maxY=std::max(maxY,y);any=true;
        }
        const auto fit=guardFlight&&any?lm_flight::groupFit(minX,maxX,minY,maxY,frontView?.41f:.43f,viewSide==0?.285f-.055f*scene.flightVerticalWeight:.27f):lm_flight::GroupFit{};
        const Vec3 correction=scene.guardianFit[lane].update({fit.x,fit.y,fit.scale},dt,190.f+150.f*stabilizerStrength,cameraReset);
        const float weight=smoothstep((adaptive-.12f)/.30f);
        if(!any||weight<=0.f)return;
        const float k=1.f+(correction.z-1.f)*weight;
        for(auto& panel:panels)if(panel.motionOffsetValid){
            const Vec3 local=cameraLocal(rawBasis,panel.visualAnchor-cam);
            const float z=std::max(.8f,local.z);
            panel.visualAnchor=cam+cameraWorld(rawBasis,{local.x*k+correction.x*z*weight,local.y*k+correction.y*z*weight,z});
            panel.motionFit=k;
        }
        if(std::abs(fit.x)+std::abs(fit.y)+1.f-fit.scale>.001f)++scene.guardianCorrections;
    };
    guardGroup(scene.panels,0);guardGroup(scene.previous,1);
    // Persist the final visible transform across solver entry/exit, after
    // guardian correction. World Anchored is intentionally never altered.
    for(auto& panel:scene.panels){
        const Vec3 local=cameraLocal(rawBasis,panel.visualAnchor-cam);
        if((local.z<=.8f&&!sharedFollow)||tracking==lm_lyrics_placement::Tracking::World){panel.continuity={};panel.relativeContinuity={};panel.continuityScale=1.f;continue;}
        const float safeDepth=std::max(.8f,local.z);const Vec3 target{local.x/safeDepth,local.y/safeDepth,local.z};
        const float envelope=std::max(scene.transitionEnvelope,panel.recovering?.45f:0.f);
        if(cameraFlight&&panel.motionSlotValid&&panel.appeared&&(lyricUniversalStabilizer.load()||envelope>.015f||relayout)){
            // Keep a small continuity floor at rest instead of dropping the filter at a threshold.
            const float floor=lyricUniversalStabilizer.load()?.25f:0.f;
            const float transition=relayout?std::max(.65f,envelope):std::max(floor,envelope);
            const Vec3 filtered=panel.continuity.update(target,dt,transition,reset||trackingChanged||!panel.continuity.known);
            const Vec3 corrected=lm_lyrics_motion::mix(target,filtered,smoothstep(transition*4.f));
            panel.visualAnchor=cam+cameraWorld(rawBasis,{corrected.x*corrected.z,corrected.y*corrected.z,corrected.z});
        }else panel.continuity.record(target);
        float scale=panel.motionScale*panel.motionFit;
        if(panel.flightWeight>.012f&&lyricV5Scale.load()){
            const float depth=std::max(.8f,dot(panel.visualAnchor-cam,rawBasis.forward));
            scale=(1.f+(panel.apparentScale*lm_flight::scaleAtDepth(depth,panel.motionReferenceDepth)-1.f)*panel.flightWeight)*panel.motionFit;
        }
        // Player / Elastic / following Legacy: smooth the composition relative
        // to the moving player; never make lyrics lag by the full flight distance.
        // Camera already has an angular solver, so only filter its visual scale.
        const bool worldFollow=tracking==lm_lyrics_placement::Tracking::Player||
            tracking==lm_lyrics_placement::Tracking::Elastic||
            (tracking==lm_lyrics_placement::Tracking::Legacy&&lyricTrailFollow.load());
        const Vec3 followOrigin=sharedFollow?(tracking==lm_lyrics_placement::Tracking::Elastic?elasticOrigin:playerOrigin):visualPlayer;
        const Vec3 relative=panel.visualAnchor-followOrigin;
        const bool preparedThirdSlot=thirdView&&sharedFollow&&panel.layoutMode&&panel.motionSlotValid;
        if((panel.appeared||preparedThirdSlot)&&(worldFollow||cameraFlight)){
            const auto smoothed=panel.relativeContinuity.update(relative,scale,dt,envelope,continuityMs,reset||trackingChanged);
            if(sharedFollow)panel.visualAnchor=followOrigin+smoothed;
            else if(worldFollow&&envelope>.015f)panel.visualAnchor=visualPlayer+lm_lyrics_motion::mix(relative,smoothed,smoothstep(envelope*4.f));
            const float weight=sharedFollow?1.f:smoothstep(envelope*4.f);
            const float visibleScale=scale+(panel.relativeContinuity.scale-scale)*weight;
            panel.continuityScale=std::clamp(visibleScale/std::max(.0001f,scale),.45f,2.2f);
        }else{panel.relativeContinuity={};panel.continuityScale=1.f;}
        panel.lastRenderedScale=scale*panel.continuityScale;panel.renderedScaleKnown=true;
    }
    // Fit actual projected glyph bounds in the flight composition. The
    // layout is at most eight primary panels per page; no block queries or
    // per-glyph intersection tests. Incoming and outgoing cues fit separately.
    // Flight words use the immutable packed slot scales, avoiding repeated per-frame pairwise shrink.
    // Outgoing lyrics normally fade exactly where the viewer last saw them. Applying
    // the new cue's follow target to an outgoing panel made it snap toward the
    // player immediately before disappearing.
    for(auto& panel:scene.panels)if(!panel.appeared&&
        (panel.sourceWord<0||(size_t(panel.sourceWord)<scene.words.size()&&
            position>=float(scene.words[size_t(panel.sourceWord)].startMs)))&&
        (panel.progressiveScript?position>=float(panel.revealPosition):classic?shouldReveal(now,panel.born,false,freshPulse):
            (position>=float(panel.revealPosition)&&
             shouldReveal(now,scene.words.empty()?std::min(now,panel.born):panel.born,
                          false,freshPulse)))){
        // Third-person following panels are prepositioned by the same solver used
        // for visible words. Re-rolling their anchor here would bypass that solver
        // for one frame and pull the word toward the player on the next frame.
        const bool thirdFollowing=thirdView&&tracking!=lm_lyrics_placement::Tracking::World&&
            (tracking!=lm_lyrics_placement::Tracking::Legacy||lyricTrailFollow.load());
        if(panel.sourceWord>=0&&panel.layoutMode==0&&!thirdFollowing){
            // A timed word chooses its own world anchor at its actual timestamp.
            // Already revealed words retain their anchor and orientation.
            const bool thirdPerson=magnitude2(cam-(view.position+Vec3{0,1.6f,0}))>6.25f;
            const Vec3 playerRay=view.position+Vec3{0,1.6f,0}-cam;
            const Vec3 gaze=normalized(playerRay);
            Vec3 best=panel.anchor;float bestScore=-100.f;
            for(size_t attempt=0;attempt<(lyricAntiOverlap.load()?48U:1U);++attempt){
                const uint64_t seed=serial*733+uint64_t(panel.partIndex+1)*977+
                    uint64_t(attempt)*137;
                const Vec3 candidate=lyricAnchor(view,cam,seed,thirdPerson);
                const Vec3 ray=candidate-cam;
                float score=100.f;
                if(thirdPerson){
                    const float facing=ray.x*gaze.x+ray.y*gaze.y+ray.z*gaze.z;
                    const float distance=std::sqrt(magnitude2(ray));
                    const float alignment=facing/std::max(distance,.01f);
                    if(alignment<.4f)score=-5.f;
                    if(alignment>.94f&&distance>std::sqrt(magnitude2(playerRay))+.35f)
                        score=-4.f; // player would hide the lyric
                }
                for(const auto& old:scene.panels)if(lyricAntiOverlap.load()&&old.appeared&&
                    (old.sourceWord<0||newestWord-old.sourceWord<4))
                    score=std::min(score,panelClearance(candidate,panel.width,cam,
                        old.visualAnchor+Vec3{0,old.visualLift,0},old.width));
                for(const auto& old:scene.previous)if(lyricAntiOverlap.load()&&old.appeared&&old.visibleAlpha>.05f)
                    score=std::min(score,panelClearance(candidate,panel.width,cam,
                        old.visualAnchor+Vec3{0,old.visualLift,0},old.width));
                if(score>bestScore){bestScore=score;best=candidate;}
                if(score>=1.3f)break;
            }
            panel.anchor=best;
            panel.visualAnchor=best;
            panel.spawnPlayer=view.position;panel.spawnCamera=cam;panel.spawnYaw=trackingYaw(view,cam);
            panel.cameraLocal=cameraLocal(liveBasis,best-cam);panel.cameraLocalValid=true;
            // The new anchor invalidates projection history from the unrevealed panel.
            panel.continuity={};panel.relativeContinuity={};panel.screenContinuity={};panel.finalProjection={};
            panel.motionOffsetValid=false;panel.recovering=false;panel.recoveryLocal={};panel.recoveryWorld={};
            panel.screenFit=1.f;panel.continuityScale=1.f;panel.renderedScaleKnown=false;
            panel.visualLift=0.f;
            panel.facing=normalized(cam-best);
            panel.right=normalized({panel.facing.z,0,-panel.facing.x});
        }
        panel.appeared=now;
        panel.appearedPosition=position;
        panel.entryStrength=freshPulse?std::clamp(beat,.48f,1.f):0.f;
        if(freshPulse){scene.lastBeatPulse=pulse;freshPulse=false;}
    }
    // Third-person following modes: screen-space visual correction after world
    // motion/continuity and reveal. Never feed this back into the world target.
    // Camera Follow retains its existing guardian; Anchored and fixed Legacy
    // keep their exact world positions.
    const bool thirdGuard=thirdView&&sharedFollow&&lyricV5Guardian.load()&&lyricScreenFraming.load()>0;
    const float framing=lyricScreenFraming.load()*.01f;
    auto frameThird=[&](std::vector<Panel>& panels,int lane){
        if(!thirdGuard){for(auto& p:panels){p.screenFit=1.f;p.screenCandidate=false;p.screenContinuity={};}scene.thirdGuardianFit[lane]={};return;}
        int page=0;for(const auto& p:panels)if(p.appeared&&!p.reading)page=std::max(page,p.layoutPage);
        lm_flight::ScreenBounds bounds;
        // Two passes over the same panel storage; no per-frame temporary vector.
        for(auto& p:panels){
            p.screenFit=1.f;p.screenCandidate=false;
            // Reserve the full packed page before word reveal; Legacy keeps its timed world anchors.
            if(p.layoutPage!=page||(!p.appeared&&(!p.layoutMode||!p.motionSlotValid)))continue;
            const Vec3 local=cameraLocal(rawBasis,p.visualAnchor-cam);
            // Behind-camera world-ring words remain out of view when stationary.
            // During motion, use their own packed slots instead of collapsing them.
            if(adaptive<.04f&&local.z<.35f){p.screenContinuity={};continue;}
            if(local.z<=.8f&&adaptive<.08f&&!p.screenContinuity.known)continue;
            const float sx=p.motionSlotValid?(frontView?p.motionFront.x:p.motionSlot.x):(.16f*float((p.partIndex%3)-1));
            const float sy=p.motionSlotValid?(frontView?p.motionFront.y:p.motionSlot.y):(.10f*float((p.partIndex%3)-1));
            const auto target=lm_flight::screenTarget(local,sx,sy,std::clamp(avatarDepth+baseDistance,2.f,18.f));
            const auto a=p.screenContinuity.update(target,dt,framing,reset||trackingChanged||!p.screenContinuity.known);
            const float depth=std::max(1.2f,a.z);
            const float scale=p.motionScale*p.motionFit*p.continuityScale;
            const float hw=std::min(.60f,.63f*p.width*scale/depth);
            const float hh=std::min(.35f,.75f*std::max(p.motionHeight,18.f*p.pixelScale)*scale/depth+.025f);
            bounds.add(a.x,a.y,hw,hh);p.screenCandidate=true;
        }
        const float halfX=frontView?.40f:.43f,halfY=frontView?.245f:.26f;
        const auto fit=bounds.fit(halfX,halfY);
        auto correction=scene.thirdGuardianFit[lane].update({fit.x,fit.y,fit.scale},dt,150.f+150.f*framing,reset||trackingChanged);
        // Soft framing normally; prevent a lagging spring from leaving the safe area.
        lm_flight::ScreenBounds transformed;
        if(bounds.any){transformed.add((bounds.minX+bounds.maxX)*.5f*correction.z+correction.x,(bounds.minY+bounds.maxY)*.5f*correction.z+correction.y,(bounds.maxX-bounds.minX)*.5f*correction.z,(bounds.maxY-bounds.minY)*.5f*correction.z);}
        const auto safety=transformed.fit(halfX,halfY);
        const Vec3 safeCorrection{correction.x*safety.scale+safety.x,correction.y*safety.scale+safety.y,correction.z*safety.scale};
        // Do not teleport an entire page when a glyph enters the safe-area bounds.
        // Retain immediate recovery only on genuine scene/tracking resets.
        correction=lm_lyrics_motion::mix(correction,safeCorrection,(reset||trackingChanged)?1.f:lm_lyrics_motion::response(dt,120.f));
        scene.thirdGuardianFit[lane].value=correction;
        for(auto& p:panels)if(p.screenCandidate){
            auto a=p.screenContinuity.value;a.z=std::max(1.2f,a.z);
            const float k=std::clamp(correction.z,.0001f,1.f);
            p.screenFit=k;p.visualAnchor=cam+cameraWorld(rawBasis,{(a.x*k+correction.x)*a.z,(a.y*k+correction.y)*a.z,a.z});
            // Facing is the projection basis; internal animation is untouched.
            p.right=rawBasis.right;p.spawnUp=rawBasis.up;p.facing=rawBasis.forward*(-1.f);
        }
        if(bounds.any&&(std::abs(fit.x)+std::abs(fit.y)+1.f-fit.scale)>.001f)++scene.guardianCorrections;
    };
    frameThird(scene.panels,0);
    // Last-stage anti-snap guard, after both solvers and visibility corrections.
    // Preserve actual world-anchored and fixed Legacy semantics; do not pull a
    // stationary world-ring word from behind the camera into the viewport.
    for(auto& p:scene.panels){
        const bool eligible=lyricUniversalStabilizer.load()&&p.layoutMode&&(p.appeared||(p.screenCandidate&&p.motionSlotValid))&&
            (p.screenCandidate||(cameraFlight&&p.motionSlotValid));
        if(!eligible){p.finalProjection={};continue;}
        const Vec3 local=cameraLocal(rawBasis,p.visualAnchor-cam);
        if(local.z<=.35f){p.finalProjection={};continue;}
        const Vec3 target{local.x/local.z,local.y/local.z,local.z};
        const Vec3 final=p.finalProjection.update(target,p.screenFit,dt,angularError,hardReset||trackingChanged);
        p.visualAnchor=cam+cameraWorld(rawBasis,{final.x*final.z,final.y*final.z,final.z});
        p.screenFit=std::clamp(p.finalProjection.scale,.0001f,1.f);
    }
    // Outgoing panels retain frozen world anchors and fade at their last location.
    // Each dense cue uses bounded pages: preserve timestamp order and fade the old page
    // before the next page starts. No independently clamped positions or stacked pages.
    int activePage=0;
    for(const auto& panel:scene.panels)if(panel.layoutMode&&panel.appeared&&!panel.reading)activePage=std::max(activePage,panel.layoutPage);
    // Keep the previous page visible until the next page actually reveals.
    if(activePage!=scene.currentPage){scene.currentPage=activePage;scene.pageChangedAt=position;}
    auto pageOpacity=[&](const Panel& p){
        if(!p.layoutMode||p.layoutPage==activePage)return 1.f;
        // Protect a still-singing timed token even across a layout page boundary.
        const int lastWord=p.explicitWordMap?p.sourceWord+p.wordCount-1:p.sourceWord;
        if(lastWord>=0&&size_t(lastWord)<scene.words.size()&&position<float(scene.words[size_t(lastWord)].endMs))return 1.f;
        if(lyricV2Persistent.load()&&p.layoutPage==activePage-1){
            const float life=float(std::max(250,lyricV2Lifetime.load()));
            return .45f*(1.f-smoothstep((position-scene.pageChangedAt)/life));
        }
        return 0.f;
    };
    const bool fading=now<scene.previousUntil&&!scene.previous.empty()&&(classic||lyricExitAnimation.load());
    if(scene.panels.empty()&&!fading)return;
    const float activeFade=(!classic&&!lyricExitAnimation.load())?(position<float(end)?1.f:0.f):cueFade(position,start,end);
    if(activeFade<=0.f)for(auto& panel:scene.panels)panel.visibleAlpha=0.f;
    auto timedAlpha=[&](const Panel& panel,uint8_t localWord){
        if(panel.reading)return 1.f;
        return timedWordAlpha(panel,scene.words,scene.displayWords,position,newestWord,localWord);
    };
    auto exitAlpha=[](const Panel& panel,uint8_t word){
        return panel.transitionWords.empty()?1.f:
            panel.transitionWords[std::min<size_t>(word,panel.transitionWords.size()-1)];
    };
    const int expressiveStyle=lyricExpressiveStyle.load();
    const float expressiveStrength=lyricExpressiveStrength.load()*.01f;
    const bool expressive=expressiveStyle>0&&expressiveStrength>0.f;
    const bool expressiveReactive=expressive&&lyricExpressiveReactive.load()&&playing&&music.fresh(uint64_t(now));
    const int animationSpeed=lyricAnimationSpeed.load();
    const int motionStrength=selectedProfile==3&&beats?std::clamp(int(float(lyricMotionStrength.load())*(.65f+.35f*scene.directorEnergy)),0,100):lyricMotionStrength.load();
    const bool idleMotion=lyricIdleMotion.load();
    auto directPanel=[&](const Panel& p){return layered&&p.directorDriven&&lyricV2Director.load();};
    auto panelDirection=[](const Panel& p){return lm_lyrics_animation::direction(p.directorBand,p.experienceStage);};
    auto layeredSample=[&](const Panel& panel){
        const bool direct=directPanel(panel);const auto direction=panelDirection(panel);
        return lm_lyrics_animation::layered(direct?direction.entrance:lyricV2Entrance.load(),direct?direction.idle:lyricV2Idle.load(),panel.animationAge,
            direct?direction.entranceMs:lyricV2EntranceMs.load(),direct?direction.idleMs:lyricV2IdleMs.load(),
            lyricV2EntranceStrength.load(),lyricV2IdleStrength.load(),panel.partIndex,beat);
    };
    int latestPart=-1;
    for(const auto& panel:scene.panels)if(panel.appeared&&!panel.reading)latestPart=std::max(latestPart,panel.partIndex);
    for(auto& panel:scene.panels)if(panel.appeared){
        panel.animationAge=std::max(0.f,position-panel.appearedPosition);
        const int last=panel.sourceWord+(panel.explicitWordMap?panel.wordCount:1);
        const bool active=scene.words.empty()?panel.partIndex==latestPart:panel.sourceWord>=0&&newestWord>=panel.sourceWord&&newestWord<last;
        const float weight=lm_lyrics_motion::response(dt,ultraVisuals()?(active?95.f:190.f):(active?65.f:145.f));
        panel.wordEmphasis+=(float(active)-panel.wordEmphasis)*weight;
        for(int w=0;w<4;++w){
            const bool wordActive=panel.sourceWord>=0&&newestWord==panel.sourceWord+w;
            panel.wordEmphases[size_t(w)]+=(float(wordActive)-panel.wordEmphases[size_t(w)])*lm_lyrics_motion::response(dt,wordActive?60.f:145.f);
        }
    }
    const int fxMode=lyricFxColorMode.load(),fxDir=lyricFxDirection.load(),fxQuality=std::max(0,lm_lyrics_fx::qualityTier(qualityProfile,lyricFxQuality.load())-pressure);
    const bool ultraLyric=ultraVisuals();
    const auto ultraFxGuard=lyra_ultra::guard(ultraLyric,pressure,scene.frameMs);
    const float baseFxStrength=float(std::clamp(lyricFxIntensity.load(),0,100))*.01f;
    const bool cinematicFx=cinematicLyrics&&lyra_camera::get("cineFx");
    const bool cinematicFxScale=cinematicFx&&lyra_camera::get("cineFxScale");
    const float cineFxIntensity=cinematicFx?lyra_camera::get("cineFxIntensity")*.01f:1.f;
    const float fxStrength=std::max(cinematicFx?lyra_cine_lyrics::fxGain(baseFxStrength,cineFxIntensity,spectrum?rm:0.f,0.f):baseFxStrength,ultraLyric?.55f:0.f);
    const float glowGain=(audioGlow.load()?1.f+1.10f*lyricReactiveGlow.load()*.01f*rb:1.f)*(1.f+.25f*scene.caveVisual);
    const float splitGain=audioSplit.load()?1.f+.6f*ro:1.f;
    const float trailGain=(audioTrail.load()?1.f+.7f*rm:1.f)*(.40f+2.f*lyricReactiveTrail.load()*.01f);
    const float particleGain=(audioParticles.load()?lm_lyrics_fx::reactiveParticleGain(rt,ro,lyricReactiveStardust.load()*.01f):1.f)*(expressiveReactive?1.f+.45f*scene.expressiveTreble*expressiveStrength:1.f);
    const float fxPhase=position*.00012f*float(lyricFxSpeed.load())*.01f;
    const auto colorA=lm_lyrics_fx::colorChoice(lyricFxColorA.load()),colorB=lm_lyrics_fx::colorChoice(lyricFxColorB.load());
    if(fxMode==4)for(size_t i=0;i<3;++i){
        const auto target=lm_lyrics_fx::mix(lm_lyrics_fx::fromArgb(lyricCoverColors[i].load()),lm_lyrics_fx::white,.38f);
        const float blend=lyricFxSmoothColor.load()?1.f-std::exp(-std::max(1.f,dt)*float(lyricFxSpeed.load())*.00002f):1.f;
        scene.coverColors[i]=lm_lyrics_fx::mix(scene.coverColors[i],target,blend);
    }
    const unsigned expressiveFx=expressive?(unsigned(lm_lyrics_fx::Glow)|((expressiveStyle==1||expressiveStyle==4)?unsigned(lm_lyrics_fx::Trail):0U)):0U;
    // Beta12 Ultra: layered glow + soft shadow + trail are part of the
    // Ultra look even when the individual FX toggles are off.
    const int typography=lyricTypography.load();
    // Beta21: Soft Shadow already draws its shifted contour shadow and
    // Clean means no shadow, so Ultra must not add a second FX Shadow
    // for typography 1/3. Glow/halo/trail stay for both.
    const unsigned ultraShadow=(typography==1||typography==3)?0U:unsigned(lm_lyrics_fx::Shadow);
    const unsigned ultraFx=ultraLyric?(unsigned(lm_lyrics_fx::Glow)|unsigned(lm_lyrics_fx::Halo)|unsigned(lm_lyrics_fx::UltraGlow)|ultraShadow|unsigned(lm_lyrics_fx::Trail)|unsigned(lm_lyrics_fx::TrailEcho)):0U;
    const unsigned wantedFx=ultraFx|expressiveFx|(lyricFxGlow.load()?unsigned(lm_lyrics_fx::Glow):0U)|(lyricFxSplit.load()?unsigned(lm_lyrics_fx::Split):0U)|(lyricFxTrail.load()?unsigned(lm_lyrics_fx::Trail):0U);
    const bool particles=ultraLyric||lyricFxParticles.load()||(expressive&&(expressiveStyle==2||expressiveStyle==3||expressiveStyle==5));
    const bool impactFx=lyricV2Echo.load()||lyricV2Glitch.load()||lyricV2Glow.load();
    const float impactBeatAge=float(now-beatPulseTime.load());
    const float impactBeat=beats&&impactBeatAge>=0.f&&impactBeatAge<300.f?std::clamp(beat,0.f,1.f)*(1.f-smoothstep(impactBeatAge/300.f)):0.f;
    ColorGuard guard(colors);
    // Admit whole panels, not partial glyphs. Active panels take priority over
    // outgoing ones. The same selection is used for the count and emission.
    const size_t quadBudget=32000; // base geometry is never reduced to make room for optional effects
    size_t count=0;
    int currentPart=-1;
    // Beta4: no flat lyric backplate (Beta2's per-panel plate read as
    // nested boxes) and no special outline boost. Readability against
    // special scenes comes from protectSpecial dimming/clearance in the
    // scene pass plus the normal user outline. Minimal HUD is a separate
    // pass and untouched (no glow added there).
    const bool specialShown=specialRenderWanted.load();
    const float outlineStrength=float(lyricOutlineStrength.load())*.01f;
    for(auto& panel:scene.panels){panel.drawSelected=false;panel.fxMask=0;panel.fxParticles=0;panel.visualSegments=0;}
    for(auto& panel:scene.previous){panel.drawSelected=false;panel.fxMask=0;panel.fxParticles=0;panel.visualSegments=0;}
    auto panelStyle=[&](const Panel& panel){return panel.experienceStage==1&&panel.experienceStyle==2?lm_lyrics_animation::Style::Typewriter:animationStyle;};
    auto glyphMotion=[&](const Panel& panel,unsigned group){
        if(panel.explicitWordMap&&panel.wordCount>1)return lm_lyrics_animation::GroupMotion{}; // real word timestamps drive grouped reveal
        if(layered&&(directPanel(panel)?panelDirection(panel).entrance:lyricV2Entrance.load())==5&&!panel.progressiveScript){
            const float window=float(std::clamp(lyricV2EntranceMs.load(),100,1600));
            const float limit=float(std::max<size_t>(1,std::min<size_t>(63,panel.letters?panel.letters-1:0)));
            const float age=panel.animationAge-window*.8f*float(group)/limit;
            return lm_lyrics_animation::GroupMotion{age>=0.f?1.f:0.f,0.f};
        }
        if(panel.progressiveScript&&panel.lastGlyphGroup){
            const float delay=panel.glyphRevealWindow*float(group)/float(panel.lastGlyphGroup);
            const float age=panel.animationAge-delay;
            if(group&&age<0.f)return lm_lyrics_animation::GroupMotion{0.f,0.f};
            return lm_lyrics_animation::GroupMotion{.15f+.85f*smoothstep(age/85.f),0.f};
        }
        if(layered)return lm_lyrics_animation::GroupMotion{};
        return lm_lyrics_animation::groupMotion(panelStyle(panel),panel.animationAge,group,animationSpeed,motionStrength,idleMotion);
    };
    auto vocalBurst=[&](const Panel& panel){
        if(panel.reading||panel.experienceStage!=0||newestWord<0||size_t(newestWord)>=scene.words.size()||
            panel.sourceWord<0||newestWord<panel.sourceWord||newestWord>=panel.sourceWord+(panel.explicitWordMap?panel.wordCount:1))return 0.f;
        const auto& word=scene.words[size_t(newestWord)];
        return lm_lyrics_fx::vocalSparkle(position-float(word.startMs),float(word.endMs-word.startMs));
    };
    // Camera-only lyric composition; vertices remain relative to the native source camera.
    const Vec3 cineCam{cinematicView.x,cinematicView.y,cinematicView.z};
    const Vec3 cineForward{cinematicView.fx,cinematicView.fy,cinematicView.fz};
    const Vec3 cineUp{cinematicView.ux,cinematicView.uy,cinematicView.uz};
    const Vec3 cineRight=normalized({cineForward.y*cineUp.z-cineForward.z*cineUp.y,cineForward.z*cineUp.x-cineForward.x*cineUp.z,cineForward.x*cineUp.y-cineForward.y*cineUp.x});
    // Filter only cinematic depth; normal placement retains its own motion solver.
    static thread_local lyra_cine_lyrics::Controls cineControls;
    static thread_local int cineLastShot=-1;
    static thread_local float cineWantedSide=1.f,cineLane=.32f,cineSkyRow=0.f;
    if(cinematicChanged){
        for(auto* group:{&scene.panels,&scene.previous})for(auto& panel:*group){panel.cinePlacement=-1;panel.cineRequestedMode=-1;panel.cineWorldReady=false;panel.cineWorldBlend=0;panel.cineAnchorGate={};panel.cineAnchorRecovery={};}
    }
    if(cinematicLyrics){
        const Vec3 subject=view.position+Vec3{0,1.25f,0};
        const float measured=std::clamp(dot(subject-cineCam,cineForward),2.5f,6.f);
        if(identityReset||cineLastShot!=cinematicView.shot){
            const float avatarX=dot(subject-cineCam,cineRight)/measured;
            cineWantedSide=lyra_cine_lyrics::compositionSide(avatarX,cineWantedSide,cinematicView.shot,identityReset||!cineControls.ready);
            cineLastShot=cinematicView.shot;
        }
        const float nextLane=lyra_camera::get("cineAdaptiveComposition")?lyra_cine_v2::lyricLane(cinematicView.shot,cinematicView.cue):.32f;
        cineLane=lyra_cine_type::smoothLane(cineLane,nextLane,scene.frameMs,identityReset);
        const float skyRow=lyra_cosmos_director::lyricRowOffset(cinematicView.skyMask,lyra_camera::get("cineAdaptiveComposition")!=0,cinematicView.cue.vocal);
        cineSkyRow=identityReset?skyRow:lyra_cine_smart::smooth(cineSkyRow,skyRow,scene.frameMs,85);
        cineControls.update(measured,lyra_camera::get("cineLyricSize"),lyra_camera::get("cineLyricTarget"),lyra_camera::get("cineLyricLens"),cineWantedSide,scene.frameMs,identityReset);
    } else {cineControls.ready=false;cineSkyRow=0.f;}
    static thread_local lyra_cine_type::Director typeDirector;
    auto typeCue=cinematicView.cue;
    const bool typeSync=cinematicLyrics&&lyra_camera::get("cineVisualSync")!=0;
    if(!typeSync){typeCue.audioValid=false;typeCue.energy=typeCue.onset=0.f;}
    const auto typeDirection=typeDirector.update(typeCue,scene.frameMs,hardReset||identityReset||!cinematicLyrics);
    const bool typeEnabled=cinematicLyrics&&lyra_camera::get("cineTypography")!=0;
    const bool typeSpatial=typeEnabled&&lyra_camera::get("cineTypeSpatial")!=0;
    const bool typeProtect=cinematicLyrics&&lyra_camera::get("cineTypeProtect")!=0;
    const bool typeInstrument=cinematicLyrics&&lyra_camera::get("cineInstrumentDirector")!=0;
    const bool smartType=typeEnabled&&typeSync&&lyra_camera::get("cineSmartType")&&lyra_camera::get("cineDirector")&&lyra_camera::get("cineStyle")==0;
    const auto typeMood=lyra_cine_adaptive::style(smartType?lyra_camera::get("cineMoodStyle"):0);
    const int typeStrength=typeEnabled?lyra_cine_adaptive::scaleStrength(lyra_camera::get("cineTypeMotion"),typeMood.typography):0;
    const int cineMode=cinematicLyrics?lyra_camera::get("cinePlacement"):0;
    const float cineDensity=cinematicLyrics?lyra_cine_smart::wordPhrase(scene.words,int(position),end).density:0.f;
    const int cineSmooth=cinematicLyrics?lyra_camera::get("cineComposeSmooth"):85;
    const int cineChance=cinematicLyrics?lyra_camera::get("cineWorldChance"):0;
    const float cineSpread=cinematicLyrics?lyra_camera::get("cineSpatialSpread")*.01f:1.f;
    const bool cineAdaptive=cinematicLyrics&&lyra_camera::get("cineLyricAdaptive")!=0;
    const bool cineEnvironmentAware=cinematicLyrics&&lyra_camera::get("cineEnvironmentAware")!=0;
    const auto cineTerrain=cineEnvironmentAware?lm_immersive::snapshot(view.player,view.world,now).terrain:lyra_terrain::Result{};
    std::array<int,3> cineRowOwner{-1,-1,-1};
    auto reservePanel=[&](Panel& panel,bool leaving){
        // Three vertically stacked segments leave room for readable lyric glyphs.
        const bool sungNow=!leaving&&!panel.reading&&panel.sourceWord>=0&&newestWord>=panel.sourceWord&&newestWord<panel.sourceWord+(panel.explicitWordMap?panel.wordCount:1);
        if(cinematicLyrics&&(!leaving&&panel.partIndex<std::max(0,latestPart-2))&&!sungNow)return;
        if(cinematicLyrics&&leaving&&latestPart>=0)return;
        const int rowSlot=lyra_cine_type::rowSlot(panel.partIndex);
        if(cinematicLyrics&&!leaving){
            const int owner=cineRowOwner[size_t(rowSlot)];
            if(panel.reading?owner!=panel.partIndex:owner>=0&&owner!=panel.partIndex)return;
        }
        // Only discard words behind the camera, not words behind the player.
        // No approximate FOV side culling: the game owns the actual projection.
        if(!cinematicLyrics&&panel.playerSpatial&&dot(panel.visualAnchor-cam,rawBasis.forward)<.10f)return;
        // The same reveal data drives reservation, effects and emission.
        // Evaluate once per word/glyph group rather than once per raster pixel.
        panel.frameWordAlpha.fill(1.f);
        if(!(!leaving&&scene.words.empty())&&!(leaving&&panel.transitionWords.empty()))
            for(size_t i=0;i<=panel.maxLocalWord&&i<panel.frameWordAlpha.size();++i)
                panel.frameWordAlpha[i]=leaving?exitAlpha(panel,uint8_t(i)):timedAlpha(panel,uint8_t(i));
        if(cinematicLyrics&&panel.cineGlyphHeight<=0.f&&!panel.pixels.empty()){
            float loX=panel.pixels.front().x,hiX=loX,loY=panel.pixels.front().y,hiY=loY;
            for(const auto& p:panel.pixels){loX=std::min(loX,p.x);hiX=std::max(hiX,p.x);loY=std::min(loY,p.y);hiY=std::max(hiY,p.y);}
            panel.cineGlyphWidth=std::max(1.f,hiX-loX+1.f);
            panel.cineGlyphHeight=std::max(1.f,hiY-loY+1.f);
            panel.cineGlyphCenterX=(loX+hiX+.98f)*.5f;
            panel.cineGlyphCenterY=(loY+hiY-.98f)*.5f;
        }
        const auto style=panelStyle(panel);
        const bool glyphEffect=panel.progressiveScript||(layered?(directPanel(panel)?panelDirection(panel).entrance:lyricV2Entrance.load())==5:
            style==lm_lyrics_animation::Style::Typewriter||style==lm_lyrics_animation::Style::Wave);
        panel.frameGroups.fill(lm_lyrics_animation::GroupMotion{});
        if(glyphEffect)for(size_t i=0;i<=panel.maxGlyphGroup&&i<panel.frameGroups.size();++i)panel.frameGroups[i]=glyphMotion(panel,unsigned(i));
        panel.detailTier=lm_flight::detailTier(panel.detailTier,scene.frameMs,cinematicLyrics?cineControls.depth:std::sqrt(magnitude2(panel.visualAnchor-cam)));
        panel.outlineStride=1U; // Beta13: full contour every tier; stride only as budget fallback below
        auto visiblePixel=[&](const Pixel& pixel){
            return panel.frameWordAlpha[pixel.word]>0.f&&panel.frameGroups[std::min<unsigned>(pixel.group,63)].alpha>0.f;
        };
        // Beta15 fast-path: when every word alpha and glyph-group alpha
        // is >0 (the common steady state), visible counts are exactly
        // the pixel/outline sizes; skip both scans. Identical output.
        panel.frameAllVisible=true;
        for(size_t i=0;i<=panel.maxLocalWord&&i<panel.frameWordAlpha.size();++i)
            if(panel.frameWordAlpha[i]<=0.f){panel.frameAllVisible=false;break;}
        if(panel.frameAllVisible&&glyphEffect)
            for(size_t i=0;i<=panel.maxGlyphGroup&&i<panel.frameGroups.size();++i)
                if(panel.frameGroups[i].alpha<=0.f){panel.frameAllVisible=false;break;}
        size_t visible=0;
        if(panel.frameAllVisible){visible=panel.pixels.size();++lyricFrameScanSkips;}
        else for(const auto& pixel:panel.pixels)if(visiblePixel(pixel))++visible;
        const size_t baseVisible=visible;
        if(!baseVisible||baseVisible>quadBudget-count)return;
        // Beta13: one pass counts visible outline cells for every
        // stride; identical inventory, no repeated outline scans.
        std::array<size_t,9> outlineByStride{};
        // Beta14: contour only Soft Shadow/Neon; Original/Clean skip
        // the outline scan and reserve entirely (quad count normal).
        if(lm_lyrics_sky::contourEnabled(typography,panel.blocky)){
            if(panel.frameAllVisible)outlineByStride[1]=panel.outline.size();
            else for(const auto& px:panel.outline)if(visiblePixel(px))++outlineByStride[1];
        }
        auto countOutline=[&](){return panel.outlineStride?outlineByStride[std::min(8U,panel.outlineStride)]:size_t(0);};
        visible=baseVisible+countOutline();
        if(visible>quadBudget-count){
            // Keep every base glyph cell; use only remaining room for outlines.
            // Lazy fallback strides: only counted on budget overflow.
            for(unsigned stride=2;stride<=8&&visible>quadBudget-count;++stride){
                if(!outlineByStride[stride])for(size_t i=0;i<panel.outline.size();i+=stride)if(visiblePixel(panel.outline[i]))++outlineByStride[stride];
                panel.outlineStride=stride;visible=baseVisible+countOutline();
            }
            if(visible>quadBudget-count){panel.outlineStride=0;visible=baseVisible;}
        }
        if(visible>quadBudget-count)return;
        lyricDiagnosticContourQuads.fetch_add(unsigned(countOutline()));
        panel.drawSelected=true;
        if(cinematicLyrics&&!leaving&&!panel.reading)cineRowOwner[size_t(rowSlot)]=panel.partIndex;
        count+=visible;
        if(!leaving&&!panel.reading)currentPart=std::max(currentPart,panel.partIndex);
    };
    lyricDiagnosticContourQuads.store(0);lyricDiagnosticCacheHits.store(lyricFrameCacheHits);lyricDiagnosticScanSkips.store(lyricFrameScanSkips);lyricFrameScanSkips=0;
    if(activeFade>0.f){
        if((cinematicLyrics||readability>.2f)&&newestWord>=0)for(auto& panel:scene.panels){
            const int last=panel.sourceWord+(panel.explicitWordMap?panel.wordCount:1);
            if(!panel.reading&&panel.appeared&&pageOpacity(panel)>0.f&&panel.sourceWord>=0&&newestWord>=panel.sourceWord&&newestWord<last)
                reservePanel(panel,false);
        }
        for(auto it=scene.panels.rbegin();it!=scene.panels.rend();++it)
            if(!it->drawSelected&&it->appeared&&pageOpacity(*it)>0.f&&(!cinematicLyrics||!it->reading))reservePanel(*it,false);
        if(cinematicLyrics)for(auto& panel:scene.panels)if(panel.reading&&panel.appeared&&pageOpacity(panel)>0.f)reservePanel(panel,false);
    }
    if(fading&&lyricV2PreviousOpacity.load()>0)for(auto& panel:scene.previous)if(panel.appeared&&
        panel.transitionAlpha>0.f&&transitionFade(now,scene.previousFadeStart,
            exitDelay(panel,scene.previousStagger),1)>0.f)
        reservePanel(panel,true);
    if(!count){for(auto& panel:scene.panels)panel.visibleAlpha=0.f;}
    const size_t baseQuads=count;
    if(fxStrength>0.f&&(wantedFx||particles||impactFx)){
        const float frameBudget=scene.flightQuality;
        size_t room=std::min({quadBudget-count,lm_lyrics_fx::optionalRoom(baseQuads,scene.frameMs,frameBudget,fxQuality),size_t(float(lm_lyrics_fx::budget(fxQuality,scene.frameMs))*lm_lyrics_motion::effectFraction(fxAdapt,lyricFlightFxStrength.load())*frameBudget)});
        auto reserveFx=[&](Panel& panel,bool leaving){
            if(!room||!panel.drawSelected||panel.reading||(!cinematicLyrics&&magnitude2(panel.visualAnchor-cam)>(adaptive>.012f?1600.f:100.f)))return;
            panel.fxStride=leaving?panel.exitFxStride:(fxQuality==0?4U:fxQuality>=2?1U:2U);
            if(!leaving&&scene.frameMs>32.f)panel.fxStride*=2;
            if(!leaving&&scene.frameMs>45.f)panel.fxStride*=2;
            if(scene.frameMs>55.f)panel.fxStride=std::max(panel.fxStride,8U);
            if(!leaving)panel.fxStride*=unsigned(1+panel.detailTier);
            if(cinematicFx&&scene.frameMs<32.f&&fxQuality>=1)panel.fxStride=std::max(1U,panel.fxStride/2);
            const auto motion=layered?layeredSample(panel):lm_lyrics_animation::sample(animationStyle,panel.animationAge,panel.partIndex,animationSpeed,motionStrength,idleMotion);
            const Vec3 center=panel.visualAnchor+panel.right*motion.lateral+Vec3{0,panel.visualLift+motion.lift+(classic?.022f*std::sin(float(now-panel.appeared)*.00115f+panel.partIndex*.32f):0.f),0};
            if(!leaving){
            if(!panel.trailStamp){panel.trailAnchor=center;panel.trailPrevious=center;panel.trailStamp=now;}
            if(playing&&now-panel.trailStamp>=100){panel.trailPrevious=panel.trailAnchor;panel.trailAnchor=center;panel.trailStamp=now;panel.trailReady=true;}
            const Vec3 rawTrail=panel.trailPrevious-center;
            const Vec3 trailTarget=panel.trailReady&&magnitude2(rawTrail)>.0004f&&magnitude2(rawTrail)<4.f?normalized(rawTrail)*std::clamp(std::sqrt(magnitude2(rawTrail)),.09f,.42f):panel.right*(-.075f-.055f*fxStrength)+Vec3{0,-.065f,0};
            panel.trailDelta=lm_lyrics_motion::mix(panel.trailDelta,trailTarget,lm_lyrics_motion::response(dt,ultraLyric?230.f:140.f));
            }
            const unsigned allowedFx=wantedFx|((fxQuality==3||(cinematicFx&&fxQuality>=2))&&lyricFxGlow.load()?unsigned(lm_lyrics_fx::Halo):0U);
            unsigned mask=leaving?(panel.exitFxMask&allowedFx):allowedFx;
            if(ultraLyric&&leaving)mask|=unsigned(lm_lyrics_fx::Trail)|unsigned(lm_lyrics_fx::TrailEcho); // directional-blur approx
            // Guard order: blur/companion layers first, lyric quality last.
            if(ultraLyric&&ultraFxGuard.blurLayers<3)mask&=~unsigned(lm_lyrics_fx::UltraGlow);
            if(ultraLyric&&ultraFxGuard.blurLayers<2)mask&=~unsigned(lm_lyrics_fx::Halo);
            if(ultraLyric&&!ultraFxGuard.companion)mask&=~unsigned(lm_lyrics_fx::TrailEcho);
            if(!leaving&&(panel.animationAge<380.f||impactBeat>.15f)){if(lyricV2Echo.load())mask|=lm_lyrics_fx::Echo;if(lyricV2Glitch.load())mask|=lm_lyrics_fx::Split;if(lyricV2Glow.load())mask|=lm_lyrics_fx::Glow;}
            if(scene.frameMs>32.f&&!ultraLyric)mask&=~unsigned(lm_lyrics_fx::Halo);
            if(scene.frameMs>55.f)mask&=~unsigned(lm_lyrics_fx::Trail);
            if(scene.frameMs>45.f&&scene.flightQuality<.60f)mask&=~unsigned(lm_lyrics_fx::Echo|lm_lyrics_fx::Split);
            auto sampleCount=[&](){
                // Beta15: stride 1 + all-visible = cached counts exactly.
                if(panel.fxStride<=1&&panel.frameAllVisible)
                    return std::pair<size_t,size_t>{panel.pixels.size(),
                        panel.blocky?panel.edgePixels:panel.pixels.size()};
                std::pair<size_t,size_t> samples{};
                for(size_t i=0;i<panel.pixels.size();i+=std::max(1U,panel.fxStride)){const auto& p=panel.pixels[i];
                    if(panel.frameWordAlpha[p.word]>0.f&&panel.frameGroups[std::min<unsigned>(p.group,63)].alpha>0.f){
                        ++samples.first;
                        if(!panel.blocky||p.edge)++samples.second;
                    }
                }
                return samples;
            };
            // Particle-only plans do not need to scan every glyph pixel.
            auto samples=mask?sampleCount():std::pair<size_t,size_t>{};
            if(cinematicFx&&mask){
                const auto stride=lm_lyrics_fx::cinematicStride(panel.fxStride,samples.first,mask,room>32?room-32:room);
                if(stride>panel.fxStride){panel.fxStride=stride;samples=sampleCount();}
            }
            const size_t desiredParticles=particles?(leaving?panel.exitFxParticles:size_t((fxQuality==0?3:fxQuality==1?7:fxQuality==2?12:18)*(ultraLyric?ultraFxGuard.particleScale:1.f)*fxStrength*particleGain*lm_lyrics_motion::effectFraction(fxAdapt,lyricFlightFxStrength.load())*(1.f+.5f*vocalBurst(panel))*(cinematicFx?1.65f:1.f)+.5f)):0;
            const auto plan=lm_lyrics_fx::plan(mask,samples.first,samples.second,desiredParticles,room);
            panel.fxMask=plan.mask;panel.fxParticles=plan.particles;count+=plan.quads;room-=plan.quads;
        };
        for(auto it=scene.panels.rbegin();it!=scene.panels.rend()&&room>0;++it)reserveFx(*it,false);
        if(fading)for(auto& panel:scene.previous)reserveFx(panel,true);
    }
    // Real measured spectrum / PCM trace. Retain the last signal during outgoing fade.
    auto reserveVisual=[&](Panel& panel,bool leaving){
        if(!panel.drawSelected||panel.reading||panel.partIndex!=0||panel.experienceStage!=2||(cinematicLyrics&&lyra_camera::get("cineInstrumentIntensity")==0))return;
        size_t n=cinematicFx?lm_lyrics_visualizer::cinematicSegments(panel.experienceStyle,fxQuality):lm_lyrics_visualizer::segments(panel.experienceStyle);
        if(n>quadBudget-count&&cinematicFx)n=lm_lyrics_visualizer::cinematicSegments(panel.experienceStyle,0);
        if(!n||n>quadBudget-count)return;
        if(!leaving){panel.visualSignal=liveSignal;}
        if(!panel.visualSignal.valid)return;
        // visualLayers = quads emitted per segment, reserved up front so
        // the tessellator count matches emission exactly: core only (1),
        // or core + two thin gradient halo strips (3). The halo is wanted
        // for cinematic glow or a shown special scene, but only when it
        // would be visible (fxStrength>0) and the whole halo fits;
        // otherwise fall back to the core alone. (Beta2 emitted the
        // special halo without reserving it, undercounting the batch.)
        const bool wantHalo=fxStrength>0.f&&(specialShown||
            (cinematicFx&&lyricFxGlow.load()&&scene.frameMs<40.f&&fxQuality>=1));
        panel.visualLayers=wantHalo&&n*3<=quadBudget-count?3U:1U;
        panel.visualSegments=n;count+=n*panel.visualLayers;
    };
    if(fading)for(auto& panel:scene.previous)reserveVisual(panel,true);
    for(auto& panel:scene.panels)reserveVisual(panel,false);
    // Preview is a separate low-priority glyph batch; it never participates
    // in current-word timing, motion, FX, or previous-cue history.
    const bool previewEligible=!cinematicLyrics&&lyricV2Next.load()&&nextMeshes&&experienceStage==0&&nextStart>position&&nextStart-position<=2400.f;
    size_t previewPixels=0;
    if(previewEligible){
        for(const auto& mesh:*nextMeshes)previewPixels+=mesh.pixels.size();
        if(previewPixels>std::min<size_t>(4000,quadBudget-count)||previewPixels>lm_lyrics_fx::optionalRoom(count,scene.frameMs,scene.flightQuality))previewPixels=0;
        count+=previewPixels;
    }
    if(lyricV5Debug.load()&&now-scene.flightLogAt>=1000){
        scene.flightLogAt=now;
        __android_log_print(ANDROID_LOG_INFO,"LeviMusicFlight","nativeFlight=%d gliding=%d ground=%d cameraBasis=%d",int(nativeFlightKnown),int(nativeGliding),int(view.onGround),int(nativeBasisUsed));
        __android_log_print(ANDROID_LOG_INFO,"LeviMusicFlight","h=%.2f vy=%.2f view=%d posture=%.2f span=%.2f blend=%.2f vertical=%d guardian=%d quads=%zu frameMs=%.2f stage=%d centerX=%.3f centerY=%.3f centerDepth=%.2f align=%.2f baseQuads=%zu extraQuads=%zu cpuMs=%.2f gazeError=%.2f quality=%.2f stabilizer=%.2f centerSpeed=%.4f tracking=%d shift=%.3f transition=%.3f",lm_flight::horizontal(velocity),velocity.y,viewSide,scene.lowPosture,scene.forwardSpan,adaptive,int(scene.verticalFlight),scene.guardianCorrections,count,scene.frameMs,experienceStage,flightCenter.x,flightCenter.y,flightCenter.z,alignment,baseQuads,count-baseQuads,scene.rendererCpuMs,scene.cameraTurnRate,scene.flightQuality,stabilizerStrength,scene.centerJitter,selectedTracking,lm_lyrics_motion::length(worldShift),scene.transitionEnvelope);
    }
    // Beta12/Beta13 Sky extras reserved exactly: darkness gradient
    // strips, single-owner hopping note, instrumental floating note.
    // Base 32000 unchanged; romanization panels never own the hop.
    bool darknessReserved=false,hopReserved=false,instrumentalReserved=false;
    int activePart=currentPart;
    for(const auto& panel:scene.panels)if(panel.drawSelected&&!panel.reading&&panel.sourceWord>=0&&newestWord>=panel.sourceWord&&newestWord<panel.sourceWord+(panel.explicitWordMap?panel.wordCount:1))activePart=panel.partIndex;
    const auto skyIntensity=lm_lyrics_sky::intensity(lyricIntensityPreset.load());
    const float skyMotionGate=lm_lyrics_sky::motionGate(motionStrength,lyricIntensityPreset.load(),classic);
    const Panel* hopOwner=nullptr;
    {
        int darknessPanels=0,instrumentalPanels=0;
        if(lyricSkyDarkness.load()>0)for(auto* group:{&scene.panels,&scene.previous})for(auto& panel:*group)if(panel.drawSelected)++darknessPanels;
        if(newestWord>=0&&experienceStage==0)for(auto& panel:scene.panels)
            if(lm_lyrics_sky::hopEligible(panel.reading,panel.drawSelected,panel.partIndex,activePart,panel.experienceStage,lyricHoppingNote.load(),skyIntensity.hop*skyMotionGate)){hopOwner=&panel;break;}
        for(auto* group:{&scene.panels,&scene.previous})for(auto& panel:*group)if(panel.drawSelected&&panel.experienceStage==2&&panel.partIndex==0&&!panel.reading)++instrumentalPanels;
        // Priority: hop + instrumental first, darkness droppable whole.
        const size_t coreExtra=size_t(lm_lyrics_sky::skyExtraQuads(0,hopOwner!=nullptr,instrumentalPanels));
        const size_t darkExtra=size_t(darknessPanels*12);
        if(coreExtra<=quadBudget-count){
            count+=coreExtra;hopReserved=hopOwner!=nullptr;instrumentalReserved=instrumentalPanels>0;
            if(darkExtra<=quadBudget-count){count+=darkExtra;darknessReserved=darknessPanels>0;}
        }else hopOwner=nullptr;
    }
    lyricDiagnosticQuads.store(unsigned(std::min<size_t>(count,quadBudget)));lyricFrameCacheHits=0;
    if(!count)return;
    nativeTrace26703(48,"tessellator begin");tessBegin(tess,nullptr,1,int(count*4),0);nativeTrace26703(49,"tessellator returned");
    // Use stable page centers (including unrevealed words) to expand following
    // compositions without moving stored anchors or changing cue timing.
    struct ScalePage {
        Vec3 sum{};unsigned count=0;
        // Line expansion state, computed once per page per frame and
        // reused by every panel draw (no per-panel layout search).
        bool bounds=false;unsigned angularCount=0;
        float sumAx=0.f,sumAy=0.f,minX=1e6f,maxX=-1e6f,minY=1e6f,maxY=-1e6f,k=1.f;
    };
    std::array<ScalePage,64> scalePages[2]{};
    for(auto& lanePages:scalePages)for(auto& page:lanePages)page.k=ordinaryFactor;
    {
        // Beta20: every placement shares the Line expansion contract.
        // Glyphs grow by the per-camera factor in every mode, so anchors
        // must spread by the same size-capped factor in every mode;
        // the old ordinary path spread anchors by sqrt(factor) capped
        // at 1.8 while glyphs grew by the full factor (up to 4x, now
        // 6x), so large sizes overlapped in every non-Line placement.
        auto collect=[&](const auto& panels,int lane){for(const auto& p:panels){
            // Beta21: player-spatial ring panels join the bounds cap
            // (glyphs previously grew by the full factor, up to 6x,
            // uncapped and overlapping). The spread centre sum/count
            // stays non-spatial only; ring anchors are not spread.
            if(!ordinaryScaling||p.layoutPage<0||size_t(p.layoutPage)>=scalePages[lane].size())continue;
            auto& page=scalePages[lane][size_t(p.layoutPage)];
            if(!p.reading&&!p.playerSpatial){page.sum=page.sum+p.visualAnchor;++page.count;}
            const Vec3 local=cameraLocal(rawBasis,p.visualAnchor-cam);
            if(local.z<=.35f)continue;
            float eff=p.motionScale*p.motionFit*p.continuityScale*p.screenFit;
            if(!cinematicLyrics&&p.motionSlotValid&&p.flightWeight>.012f&&lyricV5Scale.load()){
                const float factor=lm_flight::scaleAtDepth(std::max(.8f,local.z),p.motionReferenceDepth);
                eff=(1.f+(p.apparentScale*factor-1.f)*p.flightWeight)*
                    p.motionFit*p.continuityScale*p.screenFit;
            }
            const float headroom=p.layoutMode==10?lm_lyrics_layout::lineDrawHeadroom:lm_lyrics_layout::motionHeadroom;
            const float hw=.5f*p.width*eff*headroom/local.z;
            const float hh=.5f*std::max(p.motionHeight,18.f*p.pixelScale)*eff*headroom/local.z;
            const float ax=local.x/local.z,ay=local.y/local.z;
            page.minX=std::min(page.minX,ax-hw);page.maxX=std::max(page.maxX,ax+hw);
            page.minY=std::min(page.minY,ay-hh);page.maxY=std::max(page.maxY,ay+hh);
            page.bounds=true;
            if(!p.reading){page.sumAx+=ax;page.sumAy+=ay;++page.angularCount;}
        }};
        collect(scene.panels,0);collect(scene.previous,1);
        for(auto& lanePages:scalePages)for(auto& page:lanePages)
            if(page.bounds&&page.angularCount)
                page.k=lm_lyrics_layout::compositionExpansion(
                    page.minX,page.maxX,page.minY,page.maxY,ordinaryFactor);
    }
    // Native tessellator color remains active across vertices: avoid redundant
    // calls for consecutive cells with identical color and coverage.
    std::array<float,4> lastColor{};bool colorKnown=false;
    auto setLyricColor=[&](float r,float g,float b,float a){
        const std::array<float,4> next{r,g,b,a};
        if(!colorKnown||next!=lastColor){tessColor(tess,r,g,b,a);lastColor=next;colorKnown=true;}
    };
    auto draw=[&](Panel& panel,float alpha,float lift,bool leaving=false){
        alpha*=playbackOpacity;
        if(alpha<=0.f)return;
        // Glyphs grow by the same capped factor their anchors spread
        // by (see collect above), in every placement.
        const float drawFactor=ordinaryScaling&&panel.layoutPage>=0&& // Beta21: spatial glyphs capped too
            size_t(panel.layoutPage)<scalePages[0].size()&&
            scalePages[leaving?1:0][size_t(panel.layoutPage)].bounds
            ?scalePages[leaving?1:0][size_t(panel.layoutPage)].k:ordinaryFactor;
        float baseScale=panel.pixelScale*float(panel.fontPercent)*.01f*panel.motionScale*panel.motionFit;
        const float panelFlight=!cinematicLyrics&&panel.motionSlotValid?panel.flightWeight:0.f;
        if(panelFlight>.012f&&lyricV5Scale.load()){
            const float depth=std::max(.8f,dot(panel.visualAnchor-cam,rawBasis.forward));
            const float factor=lm_flight::scaleAtDepth(depth,panel.motionReferenceDepth);
            // Smooth the apparent scale independently, then apply depth once.
            const float target=panel.pixelScale*float(panel.fontPercent)*.01f*panel.apparentScale*factor;
            baseScale=(panel.pixelScale*float(panel.fontPercent)*.01f+(target-panel.pixelScale*float(panel.fontPercent)*.01f)*panelFlight)*panel.motionFit;
        }
        baseScale*=panel.continuityScale*panel.screenFit*drawFactor;
        const float entryAge=leaving?panel.exitEntryAge:panel.animationAge;
        const float pulseFade=1.f-smoothstep(entryAge/340.f);
        const float enter=smoothstep(entryAge/270.f);
        const float settle=smoothstep((entryAge-250.f)/180.f);
        float scale=baseScale*std::clamp(1.06f-float(panel.letters)*.006f,.94f,1.04f)
            *(.78f+.28f*enter-.06f*settle+panel.entryStrength*.13f*pulseFade);
        // One slow, tiny floating motion for the entire lyric segment.
        // Beats never change its tilt or animate individual glyph geometry.
        const float t=entryAge*.001f;
        float tilt=.005f*std::sin(t*.95f+panel.partIndex*.27f);
        const auto motion=layered?layeredSample(panel):lm_lyrics_animation::sample(animationStyle,
            panel.animationAge,panel.partIndex,
            animationSpeed,motionStrength,idleMotion);
        if(layered||animationStyle!=lm_lyrics_animation::Style::Classic){
            scale=baseScale*motion.scale;tilt=motion.tilt;
        }
        float beatLift=0.f;
        if(beats&&playing&&!leaving){const float pulseAge=float(now-beatPulseTime.load());
            const float strength=float(audioBeatStrength.load())*.01f*reactProfile;
            const float pulse=lm_lyrics_fx::reactivePulse(pulseAge,spectrum?rb:beat,spectrum?ro:beat);
            if(audioPulse.load())scale*=1.f+std::min(.22f,strength*(.14f*(spectrum?rb:beat)+.20f*pulse));
            if(audioBounce.load())beatLift=std::min(.16f,.18f*strength*pulse*(spectrum?ro:beat));
        }
        const float impact=std::max(1.f-smoothstep(panel.animationAge/300.f),impactBeat)*(directPanel(panel)?panelDirection(panel).impact:1.f);
        if(!leaving&&!panel.reading){
            const float energy=std::max(impact*.65f,beats?std::clamp(ro,0.f,1.f):0.f);
            scale*=1.f+.14f*float(lyricV2Pulse.load())*.01f*energy;
            tilt+=.085f*float(lyricV2Rotation.load())*.01f*std::sin(float(panel.partIndex)*2.39996f);
            tilt+=.035f*float(lyricV2Shake.load())*.01f*energy*std::sin(panel.animationAge*.064f);
        }
        const float exitProgress=leaving?1.f-transitionFade(now,scene.previousFadeStart,exitDelay(panel,scene.previousStagger),1):0.f;
        const int exitStyle=directPanel(panel)?panelDirection(panel).exit:lyricV2Exit.load();
        const auto exitMotion=lm_lyrics_animation::layeredExit(exitStyle,exitProgress,lyricV2ExitStrength.load(),panel.partIndex);
        if(layered&&leaving){tilt+=exitMotion.tilt;scale*=exitMotion.scale;}
        const float motionDamping=panel.motionSlotValid?lm_flight::animationGain(lyricV3Readability.load()?panelFlight:0.f,scene.frameMs,lyricFlightAnimStrength.load()):1.f;
        tilt*=motionDamping;scale=baseScale+(scale-baseScale)*motionDamping;
        const auto expressiveTarget=lyra_expressive::sample(!leaving&&!panel.reading&&panel.experienceStage==0?expressiveStyle:0,entryAge,panel.partIndex,
            scene.expressiveBass,scene.expressiveMid,
            scene.expressiveTreble,scene.expressiveOnset,
            expressiveStrength,motionDamping*(cinematicLyrics?lyra_cine_v2::lyricMotionGain(cinematicView.shot,cinematicView.cue,pressure):(pressure==2?.55f:1.f)));
        panel.expressivePose=lyra_expressive::approach(panel.expressivePose,expressiveTarget,dt,leaving?220.f:95.f);
        const auto expressiveMotion=panel.expressivePose;
        scale*=expressiveMotion.scale;tilt+=expressiveMotion.tilt;
        if(ultraLyric&&!panel.reading&&panel.experienceStage==0){
            // Line-transition morph + enveloped bass breathing.
            scale*=lyra_ultra::morphScale(leaving,leaving?exitProgress:panel.animationAge/420.f);
            if(!leaving)scale*=lyra_ultra::bassBreath(scene.ultraBass.value,position*.001f);
        }
        if((panel.layoutMode==1||panel.layoutMode==6||panel.layoutMode==8)&&!panel.reading&&panel.experienceStage==0&&!leaving)
            tilt+=lm_flight::spatialTilt(panel.partIndex,viewSide,lyricSpatialRotation.load()*.01f)*(.35f+.65f*panelFlight*lyricV5Cinematic.load()*.01f);
        const int typeFamily=cinematicView.shot<24?cinematicView.shot/6:(cinematicView.shot-24)%4;
        const int panelTypeStrength=smartType?lyra_cine_adaptive::scaleStrength(typeStrength,lyra_cine_adaptive::lyricMotion(typeDirection.density,panel.reading,panelFlight)):typeStrength;
        const auto phrasePose=typeEnabled&&!panel.reading&&panel.experienceStage==0?lyra_cine_type::phraseMotion(typeDirection,typeFamily,panel.partIndex,panel.animationAge,exitProgress,panelTypeStrength,pressure):lyra_cine_type::PhraseMotion{};
        if(cinematicLyrics){tilt=std::clamp(tilt+phrasePose.tilt,-.045f,.045f);scale*=phrasePose.scale;}
        const Vec3 basisUp=cinematicLyrics?cineUp:(panelFlight>.012f?rawBasis.up:tracking==lm_lyrics_placement::Tracking::Camera&&!leaving?liveBasis.up:panel.spawnUp);
        const Vec3 panelRight=cinematicLyrics?cineRight:panel.right;
        const Vec3 drawFacing=cinematicLyrics?cineForward*(-1.f):panel.facing;
        Vec3 right=panelRight*std::cos(tilt)+basisUp*std::sin(tilt);
        Vec3 up=basisUp*std::cos(tilt)-panelRight*std::sin(tilt);
        if(panel.layoutMode==9||panel.layoutMode==10){ // Sky/Line yaw-only billboard
            Vec3 flat{right.x,0.f,right.z};const float n=std::sqrt(magnitude2(flat));
            if(n>.001f){right=flat*(1.f/n);up=Vec3{0,1,0};}
        }
        { // Beta13 staggered spring + speed fade, motion-gated
            if(!leaving&&panel.experienceStage==0&&skyMotionGate>0.f){
                const float lineMs=float(std::max(600,panel.cueEnd-panel.cueStart));
                scale*=lm_lyrics_sky::gatedSpringScale(entryAge,panel.partIndex,lineMs,skyMotionGate);
                alpha*=lm_lyrics_sky::gatedSpringAlpha(entryAge,panel.partIndex,lineMs,skyMotionGate);
                alpha*=lm_lyrics_sky::gatedSpeedFade(speed,panel.partIndex==activePart,skyMotionGate);
                const auto breath=lm_lyrics_sky::idleBreath(entryAge*.001f,panel.partIndex,skyMotionGate,beats?std::clamp(ro,0.f,1.f):0.f);
                scale*=breath.scale;lift+=breath.lift;
            }
            if(leaving&&skyMotionGate>0.f)alpha*=1.f-lm_lyrics_sky::exitDip(exitProgress,skyMotionGate);
        }
        const float layoutMotion=(panel.layoutMode?.72f:1.f)*motionDamping;
        Vec3 anchor=panel.visualAnchor+panel.right*(motion.lateral*layoutMotion);
        if(ordinaryScaling&&!panel.playerSpatial&&panel.layoutPage>=0&&size_t(panel.layoutPage)<scalePages[0].size()){
            // Spread around the primary composition centre in the camera
            // plane by exactly the glyph factor: separation and glyph
            // size scale together, so gaps stay consistent at any
            // per-camera/global scale, in flight and at rest, in every
            // placement (Beta20; previously Line only).
            const auto& page=scalePages[leaving?1:0][size_t(panel.layoutPage)];
            if(page.bounds&&page.count>0&&std::abs(drawFactor-1.f)>.0001f){
                const Vec3 relative=panel.visualAnchor-page.sum*(1.f/float(page.count));
                const Vec3 lateral=rawBasis.right*dot(relative,rawBasis.right)+rawBasis.up*dot(relative,rawBasis.up);
                anchor=anchor+lateral*(drawFactor-1.f);
            }
        }
        if(cinematicLyrics){
            panel.cineDrawWeight=0.f;
            const float depth=cineControls.depth;
            const int family=cinematicView.shot<24?cinematicView.shot/6:(cinematicView.shot-24)%4;
            const bool adaptiveComposition=lyra_camera::get("cineAdaptiveComposition")!=0;
            const float lane=cineLane;
            const float row=float(lyra_cine_type::rowSlot(panel.partIndex));
            // Side is already smoothed and chosen opposite the subject in cineControls.
            anchor=cineCam+cineForward*depth+cineRight*(cineControls.side*depth*lane*cineControls.lens)+cineUp*(depth*(.24f+cineSkyRow-row*lyra_cine_type::rowSpacing(typeDirection,typeStrength,pressure)-(panel.reading?.105f:0.f))*cineControls.lens);
            // The original 0.112-depth width cap canceled almost every slider
            // increase. Derive size from a reference angular glyph height,
            // independent of normal motion/screen fit. Width remains bounded.
            const float nominal=std::max(.0001f,panel.pixelScale*float(panel.fontPercent)*.01f);
            const float glyphWidth=panel.cineGlyphWidth>0.f?panel.cineGlyphWidth:std::max(1.f,panel.width/nominal);
            const float glyphHeight=panel.cineGlyphHeight>0.f?panel.cineGlyphHeight:std::max(4.f,glyphWidth/float(std::max<size_t>(1,panel.letters))*1.55f);
            const float animation=std::clamp(scale/std::max(.0001f,baseScale),.50f,1.30f);
            scale=lyra_cine_lyrics::glyphScale(cineControls,glyphWidth,glyphHeight,panel.reading,cineAdaptive,animation);
            if(adaptiveComposition){
                const float fittedLane=lyra_cine_lyrics::compositionLane(lane,glyphWidth*scale,depth,cineControls.lens);
                anchor=anchor+cineRight*(cineControls.side*depth*(fittedLane-lane)*cineControls.lens);
            }
            // Reserve horizontal clearance for motion as well as the final glyph footprint.
            const float motionLane=lyra_cine_lyrics::compositionLane(.45f,glyphWidth*scale*1.16f,depth,cineControls.lens);
            const float finalLane=std::clamp(dot(anchor-cineCam,cineRight)/std::max(.01f,depth*cineControls.lens)+phrasePose.offset,-motionLane,motionLane);
            anchor=anchor+cineRight*(finalLane*depth*cineControls.lens-dot(anchor-cineCam,cineRight));
            if(panel.cinePlacement<0||(!leaving&&panel.cineRequestedMode!=cineMode)){
                panel.cineRequestedMode=cineMode;
                panel.cinePlacement=lyra_cine_smart::placement(cineMode,family,cineChance,panel.partIndex,std::max(0.f,cineDensity),panel.experienceStage!=0,uint32_t(panel.cueStart));
            }
            const bool worldWanted=panel.cinePlacement==2||panel.cinePlacement==3||(panel.cinePlacement==4&&(leaving||panel.partIndex<latestPart));
            if(worldWanted&&!panel.cineWorldReady){
                const float spread=cineSpread;
                const float side=(panel.partIndex%2?1.f:-1.f)*cineControls.side;
                panel.cineWorldAnchor=panel.cinePlacement==3?anchor+cineRight*(side*.36f*spread)+cineForward*(float(panel.partIndex%3)*.26f*spread):anchor;
                panel.cineWorldScale=scale/std::max(.5f,animation);panel.cineWorldDepth=depth;
                panel.cineWorldReady=true;panel.cineAnchorGate={};
                // First world frame starts exactly at screen position; only spatial offset eases in.
                panel.cineWorldBlend=0.f;
            }
            if(panel.cineWorldReady){
                const Vec3 rel=panel.cineWorldAnchor-cineCam;
                auto fixed=cineControls;fixed.depth=panel.cineWorldDepth;
                const float worldScale=lyra_cine_lyrics::glyphScale(fixed,glyphWidth,glyphHeight,panel.reading,cineAdaptive,1.f);
                panel.cineWorldScale=lyra_cine_smart::smooth(panel.cineWorldScale,worldScale,scene.frameMs,cineSmooth);
                const float visibility=lyra_cine_smart::visibleWeight(dot(rel,cineForward),dot(rel,cineRight),dot(rel,cineUp),cineControls.lens,glyphWidth*panel.cineWorldScale*(typeProtect?.60f:.5f),glyphHeight*panel.cineWorldScale*(typeProtect?.64f:.5f));
                const bool blocked=cineEnvironmentAware&&lyra_terrain::cameraObstructed(cineTerrain,cineCam.x,cineCam.y,cineCam.z,panel.cineWorldAnchor.x,panel.cineWorldAnchor.y,panel.cineWorldAnchor.z);
                const float gated=typeProtect?panel.cineAnchorGate.update(visibility,dot(rel,cineForward),blocked,worldWanted,scene.frameMs):(worldWanted&&!blocked?visibility:0.f);
                if(!typeProtect)panel.cineAnchorGate={};
                const float wanted=gated;
                panel.cineWorldBlend=lyra_cine_smart::smooth(panel.cineWorldBlend,wanted,scene.frameMs,cineSmooth);
                const float weight=blocked?0.f:lyra_cine_type::anchorWeight(panel.cineWorldBlend,visibility,dot(rel,cineForward),typeProtect);
                if(blocked)panel.cineWorldBlend=0.f;
                panel.cineDrawWeight=weight;
                // Re-home a completely hidden automatic anchor once per shot.
                // The existing visibility and terrain gates still validate its
                // new location before allowing any world attachment.
                const bool recover=smartType&&cineMode==0&&!leaving&&!panel.reading&&panel.experienceStage==0&&pressure<2;
                if(panel.cineAnchorRecovery.update(cinematicView.shot,recover&&worldWanted,blocked?0.f:visibility,weight,scene.frameMs)){
                    panel.cineWorldAnchor=anchor;panel.cineWorldScale=scale/std::max(.5f,animation);
                    panel.cineWorldDepth=depth;panel.cineWorldBlend=0.f;panel.cineAnchorGate={};panel.cineDrawWeight=0.f;
                }else{
                    anchor=anchor+(panel.cineWorldAnchor-anchor)*weight;
                    scale=scale+(panel.cineWorldScale*animation-scale)*weight;
                }
            }
        }
        if(classic)
            lift+=.022f*std::sin(t*1.15f+panel.partIndex*.32f)
                  +panel.entryStrength*.055f*pulseFade;
        else lift=motion.lift;
        lift=(lift+beatLift)*layoutMotion+expressiveMotion.lift;
        anchor=anchor+right*expressiveMotion.lateral*(cinematicLyrics?.35f:1.f);
        if(!leaving&&playing)lift+=scene.waterVisual*.035f*std::sin(t*1.3f+panel.partIndex*.62f);
        const int focusMode=lyricFocusMode.load();
        const float emphasis=float(lyricFocusStrength.load())*.01f;
        const bool activePanel=scene.words.empty()?panel.partIndex==currentPart:(panel.sourceWord>=0&&newestWord>=panel.sourceWord&&newestWord<panel.sourceWord+(panel.explicitWordMap?panel.wordCount:1));
        if(!leaving&&(panel.experienceStage==0||panel.experienceStage==4)&&focusMode==2)scale*=1.f+.045f*emphasis*(adaptive>.012f?panel.wordEmphasis:float(activePanel));
        if(!leaving&&!panel.reading&&panel.experienceStage==0&&(!panel.explicitWordMap||panel.wordCount==1)){
            float emphasisDuration=.5f;if(panel.sourceWord>=0&&size_t(panel.sourceWord)<scene.words.size()){const auto& cue=scene.words[size_t(panel.sourceWord)];emphasisDuration=std::clamp(float(cue.endMs-cue.startMs)/1200.f,.15f,1.f);}
            scale*=1.f+(.12f*float(lyricV2WordSize.load())*.01f+.20f*lyricSpatialWordScale.load()*.01f*emphasisDuration)*panel.wordEmphasis;
        }
        lm_lyrics_animation::VocalExpression expression{};
        if(lyricVocalExpression.load()&&!leaving&&!panel.reading&&panel.experienceStage==0&&activePanel&&newestWord>=0&&size_t(newestWord)<scene.words.size()){
            const auto& cue=scene.words[size_t(newestWord)];expression=lm_lyrics_animation::expression(position,cue.startMs,cue.endMs,lyricExpressionStrength.load()*.01f,spectrum?rm:0.f);
            scale*=expression.scale;lift+=expression.lift;
        }
        if(panel.instrumentHandoff&&!leaving){const auto h=lm_lyrics_experience::handoff(panel.animationAge/320.f,true);scale*=h.scale;lift+=h.lift;}
        if(panel.experienceStage==2){
            const auto m=lm_lyrics_experience::instrumental(panel.experienceStyle,panel.animationAge*.001f,panel.partIndex,.8f);
            if(spectrum&&!leaving&&audioWave.load()){
                const float band=panel.partIndex%3==0?rb:panel.partIndex%3==1?rm:rt;
                scale*=1.f+.30f*band;lift+=.12f*band;
            }
            anchor=anchor+right*(m.side*motionDamping);lift+=m.lift*motionDamping;scale*=1.f+(m.scale-1.f)*motionDamping;
            if(leaving&&experienceStage==0){const auto h=lm_lyrics_experience::handoff(exitProgress,false);scale*=h.scale;lift+=h.lift;}
        }else if(panel.experienceStage==1){
            const float entry=smoothstep(panel.animationAge/900.f);
            if(panel.experienceStyle==0){lift-=.25f*(1.f-entry);scale*=.8f+.2f*entry;}
        }else if(panel.experienceStage==3){
            const float endProgress=smoothstep(panel.animationAge/1500.f);
            if(panel.experienceStyle==1)lift+=.35f*endProgress;
            if(panel.experienceStyle==2)scale*=1.f-.55f*endProgress;
            if(panel.experienceStyle==3){lift+=.20f*endProgress;scale*=1.f-.30f*endProgress;}
        }
        if(leaving){
            const float exit=1.f-transitionFade(now,scene.previousFadeStart,exitDelay(panel,scene.previousStagger),1);
            if(layered){lift+=exitMotion.lift*motionDamping;anchor=anchor+right*(exitMotion.lateral*motionDamping);}
            else {lift+=panel.lastEntryLift+.18f*exit;
                if(panel.layoutMode)anchor=anchor+right*((panel.partIndex%2?1.f:-1.f)*.075f*exit);
                if(animationStyle==lm_lyrics_animation::Style::Edit)scale*=1.f-.18f*exit;
                else if(animationStyle==lm_lyrics_animation::Style::Cinematic)lift+=.12f*exit;}
        }
        if(lyricTrailFollow.load()||tracking!=lm_lyrics_placement::Tracking::Legacy){
            lift+=panel.visualLift;
        }
        if(cinematicLyrics){
            if(typeProtect&&panel.experienceStage==0)scale=lyra_cine_type::fitScale(scale,panel.cineGlyphWidth,panel.cineGlyphHeight,dot(anchor-cineCam,cineForward),cineControls.lens);
            const auto envelope=lyra_cine_lyrics::fxEnvelope(scale,panel.cineGlyphWidth,panel.cineGlyphHeight);
            lift=std::clamp(lift,-envelope.lift,envelope.lift);
        }
        if(panelFlight>.012f){
            // Keep expressive entry and exit, while bounding translation and
            // tilt relative to actual depth, independent from the solver.
            const float depth=std::max(.8f,dot(panel.visualAnchor-cam,rawBasis.forward));
            anchor=panel.visualAnchor+lm_lyrics_motion::limit(anchor-panel.visualAnchor,depth*.045f);
            lift=std::clamp(lift,-depth*.045f,depth*.045f);
            scale=std::clamp(scale,baseScale*.35f,baseScale*1.32f);
        }
        if(cinematicLyrics&&!leaving){panel.cineDrawAnchor=anchor+up*lift;panel.cineDrawWidth=panel.cineGlyphWidth*scale;panel.cineDrawStamp=now;panel.cineDrawShot=cinematicView.shot;}
        const auto cineFx=cinematicLyrics?lyra_cine_lyrics::fxEnvelope(scale,panel.cineGlyphWidth,panel.cineGlyphHeight):lyra_cine_lyrics::FxEnvelope{};
        const float effectGain=cinematicFx?lyra_cine_lyrics::fxGain(baseFxStrength,cineFxIntensity,spectrum?rm:0.f,vocalBurst(panel)):fxStrength;
        auto quad=[&](Vec3 tl,float size=1.f){
            auto tr=tl+right*(scale*.98f*size),bl=tl-up*(scale*.98f*size),br=tr-up*(scale*.98f*size);
            for(auto p:{bl,br,tr,tl})tessVertex(tess,p.x,p.y,p.z);
        };
        { // Beta13 darkness gradient (not a flat box) + note glyphs
            const auto& skyI=skyIntensity;
            auto skyQuad=[&](Vec3 c,float w,float h,float a,lm_lyrics_fx::Color col){
                setLyricColor(col[0],col[1],col[2],std::clamp(a,0.f,1.f));
                const Vec3 tl=c-right*w+up*h,tr=c+right*w+up*h,br=c+right*w-up*h,bl=c-right*w-up*h;
                for(auto v:{bl,br,tr,tl})tessVertex(tess,v.x-cam.x,v.y-cam.y,v.z-cam.z);
            };
            if(darknessReserved&&lyricSkyDarkness.load()>0&&panel.drawSelected){
                const float peak=lm_lyrics_sky::darknessAlpha(lyricSkyDarkness.load())*alpha;
                const Vec3 c=anchor+up*lift-drawFacing*.01f;
                for(int i=0;i<12;++i){const float f=float(i)/11.f;
                    skyQuad(c+right*((f-.5f)*panel.width*1.15f),panel.width*.07f,panel.width*.16f,peak*std::sin(f*3.14159265f),{0.f,0.f,0.f});}
            }
            if(hopReserved&&!leaving&&hopOwner==&panel){
                float prog=.5f;if(size_t(newestWord)<scene.words.size()){const auto& w=scene.words[size_t(newestWord)];prog=lm_lyrics_sky::wordProgress(position,w.startMs,w.endMs);}
                const auto hop=lm_lyrics_sky::hop(-panel.width*.4f,panel.width*.4f,prog);
                const Vec3 c=anchor+right*hop.x+up*(lift+panel.width*.22f+hop.lift*panel.width*.18f*skyI.hop*skyMotionGate)+drawFacing*.01f;
                for(const auto& q:lm_lyrics_sky::hopNoteShape())
                    skyQuad(c+right*(q.dx*scale*1.35f)+up*(q.dy*scale*1.35f),scale*q.w*.8f,scale*q.h*.8f,alpha*hop.alpha*.92f,{1.f,.85f,.35f});
            }
            if(instrumentalReserved&&panel.experienceStage==2&&panel.partIndex==0&&panel.drawSelected&&!panel.reading){
                const float bob=lm_lyrics_sky::instrumentalBob(panel.animationAge*.001f)*skyMotionGate;
                const Vec3 c=anchor+up*(lift+panel.width*.30f+bob*.08f)+drawFacing*.01f;
                for(const auto& q:lm_lyrics_sky::instrumentalNoteShape())
                    skyQuad(c+right*(q.dx*scale*1.35f)+up*(q.dy*scale*1.35f),scale*q.w*.8f,scale*q.h*.8f,alpha*.88f,{.65f,.9f,1.f});
            }
        }
        const auto& groups=panel.frameGroups;
        std::array<float,64> waveLifts{};
        if(audioWave.load()&&!leaving&&!panel.reading&&lyricFrequencyWave.load()>0&&(rb+rm+rt)>.001f){
            const float strength=lyricFrequencyWave.load()*.01f*layoutMotion;
            const float divisor=float(std::max({1U,panel.lastGlyphGroup,panel.maxGlyphGroup}));
            for(size_t i=0;i<=panel.maxGlyphGroup&&i<waveLifts.size();++i)waveLifts[i]=lm_lyrics_fx::frequencyWave(position*.001f+panel.partIndex*.13f,std::min(1.f,float(i)/divisor),rb,rm,rt,strength);
        }
        auto glowProfile=panel.blocky?lm_lyrics_fx::pixelGlow(glowGain+expression.glow,effectGain,panel.detailTier):
            lm_lyrics_fx::softGlow(glowGain+expression.glow,effectGain,panel.detailTier);
        if(cinematicFx){
            glowProfile.size*=panel.blocky?1.04f:1.22f;
            glowProfile.opacity=std::min(panel.blocky?.32f:.8f,glowProfile.opacity*(panel.blocky?1.12f:1.3f));
        }
        if(ultraLyric){ // layered glow: wider, softer inner layer
            glowProfile.size*=panel.blocky?1.10f:1.28f;
            glowProfile.opacity=std::min(panel.blocky?.36f:.85f,glowProfile.opacity*1.35f+.06f);
        }
        const auto haloProfile=panel.blocky?lm_lyrics_fx::pixelHalo(glowProfile):lm_lyrics_fx::outerGlow(glowProfile);
        const bool persistentGlow=ultraLyric||lyricFxGlow.load()||expressive;
        std::array<lm_lyrics_animation::WordMotion,4> vocalMotion{};
        if(!leaving&&layered&&panel.explicitWordMap&&panel.wordCount>1&&!panel.reading){
            const int entrance=directPanel(panel)?panelDirection(panel).entrance:lyricV2Entrance.load();
            for(int i=0;i<std::min(4,panel.wordCount);++i){
                const int wi=panel.sourceWord+i;
                if(wi>=0&&size_t(wi)<scene.words.size()){
                    const auto& word=scene.words[size_t(wi)];
                    vocalMotion[size_t(i)]=lm_lyrics_animation::timedWord(position,word.startMs,word.endMs,entrance,lyricV2EntranceStrength.load());
                }
            }
        }
        // Fixed-size word transforms: calculate trigonometry once per word, not per glyph pixel.
        std::array<lyra_cine_type::WordPose,4> typePoses{};
        std::array<Vec3,4> typeRights{},typeUps{};
        const bool expressiveWords=typeSpatial&&!leaving&&!panel.reading&&panel.experienceStage==0&&panel.explicitWordMap&&panel.wordCount>1;
        for(size_t wi=0;wi<typePoses.size();++wi){
            if(expressiveWords)typePoses[wi]=lyra_cine_type::wordPose(typeDirection,panel.wordEmphases[wi],int(wi),panelTypeStrength,pressure);
            const auto& pose=typePoses[wi];
            typeRights[wi]=right*pose.cosine+up*pose.sine;
            typeUps[wi]=up*pose.cosine-right*pose.sine;
        }
        // Word-specific color and focus are invariant across raster pixels.
        // Cache lazily so even large Unicode glyph batches only calculate
        // them once per word, per panel.
        const bool expressiveWordsEnabled=expressive&&lyricExpressiveWords.load()&&!leaving&&!panel.reading&&panel.experienceStage==0;
        const bool karaoke=!leaving&&!panel.reading&&(animationStyle==lm_lyrics_animation::Style::Karaoke||expressiveWordsEnabled);
        const bool emphasizeWord=!leaving&&panel.explicitWordMap&&panel.wordCount>1;
        const float wordSizeGain=emphasizeWord?(.12f*float(lyricV2WordSize.load())*.01f+.12f*lyricSpatialWordScale.load()*.01f):0.f;
        std::array<float,4> wordScales{};
        for(size_t wi=0;wi<wordScales.size();++wi){
            const float base=emphasizeWord?(1.f+wordSizeGain*panel.wordEmphases[wi])*(1.f+(vocalMotion[wi].scale-1.f)*motionDamping):1.f;
            wordScales[wi]=base*typePoses[wi].scale*(expressiveWordsEnabled&&panel.explicitWordMap?lyra_expressive::wordScale(panel.wordEmphases[wi],expressiveStrength,motionDamping):1.f);
            if(ultraLyric&&!leaving&&!panel.reading)
                wordScales[wi]*=lyra_ultra::karaokeScale(panel.explicitWordMap?panel.wordEmphases[wi]:panel.wordEmphasis);
        }
        std::array<lm_lyrics_fx::Color,256> karaokeTint{};
        std::array<float,256> karaokeProgress{};std::array<bool,256> karaokeActive{}; // Beta13 per-word cache
        std::array<lm_lyrics_fx::Color,256> wordTint{};
        std::array<float,256> wordFocus{};
        std::array<bool,256> wordReady{};
        const auto gradientStart=fxMode==2?lm_lyrics_fx::mix(lyricTint(panel.partIndex,0),lm_lyrics_fx::colorChoice(1),.55f):colorA;
        const auto gradientEnd=fxMode==2?lm_lyrics_fx::mix(lyricTint(panel.partIndex+1,1),lm_lyrics_fx::colorChoice(3),.55f):colorB;
        const float wordAlpha=leaving?transitionFade(now,scene.previousFadeStart,exitDelay(panel,scene.previousStagger),1):1.f;
        const float gradientWidth=cinematicLyrics?std::max(1.f,panel.cineGlyphWidth):panel.width/std::max(baseScale/drawFactor,.0001f);
        // No backplate quad for any panel (lyric or instrument): glyphs
        // and the instrument trace sit directly on the scene, kept
        // readable by protectSpecial clearance/dimming in the scene pass.
        // Composite effects first, then outline, then untouched foreground.
        // A later pixel's oversized glow must never paint over earlier ink.
        for(int pass=0;pass<3;++pass){
            const bool effects=pass==0,outline=pass==1;
            if(effects&&!panel.fxMask)continue;
            if(outline&&(!lm_lyrics_sky::contourEnabled(typography,panel.blocky)||!panel.outlineStride||panel.outline.empty()))continue;
            const Vec3 shadowShift=outline&&typography==1?right*(scale*.95f)-up*(scale*1.25f):Vec3{};
            const auto origin=anchor-cam+up*(lift-(cinematicLyrics?panel.cineGlyphCenterY:panel.glyphCenterY)*scale)-right*(cinematicLyrics?panel.cineGlyphCenterX*scale:0.f)+drawFacing*(effects?-.004f:outline?0.f:.001f)+shadowShift;
            const auto& pixels=outline?panel.outline:panel.pixels;
            for(size_t pixelIndex=0;pixelIndex<pixels.size();++pixelIndex){
                if(outline&&(!panel.outlineStride||pixelIndex%panel.outlineStride!=0))continue;
                const auto& p=pixels[pixelIndex];
                unsigned pixelMask=0;
                if(effects){
                    if(!lm_lyrics_fx::samplePixel(pixelIndex,panel.fxStride))continue;
                    pixelMask=panel.fxMask;
                    if(panel.blocky&&!p.edge)pixelMask&=~unsigned(lm_lyrics_fx::Glow|lm_lyrics_fx::Halo);
                    if(!pixelMask)continue;
                }
                const float reveal=panel.frameWordAlpha[p.word];
                if(reveal<=0.f)continue;
                const auto& group=groups[std::min<size_t>(p.group,groups.size()-1)];
                if(group.alpha<=0.f)continue;
                if(!wordReady[p.word]){
                    wordReady[p.word]=true;
                    wordTint[p.word]=panel.reading?lm_lyrics_fx::Color{.84f,.90f,.94f}:lyricTint(panel.partIndex,p.word);
                    float focused=1.f;
                    if(!leaving&&focusMode&&(panel.experienceStage==0||panel.experienceStage==4)&&!panel.reading){
                        const int active=scene.words.empty()?currentPart:newestWord;
                        const int word=scene.words.empty()?panel.partIndex:panelWordIndex(panel,scene.displayWords,int(scene.words.size()),p.word);
                        if(active>=0&&word>=0){
                            const int diff=std::abs(active-word);
                            const float target=focusMode==4?(diff<=1?1.f:.10f):focusMode==3?(word<active?std::max(.30f,1.f-.23f*float(diff)):1.f):(diff==0?1.f:.54f);
                            focused=1.f+(target-1.f)*emphasis;
                        }
                    }
                    wordFocus[p.word]=focused;
                    if(karaoke){
                        if(!scene.words.empty()){
                            const int wi=panelWordIndex(panel,scene.displayWords,int(scene.words.size()),p.word);
                            if(wi>=0&&size_t(wi)<scene.words.size()){
                                const auto& word=scene.words[size_t(wi)];
                                const auto wstate=lm_lyrics_sky::wordState(position,word.startMs,word.endMs);
                                karaokeProgress[p.word]=lm_lyrics_sky::wordProgress(position,word.startMs,word.endMs);
                                // Beta15: per-letter sweep only while truly
                                // Active; finished settles, next anticipates.
                                karaokeActive[p.word]=wstate==lm_lyrics_sky::WordState::Active;
                                ++lyricFrameCacheHits;
                                {const auto hc=lm_lyrics_sky::continuityColor(position,word.startMs,word.endMs,wi==newestWord+1,skyMotionGate,.5f);
                                karaokeTint[p.word]=expressiveWordsEnabled&&wstate==lm_lyrics_sky::WordState::Active?lm_lyrics_fx::mix(lm_lyrics_fx::Color{.54f,.62f,.75f},lm_lyrics_fx::Color{.85f,.97f,1.f},lyra_expressive::wordWeight(position,word.startMs,word.endMs)):lm_lyrics_fx::Color{hc.r,hc.g,hc.b};}
                            }
                        }else {const auto st=panel.partIndex<currentPart?lm_lyrics_sky::WordState::Finished:panel.partIndex==currentPart?lm_lyrics_sky::WordState::Active:lm_lyrics_sky::WordState::Pending;
                                const auto hc=lm_lyrics_sky::karaokeHierarchyColor(st,panel.wordEmphasis,.5f);
                                karaokeTint[p.word]=expressiveWordsEnabled&&st==lm_lyrics_sky::WordState::Active?lm_lyrics_fx::mix(lm_lyrics_fx::Color{.54f,.62f,.75f},lm_lyrics_fx::Color{.85f,.97f,1.f},panel.wordEmphasis):lm_lyrics_fx::Color{hc.r,hc.g,hc.b};}
                    }
                }
                auto tint=wordTint[p.word];
                const float focused=wordFocus[p.word];
                // Beta21: skip tint work for passes that discard it:
                // outline typography 0/1 non-Ultra inks black, and an
                // effects mask of only Shadow/Split emits fixed colors.
                const bool tintUsed=outline?(typography==2||ultraLyric)
                    :!effects||(pixelMask&~unsigned(lm_lyrics_fx::Shadow|lm_lyrics_fx::Split))!=0;
                if(tintUsed&&fxMode&&!panel.reading){
                    const float coordinate=lm_lyrics_fx::gradient(p.x,p.y,gradientWidth,fxDir);
                    tint=lm_lyrics_fx::color(fxMode,tint,coordinate,fxPhase,gradientStart,gradientEnd,scene.coverColors);
                }
                if(tintUsed&&karaoke&&karaokeTint[p.word][0]>0.f)tint=expressiveWordsEnabled?lm_lyrics_fx::mix(tint,karaokeTint[p.word],expressiveStrength):karaokeTint[p.word];
                if(tintUsed&&karaoke&&karaokeActive[p.word]&&!scene.words.empty()){ // Beta13 per-letter fill, active word only
                    // Fraction from this word's cached pixel-x bounds:
                    // correct for Latin and East-Asian alike; progress
                    // cached once per word above, not recomputed per pixel.
                    const auto& bounds=panel.wordBounds[p.word];
                    const float frac=bounds.known?lm_lyrics_sky::letterFraction(p.x,bounds.left,bounds.right):.5f;
                    const auto kc=lm_lyrics_sky::karaokeColor(karaokeProgress[p.word],frac);
                    tint=lm_lyrics_fx::Color{kc.r,kc.g,kc.b};
                }
                if(tintUsed&&!outline&&!leaving&&scene.waterVisual>.001f)tint=lm_lyrics_fx::mix(tint,{.55f,.85f,1.f},.22f*scene.waterVisual);
                const float rawCoverage=float(p.coverage)/255.f;
                const float coverage=pass==2?lm_lyrics_sky::coverageCurve(rawCoverage):rawCoverage;
                const float opacity=alpha*(panel.reading?.72f:1.f)*wordAlpha*reveal*group.alpha*(outline&&typography==1?lm_lyrics_fx::shadowOpacity(coverage):coverage)*focused*(outline&&typography!=0?outlineStrength:1.f);
                const size_t wordSlot=std::min<size_t>(3,p.word);
                const auto& vocal=vocalMotion[wordSlot];
                const float centerX=panel.wordCenters[wordSlot];
                const auto& pose=typePoses[wordSlot];
                const float wordScale=wordScales[wordSlot];
                const auto& wordRight=typeRights[wordSlot];const auto& wordUp=typeUps[wordSlot];
                const float ultraEmphasis=ultraLyric&&!leaving&&!panel.reading?(panel.explicitWordMap?panel.wordEmphases[wordSlot]:panel.wordEmphasis):0.f;
                const float wordLift=vocal.lift*scale*4.f*motionDamping+(group.lift*layoutMotion+waveLifts[std::min<unsigned>(p.group,63)])*(cinematicLyrics?std::clamp(cineFx.height/.18f,.2f,5.f):1.f)+lyra_ultra::karaokeRise(ultraEmphasis)*scale;
                const float pivotY=expressiveWords?panel.cineGlyphCenterY:0.f;
                Vec3 location=origin+right*(centerX*scale)+up*(pivotY*scale+wordLift)
                    +wordRight*((p.x-centerX)*wordScale*scale)+wordUp*((p.y-pivotY)*wordScale*scale);
                if(expressiveWords)location=location+cineForward*(pose.depth*std::min(cineControls.depth,4.f));
                auto wordQuad=[&](Vec3 tl,float size){
                    const auto tr=tl+wordRight*(scale*.98f*size),bl=tl-wordUp*(scale*.98f*size),br=tr-wordUp*(scale*.98f*size);
                    for(auto vertex:{bl,br,tr,tl})tessVertex(tess,vertex.x,vertex.y,vertex.z);
                };
                if(layered&&leaving&&exitStyle==3){const float disperse=exitProgress*exitProgress*.25f*float(lyricV2ExitStrength.load())*.01f*motionDamping;const float seed=float(pixelIndex%127)*2.39996f;location=location+right*(std::sin(seed)*disperse)+up*(std::cos(seed)*disperse);}
                if(effects){
                    const Vec3 behind=location-drawFacing*.003f;
                    const float splitOffset=cinematicFxScale?cineFx.split*(.5f+.5f*effectGain*splitGain):(.035f+.035f*fxStrength*splitGain)*drawFactor;
                    const Vec3 trailOffset=cinematicFxScale?right*(-cineFx.trail)-up*(cineFx.trail*.28f):panel.trailDelta*(trailGain*drawFactor);
                    auto emit=[&](Vec3 at,lm_lyrics_fx::Color color,float a,float size=1.f){
                        setLyricColor(color[0],color[1],color[2],std::clamp(a,0.f,1.f));wordQuad(at,size*wordScale);
                    };
                    if(pixelMask&lm_lyrics_fx::Echo)emit(location+right*(p.x*scale*.16f*impact)+up*(p.y*scale*.16f*impact)-drawFacing*.004f,tint,opacity*effectGain*.45f*impact,1.25f);
                    auto glowAt=[&](const lm_lyrics_fx::GlowProfile& g,lm_lyrics_fx::Color color,float depth){
                        // Expand about the actual rotated and scaled cell center.
                        const float offset=lm_lyrics_fx::centeredExpansion(g.size,scale*wordScale*.98f);
                        emit(location+drawFacing*depth-wordRight*offset+wordUp*offset,color,
                            opacity*effectGain*g.opacity*(persistentGlow?1.f:impact),g.size);
                    };
                    if(pixelMask&lm_lyrics_fx::Shadow) // soft drop shadow, offset down-right
                        emit(location+right*(scale*.85f)-up*(scale*1.05f)-drawFacing*.005f,lm_lyrics_fx::Color{0.f,0.f,0.f},opacity*effectGain*.42f,1.06f);
                    if(pixelMask&lm_lyrics_fx::UltraGlow){ // third, widest glow layer
                        const lm_lyrics_fx::GlowProfile outer{haloProfile.size*1.45f,haloProfile.opacity*.55f};
                        glowAt(outer,tint,-.003f);
                    }
                    if(pixelMask&lm_lyrics_fx::Halo)glowAt(haloProfile,tint,-.002f);
                    if(pixelMask&lm_lyrics_fx::Glow){
                        const float karaokeGain=lyra_ultra::karaokeGlow(ultraEmphasis);
                        const lm_lyrics_fx::GlowProfile inner{glowProfile.size*(1.f+.18f*ultraEmphasis),std::min(.9f,glowProfile.opacity*karaokeGain)};
                        glowAt(inner,lm_lyrics_fx::mix(tint,lm_lyrics_fx::white,.24f),-.001f);
                    }
                    if(pixelMask&lm_lyrics_fx::Split){
                        emit(behind-right*splitOffset,{1.f,.18f,.34f},opacity*effectGain*.70f*(lyricFxSplit.load()?1.f:impact));
                        emit(behind+right*splitOffset,{.15f,.90f,1.f},opacity*effectGain*.70f*(lyricFxSplit.load()?1.f:impact));
                    }
                    if(pixelMask&lm_lyrics_fx::Trail){
                        emit(location+trailOffset+drawFacing*.001f,lm_lyrics_fx::mix(tint,lm_lyrics_fx::white,.20f),opacity*effectGain*.65f,1.15f);
                        if(pixelMask&lm_lyrics_fx::TrailEcho) // smoother, longer trail / directional blur
                            emit(location+trailOffset*lyra_ultra::blurStretch(leaving,exitProgress)*1.7f+drawFacing*.0015f,lm_lyrics_fx::mix(tint,lm_lyrics_fx::white,.10f),opacity*effectGain*.30f,1.28f);
                    }
                    continue;
                }
                const auto ink=outline?(typography==2?lm_lyrics_fx::mix(tint,{.35f,.18f,.80f},.48f):ultraLyric?lm_lyrics_fx::mix(tint,lm_lyrics_fx::Color{0.f,0.f,0.f},.74f):lm_lyrics_fx::Color{0.f,0.f,0.f}):tint;
                setLyricColor(ink[0],ink[1],ink[2],opacity);
                wordQuad(location,wordScale);
            }
        }
        if(panel.visualSegments){
            const Vec3 center=anchor-cam+up*lift+drawFacing*.006f;
            const float visualDepth=std::max(.8f,dot(panel.visualAnchor-cam,rawBasis.forward));
            const float normalSize=std::clamp(std::sqrt(magnitude2(panel.visualAnchor-cam))*.36f,.40f,1.2f);
            const float flightSize=std::clamp(visualDepth*.16f,.40f,4.f);
            auto visualControls=cineControls;
            if(cinematicLyrics)visualControls.depth=std::clamp(dot(anchor-cineCam,cineForward),2.5f,6.f);
            const float size=cinematicLyrics?lyra_cine_lyrics::instrumentalSize(visualControls,cineAdaptive,std::clamp(scale/std::max(.0001f,lyra_cine_lyrics::glyphScale(cineControls,panel.cineGlyphWidth,panel.cineGlyphHeight,panel.reading,cineAdaptive,1.f)),.5f,1.3f)):(normalSize+(flightSize-normalSize)*(lyricV5Scale.load()?smoothstep(panelFlight):0.f))*panel.screenFit*drawFactor;
            const float fade=leaving?transitionFade(now,scene.previousFadeStart,exitDelay(panel,scene.previousStagger),1):1.f;
            const float instrumentGain=cinematicLyrics?lyra_camera::get("cineInstrumentIntensity")*.01f*(typeInstrument?lyra_cine_type::instrumentGain(typeDirection)*lyra_cine_type::instrumentHandoff(typeDirection):1.f):1.f;
            for(size_t i=0;i<panel.visualSegments;++i){
                const auto s=cinematicFx?lm_lyrics_visualizer::cinematicSegment(panel.experienceStyle,i,panel.visualSegments,panel.visualSignal,panel.animationAge*.001f,spectrum?std::clamp((rb+rm+rt)/3.f,0.f,1.f):0.f):lm_lyrics_visualizer::segment(panel.experienceStyle,i,panel.visualSignal);
                const float widthGain=typeInstrument?lyra_cine_type::instrumentWidth(typeDirection):1.f;
                const Vec3 a=center+right*(s.x0*size*widthGain)+up*(s.y0*size),b=center+right*(s.x1*size*widthGain)+up*(s.y1*size);
                const float dx=(s.x1-s.x0)*widthGain,dy=s.y1-s.y0;
                const float pulse=cinematicFx&&spectrum?1.f+.28f*std::clamp(rb*.6f+rm*.3f+rt*.1f,0.f,1.f):1.f;
                const float inv=(cinematicLyrics?.016f:.010f)*size*pulse/std::max(.001f,std::hypot(dx,dy));
                const Vec3 n=right*(-dy*inv)+up*(dx*inv);
                auto tint=lm_lyrics_fx::mix(colorA,colorB,float(i)/float(std::max<size_t>(1,panel.visualSegments-1)));
                if(panel.visualLayers>1){
                    // Thin gradient halo (Beta4): back to the pre-Beta2
                    // 2.6 width (no special widening), peak alpha capped
                    // at .23 at the core edge fading to 0 at the outer
                    // edge. Two strips (one per side) so the gradient is
                    // symmetric; reserveVisual reserved both strips plus
                    // the core (visualLayers==3), keeping the tessellator
                    // vertex count exact.
                    const Vec3 halo=n*2.6f;
                    const float peak=std::min(.23f,std::clamp(alpha*fade*.23f*instrumentGain*fxStrength,0.f,1.f));
                    const std::array<std::pair<Vec3,float>,8> haloVerts{{
                        {a-halo,0.f},{b-halo,0.f},{b,peak},{a,peak},
                        {a,peak},{b,peak},{b+halo,0.f},{a+halo,0.f}}};
                    for(const auto& [vertex,vertexAlpha]:haloVerts){
                        setLyricColor(tint[0],tint[1],tint[2],vertexAlpha);
                        tessVertex(tess,vertex.x,vertex.y,vertex.z);
                    }
                }
                if(cinematicLyrics)tint=lm_lyrics_fx::mix(tint,lm_lyrics_fx::white,.20f);
                setLyricColor(tint[0],tint[1],tint[2],std::clamp(alpha*fade*(specialShown?1.f:.85f)*instrumentGain,0.f,1.f));
                for(auto vertex:{a-n,b-n,b+n,a+n})tessVertex(tess,vertex.x,vertex.y,vertex.z);
            }
        }
        const float sparkle=leaving?0.f:vocalBurst(panel);
        for(size_t i=0;i<panel.fxParticles;++i){
            const bool companion=ultraLyric&&i%3==2;
            const float phase=panel.animationAge*.001f*(companion?.55f:1.f)+float(i)*.618f;
            const float p=phase-std::floor(phase);
            const float angle=float(i)*2.399963f+float(panel.partIndex)*.8f+(companion?3.14159265f:0.f);
            const float radius=(.12f+panel.width*.45f)*(.25f+.75f*p)*(1.f+.18f*sparkle)*drawFactor;
            const float spread=(.25f+.75f*p)*(1.f+.18f*sparkle);
            const float radiusX=cinematicFxScale?cineFx.particleX*spread:radius;
            const float radiusY=cinematicFxScale?cineFx.particleY*spread:radius;
            const Vec3 at=anchor-cam+right*(std::cos(angle)*radiusX)+up*(lift+std::sin(angle)*radiusY+(cinematicFxScale?cineFx.lift:.18f)*p)+drawFacing*.002f;
            const auto tint=lm_lyrics_fx::mix(lm_lyrics_fx::mix(colorA,colorB,float(i%5)*.25f),lm_lyrics_fx::white,sparkle*.55f);
            setLyricColor(tint[0],tint[1],tint[2],std::clamp(alpha*effectGain*(.8f+.3f*sparkle)*std::sin(p*3.14159265f),0.f,1.f)*(leaving?transitionFade(now,scene.previousFadeStart,exitDelay(panel,scene.previousStagger),1):1.f));
            quad(at,(cinematicFxScale?cineFx.particleSize/std::max(scale,.0001f):std::clamp(.018f*drawFactor/std::max(scale,.0001f),.6f,4.f))*(companion?.55f:1.f));
        }
    };
    if(fading){
        for(auto& panel:scene.previous)if(panel.drawSelected)
            draw(panel,panel.transitionAlpha*float(lyricV2PreviousOpacity.load())*.01f,0.f,true);
    }
    for(auto& panel:scene.panels)if(panel.appeared){
        const float appear=layered?layeredSample(panel).alpha:typing?1.f:animationStyle==lm_lyrics_animation::Style::Classic?
            std::max(.03f,smoothstep((panel.layoutMode?panel.animationAge:float(now-panel.appeared))/350.f)):
            lm_lyrics_animation::sample(animationStyle,std::max(0.f,position-panel.appearedPosition),
                panel.partIndex,animationSpeed,motionStrength,idleMotion).alpha;
        float focus=scene.words.empty()?(panel.partIndex==currentPart?1.f:.68f):1.f;
        if(readability>.0f&&!scene.words.empty()&&!panel.reading&&panel.sourceWord>=0){
            const int last=panel.sourceWord+(panel.explicitWordMap?panel.wordCount:1);
            if(newestWord>=last)focus*=1.f-.30f*readability;
        }
        panel.visibleAlpha=panel.drawSelected?appear*focus*activeFade*pageOpacity(panel):0.f;
        panel.lastEntryLift=classic?(1.f-appear)*(-.09f):0.f;
        if(panel.drawSelected)draw(panel,panel.visibleAlpha,panel.lastEntryLift);
    }
    if(cinematicLyrics){
        Vec3 target{};float sum=0.f,drawnOpacity=0.f;
        for(const auto& panel:scene.panels){
            if(panel.reading||!panel.drawSelected||panel.cineDrawStamp!=now||panel.experienceStage!=0)continue;
            drawnOpacity=std::max(drawnOpacity,lyra_music::unit(panel.visibleAlpha*playbackOpacity));
            if(!panel.cineWorldReady)continue;
            const bool sung=panel.sourceWord>=0&&newestWord>=panel.sourceWord&&newestWord<panel.sourceWord+(panel.explicitWordMap?panel.wordCount:1);
            const float w=panel.cineDrawWeight*panel.visibleAlpha*(sung?1.f:panel.partIndex==currentPart?.65f:.18f);
            if(w<.01f)continue;
            target=target+panel.cineDrawAnchor*w;
            sum+=w;
        }
        lyra_camera::publishLyricVisibility(drawnOpacity);
        if(sum>.01f){target=target*(1.f/sum);lyra_camera::targetLyrics(target.x,target.y,target.z,std::min(1.f,sum));}
        else lyra_camera::targetLyrics(0,0,0,0);
    }
    if(previewPixels){
        float width=0.f,maxHeight=0.f;
        for(const auto& mesh:*nextMeshes){width+=mesh.width*mesh.scale+.035f;for(const auto& p:mesh.pixels)maxHeight=std::max(maxHeight,std::abs(p.y*mesh.scale));}
        const float basePreview=float(lyricV2PreviewDistance.load())*.1f;
        const float distance=basePreview+(std::min(viewSide==2?4.f:32.f,flightCenter.z+1.f)-basePreview)*adaptive*float(forwardEnabled);
        const float depthScale=std::clamp(distance/std::max(1.f,basePreview),1.f,12.f);
        const float fit=std::min({.78f,1.50f/std::max(.01f,width),.18f/std::max(.01f,maxHeight)})*depthScale*ordinaryFactor;
        const auto previewBasis=adaptive>.012f?rawBasis:liveBasis;
        const Vec3 center=previewBasis.forward*distance-previewBasis.up*(distance*.27f);
        float cursor=-width*fit*.5f;
        const float opacity=float(lyricV2PreviewOpacity.load())*.01f*smoothstep((2400.f-(float(nextStart)-position))/300.f);
        for(const auto& mesh:*nextMeshes){
            const float scale=mesh.scale*fit;
            const Vec3 origin=center+previewBasis.right*(cursor+mesh.width*scale*.5f);
            for(const auto& p:mesh.pixels){
                const Vec3 tl=origin+previewBasis.right*(p.x*scale)+previewBasis.up*(p.y*scale);
                const auto tr=tl+previewBasis.right*(scale*.98f),bl=tl-previewBasis.up*(scale*.98f),br=tr-previewBasis.up*(scale*.98f);
                setLyricColor(.80f,.86f,.96f,opacity*playbackOpacity*float(p.coverage)/255.f);
                for(auto v:{bl,br,tr,tl})tessVertex(tess,v.x,v.y,v.z);
            }
            cursor+=(mesh.width*mesh.scale+.035f)*fit;
        }
    }
    alignas(8) char texture[0x58]{};
    nativeTrace26703(50,"mesh begin");renderMesh(ctx,tess,&material,texture);nativeTrace26703(51,"mesh returned");
    const float cpuMs=std::chrono::duration<float,std::milli>(Clock::now()-cpuStart).count();
    scene.rendererCpuMs+=(cpuMs-scene.rendererCpuMs)*lm_lyrics_motion::response(dt,200.f);
    if(enabled.load()&&gen==generation.load()){renderStage=4;lastDraw=now;}
}
inline bool active(){int64_t n=lastDraw.load();return enabled.load()&&n>0&&nowMs()-n<500;}
inline const char* status(){
    if(!enabled.load())return "3D off";
    switch(state.load()){
        case State::Idle:case State::Preparing:return "Preparing 3D renderer";
        case State::Unsupported:return candidate26703Matches.load()>=0?"3D: 1.26.70.3 ABI audit pending (safe fallback)":"3D: game renderer signatures unavailable";
        case State::BindingMismatch:return "3D: renderer bindings changed";
        case State::HookFailed:return "3D: renderer hook failed";
        case State::Ready:
            if(active()){
                if(experimentalBeats.load()){
                    switch(beatState.load()){
                        case 1:return "3D active | Beats: allow audio in app Settings";
                        case 2:return "3D active | Beats: waiting for LeviMusic audio";
                        case 3:return "3D active | Beats: audio connected";
                        default:return "3D active | Beats: Bridge unavailable";
                    }
                }
                return "3D lyrics active";
            }
            switch(renderStage.load()){
                case 1:return "3D: waiting for local player";
                case 2:return "3D: waiting for synced lyrics";
                case 3:return "3D: game material unavailable";
                case 4:return "3D: waiting for next world frame";
                default:return "3D: waiting for world renderer";
            }
    }
    return "";
}
struct Image{
    uintptr_t base=0;const ElfW(Phdr)* headers=nullptr;size_t count=0;const Profile* selected=nullptr;bool candidate26703=false;
    bool contains(uintptr_t at,size_t size,unsigned flags)const{
        for(size_t i=0;i<count;++i){const auto& h=headers[i];
            if(h.p_type!=PT_LOAD||(h.p_flags&flags)!=flags)continue;
            auto start=base+h.p_vaddr;
            if(at>=start&&at-start<=h.p_memsz&&size<=h.p_memsz-(at-start))return true;
        }
        return false;
    }
};
inline Image findImage(){
    Image result;
    dl_iterate_phdr([](dl_phdr_info* info,size_t,void* arg){
        if(!info->dlpi_name)return 0;
        std::string_view name(info->dlpi_name);
        if(name.substr(name.find_last_of('/')+1)!="libminecraftpe.so")return 0;
        auto& image=*static_cast<Image*>(arg);
        image={info->dlpi_addr,info->dlpi_phdr,info->dlpi_phnum,nullptr};
        for(size_t i=0;i<image.count;++i){const auto& h=image.headers[i];
            auto start=image.base+h.p_vaddr;
            if(h.p_type!=PT_NOTE||!image.contains(start,h.p_memsz,PF_R))continue;
            if(matchesBuildId({reinterpret_cast<const uint8_t*>(start),size_t(h.p_memsz)},lyra_26703::buildId)){
                image.candidate26703=true;
                if(lyra_26703::hookReady)image.selected=&lyra_26703::profile;
            }
            if(matchesBuildId({reinterpret_cast<const uint8_t*>(start),size_t(h.p_memsz)},lyra_26711::buildId))
                image.selected=&lyra_26711::profile;
            for(const auto& prof:profiles)
                if(matchesBuildId({reinterpret_cast<const uint8_t*>(start),size_t(h.p_memsz)},prof.buildId))
                    image.selected=&prof;
        }
        return 1;
    },&result);
    return result;
}
inline void prepare(){
    auto image=findImage();
    if(!image.headers){
        __android_log_print(ANDROID_LOG_WARN,"LeviMusicWorld3D","libminecraftpe.so not loaded; renderer cannot bind");
        state=State::Unsupported;return;
    }
    candidate26703Matches=-1;
    if(image.candidate26703&&!lyra_26703::hookReady){
        int verified=0;
        for(const auto& b:lyra_26703::bindings){
            const auto at=image.base+b.rva;const auto n=patternBytes(b.pattern);
            if(image.contains(at,n,PF_R|PF_X)&&matchesPattern({reinterpret_cast<const uint8_t*>(at),n},b.pattern))++verified;
        }
        candidate26703Matches=verified;
        __android_log_print(ANDROID_LOG_WARN,"LeviMusicWorld3D","1.26.70.3: %d/7 candidate signatures match; native ABI pending, safe fallback",verified);
        state=State::Unsupported;return;
    }
    const bool exact26661=image.selected&&image.selected->name=="1.26.66.1";
    const bool exact26703=image.selected==&lyra_26703::profile;
    const bool exact26711=image.selected==&lyra_26711::profile;
    lyra_camera::configureIdentity(exact26703||exact26711);
    if(exact26703||exact26711){
        native26703Active=true;
        nativeTrace26703(0,"exact profile selected; full renderer");
    }
#if !defined(LEVI_STANDALONE) || defined(LEVI_UNIFIED)
    lm_immersive::prepare(image.base,exact26661,exact26703,exact26711);
#endif
    std::array<uintptr_t,BindingCount> addresses{};
    auto exact=[&](const Profile& candidate){
        for(size_t i=0;i<addresses.size();++i){
            const auto& binding=candidate.bindings[i];auto at=image.base+binding.rva;
            if(!image.contains(at,patternBytes(binding.pattern),PF_R|PF_X)){
                __android_log_print(ANDROID_LOG_WARN,"LeviMusicWorld3D","exact binding %zu address outside executable image",i);
                return false;
            }
            if(!matchesPattern({reinterpret_cast<const uint8_t*>(at),patternBytes(binding.pattern)},binding.pattern)){
                // A second mod may already have replaced the entry trampoline.
                // With the same exact ELF Build ID, accept only when the untouched
                // body after the 16-byte hook stub still matches our audited code.
                if(i==MaterialGroup)return false; // ADRP/ADD is needed to locate the material table.
                std::string_view tail=binding.pattern;
                for(int skip=0;skip<16;++skip){
                    auto space=tail.find(' ');
                    if(space==std::string_view::npos)return false;
                    tail.remove_prefix(space+1);
                }
                if(!image.contains(at+16,patternBytes(tail),PF_R|PF_X)
                   ||!matchesPattern({reinterpret_cast<const uint8_t*>(at+16),patternBytes(tail)},tail)){
                    __android_log_print(ANDROID_LOG_WARN,"LeviMusicWorld3D","exact binding %zu differs beyond the hook stub",i);
                    return false;
                }
                __android_log_print(ANDROID_LOG_INFO,"LeviMusicWorld3D",
                    "existing hook at binding %zu on exact build %.*s; preserving hook chain",
                    i,int(candidate.name.size()),candidate.name.data());
            }
            addresses[i]=at;
        }
        return true;
    };
    const Profile* selected=nullptr;
    if(image.selected&&exact(*image.selected))selected=image.selected;
    // Never fall through to an older layout for this exact build.
    if((exact26703||exact26711)&&!selected){nativeTrace26703(2,"required signature rejected");state=State::BindingMismatch;return;}
    // The Android LHolo package also resolves native signatures at runtime.
    // Accept a later hotfix only when EVERY function from one audited layout
    // still has the same unique instruction signature. Keep this off the music
    // worker and decline partial matches rather than mixing incompatible ABIs.
    if(!selected){
        for(const auto& candidate:profiles){
            std::array<uintptr_t,BindingCount> found{};
            bool complete=true;int matched=0;
            for(size_t i=0;i<found.size();++i){
                const auto& binding=candidate.bindings[i];
                auto at=pl::memory::resolveSignature(binding.pattern.data(),"libminecraftpe.so");
                if(!at||!image.contains(at,patternBytes(binding.pattern),PF_R|PF_X)
                   ||!matchesPattern({reinterpret_cast<const uint8_t*>(at),patternBytes(binding.pattern)},binding.pattern)){
                    complete=false;break;
                }
                found[i]=at;++matched;
            }
            matchingBindings=std::max(matchingBindings.load(),matched);
            __android_log_print(ANDROID_LOG_INFO,"LeviMusicWorld3D",
                "profile %.*s: %d/%zu signatures verified, exact ELF ID=%d",
                int(candidate.name.size()),candidate.name.data(),matched,found.size(),int(image.selected==&candidate));
            if(complete){selected=&candidate;addresses=found;break;}
        }
        if(!selected){
            __android_log_print(ANDROID_LOG_WARN,"LeviMusicWorld3D",
                "no complete render profile: %d/%zu matching signatures, exact ID=%d",
                matchingBindings.load(),addresses.size(),int(image.selected!=nullptr));
            state=image.selected?State::BindingMismatch:State::Unsupported;return;
        }
    }
    // World Analysis resolves the material group from ADRP x0 / ADD x0
    // at the verified common-material function, then skips 32 bytes.
    auto at=addresses[MaterialGroup];uint32_t a=0,b=0;
    std::memcpy(&a,reinterpret_cast<void*>(at),4);std::memcpy(&b,reinterpret_cast<void*>(at+4),4);
    if((a&0x9F00001F)!=0x90000000||(b&0xFF8003FF)!=0x91000000){state=State::BindingMismatch;return;}
    int64_t imm=((a>>5)&0x7FFFF)*4+((a>>29)&3);
    if(imm&(1<<20))imm-=(1<<21);
    auto group=uintptr_t(int64_t(at&~uintptr_t(0xfff))+imm*4096)
        +(((b>>10)&0xfff)<<((b&0x400000)?12:0))+32;
    if(!image.contains(group,sizeof(void*),PF_R)){state=State::BindingMismatch;return;}
    profile=selected;materialGroup=reinterpret_cast<void*>(group);
    nativeMaterialCtor26703=nullptr;nativeMaterialDelete26703=nullptr;nativeMaterialTarget26703=0;
    nativeIsGliding=nullptr;nativeOnGround=nullptr;nativeCameraVerified=false;
    nativeCameraForwardOffset=0x1178;nativeCameraUpOffset=0x1184;
    // Exact ELF identity and exact function-entry bytes are required. Do not
    // carry these bindings to a signature-compatible hotfix automatically.
    if(exact26661&&selected==image.selected){
        auto verified=[&](uintptr_t rva,std::string_view pattern){
            const auto addr=image.base+rva;const auto size=patternBytes(pattern);
            return image.contains(addr,size,PF_R|PF_X)&&
                matchesPattern({reinterpret_cast<const uint8_t*>(addr),size},pattern);
        };
        if(verified(0xfa861f8,"01 04 80 52 44 1D 0C 14")&&
           verified(0x101bf8e4,"09 04 40 F9 0A 14 8F 52 0A 52 B8 72 2B A1 43 A9")&&
           verified(0xfd8d70c,"00 20 00 91 40 F2 85 14")&&
           verified(0x11f0a010,"09 04 40 F9 6A DE 84 52 8A CE B8 72 2B A1 43 A9")){
            nativeIsGliding=reinterpret_cast<FlightFlagFn>(image.base+0xfa861f8);
            nativeOnGround=reinterpret_cast<FlightFlagFn>(image.base+0x101bf8e4);
            __android_log_print(ANDROID_LOG_INFO,"LeviMusicFlight","Exact 1.26.66.1 read-only native flight bindings enabled");
        }else __android_log_print(ANDROID_LOG_WARN,"LeviMusicFlight","Native flight bindings rejected; using motion estimate");
        nativeCameraVerified=verified(0xb7d02a8,"75 7A 11 BD 72 12 43 FD 10 2A 33 1E 76 7E 11 BD")&&
            verified(0xb7d02bc,"77 82 11 BD 67 86 11 BD 70 8A 11 BD")&&verified(0xb7d02cc,"71 8E 11 BD");
        __android_log_print(ANDROID_LOG_INFO,"LeviMusicFlight","Native camera reader binding=%d",int(nativeCameraVerified));
    }
    if(exact26703&&selected==image.selected){
        auto verified=[&](uintptr_t rva,std::string_view pattern){
            const auto addr=image.base+rva;const auto size=patternBytes(pattern);
            return image.contains(addr,size,PF_R|PF_X)&&
                matchesPattern({reinterpret_cast<const uint8_t*>(addr),size},pattern);
        };
        // Exact 26.70.3: distinguish the actual HashedString constructor
        // from the similarly sized ResourceLocation-like key. Check both
        // constructor stores, discriminator dispatch, hash getter, map
        // node layout, mutex acquisition and the shared_ptr return path.
        const bool materialAbiOk=
            group==image.base+0x14197b28 &&
            verified(0x1362735c,"FF 03 01 D1 FD 7B 02 A9 F4 4F 03 A9 FD 83 00 91 54 D0 3B D5 F3 03 00 AA 88 16 40 F9 A8 83 1F F8 E2 01 00 B4") &&
            verified(0x136273bc,"E0 03 00 91 68 02 00 F9 E7 35 06 94 E0 03 C0 3D E8 0B 40 F9 7F 22 00 B9 7F 16 00 F9 60 82 80 3C 68 0E 00 F9") &&
            verified(0xd9fd320,"0F A8 70 15") &&
            verified(0x13626e48,"68 22 40 B9 1F 05 00 31 00 06 00 54 58 51 00 90 18 E3 1E 91 E9 3F 00 91 08 7B 68 F8 E9 0B 00 F9 E0 43 00 91 61 22 00 91 00 01 3F D6") &&
            verified(0x136277ec,"00 00 40 F9 C0 03 5F D6") &&
            verified(0x1363207c,"28 00 40 39 2A A4 40 A9 0B FD 41 D3 1F 01 00 72 20 15 81 9A 61 01 8A 9A C0 03 5F D6 20 04 40 A9 C0 03 5F D6") &&
            verified(0xa1bab20,"78 1E 40 F9 D8 05 00 B5 F8 03 13 AA 00 8F 45 F8 18 12 02 94 1F 7F 00 A9 18 83 1F F8 68 02 03 91") &&
            verified(0xa24377c,"00 0A 80 52 77 42 00 91 18 2B DE 94 C1 02 40 F9 F4 03 00 AA E0 5F 00 A9 FF 43 00 39 1F 54 81 A8 3D E2 DE 94 21 03 23 9E 68 0E 40 F9 60 22 40 BD 29 00 80 52 9F 7E 04 A9") &&
            verified(0xd9ce1d0,"88 98 77 15 8B 98 77 15") &&
            verified(0xd9ce2c8,"EE 97 77 15") &&
            verified(0x137b4280,"D0 45 00 F0 11 0A 41 F9 10 42 08 91 20 02 1F D6") &&
            verified(0xa1baf90,"00 80 00 D1 93 FF FF 17") &&
            verified(0xa1bade0,"FF C3 01 D1 FD 7B 01 A9 FB 13 00 F9 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 43 00 91 5A D0 3B D5 F4 03 08 AA") &&
            verified(0xa1bae34,"08 20 40 F9") &&
            verified(0xa1bae5c,"C9 26 40 F9 88 26 00 A9 89 00 00 B4");
        if(materialAbiOk){
            nativeMaterialCtor26703=reinterpret_cast<NativeMaterialCtor26703>(image.base+0xd9fd320);
            nativeMaterialDelete26703=reinterpret_cast<NativeMaterialDelete26703>(image.base+0xd9ce2c8);
            nativeMaterialTarget26703=image.base+0xa1baf90;
        }
        __android_log_print(materialAbiOk?ANDROID_LOG_INFO:ANDROID_LOG_WARN,"LeviMusicWorld3D",
            "1.26.70.3 material ABI: %s",materialAbiOk?"verified HashedString variant key":"rejected; 3D material fallback");
        if(verified(lyra_26703::isGlidingRva,"01 04 80 52 79 EA 0A 14")&&
           verified(lyra_26703::onGroundRva,"09 04 40 F9 0A 14 8F 52 0A 52 B8 72 2B A1 43 A9")){
            nativeIsGliding=reinterpret_cast<FlightFlagFn>(image.base+lyra_26703::isGlidingRva);
            nativeOnGround=reinterpret_cast<FlightFlagFn>(image.base+lyra_26703::onGroundRva);
            __android_log_print(ANDROID_LOG_INFO,"LeviMusicFlight","Exact 1.26.70.3 read-only native flight bindings enabled");
        }else __android_log_print(ANDROID_LOG_WARN,"LeviMusicFlight","1.26.70.3 native flight bindings rejected");
        nativeCameraVerified=
            verified(lyra_26703::cameraEvidenceRva,"75 82 11 BD 72 16 43 FD 10 2A 33 1E 76 86 11 BD")&&
            verified(lyra_26703::cameraEvidenceRva+0x14,"77 8A 11 BD 67 8E 11 BD 70 92 11 BD")&&
            verified(lyra_26703::cameraEvidenceRva+0x24,"71 96 11 BD");
        if(nativeCameraVerified){
            nativeCameraForwardOffset=lyra_26703::cameraForward;
            nativeCameraUpOffset=lyra_26703::cameraUp;
        }
        __android_log_print(ANDROID_LOG_INFO,"LeviMusicFlight","1.26.70.3 native camera reader binding=%d",int(nativeCameraVerified));
    }
    if(exact26711){
        auto verified=[&](const Binding& binding){
            const auto addr=image.base+binding.rva;
            const auto size=patternBytes(binding.pattern);
            return image.contains(addr,size,PF_R|PF_X)&&
                matchesPattern({reinterpret_cast<const uint8_t*>(addr),size},binding.pattern);
        };
        using namespace lyra_26711;
        if(group!=image.base+lyra_26711::materialGroup ||
           !verified(renderCoordinates)||!verified(tessContext)||!verified(actorLayout)||
           !verified(waterLayout)||!verified(ctorThunk)||!verified(ctor)||!verified(ctorLayout)||
           !verified(keyDispatch)||!verified(meshReturn)||!verified(materialLookup)||
           !verified(materialPointee)||!verified(materialMap)||!verified(materialUse)||
           !verified(del)||!verified(delTarget)){
            nativeTrace26703(2,"26.71.1 renderer ABI rejected");
            state=State::BindingMismatch;
            return;
        }
        nativeMaterialCtor26703=reinterpret_cast<NativeMaterialCtor26703>(image.base+ctorThunk.rva);
        nativeMaterialDelete26703=reinterpret_cast<NativeMaterialDelete26703>(image.base+del.rva);
        nativeMaterialTarget26703=image.base+materialLookup.rva;
        if(verified(isGliding)&&verified(onGround)){
            nativeIsGliding=reinterpret_cast<FlightFlagFn>(image.base+isGliding.rva);
            nativeOnGround=reinterpret_cast<FlightFlagFn>(image.base+onGround.rva);
        }
        nativeCameraVerified=verified(lyra_26711::cameraBasis);
        if(nativeCameraVerified){
            nativeCameraForwardOffset=lyra_26703::cameraForward;
            nativeCameraUpOffset=lyra_26703::cameraUp;
        }
    }
    tessBegin=reinterpret_cast<TessBegin>(addresses[Begin]);
    tessColor=reinterpret_cast<TessColor>(addresses[Color]);
    tessVertex=reinterpret_cast<TessVertex>(addresses[Vertex]);
    renderMesh=reinterpret_cast<RenderMesh>(addresses[Mesh]);
    tickTarget=reinterpret_cast<void*>(addresses[Tick]);
    renderTarget=reinterpret_cast<void*>(addresses[Render]);
    nativeTrace26703(3,"tick hook install begin");
    if(pl::memory::hook(tickTarget,reinterpret_cast<void*>(&tickHook),
                        reinterpret_cast<void**>(&originalTick))!=0){state=State::HookFailed;return;}
    tickHooked=true;
    nativeTrace26703(15,"tick hook installed");
    nativeTrace26703(17,"render hook install begin");
    if(pl::memory::hook(renderTarget,reinterpret_cast<void*>(&renderHook),
                        reinterpret_cast<void**>(&originalRender))!=0){state=State::HookFailed;return;}
    renderHooked=true;installed.store(true,std::memory_order_release);state=State::Ready;
    nativeTrace26703(18,"render hook installed");
    if((exact26703||exact26711)&&selected==image.selected&&nativeCameraVerified)lyra_camera::prepare();
    __android_log_print(ANDROID_LOG_INFO,"LeviMusicWorld3D","world renderer ready: %s (%s)",profile->name.data(),image.selected?"exact build":"matching hotfix signatures");
}
inline void request(bool value,bool monitor=false){
    if(enabled.exchange(value)!=value){++generation;lastDraw=0;renderStage=0;}
    if(!value&&!monitor)return;
    std::lock_guard lock(lifecycle);
    if(state.load()!=State::Idle)return;
    state=State::Preparing;
    installer=std::thread([]{
        try{prepare();}catch(...){state=State::HookFailed;}
        if(state.load()!=State::Ready)
            __android_log_print(ANDROID_LOG_WARN,"LeviMusicWorld3D","renderer unavailable (%d)",int(state.load()));
    });
}
inline bool inWorld(){
    return lastPlayerWorld.load()!=0&&nowMs()-lastPlayerTick.load()<1800;
}
inline void shutdown(){
    lyra_camera::shutdown();
    motionDiagnosticStamp=0;renderPressure=0;renderPressureStamp=0;
    holoEnabled=false;{std::lock_guard lock(holoMutex);holoCue={};holoCovers={};holoCoverCursor=0;holoPinnedArt=0;}
    ambientEnvironment=false;ambientPlaying=false;ambientVocal=-1;++ambientEpoch;
    {std::lock_guard lock(specialMutex);specialState.controller.setPreview(-1);specialState.controller.onPlaybackStopped();specialState.title.clear();specialState.artist.clear();specialState.playing=false;specialState.matched=-1;specialPublishWantedLocked();}
    request(false,false);publish("");lastPlayerTick=0;lastPlayerWorld=0;lastPlayerActor26703=0;
    lm_immersive::request(false);
    std::lock_guard lock(lifecycle);
    if(installer.joinable())installer.join();
}
inline void unload(){
    shutdown();
    lm_immersive::unload();
    if(renderHooked)pl::memory::unhook(renderTarget,reinterpret_cast<void*>(&renderHook));
    if(tickHooked)pl::memory::unhook(tickTarget,reinterpret_cast<void*>(&tickHook));
    installed=false;
}
} // namespace lm_world3d


