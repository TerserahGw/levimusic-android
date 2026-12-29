#include "CosmeticStudio.hpp"
#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>
#include "CinematicScenes.hpp"
#include "CinematicMotion.hpp"
#include "UniversalAfkInput.hpp"
#include "CinematicDirectorCore.hpp"
#include "CinematicDirector2.hpp"
#include "AdaptiveCinematic.hpp"
#include "CinematicProcedural.hpp"
#include "GameplayBeat.hpp"
#include "CosmosDirector.hpp"
#include "LyraCinematic.hpp"
#include "CinematicTypography.hpp"
#include "LetterboxLyrics.hpp"
#include <pl/memory/Hook.hpp>
#include <android/log.h>
#include <link.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#include <atomic>
#include <array>
#include <inttypes.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>
#include <cstdarg>
#include "WorldLyricsBindings.hpp"
#include "NativeCandidate26711.hpp"
#include "NativeProbeGuard.hpp"
#include "ImmersiveEnvironment.hpp"

// Assembly probes preserve AAPCS64 arguments and tail-call the original;
// no guessed C++ prototype. Dev13 retains the validated Dev12 AFK controller with a 24-shot director and letterbox.
extern "C" {
__attribute__((visibility("hidden"))) void* finder_setup_origin=nullptr;
__attribute__((visibility("hidden"))) void* finder_transform_origin=nullptr;
void finder_setup_probe();
void finder_transform_probe();
}
namespace {
constexpr char Tag[]="LyraCinematic";
constexpr std::string_view Setup66="FF 03 04 D1 EE 3B 00 FD ED 33 08 6D EB 2B 09 6D E9 23 0A 6D FD 7B 0B A9 FA 67 0C A9 F8 5F 0D A9 F6 57 0E A9 F4 4F 0F A9";
constexpr std::string_view Transform66="28 00 80 52 E0 03 22 1E E1 03 22 1E 02 01 22 1E E3 03 22 1E 49 00 80 52";
constexpr std::string_view Basis66="75 7A 11 BD 72 12 43 FD 10 2A 33 1E 76 7E 11 BD";
constexpr std::string_view Basis70="75 82 11 BD 72 16 43 FD 10 2A 33 1E 76 86 11 BD";
struct CameraNativeProfile {
    uintptr_t setup,transform,setupReturn,perspective,hand;
    std::string_view callerA,callerB,transformPredecessor;
    std::string_view setupCaller;
};
constexpr CameraNativeProfile Camera26703{
    0xad74c0c,0x8f5ab20,0x9287794,0x7d4004c,0xadb9f2c,
    "F8 83 00 91 C1 C2 00 91 76 97 87 97",
    "E0 83 00 91 C1 C2 00 91 DB 96 87 97",
    "C0 03 5F D6 8E CD 29 95","E0 03 13 AA 68 7F FE 97 61 0E 40 F9 E0 03 17 AA 1F B5 6B 94 E0 03 16 AA 7E F1 6A 94"
};
constexpr CameraNativeProfile Camera26711{
    0xad9a6c8,0x8f801c0,0x92ace34,0x7d6570c,0xaddf9e8,
    "F8 83 00 91 C1 C2 00 91 6F 96 87 97",
    "E0 83 00 91 C1 C2 00 91 D4 95 87 97",
    "C0 03 5F D6 D9 4F 29 95","E0 03 13 AA 68 7F FE 97 61 0E 40 F9 E0 03 17 AA 26 B6 6B 94 E0 03 16 AA 85 F2 6A 94"
};
const CameraNativeProfile* cameraProfile(const lm_world3d::Profile* p){
    if(p==&lyra_26703::profile)return &Camera26703;
    if(p==&lyra_26711::profile)return &Camera26711;
    return nullptr;
}
const CameraNativeProfile* cameraNative=nullptr;
constexpr std::string_view Setup70="FF 03 04 D1 EE 3B 00 FD ED 33 08 6D EB 2B 09 6D E9 23 0A 6D FD 7B 0B A9 FA 67 0C A9 F8 5F 0D A9 F6 57 0E A9 F4 4F 0F A9 FD C3 02 91 59 D0 3B D5 F3 03 00 AA E0 03 01 AA 28 17 40 F9 F7 03 01 AA";
using lm_world3d::Profile;
struct Image {
    uintptr_t base{};
    const ElfW(Phdr)* ph{};
    size_t count{};
    const Profile* profile{};
    bool contains(uintptr_t a,size_t n,unsigned flags) const {
        for(size_t i=0;i<count;++i){
            const auto& h=ph[i];
            if(h.p_type!=PT_LOAD||(h.p_flags&flags)!=flags)continue;
            const auto start=base+h.p_vaddr;
            if(a>=start&&a-start<=h.p_memsz&&n<=h.p_memsz-(a-start))return true;
        }
        return false;
    }
};
Image locate(){
    Image out;
    dl_iterate_phdr([](dl_phdr_info* info,size_t,void* p){
        if(!info->dlpi_name)return 0;
        std::string_view name(info->dlpi_name);
        if(name.substr(name.find_last_of('/')+1)!="libminecraftpe.so")return 0;
        auto& im=*static_cast<Image*>(p);
        im={info->dlpi_addr,info->dlpi_phdr,info->dlpi_phnum,nullptr};
        for(size_t i=0;i<im.count;++i){
            const auto& h=im.ph[i];auto at=im.base+h.p_vaddr;
            if(h.p_type!=PT_NOTE||!im.contains(at,h.p_memsz,PF_R))continue;
            std::span<const uint8_t> bytes(reinterpret_cast<const uint8_t*>(at),size_t(h.p_memsz));
            if(lm_world3d::matchesBuildId(bytes,lyra_26703::buildId))im.profile=&lyra_26703::profile;
            if(lm_world3d::matchesBuildId(bytes,lyra_26711::buildId))im.profile=&lyra_26711::profile;
            for(const auto& p:lm_world3d::profiles)if(lm_world3d::matchesBuildId(bytes,p.buildId))im.profile=&p;
        }
        return 1;
    },&out);
    return out;
}
bool verify(const Image& im,uintptr_t rva,std::string_view pat){
    const auto n=lm_world3d::patternBytes(pat),a=im.base+rva;
    return n&&im.contains(a,n,PF_R|PF_X)&&lm_world3d::matchesPattern({reinterpret_cast<const uint8_t*>(a),n},pat);
}
std::mutex logMutex;
FILE* report=nullptr;
std::string reportPath,ownerModId;
std::atomic<const char*> cameraStatus{"Waiting for native renderer"};
void log(const char* fmt,...){
    char buf[1024];va_list args;va_start(args,fmt);vsnprintf(buf,sizeof(buf),fmt,args);va_end(args);
    __android_log_print(ANDROID_LOG_INFO,Tag,"%s",buf);
    std::lock_guard lock(logMutex);
    if(report){fprintf(report,"%s\n",buf);fflush(report);}
}
std::atomic<bool> active{false};
std::atomic<bool> armed{false},testFinished{false};
std::atomic<uint64_t> lastSample{0},frames{0};
void* setupTarget=nullptr;
void* transformTarget=nullptr;
std::atomic<uint64_t> setupTotal{0},transformTotal{0};
struct Trace {uint64_t setup=0,transform=0,setupAt=0,transformAt=0; uintptr_t setupOwner=0,transformArg0=0,transformArg1=0,setupCaller=0,transformCaller=0;};
thread_local Trace trace{};
uintptr_t gameBase=0;
const Profile* profile=nullptr;
size_t forwardOffset=0,upOffset=0;
bool basisVerified=false;
bool matrixCodeVerified=false;
std::atomic<uint64_t> setupTransformA{0},setupTransformB{0};

struct Vec {float x,y,z;};
template<class T> bool readAt(uintptr_t at,T& val){
    // Called only on native tick/render threads with exact audited bindings.
    // Readable maps reject unmapped ranges; they are not a lifetime guarantee.
    static thread_local lyra_probe::ReadableMaps maps;
    const auto now=std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    if(at<0x10000||at>0x0000ffffffffffffULL-sizeof(T)||!maps.ensure(now))return false;
    return maps.read(at,val);
}
bool finite(Vec a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
bool sane(Vec a){return finite(a)&&std::abs(a.x)<4.e7f&&std::abs(a.y)<4.e7f&&std::abs(a.z)<4.e7f;}
bool unit(Vec a){float n=a.x*a.x+a.y*a.y+a.z*a.z;return finite(a)&&n>.5f&&n<1.5f;}
uint64_t millis(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
// LocalPlayer tick binding is from the exact 26.70.3 native audit.
using PerspectiveFn=int(*)(void*);
using HandFn=void(*)(void*,void*,void*,int);
PerspectiveFn originalPerspective=nullptr;
HandFn originalHand=nullptr;
void* perspectiveTarget=nullptr;
void* handTarget=nullptr;
struct PlayerPose { Vec pos{}; float yaw=0,pitch=0; uintptr_t actor=0,world=0; uint64_t stamp=0,since=0; unsigned ticks=0; };
std::mutex poseMutex;
PlayerPose pose{};
std::atomic<uint64_t> playerHeartbeat{0},renderHeartbeat{0},perspectiveAt{0},forcedCalls{0},handSkipped{0},lastForcedAt{0};
std::atomic<uintptr_t> perspectiveOwner{0};
std::atomic<int> nativePerspective{-1},expectedNativeMode{-1};
std::atomic<bool> forceThird{false};
std::atomic<int> fadeAlpha{0},letterboxAmount{0};
std::atomic<uint64_t> sessionGeneration{0};
std::atomic<bool> overlayReady{false};
std::atomic<uint64_t> drawnLyricVisibility{0},transportEpoch{0},cosmosObservation{0};
constexpr std::string_view FadeModule="levimusic.cinematic.overlay";
std::atomic<bool> studioWanted{false},studioOwned{false},studioSpin{true};
std::atomic<uint64_t> studioExit{0},studioRequestAt{0},studioProofAt{0};
std::atomic<int> studioState{0},studioTurn{0},studioZoom{0}; // state: 0 inactive, 1 acquiring, 2 live, 3 blocked, 4 fatal
std::atomic<float> studioRatio{1.78f};
std::atomic<bool> exactIdentity{false},ready{false},runtime{false},playingMusic{false},uiBlocked{false},requested{false};
// 1.9.10 Beta2 gameplay beat: arms the verified hooks on its own,
// without Cinematic AFK, letterbox, forced third person or HUD hiding.
std::atomic<bool> beatRequested{false};
// Envelope fallback beat (Beta3): when PCM spectrum is unavailable the
// shared music signal is cleared, which starved gameplay beat entirely.
// LeviMusic publishes the envelope pulse here so the three gameplay
// cameras still move; Cinematic AFK never reads this.
std::atomic<uint64_t> envelopeBeatSerial{0},envelopeBeatAt{0},envelopeBeatUpdated{0};
std::atomic<float> envelopeBeatStrength{0.f};
std::atomic<int> cineGameplayBeatStrength{25},cineGameplayBeatReduced{0};
std::atomic<uint64_t> lastActivityAt{0}; // attack proxy timestamp
std::atomic<uint64_t> lastInput{0},acknowledgedInput{0};
std::atomic<int> cineDelay{60};
std::atomic<int> cineStyle{0},cineMoodStyle{0},cinePredictBeat{1},cineOrchestrate{1},cineSmartType{1};
std::atomic<int> cineSpeed{100};
std::atomic<int> cineSmoothing{85};
std::atomic<int> cinePlacement{2};
std::atomic<int> cineWorldChance{75};
std::atomic<int> cineSpatialSpread{100};
std::atomic<int> cineComposeSmooth{85};
std::atomic<int> cineAware{1};
std::atomic<int> cineAudioAware{1};
std::atomic<int> cineSmartTiming{1};
std::atomic<int> cineDynamics{50};
std::atomic<int> cineBeatDelay{0};
std::atomic<int> cineProcedural{1},cineVariation{75},cineRhythmRoll{20},cineBassImpact{25},cineBeatSway{20},cineContinuity{1},cinePredictAim{1},cineManual{0};
std::atomic<uint64_t> manualRequest{0};
std::atomic<int> cameraQuality{2},cameraPressure{0};
std::atomic<int> cineDirector{1},cineAdaptiveComposition{1},cineFx{1},cineFxScale{1},cineFxIntensity{100},cineInstrumentIntensity{100},cineBeatMotion{35},cineEnvironmentAware{1};
std::atomic<int> cineTypography{1},cineTypeSpatial{1},cineTypeMotion{65},cineTypeProtect{1},cineDynamicBars{1},cineInstrumentDirector{1},cineVisualSync{1},cineTypeFlyby{1};
std::atomic<int> cineRollStrength{25};
std::atomic<int> cineLetterLyrics{1};
std::atomic<int> cineLetterSize{100};
std::atomic<int> cineLetterRoman{75};
std::atomic<int> cineLetterKaraoke{1};
std::atomic<int> cineLetterOpacity{100};
std::atomic<int> cineLetterDuration{1}; // duration bar at letterbox bottom edge
std::atomic<int> cineBarBreath{0};      // optional tiny beat breath on bar size
// Letterbox diagnostics (pct-points x100), written by the overlay worker,
// read via letterboxDiagnostics() and appended to status().
std::atomic<int> diagBarCurrentPct{0},diagBarTargetPct{0};
std::mutex cueMutex;lyra_cine_smart::Cue songCue;lyra_camera::LetterCue letterCue;uint64_t cueAt=0;std::atomic<uint64_t> letterStamp{0},letterRevision{0},cueEpoch{0};std::atomic<bool> letterboxVisible{false};
// Beta7 Special Environment focus (shown song scene only; the world
// renderer publishes inactive for preview/leaving/none). Read only
// inside the existing AFK shot formation; staleness expires it.
std::mutex specialFocusMutex;lyra_camera::SpecialFocus specialFocus;uint64_t specialFocusAt=0;
lyra_camera::SpecialFraming currentSpecialFraming(uint64_t now,Vec focus){
 std::lock_guard lock(specialFocusMutex);
 if(!specialFocusAt||now<specialFocusAt||now-specialFocusAt>1000)return {};
 const auto& f=specialFocus;
 // A world-locked domain the player has left far behind (or a stale
 // world) must not steer the shot; Incursion hero sits 36-40m out.
 // The collision point needs no own check: it is centre+55/+32, so
 // the centre bound already keeps it within ~184m of the player.
 const auto far=[&](float x,float y,float z,float limit){
  const float dx=x-focus.x,dy=y-focus.y,dz=z-focus.z;
  return dx*dx+dy*dy+dz*dz>limit*limit;};
 if(f.active&&(far(f.heroX,f.heroY,f.heroZ,140.f)||
               far(f.centerX,f.centerY,f.centerZ,120.f)))return {};
 return lyra_camera::specialFraming(f);
}
std::atomic<bool> letterboxInk{false};
// Release owned lyric text on stop/disable; invalidate each consumer's
// thread-local copy without waiting on a render thread.
void clearCue(){
 std::lock_guard lock(cueMutex);
 songCue={};letterCue={};cueAt=0;letterStamp=0;letterboxInk=false;
 ++letterRevision;++cueEpoch;
}
std::atomic<int> cineTransitionMs{1800};
std::atomic<int> cineDuration{60};
std::atomic<int> cineMusicOnly{1};
std::atomic<int> cineResume{1};
std::atomic<int> cineFade{1};
std::atomic<int> cineBars{1};
std::atomic<int> cineBarSize{9};
std::atomic<int> cineFadeMs{800};
std::atomic<int> cineRadius{40};
std::atomic<int> cineHeight{10};
std::atomic<int> cineRoll{1};
std::atomic<int> cineComposition{0};
std::atomic<int> cineLyrics{1};
std::atomic<int> cineLyricSize{298};
 std::atomic<int> cineLyricAdaptive{1};
 std::atomic<int> cineLyricTarget{5};
 std::atomic<int> cineLyricLens{70};
std::atomic<int> cineHideHud{0};
std::atomic<int> cineTrackTransition{1},cineTrackDuration{3000},cineTrackCover{100},cineTrackAmbient{65},cineTrackStyle{0};
std::mutex trackMutex;lyra_camera::TrackCard trackCard;
std::atomic<uint64_t> trackStart{0},trackReady{0},trackRevision{0},trackDeadline{0};
// Serialize track writers; a render-side cancellation cannot interleave with
// publication of a new card. Readers retain cheap atomic timing checks.
void clearTrack(){
    std::lock_guard lock(trackMutex);
    if(!trackStart.load()&&!trackDeadline.load())return;
    trackDeadline=0;const auto had=trackStart.exchange(0);trackReady=0;
    if(had){trackCard={};++trackRevision;}
}
bool musicAllowed(uint64_t now){return playingMusic.load()||(trackDeadline.load()>now&&forceThird.load());}
float transitionAlpha(uint64_t now){
 return lyra_cine_smart::trackCardAlpha(now,trackStart.load(),trackReady.load(),cineTrackDuration.load(),cineTrackTransition.load());
}
// Presentation grace is independent of native camera permission; never extend forceAllowed().
constexpr uint64_t PresentationGraceMs=700;
bool presentationLive(uint64_t now){const auto stamp=renderHeartbeat.load();return armed.load()&&!uiBlocked.load()&&!testFinished.load()&&stamp&&now>=stamp&&now-stamp<=PresentationGraceMs&&letterboxAmount.load()>0;}
uint64_t idleMs(){return uint64_t(cineDelay.load())*1000;}
uint64_t fadeMs(){return uint64_t(cineFadeMs.load());}
bool fresh(uint64_t stamp,uint64_t now,uint64_t limit){return stamp&&now>=stamp&&now-stamp<=limit;}
bool forceAllowed(){
    const auto now=millis();
    if(studioOwned.load())return studioState.load()<3&&active.load()&&armed.load()&&!testFinished.load()&&forceThird.load()&&uiBlocked.load()&&(studioWanted.load()||fresh(studioExit.load(),now,lyra_studio::exitMs+160))&&fresh(playerHeartbeat.load(),now,750)&&fresh(renderHeartbeat.load(),now,250);
    return active.load()&&armed.load()&&!testFinished.load()&&forceThird.load()
        &&lastInput.load(std::memory_order_acquire)==acknowledgedInput.load(std::memory_order_acquire)
        &&(!cineMusicOnly.load()||musicAllowed(now))&&!uiBlocked.load()&&fresh(playerHeartbeat.load(),now,750)&&fresh(renderHeartbeat.load(),now,250);
}
void acceptPose(void* player,float x,float y,float z,float pitch,float yaw,uintptr_t world){
 if(!active.load()||!armed.load()||!player||!world)return;
 const auto actor=reinterpret_cast<uintptr_t>(player);const auto now=millis();const Vec p{x,y,z};
 if(!sane(p)||!std::isfinite(pitch)||!std::isfinite(yaw))return;
 std::lock_guard lock(poseMutex);
 if(pose.actor!=actor||pose.world!=world||!fresh(pose.stamp,now,1000)){pose={};pose.actor=actor;pose.world=world;pose.since=now;}
 pose.pos=p;pose.yaw=std::remainder(yaw,360.f);pose.pitch=pitch;pose.stamp=now;
 pose.ticks=std::min(100u,pose.ticks+1);playerHeartbeat=(pose.ticks>=4&&now-pose.since>=750)?now:0;
}
int perspective(void* self){
    const int mode=originalPerspective?originalPerspective(self):-1;
    if(!active.load()||!armed.load()||testFinished.load()||mode<0||mode>2||!self)return mode;
    const auto owner=reinterpret_cast<uintptr_t>(self);
    if(!forceThird.load()){
        perspectiveOwner=owner;nativePerspective=mode;perspectiveAt=millis();
    }else if(owner==perspectiveOwner.load()&&forceAllowed()){
        nativePerspective=mode;perspectiveAt=millis();
        if(mode!=expectedNativeMode.load()){forceThird=false;return mode;}
        lastForcedAt=millis();++forcedCalls;
        return 1; // BedrockTools Freelook uses this same getter to select third person.
    }
    return mode;
}
void firstPersonHand(void* self,void* ctx,void* projection,int flags){
    // Suppress only the exact first-person item/hand pass during an active,
    // fresh, opted-in external camera session. Never suppress other actor rendering.
    if(forceAllowed()&&fresh(lastForcedAt.load(),millis(),2000)){++handSkipped;return;}
    if(originalHand)originalHand(self,ctx,projection,flags);
}
struct Sample{Vec pos{},f{},u{};uintptr_t rp=0;bool ok=false,basis=false;};
Sample sample(void* owner){
    Sample s;uintptr_t rp=0;
    if(!profile||!readAt(reinterpret_cast<uintptr_t>(owner)+profile->rendererPlayer,rp)||!rp)return s;
    s.rp=rp;
    s.ok=readAt(rp+profile->camera,s.pos)&&sane(s.pos);
    s.basis=s.ok&&basisVerified&&readAt(rp+forwardOffset,s.f)&&readAt(rp+upOffset,s.u)&&unit(s.f)&&unit(s.u);
    return s;
}

// Dev6: substitute only the input pointer at the two audited native callers.
// The native function returns synchronously and writes its original output.
// The original component is never changed. The 7 input floats are candidates;
// the dumped transform reads quaternion but position may be consumed elsewhere.
using Mat=std::array<float,16>;
using Input=std::array<float,8>;
constexpr uint64_t ExitMs=650;
constexpr float Tau=6.28318530718f;
struct InputTest {
    uintptr_t owner=0;
    uint64_t start=0,lastRender=0,validFrames=0,lastSetup=0,pairSetup=0,lastReject=0;
    lyra_afk::Warmup warmup{};lyra_afk::CameraEvidence idleEvidence{};
    uint64_t lastIdleDiagnostic=0;
    int stage=-1,round=-1,appliedStage=-1,appliedRound=-1;
    float yaw=0,pitch=0,roll=0,shift=0,appliedYaw=0,appliedPitch=0,appliedRoll=0;
    uintptr_t pendingOutput=0;
    uint64_t pendingEpoch=0,matrixEpoch=0,matrixApplied=0,matrixRejected=0;
    Vec matrixShift{}, requestedShift{}, anchorPos{}, anchorForward{}, anchorUp{};
    bool anchorValid=false;
    bool studio=false; lyra_studio::Blend studioBlend{};lyra_studio::Orbit studioOrbit{};
    PlayerPose player{};
    Vec orbitAnchor{},orbitDesired{};
    float orbitAngle=0,orbitBlend=0;
    uint64_t forcedStart=0,settledSince=0;
    Vec settlePos{},settleForward{},settleUp{};
    int originalMode=-1;
    uint64_t idleSince=0,phaseSince=0,sceneSince=0,sceneMs=0;
    PlayerPose activityPose{};
    Vec rawPos{},rawForward{},rawUp{},idleCam{},idleForward{},idleUp{};
    bool rawValid=false,idleValid=false;
    int idleMode=-1,scene=-1;
    unsigned session=0;
    bool consumed=false;
    uint64_t sceneFade=800,observedInput=0,phraseExtra=0;bool phraseChecked=false;
    uint32_t randomState=0x7c39251du;
    lyra_cine_intel::DirectorCore director{};
    lyra_cine_smart::Cue frameCue{},pendingCue{};
    lyra_cine_type::Director visualDirector{};
    lyra_cine_adaptive::Blend adaptiveLook{};
    lyra_cine_v2::Look directorLook{};
    float prebeat=0.f;
    lyra_cine_type::CorridorMotion corridorMotion{};
    lyra_cine::Motion motion{};
    lyra_cine::ProceduralPath generated{};
    lyra_cine::RhythmMotion rhythm{};
    lyra_gameplay_beat::State gameplayBeat{};
    lyra_gameplay_beat::PoseSample gameplayPose{};
    float gameplaySpeed=14.f,gameplayYawRate=180.f;
    unsigned beatFrames=0;
    lyra_cine::TargetLead lead{};
    lyra_cine::RecoveryGate recovery{};
    Vec lastSafeCamera{};
    bool lastSafeCameraValid=false;
    bool proceduralShot=false;

    Vec lyricTarget{},lyricAim{},skyOffset{};float lyricVisibility=0;uint64_t lyricTargetAt=0,aimAt=0;float musicFraming=0,dolly=1.f,lyricFlyby=0.f;uint64_t terrainChecked=0,lastTrackReady=0,seenTransportEpoch=0;bool terrainRestricted=false,waterReported=false;
    // Beta7/Beta8 special-scene framing, eased toward neutral when
    // inactive. Beta8 Incursion adds the eased azimuth lock/roll
    // and the slow-drift phase (radians, wrapped to Tau).
    Vec specialAim{};float specialRadiusScale=1.f,specialHeightBias=0.f;
    float specialAzimuthLock=0.f,specialRoll=0.f,specialDriftPhase=0.f;
    float specialAzimuth=0.f;bool specialAzimuthValid=false;
    lyra_terrain::Result terrainSamples{};
    int shotSerial=0;
    bool shotFade=true;
    lyra_cine::Variation variation{};
    int exitBars=0;
    unsigned coherenceFaults=0,coherenceSamples=0;
    float maxViewError=0;
    float sceneProgress=0,sceneAzimuth=0;
    int sceneDirection=1;
    Vec lastPos{},expectedForward{},originalForward{},expectedUp{},originalUp{},expectedPos{};
    uint64_t expectedSetup=0;
    unsigned pauses=0;
    uint64_t appliedA=0,appliedB=0,rejected=0,expectedAt=0;
    bool pairOk=false;
    Input pairOriginal{};
    alignas(16) Input scratchA{},scratchB{};
};
thread_local InputTest test{};
thread_local uint64_t observedGeneration=0;
void resetThreadSession(){const auto g=sessionGeneration.load();if(observedGeneration!=g){test=InputTest{};observedGeneration=g;}}
bool inputCodeVerified=false,positionCodeVerified=false,leafVerified=false;
thread_local Vec positionInput{};
thread_local uint64_t positionInputSetup=0;
float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float smooth01(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
float dist(Vec a,Vec b){Vec d{a.x-b.x,a.y-b.y,a.z-b.z};return std::sqrt(dot(d,d));}
bool validQuat(const Input& i){
    float norm=0;for(size_t k=0;k<4;++k){if(!std::isfinite(i[k]))return false;norm+=i[k]*i[k];}
    return std::abs(norm-1.f)<.04f&&sane({i[4],i[5],i[6]});
}
Vec forward(const Input& q){
    const float x=q[0],y=q[1],z=q[2],w=q[3];
    return {-2.f*(x*z+y*w),-2.f*(y*z-x*w),-(1.f-2.f*(x*x+y*y))};
}
Vec up(const Input& q){
    const float x=q[0],y=q[1],z=q[2],w=q[3];
    return {2.f*(x*y-z*w),1.f-2.f*(x*x+z*z),2.f*(y*z+x*w)};
}
Input rotated(Input q,float yaw,float pitch,float roll){
    // World-Y pre-multiply (Dev6 verified), then local X pitch and local Z roll.
    // Keep position untouched: Dev6 proved this function ignores input XYZ.
    float s=std::sin(yaw*.5f),c=std::cos(yaw*.5f);
    float x=q[0],y=q[1],z=q[2],w=q[3];
    q[0]=c*x+s*z;q[1]=c*y+s*w;q[2]=c*z-s*x;q[3]=c*w-s*y;
    s=std::sin(pitch*.5f);c=std::cos(pitch*.5f);
    x=q[0];y=q[1];z=q[2];w=q[3];
    q[0]=c*x+s*w;q[1]=c*y+s*z;q[2]=c*z-s*y;q[3]=c*w-s*x;
    s=std::sin(roll*.5f);c=std::cos(roll*.5f);
    x=q[0];y=q[1];z=q[2];w=q[3];
    q[0]=c*x+s*y;q[1]=c*y-s*x;q[2]=c*z+s*w;q[3]=c*w-s*z;
    const float n=std::sqrt(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);
    if(n>.01f)for(size_t k=0;k<4;++k)q[k]/=n;
    return q;
}
Input blendQuat(Input native,const Input& target,float weight){
    float d=0;for(size_t i=0;i<4;++i)d+=native[i]*target[i];
    const float sign=d<0?-1.f:1.f;
    float n=0;for(size_t i=0;i<4;++i){native[i]=(1.f-weight)*native[i]+weight*target[i]*sign;n+=native[i]*native[i];}
    if(n>.0001f){n=std::sqrt(n);for(size_t i=0;i<4;++i)native[i]/=n;}
    return native;
}
Input lookAt(Input native,Vec direction){
    const float n=std::sqrt(dot(direction,direction));
    if(n<.01f)return native;
    native[0]=native[1]=native[2]=0;native[3]=1;
    return rotated(native,std::atan2(-direction.x,-direction.z),std::asin(std::clamp(direction.y/n,-1.f,1.f)),0);
}
void clearAngles(){test.yaw=0;test.pitch=0;test.roll=0;test.shift=0;test.requestedShift={};test.pairOk=false;test.pendingOutput=0;}
void stopTest(const char* why){
    if(test.studio){studioState=4;studioProofAt=0;studioOwned=false;}
    drawnLyricVisibility=0;letterboxInk=false;forceThird=false;clearTrack();fadeAlpha=0;letterboxAmount=0;testFinished=true;test.stage=4;clearAngles();
    log("AFK fatal stop: %s A=%llu B=%llu matrix_applied=%llu matrix_rejected=%llu input_rejects=%llu; renderer position writes=0",why,(unsigned long long)test.appliedA,(unsigned long long)test.appliedB,(unsigned long long)test.matrixApplied,(unsigned long long)test.matrixRejected,(unsigned long long)test.rejected);
}
void leaveCinematic(const char* why,uint64_t now,bool fade=true){
    const bool wasActive=test.stage==1||test.stage==3;
    if(test.studio){test.studio=false;studioOwned=false;studioProofAt=0;if(studioState.load()!=4)studioState=studioWanted.load()?3:0;fade=false;}
    drawnLyricVisibility=0;forceThird=false;clearTrack();clearAngles();test.motion.reset();test.rhythm.reset();test.lead.reset();test.lastSafeCameraValid=false;test.proceduralShot=false;test.director.resetStory();test.terrainSamples={};test.terrainChecked=0;test.terrainRestricted=false;test.lyricTargetAt=0;test.aimAt=0;test.lyricAim={};test.musicFraming=0;test.skyOffset={};cosmosObservation=0;test.dolly=1.f;test.lyricFlyby=0.f;test.visualDirector={};test.adaptiveLook={};test.directorLook={};test.prebeat=0.f;test.corridorMotion={};test.specialAim={};test.specialRadiusScale=1.f;test.specialHeightBias=0.f;test.specialAzimuthLock=0.f;test.specialRoll=0.f;test.specialDriftPhase=0.f;test.specialAzimuthValid=false;test.anchorValid=false;test.expectedAt=0;test.idleValid=false;
    test.idleEvidence.reset();test.idleSince=now;test.start=0;test.phaseSince=now;
    test.stage=wasActive&&fade?4:0;
    // Give control back immediately; reveal gameplay after a short black cover.
    test.exitBars=letterboxAmount.load();
    fadeAlpha=wasActive&&fade?255:0;
    if(!wasActive||!fade)letterboxAmount=0;
    test.coherenceFaults=0;
    if(wasActive)log("AFK exit session=%u reason=%s; perspective restored; auto-resume after %llu ms",test.session,why,(unsigned long long)idleMs());
}
uint32_t randomNext(){return lyra_cine::randomNext(test.randomState);}
float randomUnit(){return float(randomNext()%10001)/10000.f;}
lyra_cine_smart::Cue currentCue(uint64_t now,lyra_music_signal::Sample* frame=nullptr){
 static thread_local lyra_cine_smart::Cue cached{};
 static thread_local lyra_music_signal::Sample music{};
 static thread_local uint64_t cachedAt=0,lastRead=0,seenCueEpoch=0;
 const auto epoch=cueEpoch.load();
 if(seenCueEpoch!=epoch){cached={};music={};cachedAt=lastRead=0;seenCueEpoch=epoch;}
 if(frame)*frame={};
 if(!playingMusic.load()){
  cached={};music={};cachedAt=lastRead=0;return {};
 }
 if(!lastRead||now<lastRead||now-lastRead>=33){
  lastRead=now;
  // Bound both nonblocking read attempts even under contention. Never
  // hold the lyric-cue mutex while reading the separate audio bus.
  {std::unique_lock lock(cueMutex,std::try_to_lock);
   if(lock){cached=songCue;cachedAt=cueAt;}}
  lyra_music_signal::shared.tryRead(music);
 }
 if(cueEpoch.load()!=epoch||!fresh(cachedAt,now,750))return {};
 auto c=cached;
 // Bounded elapsed projection corrects the age of the copied visual cue.
 // This is not a calibrated audio output / Bluetooth latency measurement.
 c.elapsed=int(std::min<int64_t>(INT32_MAX,int64_t(c.elapsed)+int64_t(std::min<uint64_t>(now-cachedAt,100))));
 if(c.trackDuration>0)c.elapsed=std::min(c.elapsed,c.trackDuration);
 if(!cineAware.load()){c.timed=false;c.vocal=false;c.words=0;c.localDensity=-1.f;c.phraseEnd=-1;}
 c.audioValid=c.audioValid&&cineAudioAware.load()&&music.fresh(now);
 c.energy=c.audioValid?music.energy:0.f;c.onset=c.audioValid?music.onset:0.f;
 c.futureEnergy=c.audioValid?music.futureEnergy:-1.f;
 if(frame&&c.audioValid)*frame=music;
 if(c.vocal&&c.end>=0&&c.elapsed>=c.end)c.vocal=false;
 return c;
}
void selectScene(uint64_t now,bool entry=false,int preferred=-1){
    lyra_music_signal::Sample signal{};
    const auto cue=currentCue(now,&signal);
    const uint64_t entryOverhead=cineFade.load()!=0&&entry?fadeMs()+lyra_cine::blackHoldMs:0;
    const int mood=cineDirector.load()&&cineStyle.load()==0?cineMoodStyle.load():0;
    const auto style=lyra_cine_adaptive::style(mood);
    const unsigned sky=cineEnvironmentAware.load()&&cineComposition.load()==0?lyra_cosmos_director::readObservation(cosmosObservation.load(),now).mask:0u;
    const lyra_cine_intel::Settings settings{cineStyle.load(),preferred,cineDuration.load(),lyra_cine_adaptive::paceSpeed(cineSpeed.load(),mood),lyra_cine_adaptive::scaleStrength(cineDynamics.load(),style.motion),cineDirector.load()!=0,cineAudioAware.load()!=0,test.terrainRestricted,cineBeatDelay.load(),entryOverhead,mood,sky,cameraPressure.load()};
    const auto decision=test.director.choose(test.randomState,cue,signal,now,test.scene,settings);
    test.scene=decision.shot;test.sceneMs=decision.duration;
    test.sceneSince=now;test.phraseExtra=0;test.phraseChecked=false;test.sceneFade=fadeMs();test.shotFade=cineFade.load()!=0&&entry;++test.shotSerial;
    if(decision.intelligent)log("Director plan phase=%d family=%d beat=%d lyric=%d phrase=%d audio=%d",int(decision.phase),decision.family,decision.timeline.beat,decision.timeline.lyric,decision.timeline.phrase,int(cue.audioValid));
    test.sceneAzimuth=!entry&&test.motion.ready?test.motion.current.angle+(randomUnit()-.5f)*1.2f:Tau*randomUnit();test.sceneDirection=lyra_cine::continuityDirection(test.motion.velocity.angle,(randomNext()&1)?1:-1,!entry&&cineProcedural.load()&&cineContinuity.load()&&test.motion.ready);
    // Beta8 Incursion: start behind the player facing the collision
    // point (azimuth = collision bearing+pi, tight spread); the
    // per-frame azimuth lock/drift in chooseInput holds it there.
    // Beta10: ordinary special scenes with a meaningful lock
    // (stage/aisle/road/sky shots) also start near their scene
    // azimuth, with a spread that widens as the lock loosens;
    // loose orbit scenes keep the free random start. Same orbit
    // envelope; motion continuity eases the transition.
    {const auto special=currentSpecialFraming(now,{test.player.pos.x,test.player.pos.y+1.25f,test.player.pos.z});
     if(special.active&&special.incursion)
      test.sceneAzimuth=special.azimuth+(randomUnit()-.5f)*.36f;
     else if(special.active&&special.azimuthLock>=.25f)
      test.sceneAzimuth=special.azimuth+
       (randomUnit()-.5f)*(.36f+(1.f-special.azimuthLock)*.9f);}
    test.variation={.92f+.16f*randomUnit(),-.16f+.32f*randomUnit(),.92f+.16f*randomUnit(),Tau*randomUnit(),(randomNext()&1)?1.f:-1.f};
    test.proceduralShot=cineProcedural.load()!=0;
    if(test.proceduralShot){
        lyra_cine::PolarShot priorPose=test.motion.current;
        const float priorScale=std::max(.1f,float(cineRadius.load())/40.f*test.dolly);
        priorPose.radius/=priorScale;
        priorPose.height-=(cineHeight.load()-10)*.1f;
        const auto* prior=!entry&&cineContinuity.load()&&test.motion.ready?&priorPose:nullptr;
        const int quality=cameraQuality.load(),pressure=cameraPressure.load();
        const int variationStrength=lyra_cine_adaptive::pathStrength(cineVariation.load(),mood);
        test.generated.build(test.scene,test.sceneAzimuth,test.sceneDirection,test.variation,variationStrength,decision.phase,test.randomState,prior,quality,pressure);
        if(cineEnvironmentAware.load()&&test.terrainSamples.positives>0){
            const auto focus=Vec{test.player.pos.x,test.player.pos.y+1.25f,test.player.pos.z};
            const float radiusScale=float(cineRadius.load())/40.f*test.dolly,heightOffset=(cineHeight.load()-10)*.1f;
            int best=lyra_cine::positiveRisk(test.generated,test.terrainSamples,focus.x,focus.y,focus.z,radiusScale,heightOffset);
            if(best>0){
                lyra_cine::ProceduralPath alternative;
                alternative.build(test.scene,test.sceneAzimuth,-test.sceneDirection,test.variation,variationStrength,decision.phase,test.randomState,prior,quality,pressure);
                const int risk=lyra_cine::positiveRisk(alternative,test.terrainSamples,focus.x,focus.y,focus.z,radiusScale,heightOffset);
                if(risk<best){test.generated=alternative;test.sceneDirection=-test.sceneDirection;best=risk;}
                // A third compact candidate is only evaluated when positive
                // sampled obstruction persists. It remains within the existing
                // audited camera envelope; unknown blocks are not clearance.
                if(best>0&&pressure<2){
                    auto compact=test.variation;compact.radius*=.86f;compact.height-=.15f;compact.travel*=.82f;
                    lyra_cine::ProceduralPath candidate;
                    candidate.build(test.scene,test.sceneAzimuth,test.sceneDirection,compact,variationStrength/2,decision.phase,test.randomState,prior,quality,pressure);
                    const int compactRisk=lyra_cine::positiveRisk(candidate,test.terrainSamples,focus.x,focus.y,focus.z,radiusScale,heightOffset);
                    if(compactRisk<best){test.generated=candidate;test.variation=compact;best=compactRisk;}
                }
                log("Procedural positive-block candidate risk=%d",best);
            }
        }
        const auto minimum=test.generated.minimumDuration();
        if(minimum>test.sceneMs){test.sceneMs=minimum;if(decision.intelligent&&cineAudioAware.load())test.sceneMs=lyra_cine_intel::alignDuration(test.sceneMs+entryOverhead,decision.timeline,signal,cue.elapsed)-entryOverhead;}
        log("Procedural shot=%d travel=%.3f duration=%llu continuity=%d",test.scene,test.generated.travel,(unsigned long long)test.sceneMs,int(prior!=nullptr));
    }
    log("AFK scene session=%u style=%s duration_ms=%llu direction=%d bag=%d/%d radius_scale=%.3f height_bias=%.3f",test.session,lyra_cine::names[test.scene],(unsigned long long)test.sceneMs,test.sceneDirection,test.director.cursor(),test.director.count(),test.variation.radius,test.variation.height);
}
bool poseMoved(const PlayerPose& a,const PlayerPose& b){
    return a.actor!=b.actor||a.world!=b.world||lyra_afk::playerMotion(dist(a.pos,b.pos),a.yaw-b.yaw,a.pitch-b.pitch);
}
void idleDiagnostic(const char* why,uint64_t now){
    if(!test.lastIdleDiagnostic||now-test.lastIdleDiagnostic>=5000){
        test.lastIdleDiagnostic=now;log("AFK waiting: %s",why);
    }
}
void advanceTest(const Sample& s,uint64_t now){
    if(!armed.load()||testFinished.load()||!inputCodeVerified||!setupTarget||!transformTarget||!profile||!cameraNative)return;
    {std::lock_guard lock(poseMutex);test.player=pose;}
    const bool playerOk=fresh(playerHeartbeat.load(),now,750)&&fresh(test.player.stamp,now,750)
        &&test.player.actor&&test.player.world&&dist(s.pos,test.player.pos)<12.f;
    const bool valid=playerOk&&perspectiveTarget&&handTarget&&s.ok&&s.basis&&std::abs(dot(s.f,s.u))<.035f&&s.rp==trace.setupOwner&&trace.setupAt&&now>=trace.setupAt&&now-trace.setupAt<250&&trace.setupCaller==gameBase+cameraNative->setupReturn;
    // Multiple render callbacks can observe the same verified setup epoch.
    // Do not advance the state machine or refresh its heartbeat twice, and do
    // not treat a duplicate callback as a world change. All native guards stay.
    if(valid&&test.owner==s.rp&&trace.setup==test.lastSetup)return;
    test.lastSetup=trace.setup;
    if(!valid||(test.owner&&test.owner!=s.rp)){
        if(studioOwned.load()){studioOwned=false;studioProofAt=0;studioState=studioWanted.load()?1:0;forceThird=false;}
        if(test.owner&&test.owner!=s.rp){test.recovery.reset();manualRequest=0;}
        if(test.stage==1||test.stage==3)++test.pauses;
        idleDiagnostic("native world/owner/frame guard",now);
        if(test.stage!=0||test.idleValid)leaveCinematic("world/owner/frame guard",now,false);
        test.warmup.reset();test.validFrames=0;test.beatFrames=0;test.gameplayBeat.reset();test.owner=0;test.lastRender=0;test.rawValid=false;
        renderHeartbeat=0;letterboxAmount=0;return;
    }
    renderHeartbeat=now;test.owner=s.rp;test.lastRender=now;test.lastPos=s.pos;
    if(test.stage==0&&!test.studio&&test.beatFrames<120)++test.beatFrames;
    if(!test.terrainChecked||now-test.terrainChecked>=200){
        test.terrainChecked=now;
        const auto terrain=lm_immersive::snapshot(test.player.actor,test.player.world);
        const bool restricted=lyra_cine_smart::cameraTerrainRestricted(terrain.terrain);
        if(restricted!=test.terrainRestricted||test.waterReported!=(terrain.waterKnown&&terrain.inWater))log("terrain gate=%d kind=%s water_known=%d water_report=%d",int(restricted),lyra_terrain::name(terrain.terrain.kind),int(terrain.waterKnown),int(terrain.inWater));
        test.terrainRestricted=restricted;test.waterReported=terrain.waterKnown&&terrain.inWater;test.terrainSamples=terrain.terrain;
    }
    // Studio owns a distinct session, sharing only the audited native transform hooks.
    if(studioWanted.load()||test.studio){
        clearAngles();
        if(!uiBlocked.load()||test.terrainRestricted||studioState.load()>=3){
            if(test.studio)leaveCinematic("studio guard",now,false);
            if(studioWanted.load()&&studioState.load()!=4)studioState=3;
            return;
        }
        if(!test.studio){
            if(!studioWanted.load())return;
            if(test.stage!=0||test.idleValid)leaveCinematic("studio takes camera ownership",now,false);
            if(test.validFrames<120)++test.validFrames;
            if(!test.warmup.update(now)||test.validFrames<30||!test.rawValid||!fresh(perspectiveAt.load(),now,2000))return;
            const int mode=nativePerspective.load();
            if(mode<0||mode>2||!perspectiveOwner.load())return;
            test.studio=true;studioOwned=true;studioState=1;
            test.activityPose=test.player;test.stage=1;test.start=now;test.phaseSince=now;
            test.originalMode=mode;expectedNativeMode=mode;test.forcedStart=forcedCalls.load();
            lastForcedAt=0;test.settledSince=0;
            forceThird=true;fadeAlpha=0;letterboxAmount=0;
            log("Studio preview acquired native perspective mode=%d",mode);return;
        }
        if(poseMoved(test.activityPose,test.player)||!forceThird.load()){
            leaveCinematic("studio player or perspective changed",now,false);return;
        }
        if(!studioWanted.load()&&test.stage!=3){leaveCinematic("studio closed before ready",now,false);return;}
        if(test.stage==1){
            if(test.rawValid&&forcedCalls.load()!=test.forcedStart&&fresh(lastForcedAt.load(),now,2000)){
                if(!test.settledSince||lyra_afk::cameraMotion(dist(test.settlePos,test.rawPos),dot(test.settleForward,test.rawForward),dot(test.settleUp,test.rawUp),lyra_afk::Phase::Settle)){
                    test.settledSince=now;test.settlePos=test.rawPos;test.settleForward=test.rawForward;test.settleUp=test.rawUp;
                }
            }else test.settledSince=0;
            if(test.settledSince&&now-test.settledSince>=300){
                test.stage=3;test.anchorValid=false;test.studioBlend.reset(now);
                const auto p=test.rawPos, a=test.player.pos;
                test.studioOrbit.reset(std::atan2(p.x-a.x,p.z-a.z),now);
                test.orbitBlend=0;
            }else if(now-test.start>2500)leaveCinematic("studio perspective timeout",now,false);
            return;
        }
        if(!fresh(lastForcedAt.load(),now,2000)){leaveCinematic("studio perspective stale",now,false);return;}
        const bool wanted=studioWanted.load();
        test.orbitBlend=test.studioBlend.update(now,wanted);
        if(!wanted&&test.orbitBlend<=.0001f){leaveCinematic("studio transition finished",now,false);return;}
        if(wanted)test.studioOrbit.nudge(studioTurn.exchange(0));
        test.orbitAngle=test.studioOrbit.update(now,studioSpin.load()&&wanted,studioZoom.load());
        return;
    }
    if(!requested.load()){
        // Gameplay-beat-only arming (or AFK just switched off while
        // the beat keeps the verified hooks armed): never enter the
        // AFK state machine, letterbox, forced third person or HUD
        // hiding from here. A live AFK shot exits through the normal
        // fade; stage 0 is plain gameplay, where chooseInput may add
        // the bounded beat rotation only.
        if(test.stage==1||test.stage==3){leaveCinematic("cinematic disabled; gameplay beat only",now);return;}
        if(test.stage==4){
            const auto age=now-test.phaseSince;
            fadeAlpha=int(255.f*(1.f-smooth01(float(age)/float(ExitMs))));
            letterboxAmount=int(float(test.exitBars)*(1.f-smooth01(float(age)/float(ExitMs))));
            if(age>=ExitMs){test.stage=0;fadeAlpha=0;letterboxAmount=0;test.idleValid=false;}
            return;
        }
        test.stage=0;fadeAlpha=0;letterboxAmount=0;forceThird=false;
        test.idleValid=false;test.idleEvidence.reset();
        return;
    }
    // Positive enclosure evidence: restore native camera rather than risk a shot through solid blocks.
    if(test.terrainRestricted&&test.stage!=4){idleDiagnostic("terrain restriction",now);if(test.stage==1||test.stage==3)leaveCinematic("terrain restriction (see terrain gate)",now,false);test.idleValid=false;test.idleEvidence.reset();return;}
    const auto input=lastInput.load(std::memory_order_acquire);
    const bool realInput=input!=test.observedInput;
    const bool blocked=uiBlocked.load(),noMusic=cineMusicOnly.load()&&!musicAllowed(now);
    if(realInput||blocked||noMusic){
        const char* reason=realInput?"explicit touch/key/mouse activity":blocked?"menu or text input open":"music condition";
        idleDiagnostic(reason,now);
        test.observedInput=input;
        if(test.stage!=0||test.idleValid)leaveCinematic(reason,now,false);
        acknowledgedInput.store(input,std::memory_order_release);
        test.idleValid=false;test.idleEvidence.reset();return;
    }
    // Require two seconds of distinct verified render epochs at any FPS.
    // Do not tie AFK availability to a fixed 120 rendered frames.
    if(test.validFrames<120)++test.validFrames;
    if(!test.warmup.update(now)||test.validFrames<30){test.idleValid=false;return;}
    clearAngles();
    if(test.stage==4){
        const auto age=now-test.phaseSince;
        fadeAlpha=int(255.f*(1.f-smooth01(float(age)/float(ExitMs))));
        letterboxAmount=int(float(test.exitBars)*(1.f-smooth01(float(age)/float(ExitMs))));
        if(age>=ExitMs){test.stage=0;fadeAlpha=0;letterboxAmount=0;test.idleValid=false;}
        return;
    }
    if(test.stage==1||test.stage==3){
        if(!overlayReady.load()){leaveCinematic("fade overlay lost",now,false);return;}
        if(poseMoved(test.activityPose,test.player)){
            leaveCinematic("player position or look input",now);return;
        }
        if(test.stage==1){
            const auto age=now-test.phaseSince;
            fadeAlpha=int(255.f*smooth01(float(age)/float(fadeMs())));
            letterboxAmount=int(1000.f*smooth01(float(age)/float(fadeMs())));
            if(!test.start&&(nativePerspective.load()!=test.idleMode||test.idleEvidence.moved(dist(test.idleCam,test.rawPos),dot(test.idleForward,test.rawForward),dot(test.idleUp,test.rawUp),lyra_afk::Phase::Entry,now))){
                leaveCinematic("camera activity during entry",now);return;
            }
            if(!test.start&&test.idleEvidence.since)return;
            if(age>=fadeMs()&&!forceThird.load()){
                if(test.start){leaveCinematic("perspective override lost during entry",now);return;}
                const int mode=nativePerspective.load();
                if(mode<0||mode>2||!perspectiveOwner.load()||!fresh(perspectiveAt.load(),now,2000)){
                    leaveCinematic("perspective getter unavailable",now);return;
                }
                test.originalMode=mode;test.forcedStart=forcedCalls.load();expectedNativeMode=mode;lastForcedAt=0;
                test.start=now;test.settledSince=0;forceThird=true;
            }
            // Wait for the actual native third-person pose to settle rather than
            // keeping a fixed black screen for every entry. Never enter on an
            // unobserved perspective override or a moving native camera.
            if(test.start&&test.rawValid&&forceThird.load()&&forcedCalls.load()!=test.forcedStart&&fresh(lastForcedAt.load(),now,2000)){
                if(!test.settledSince||lyra_afk::cameraMotion(dist(test.settlePos,test.rawPos),dot(test.settleForward,test.rawForward),dot(test.settleUp,test.rawUp),lyra_afk::Phase::Settle)){
                    test.settledSince=now;test.settlePos=test.rawPos;test.settleForward=test.rawForward;test.settleUp=test.rawUp;
                }
            }else test.settledSince=0;
            if(test.settledSince&&now-test.settledSince>=400&&now-test.start>=600){
                if(!forceThird.load()||forcedCalls.load()==test.forcedStart||!fresh(lastForcedAt.load(),now,2000)){
                    leaveCinematic("perspective override not observed",now);return;
                }
                test.stage=3;test.anchorValid=false;test.orbitBlend=1;selectScene(now,true);
            }else{if(age>=fadeMs()+2400)leaveCinematic("perspective override/settling timeout",now);return;}
        }
        if(!forceThird.load()||!fresh(lastForcedAt.load(),now,2000)){
            leaveCinematic("native perspective changed or override stale",now);return;
        }
        const auto transport=transportEpoch.load();
        if(transport!=test.seenTransportEpoch){
            test.seenTransportEpoch=transport;test.director.resetStory();test.rhythm.reset();test.lead.reset();test.lyricTargetAt=0;test.lyricVisibility=0.f;test.aimAt=0;test.lyricAim={};test.lyricFlyby=0.f;test.corridorMotion={};test.prebeat=0.f;test.adaptiveLook={};test.directorLook={};test.visualDirector={};test.specialAim={};test.specialRadiusScale=1.f;test.specialHeightBias=0.f;test.specialAzimuthLock=0.f;test.specialRoll=0.f;test.specialDriftPhase=0.f;test.specialAzimuthValid=false;
            test.phraseExtra=0;test.phraseChecked=true;
        }
        const auto newTrack=trackReady.load();
        const auto trackBegin=trackStart.load();
        const bool covered=lyra_cine_smart::trackCardActive(now,trackBegin,newTrack,cineTrackDuration.load(),cineTrackTransition.load());
        if(lyra_cine_smart::readyTrack(now,trackBegin,newTrack,test.lastTrackReady)){test.lastTrackReady=newTrack;test.director.resetStory();selectScene(now);}
        auto age=now-test.sceneSince;
        if(cineDirector.load()&&cineStyle.load()==0&&!covered){
            lyra_music_signal::Sample signal{};
            const auto cue=currentCue(now,&signal);
            const auto context=lyra_cine_v2::context(cue,signal,now,0,cameraPressure.load());
            const int stable=test.director.earlyCut(cue,now,age,test.sceneMs,test.scene,context);
            if(stable>=0){
                selectScene(now,false,stable);age=0;
            }
        }
        const uint64_t overhead=test.shotFade?test.sceneFade+lyra_cine::blackHoldMs:0;
        const uint64_t travelEnd=test.sceneMs+(test.shotFade?test.sceneFade+lyra_cine::blackHoldMs:0);
        // Once the path has almost completed, hold its endpoint rather than
        // rescale the running progress (which would rewind the camera).
        if(!covered&&!test.phraseChecked&&age>=travelEnd){
            test.phraseChecked=true;
            if(cineSmartTiming.load()&&age<travelEnd+100){
                lyra_music_signal::Sample signal{};
                const auto cue=currentCue(now,&signal);
                test.phraseExtra=lyra_cine_smart::phraseExtension(cue,0,2200);
                if(!test.phraseExtra&&cineDirector.load()&&cineStyle.load()==0&&cineAudioAware.load()){
                    const auto hold=test.director.endpointBeatHold(cue,signal,now,cineBeatDelay.load(),250);
                    test.phraseExtra=age-travelEnd+hold;
                    if(hold)log("Director endpoint beat hold=%llu ms",(unsigned long long)hold);
                }
            }
        }
        if(lyra_cine_intel::DirectorCore::shouldAdvance(age,test.sceneMs+overhead+test.phraseExtra,covered)){
            selectScene(now);age=0;
        }
        const uint64_t end=test.sceneMs+(test.shotFade?test.sceneFade+lyra_cine::blackHoldMs:0);
        const uint64_t visualAge=age<=end?age:std::max(end,age-std::min(age-end,test.phraseExtra));
        const auto scene=test.shotFade?lyra_cine::timeline(std::min(visualAge,end),test.sceneMs,test.sceneFade):lyra_cine::Timeline{lyra_cine::cinemaEase(float(visualAge)/float(test.sceneMs)),0.f};
        test.sceneProgress=scene.progress;
        test.orbitBlend=1.f;
        test.orbitAngle=test.sceneAzimuth+test.sceneDirection*Tau*scene.progress;
        test.yaw=test.orbitAngle;
        fadeAlpha=int(255.f*scene.black);letterboxAmount=1000;
        return;
    }
    test.stage=0;fadeAlpha=0;letterboxAmount=0;
    const int mode=nativePerspective.load();
    if(!test.rawValid||mode<0||mode>2||!fresh(perspectiveAt.load(),now,2000)){
        idleDiagnostic(!test.rawValid?"native raw camera unavailable":"native perspective not fresh",now);
        test.idleValid=false;test.idleEvidence.reset();return;
    }
    const bool playerMoved=test.idleValid&&poseMoved(test.activityPose,test.player);
    const bool cameraMoved=test.idleValid&&test.idleEvidence.moved(dist(test.idleCam,test.rawPos),dot(test.idleForward,test.rawForward),dot(test.idleUp,test.rawUp),lyra_afk::Phase::Idle,now);
    if(!test.idleValid||playerMoved||test.idleMode!=mode||cameraMoved){
        if(test.idleValid)idleDiagnostic(playerMoved?"player pose activity":cameraMoved?"persistent camera activity":"perspective changed",now);
        test.idleEvidence.reset();test.activityPose=test.player;test.idleCam=test.rawPos;test.idleForward=test.rawForward;test.idleUp=test.rawUp;
        test.idleMode=mode;test.idleSince=now;test.idleValid=true;return;
    }
    // Don't begin a cinematic while moderate input evidence is being confirmed.
    if(test.idleEvidence.since)return;
    auto request=manualRequest.load();
    const bool manual=cineManual.load()!=0;
    const bool enterManual=manual&&fresh(request,now,30000)&&now-test.idleSince>=800;
    if(test.recovery.ready(now)&&(enterManual||(!manual&&now-test.idleSince>=idleMs()&&(!test.consumed||cineResume.load())))){
        // Do not enter a black-cut cinematic unless the overlay is registered
        // and its surface is live. Keep normal gameplay otherwise.
        if(!overlayReady.load()){test.idleSince=now;log("AFK entry postponed: fade overlay unavailable");return;}
        if(manual&&!manualRequest.compare_exchange_strong(request,0))return;
        test.recovery.begin(now);++test.session;test.consumed=true;test.round=int(test.session)-1;test.stage=1;test.phaseSince=now;test.start=0;
        test.randomState^=uint32_t(now)|1u;if(!test.randomState)test.randomState=1;
        log("AFK enter session=%u idle_ms=%llu player=%.3f,%.3f,%.3f",test.session,(unsigned long long)(now-test.idleSince),test.player.pos.x,test.player.pos.y,test.player.pos.z);
    }
}
bool translationStage(){return test.stage==3&&forceAllowed()&&fresh(lastForcedAt.load(),millis(),2000);}
void afterNativeTransform(uintptr_t output){
    const bool pending=test.pendingOutput==output&&test.pendingEpoch==trace.setup;
    test.pendingOutput=0;
    if(!pending||!active.load()||!armed.load()||testFinished.load()||!leafVerified||!translationStage())return;
    const auto now=millis();
    if(trace.setupOwner!=test.owner||trace.setupCaller!=gameBase+cameraNative->setupReturn||now<test.lastRender||now-test.lastRender>250)return;
    const auto& input=test.scratchA;
    static thread_local lyra_probe::ReadableMaps maps;
    Mat m{};
    const auto f=forward(input),upv=up(input);
    const bool good=maps.ensure(now)&&output%16==0&&maps.contains(output,sizeof(m),false,true)&&maps.read(output,m)
        &&std::all_of(m.begin(),m.end(),[](float v){return std::isfinite(v);})
        &&std::abs(m[3])<.001f&&std::abs(m[7])<.001f&&std::abs(m[11])<.001f
        &&std::abs(m[12])<.001f&&std::abs(m[13])<.001f&&std::abs(m[14])<.001f&&std::abs(m[15]-1.f)<.001f
        &&dot({m[4],m[5],m[6]},upv)>.995f&&dot({-m[8],-m[9],-m[10]},f)>.995f;
    if(!good){++test.matrixRejected;stopTest("native matrix layout not verified");return;}
    const Vec delta=test.requestedShift;
    // Absolute custom camera displacement is capped at 10 blocks from native camera.
    const float maxShift=10.f;
    if(!finite(delta)||dot(delta,delta)>maxShift*maxShift){++test.matrixRejected;stopTest("translation bounds");return;}
    // This is the original function's caller-owned stack output, not a renderer
    // position field or the ECS camera source. The native caller copies it next.
    const std::array<float,3> shift{delta.x,delta.y,delta.z};
    std::memcpy(reinterpret_cast<void*>(output+12*sizeof(float)),shift.data(),sizeof(shift));
    Mat check{};
    if(!maps.read(output,check)||std::memcmp(check.data()+12,shift.data(),sizeof(shift))!=0){
        if(maps.read(output,check)&&std::memcmp(check.data()+12,shift.data(),sizeof(shift))==0)
            std::memcpy(reinterpret_cast<void*>(output+12*sizeof(float)),m.data()+12,sizeof(shift));
        ++test.matrixRejected;stopTest("native matrix output readback");return;
    }
    test.matrixEpoch=trace.setup;test.matrixShift=delta;++test.matrixApplied;
}

// 1.9.10 Beta2 gameplay camera beat. Rotation-only: the native input
// position components are copied untouched, post stays false so no
// matrix translation is written, and the identical quaternion is
// substituted at both audited call sites of one setup epoch (site B
// without a matching site A stays native). Applies only in plain
// gameplay (AFK stage 0, no studio, no forced third person) in every
// native perspective 0..2 (first / third back / third front); while
// a cinematic shot runs, the existing AFK beat motion is unchanged
// and this layer adds nothing.
uintptr_t gameplayBeatInput(uintptr_t a,uintptr_t b,bool siteA,
                            const Input& input,bool valid,uint64_t now){
    if(test.stage!=0||test.studio||forceThird.load()||
       !playingMusic.load()||uiBlocked.load()||test.terrainRestricted||
       !valid||test.beatFrames<30||!inputCodeVerified||!leafVerified||
       test.owner!=trace.setupOwner||
       trace.setupCaller!=gameBase+cameraNative->setupReturn){
        test.pairOk=false;
        if(siteA)test.gameplayBeat.reset();
        return b;
    }
    if(!siteA){
        if(test.pairOk&&test.pairSetup==trace.setup&&
           std::memcmp(input.data(),test.pairOriginal.data(),
                       7*sizeof(float))==0){
            test.pairOk=false;
            return reinterpret_cast<uintptr_t>(test.scratchA.data());
        }
        return b;
    }
    // Decay path after the toggle/strength is switched off; once the
    // envelope reaches zero the native input is passed through again.
    if(!beatRequested.load()&&test.gameplayBeat.roll==0.f&&
       test.gameplayBeat.pitch==0.f)return b;
    const int mode=nativePerspective.load();
    if(mode<0||mode>2||!perspectiveOwner.load()||
       !fresh(perspectiveAt.load(),now,2000)||
       !fresh(playerHeartbeat.load(),now,750)||
       !fresh(test.player.stamp,now,750)||
       !test.player.actor||!test.player.world||
       now<test.lastRender||now-test.lastRender>250||
       now<trace.setupAt||now-trace.setupAt>150||
       dist({input[4],input[5],input[6]},test.lastPos)>=12.f){
        test.pairOk=false;test.gameplayBeat.reset();return b;
    }
    // Same call-shape guard as the AFK pair; nothing is written to a.
    static thread_local lyra_probe::ReadableMaps maps;
    if(!(a%16==0&&b%4==0&&maps.ensure(now)&&
         maps.contains(a,64,false,true))){
        test.pairOk=false;return b;
    }
    const lyra_gameplay_beat::PoseSample pose{
        test.player.pos.x,test.player.pos.y,test.player.pos.z,
        test.player.yaw,test.player.stamp,
        test.player.actor,test.player.world};
    if(!test.gameplayPose.stamp||pose.stamp!=test.gameplayPose.stamp){
        const auto r=lyra_gameplay_beat::rates(test.gameplayPose,pose);
        // Invalid rates (teleport, world change, first sample) damp
        // fully for this tick instead of guessing a speed.
        test.gameplaySpeed=r.valid?r.speed:14.f;
        test.gameplayYawRate=r.valid?r.yawRateDeg:180.f;
        test.gameplayPose=pose;
    }
    lyra_music_signal::Sample frame{};
    const auto cue=currentCue(now,&frame);
    if(!frame.fresh(now))lyra_music_signal::shared.tryRead(frame);
    using Phase=lyra_gameplay_beat::Phase;
    Phase phase=Phase::Neutral;
    switch(lyra_cine_smart::phase(cue)){
        case lyra_cine_smart::Phase::Intro:phase=Phase::Intro;break;
        case lyra_cine_smart::Phase::Vocal:phase=Phase::Verse;break;
        case lyra_cine_smart::Phase::Dense:phase=Phase::Dense;break;
        case lyra_cine_smart::Phase::Build:phase=Phase::Build;break;
        case lyra_cine_smart::Phase::Climax:phase=Phase::Chorus;break;
        case lyra_cine_smart::Phase::Quiet:
        case lyra_cine_smart::Phase::Instrumental:
            phase=Phase::Bridge;break;
        case lyra_cine_smart::Phase::Outro:phase=Phase::Outro;break;
        default:break;
    }
    // Chorus energy straight from the signal, so the section lift
    // also works when the cue carries no audio (audio-aware off).
    if(frame.fresh(now)&&frame.energy>.72f&&
       (phase==Phase::Neutral||phase==Phase::Verse||phase==Phase::Dense))
        phase=Phase::Chorus;
    // Envelope fallback: spectrum unavailable clears the shared signal,
    // so use the published envelope pulse instead of staying still.
    const bool frameFresh=frame.fresh(now);
    const uint64_t envUpdated=envelopeBeatUpdated.load();
    const bool envFresh=!frameFresh&&envUpdated&&now>=envUpdated&&now-envUpdated<=350;
    lyra_gameplay_beat::Input in;
    in.enabled=beatRequested.load();
    in.playing=true;in.uiBlocked=false;in.terrainRestricted=false;
    in.reduced=cineGameplayBeatReduced.load()!=0;
    in.sampleFresh=frameFresh||envFresh;
    in.strength=cineGameplayBeatStrength.load();
    if(envFresh){
        const float level=std::clamp(envelopeBeatStrength.load(),0.f,1.f);
        in.bass=level;in.onset=level;in.energy=level;in.futureEnergy=-1.f;
    }else{
        in.bass=frame.bass;in.onset=frame.onset;in.energy=frame.energy;
        in.futureEnergy=frame.futureEnergy;
    }
    in.speed=test.gameplaySpeed;in.yawRateDeg=test.gameplayYawRate;
    in.phase=phase;in.now=now;
    in.serial=envFresh?envelopeBeatSerial.load():frame.serial;
    in.beatAt=envFresh?envelopeBeatAt.load():frame.beatAt;
    in.sampleStamp=envFresh?envUpdated:frame.stamp;
    in.activityAt=lastActivityAt.load();
    const auto out=test.gameplayBeat.update(in);
    if(std::abs(out.roll)<1e-6f&&std::abs(out.pitch)<1e-6f){
        test.pairOk=false;return b;
    }
    test.scratchA=rotated(input,0.f,out.pitch,out.roll);
    if(!validQuat(test.scratchA)){
        test.pairOk=false;test.gameplayBeat.reset();return b;
    }
    test.pairSetup=trace.setup;test.pairOriginal=input;test.pairOk=true;
    return reinterpret_cast<uintptr_t>(test.scratchA.data());
}
uintptr_t chooseInput(uintptr_t a,uintptr_t b,uintptr_t caller,bool& post){
    resetThreadSession();
    const bool siteA=caller==gameBase+cameraNative->setup+0x140;
    const bool siteB=caller==gameBase+cameraNative->setup+0x3ac;
    if(!siteA&&!siteB)return b;
    auto& counter=siteA?setupTransformA:setupTransformB;
    const auto count=counter.fetch_add(1,std::memory_order_relaxed)+1;
    const bool eligible=active.load()&&armed.load()&&!testFinished.load()&&inputCodeVerified&&test.start&&test.owner==trace.setupOwner&&trace.setupCaller==gameBase+cameraNative->setupReturn;
    if(!eligible&&!armed.load()&&count!=1&&count%2400!=0&&siteA)return b;
    if(!eligible&& !armed.load() && count!=1&&count%2400!=0)return b;
    // Only seven known floats are read from game memory. The eighth in our
    // scratch buffer remains zero padding; the verified transform reads x1+0..12.
    std::array<float,7> raw{};
    const bool readable=readAt(b,raw);
    Input input{};if(readable)std::copy(raw.begin(),raw.end(),input.begin());
    const bool valid=readable&&validQuat(input);
    if(count==1||count%2400==0)log("setup input site=%c calls=%llu valid=%d q=%.5f,%.5f,%.5f,%.5f xyz=%.3f,%.3f,%.3f",siteA?'A':'B',(unsigned long long)count,int(valid),input[0],input[1],input[2],input[3],input[4],input[5],input[6]);
    if(siteA&&valid&&trace.setupCaller==gameBase+cameraNative->setupReturn){test.rawPos={input[4],input[5],input[6]};test.rawForward=forward(input);test.rawUp=up(input);test.rawValid=true;}
    if(siteB&&valid&&positionCodeVerified){positionInput={input[4],input[5],input[6]};positionInputSetup=trace.setup;}
    if(!eligible)return gameplayBeatInput(a,b,siteA,input,valid,millis());
    const auto now=millis();
    if(now<test.lastRender||now-test.lastRender>250||now<trace.setupAt||now-trace.setupAt>150){test.pairOk=false;return b;}
    if(test.validFrames<30||!translationStage()){test.pairOk=false;return b;}
    // Both calls must share the same setup epoch. No generic model transforms.
    // Validate the original output buffer without writing it ourselves.
    static thread_local lyra_probe::ReadableMaps maps;
    const bool guard=valid&&a%16==0&&b%4==0&&maps.ensure(now)&&maps.contains(a,64,false,true)&&dist({input[4],input[5],input[6]},test.lastPos)<12.f;
    if(!guard){test.pairOk=false;++test.rejected;if(now-test.lastReject>1000){test.lastReject=now;log("Input guard rejected site=%c valid=%d",siteA?'A':'B',int(valid));}return b;}
    if(siteA){test.pairSetup=trace.setup;test.pairOriginal=input;test.pairOk=true;}
    else {
        if(!test.pairOk||test.pairSetup!=trace.setup||std::memcmp(input.data(),test.pairOriginal.data(),7*sizeof(float))!=0){++test.rejected;test.pairOk=false;return b;}
        test.pairOk=false;
    }
    if(!translationStage()||!leafVerified)return b;
    auto& scratch=siteA?test.scratchA:test.scratchB;
    const Vec p{input[4],input[5],input[6]}, f0=forward(input), u0=up(input);
    if(test.studio){
        if(siteA){
            const auto aPos=test.player.pos;
            const auto shot=lyra_studio::frame(test.orbitAngle,studioRatio.load(),test.studioOrbit.radius);
            // Lower portrait anchor: the camera orbits around the torso rather
            // than above the head so the complete skin remains in frame.
            const Vec focus{aPos.x,aPos.y+lyra_studio::focusHeight,aPos.z};
            const Vec desired{focus.x+shot.dx,focus.y+shot.dy,focus.z+shot.dz};
            if(dist(p,desired)>9.8f||(test.lastSafeCameraValid&&lyra_terrain::cameraObstructed(test.terrainSamples,test.lastSafeCamera.x,test.lastSafeCamera.y,test.lastSafeCamera.z,desired.x,desired.y,desired.z))||lyra_terrain::cameraObstructed(test.terrainSamples,focus.x,focus.y,focus.z,desired.x,desired.y,desired.z)){
                leaveCinematic("studio camera path obstructed",now,false);return b;
            }
            test.lastSafeCamera=desired;test.lastSafeCameraValid=true;
            scratch=blendQuat(input,lookAt(input,{shot.aimX,shot.aimY-lyra_studio::lookDrop,shot.aimZ}),test.orbitBlend);
            if(!validQuat(scratch)){stopTest("studio invalid quaternion");return b;}
            test.requestedShift={(desired.x-p.x)*test.orbitBlend,(desired.y-p.y)*test.orbitBlend,(desired.z-p.z)*test.orbitBlend};
            test.orbitDesired={p.x+test.requestedShift.x,p.y+test.requestedShift.y,p.z+test.requestedShift.z};
            test.pendingOutput=a;test.pendingEpoch=trace.setup;post=true;++test.appliedA;
        }else{
            if(test.matrixEpoch!=trace.setup){stopTest("studio transform epoch mismatch");return b;}
            scratch=test.scratchA;++test.appliedB;
            if(studioWanted.load()&&test.orbitBlend>=.95f){studioProofAt=now;int status=1;studioState.compare_exchange_strong(status,2);}
            test.expectedAt=now;test.expectedSetup=trace.setup;test.expectedPos=p;
            test.originalForward=f0;test.expectedForward=forward(scratch);test.expectedUp=up(scratch);
        }
        return reinterpret_cast<uintptr_t>(scratch.data());
    }
    if(siteA){
        if(!test.anchorValid){
            test.anchorPos=p;test.anchorForward=f0;test.anchorUp=u0;
            test.orbitAnchor={test.player.pos.x,test.player.pos.y+1.25f,test.player.pos.z};
            test.anchorValid=true;
        }else if(dist(p,test.anchorPos)>.065f||dot(f0,test.anchorForward)<.99985f||dot(u0,test.anchorUp)<.99985f||
            dist(test.orbitAnchor,{test.player.pos.x,test.player.pos.y+1.25f,test.player.pos.z})>.35f){
            leaveCinematic("native player/camera moved during active custom camera",now);return b;
        }
        const Vec focus=test.orbitAnchor;
        // Identical world-space path for all entry perspectives. Transition
        // from/to the settled native third-person pose, no actor or renderer writes.
        auto shot=test.proceduralShot?test.generated.sample(test.sceneProgress):lyra_cine::path(test.scene,test.sceneProgress,test.sceneAzimuth,test.sceneDirection,test.variation);
 lyra_music_signal::Sample musicFrame{};
 const auto motionCue=currentCue(now,&musicFrame);
 const float radiusScale=float(cineRadius.load())/40.f;
 test.rhythm.update(musicFrame,now,motionCue.audioValid&&cineAudioAware.load()!=0,cineBassImpact.load(),cineBeatSway.load(),cineRhythmRoll.load());
 const float desiredDolly=cineAudioAware.load()?std::clamp(lyra_cine_smart::dollyTarget(motionCue,cineDynamics.load())-lyra_cine_smart::beatDolly(motionCue,cineBeatMotion.load())-test.rhythm.dolly(cineBassImpact.load()),.88f,1.12f):1.f;
 const auto motionStamp=uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
 const float dollyDt=test.aimAt&&motionStamp>=test.aimAt?std::clamp(float(motionStamp-test.aimAt)*.001f,0.f,100.f):0.f;
 const bool directorReset=!playingMusic.load()||uiBlocked.load()||lyra_camera::trackTransitionVisible();
 const auto visualDirection=test.visualDirector.update(motionCue,dollyDt,directorReset);
 const bool adaptiveEnabled=cineDirector.load()&&cineStyle.load()==0&&cineAudioAware.load()&&cineVisualSync.load()&&!directorReset&&!test.terrainRestricted;
 const int adaptivePressure=cameraPressure.load();
 const auto moodStyle=lyra_cine_adaptive::style(adaptiveEnabled?cineMoodStyle.load():0);
 const int adaptiveStrength=lyra_cine_adaptive::scaleStrength(cineDynamics.load(),moodStyle.motion);
 const auto directorContext=adaptiveEnabled?lyra_cine_v2::context(motionCue,musicFrame,now,
    cineEnvironmentAware.load()?lyra_cosmos_director::readObservation(cosmosObservation.load(),now).mask:0u,adaptivePressure):lyra_cine_v2::Context{};
 const auto nextLook=lyra_cine_v2::target(directorContext,cineMoodStyle.load(),cineDynamics.load());
 test.directorLook=directorReset?lyra_cine_v2::Look{}:lyra_cine_v2::approach(test.directorLook,nextLook,dollyDt);
 const bool timelineJump=test.adaptiveLook.ready&&(int64_t(motionCue.elapsed)-test.adaptiveLook.position>2500||int64_t(test.adaptiveLook.position)-motionCue.elapsed>250);
 const bool predict=adaptiveEnabled&&cinePredictBeat.load()&&adaptivePressure<2&&motionCue.audioValid&&!timelineJump;
 if(!predict)test.prebeat=0.f;
 else if(!musicFrame.tempoReady(now))test.prebeat=lyra_cine_adaptive::prebeatEnvelope(test.prebeat,0.f,dollyDt);
 else test.prebeat=lyra_cine_adaptive::prebeatEnvelope(test.prebeat,lyra_cine_adaptive::beatPreparation(motionCue,musicFrame,now),dollyDt);
 const float drawnFocus=cineLyrics.load()?lyra_cine_adaptive::freshVisibility(drawnLyricVisibility.load(),now):0.f;
 const float lyricFocus=lyra_cine_adaptive::visibleLyricFocus(letterboxInk.load()&&motionCue.hudLyrics,drawnFocus,true);
 const auto adaptiveTarget=adaptiveEnabled?lyra_cine_adaptive::target(lyra_cine_adaptive::focus(motionCue,lyricFocus),0.f,adaptiveStrength,adaptivePressure):lyra_cine_adaptive::Look{};
 const auto adaptive=test.adaptiveLook.update(adaptiveTarget,motionCue.elapsed,dollyDt,!adaptiveEnabled||adaptivePressure>=2);
 const float instrumentDolly=cineInstrumentDirector.load()&&cineVisualSync.load()&&cineAudioAware.load()&&!directorReset?lyra_cine_type::instrumentalDolly(visualDirection,cineTypeMotion.load(),cameraPressure.load()):1.f;
 test.dolly=lyra_cine_smart::smooth(test.dolly,std::clamp(desiredDolly*instrumentDolly*adaptive.dolly*test.directorLook.dolly,.88f,1.12f),dollyDt,100);
 const bool flybyEnabled=cineTypeFlyby.load()&&cineTypography.load()&&cineAware.load()&&cineLyrics.load()&&cineAdaptiveComposition.load()&&cineComposition.load()==0&&test.proceduralShot&&!test.terrainRestricted;
 const float flybyWanted=flybyEnabled&&fresh(test.lyricTargetAt,now,250)?lyra_cine_type::flybyTarget(motionCue,test.sceneProgress,test.lyricVisibility,dist(test.lyricTarget,focus),cineTypeMotion.load(),cameraPressure.load()):0.f;
 if(!flybyEnabled||directorReset||cameraPressure.load()>=2)test.lyricFlyby=0.f;
 else test.lyricFlyby=lyra_cine_smart::smooth(test.lyricFlyby,flybyWanted,dollyDt,85);
 const float flybyRadius=1.f-.07f*test.lyricFlyby;
 const float beatRadius=1.f-.018f*test.prebeat*adaptiveStrength*.01f*(adaptivePressure==1?.5f:1.f);
 // Beta7/Beta8 Special Environment framing, eased (bridge slowest)
 // and applied BEFORE the existing radius/height clamps and the
 // 9.8m translation check below, so verified bounds are unchanged:
 // azimuth blending preserves orbit radius exactly, heightBias is
 // added pre-clamp, roll joins the existing +-0.085 clamp, and the
 // aim offset only steers the normalised lookAt direction.
 // Inactive/stale/preview focus eases back to neutral. Letterbox,
 // input takeover and all entry/exit gates are untouched.
 {const auto special=directorReset?lyra_camera::SpecialFraming{}:currentSpecialFraming(now,focus);
  const int ease=special.active?(special.speedScale<.7f?98:special.speedScale>1.f?55:85):85;
  test.specialRadiusScale=lyra_cine_smart::smooth(test.specialRadiusScale,special.active?special.radiusScale:1.f,dollyDt,ease);
  test.specialHeightBias=lyra_cine_smart::smooth(test.specialHeightBias,special.active?special.heightBias:0.f,dollyDt,ease);
  test.specialAim={lyra_cine_smart::smooth(test.specialAim.x,special.active?special.aimX:0.f,dollyDt,ease),
                   lyra_cine_smart::smooth(test.specialAim.y,special.active?special.aimY:0.f,dollyDt,ease),
                   lyra_cine_smart::smooth(test.specialAim.z,special.active?special.aimZ:0.f,dollyDt,ease)};
  // Aim magnitude guard: framing bounds it (<=0.6 ordinary, <=2.6
  // Incursion) and componentwise easing between bounded vectors
  // stays bounded; clamp anyway so no state can exceed 2.6.
  {const float mag=std::sqrt(test.specialAim.x*test.specialAim.x+test.specialAim.y*test.specialAim.y+test.specialAim.z*test.specialAim.z);
   if(mag>2.6f){const float k=2.6f/mag;test.specialAim.x*=k;test.specialAim.y*=k;test.specialAim.z*=k;}}
  // Beta8 Incursion azimuth lock + slow drift + impact roll;
  // Beta10 ordinary special scenes join the same mechanism with
  // their modest per-scene lock (<=0.72) and drift, roll still
  // Incursion-only (framing roll is 0 off Incursion). In
  // restricted terrain (cave/underwater) the lock mostly releases
  // so the ordinary shot keeps working instead of pinning the
  // camera into the wall behind the player.
  // Beta9 flash hold: while flash>0 the framing already encodes
  // roll->0, radiusScale pull-back to ~1.05 and driftRate->0 with
  // driftAmp/azimuthLock unchanged; here the eased lock, drift
  // phase and azimuth state are additionally held exactly, so the
  // special shot is still during the flash and settles back as
  // flash falls. Radius/height/aim/roll above keep easing to
  // their flash targets (speedScale 1.30 = fastest ease bucket).
  const bool incursion=special.active&&special.incursion;
  const bool flashHold=incursion&&special.flash>0.f;
  const float lockTarget=special.active?special.azimuthLock*(test.terrainRestricted?.35f:1.f):0.f;
  if(!flashHold)test.specialAzimuthLock=lyra_cine_smart::smooth(test.specialAzimuthLock,lockTarget,dollyDt,ease);
  test.specialRoll=lyra_cine_smart::smooth(test.specialRoll,special.active?special.roll:0.f,dollyDt,ease);
  if(special.active&&special.azimuthLock>0.f){
   if(flashHold){
    if(!test.specialAzimuthValid){test.specialAzimuth=special.azimuth+special.driftAmp*std::sin(test.specialDriftPhase);test.specialAzimuthValid=true;}
   }else{
    test.specialDriftPhase=std::remainder(test.specialDriftPhase+special.driftRate*dollyDt*.001f,Tau);
    const float target=special.azimuth+special.driftAmp*std::sin(test.specialDriftPhase);
    if(!test.specialAzimuthValid){test.specialAzimuth=target;test.specialAzimuthValid=true;}
    // Beta10: Incursion azimuth follows slower (85) for a
    // smoother, heavier arc; ordinary scenes keep 70.
    else test.specialAzimuth+=lyra_cine_smart::smooth(0.f,std::remainder(target-test.specialAzimuth,Tau),dollyDt,incursion?85:70);
   }
  }else if(test.specialAzimuthLock<.01f){test.specialDriftPhase=0.f;test.specialAzimuthValid=false;}}
 shot.x*=radiusScale*test.dolly*flybyRadius*beatRadius*test.specialRadiusScale;shot.z*=radiusScale*test.dolly*flybyRadius*beatRadius*test.specialRadiusScale;
 // Behind-player azimuth: vector-blend the path direction toward
 // the (drifting) collision azimuth at exactly the same radius.
 // lock<1 leaves a gentle sway as the underlying path orbits;
 // chorus lock .95 holds the player/collision line.
 if(test.specialAzimuthLock>.001f&&test.specialAzimuthValid){
  const float radius=std::hypot(shot.x,shot.z);
  if(radius>.01f){
   const float lock=std::clamp(test.specialAzimuthLock,0.f,.97f);
   const float bx=(1.f-lock)*shot.x/radius+lock*std::sin(test.specialAzimuth);
   const float bz=(1.f-lock)*shot.z/radius+lock*std::cos(test.specialAzimuth);
   const float blend=std::hypot(bx,bz);
   if(blend>.05f){shot.x=radius*bx/blend;shot.z=radius*bz/blend;}
  }
 }
 shot.y+=test.specialHeightBias;
 const auto corridorTarget=flybyWanted>0.f?lyra_cine_type::passage(shot.x,shot.z,test.lyricTarget.x-focus.x,test.lyricTarget.z-focus.z,test.lyricFlyby):lyra_cine_type::Passage{};
 const auto corridor=test.corridorMotion.update(corridorTarget,dollyDt,!flybyEnabled||directorReset||cameraPressure.load()>=2);
 shot.x+=corridor.x;shot.z+=corridor.z;
 shot.y+=(cineHeight.load()-10)*.1f;
 lyra_camera::specialClampShot(shot.x,shot.y,shot.z); // orbit<=5, height bounds
 const int composition=cineComposition.load();if(composition==1)shot.framing=shot.aimY=0;else if(composition==2)shot.framing=.35f*test.variation.side;else if(composition==3){shot.framing=.45f*test.variation.side;shot.aimY=.2f;}
 if(composition!=1)shot.framing=std::clamp(shot.framing+test.rhythm.sway,-.5f,.5f);
 const auto compositionGains=lyra_cine::compositionGain(motionCue,test.proceduralShot&&cineAware.load()&&cineAdaptiveComposition.load()&&composition==0);
 shot.framing=std::clamp(shot.framing*compositionGains.framing*test.directorLook.framing+.06f*(flybyEnabled?test.lyricFlyby:0.f)*test.variation.side,-.5f,.5f);
 shot.roll=std::clamp(shot.roll+test.rhythm.roll+test.specialRoll,-.085f,.085f)*(cineRoll.load()?cineRollStrength.load()*.01f:0.f)*compositionGains.roll*adaptive.roll*test.directorLook.roll;
 if(composition==0)shot.aimY=std::clamp(shot.aimY+test.directorLook.aim,-.25f,.30f);
        const auto stampUs=motionStamp;
        const bool hadMotion=test.motion.ready;
        const auto priorQ=test.scratchA;
        shot=test.motion.update(shot,test.shotSerial,stampUs,cineSmoothing.load(),cineTransitionMs.load(),test.proceduralShot&&cineContinuity.load());
        const float scale=lyra_cine::safeScale(dist(p,focus),std::sqrt(shot.x*shot.x+shot.y*shot.y+shot.z*shot.z));
        if(scale<=0){leaveCinematic("native camera too distant for safe cinematic",now);return b;}
        const Vec desired{focus.x+shot.x*scale,focus.y+shot.y*scale,focus.z+shot.z*scale};
        if(dist(p,desired)>9.8f){leaveCinematic("scene exceeds verified translation bounds",now);return b;}
        // Consume only the existing tick-thread positive samples. Never invoke
        // native block queries from the camera/render thread.
        const bool radialBlocked=lyra_terrain::cameraObstructed(test.terrainSamples,focus.x,focus.y,focus.z,desired.x,desired.y,desired.z);
        const bool sweepBlocked=test.proceduralShot&&test.lastSafeCameraValid&&lyra_terrain::cameraObstructed(test.terrainSamples,test.lastSafeCamera.x,test.lastSafeCamera.y,test.lastSafeCamera.z,desired.x,desired.y,desired.z);
        if(radialBlocked||sweepBlocked){
            test.recovery.obstructed(now);
            log("Camera recovery cooldown=%llu ms radial=%d sweep=%d",(unsigned long long)(test.recovery.until-now),int(radialBlocked),int(sweepBlocked));
            leaveCinematic("sampled solid intersects camera path",now,false);return b;
        }
        test.lastSafeCamera=desired;test.lastSafeCameraValid=true;
        const float horizontal=std::max(.01f,std::hypot(shot.x,shot.z));
        const float frame=shot.framing*scale;
        const float aimDt=test.aimAt&&stampUs>=test.aimAt?std::clamp(float(stampUs-test.aimAt)*.001f,0.f,100.f):0.f;test.aimAt=stampUs;
        lyra_cine_smart::AimOffset offset{};
        if(cineAware.load()&&cineAdaptiveComposition.load()&&cineLyrics.load()&&composition!=1&&fresh(test.lyricTargetAt,now,300)){
            const auto lead=cinePredictAim.load()&&cameraPressure.load()<2?test.lead.lead(now):lyra_cine_smart::AimOffset{};
            offset=lyra_cine_smart::targetOffset(test.lyricTarget.x-focus.x+lead.x,test.lyricTarget.y-focus.y+lead.y,test.lyricTarget.z-focus.z+lead.z,test.lyricVisibility,cineDynamics.load());
        }
        offset.x*=compositionGains.aim;offset.y*=compositionGains.aim;offset.z*=compositionGains.aim;
        const int smoothing=cineComposeSmooth.load();
        test.lyricAim={lyra_cine_smart::smooth(test.lyricAim.x,offset.x,aimDt,smoothing),lyra_cine_smart::smooth(test.lyricAim.y,offset.y,aimDt,smoothing),lyra_cine_smart::smooth(test.lyricAim.z,offset.z,aimDt,smoothing)};
        const auto& cue=motionCue;
        const float energy=std::isfinite(cue.energy)?std::clamp(cue.energy,0.f,1.f):0.f;
        float wantedFraming=composition==0&&cineAudioAware.load()?energy*.09f*cineDynamics.load()*.01f:0.f;
        if(cinePredictAim.load()&&test.proceduralShot&&composition!=1&&cameraPressure.load()<2){
            const auto ahead=test.generated.sample(std::min(1.f,test.sceneProgress+.015f));
            wantedFraming+=std::clamp((ahead.y-test.generated.sample(test.sceneProgress).y)*.10f,-.035f,.035f);
        }
        const bool cosmic=composition==0&&cineEnvironmentAware.load()&&cineDirector.load()&&cineStyle.load()==0;
         const auto skyFrame=cosmic?lyra_cosmos_director::readObservation(cosmosObservation.load(),now):lyra_cosmos_director::Observation{};
         const unsigned sky=skyFrame.mask;
         const float skyWeight=lyra_cosmos_director::targetWeight(sky,cue.vocal||lyricFocus>.35f,test.terrainRestricted,cue.energy);
         const auto target=skyFrame.direction;
         test.skyOffset={lyra_cine_smart::smooth(test.skyOffset.x,target.x*skyWeight,aimDt,260),lyra_cine_smart::smooth(test.skyOffset.y,target.y*skyWeight,aimDt,260),lyra_cine_smart::smooth(test.skyOffset.z,target.z*skyWeight,aimDt,260)};
         if(cosmic)wantedFraming+=lyra_cosmos_director::skyAim(sky,cue.vocal||lyricFocus>.35f,test.terrainRestricted,cue.energy);
         test.musicFraming=lyra_cine_smart::smooth(test.musicFraming,wantedFraming,aimDt,180);
        const Vec aim{focus.x-desired.x+shot.z/horizontal*frame+test.lyricAim.x+test.skyOffset.x+test.specialAim.x,focus.y-desired.y+shot.aimY*scale+test.lyricAim.y+test.musicFraming+test.skyOffset.y+test.specialAim.y,focus.z-desired.z-shot.x/horizontal*frame+test.lyricAim.z+test.skyOffset.z+test.specialAim.z};
        const auto targetQ=rotated(lookAt(input,aim),0,0,shot.roll);
        test.roll=shot.roll;
        scratch=blendQuat(input,targetQ,test.orbitBlend);
        if(hadMotion){float hemisphere=0.f;for(size_t i=0;i<4;++i)hemisphere+=priorQ[i]*scratch[i];if(hemisphere<0.f)for(size_t i=0;i<4;++i)scratch[i]=-scratch[i];}
        if(!validQuat(scratch)){++test.rejected;stopTest("invalid cinematic quaternion");return b;}
        test.requestedShift={(desired.x-p.x)*test.orbitBlend,(desired.y-p.y)*test.orbitBlend,(desired.z-p.z)*test.orbitBlend};
        test.orbitDesired={p.x+test.requestedShift.x,p.y+test.requestedShift.y,p.z+test.requestedShift.z};
        test.pendingCue=motionCue;test.pendingOutput=a;test.pendingEpoch=trace.setup;post=true;++test.appliedA;
    }else{
        // Use identical quaternion for both native calls in the same epoch.
        if(test.matrixEpoch!=trace.setup){++test.rejected;stopTest("combined output epoch mismatch");return b;}
        scratch=test.scratchA;
        ++test.appliedB;test.expectedAt=now;test.frameCue=test.pendingCue;
        test.originalForward=f0;test.expectedForward=forward(scratch);
        test.originalUp=u0;test.expectedUp=up(scratch);test.expectedSetup=trace.setup;
        test.appliedStage=test.stage;test.appliedRound=test.round;
        test.appliedYaw=test.yaw;test.appliedPitch=test.pitch;test.appliedRoll=test.roll;
        test.expectedPos=p;
    }
    return reinterpret_cast<uintptr_t>(scratch.data());
}
void render(void* owner){
    if(!active.load()||!armed.load())return;
    resetThreadSession();
    const auto frame=frames.fetch_add(1,std::memory_order_relaxed)+1;
    auto now=millis(),prev=lastSample.load(std::memory_order_relaxed);
    const bool take=active.load()&&now-prev>=2500&&lastSample.compare_exchange_strong(prev,now);
    Sample before;
    const bool testing=active.load()&&armed.load()&&!testFinished.load();
    if(take||testing)before=sample(owner);
    if(take&&test.expectedAt&&test.expectedSetup==trace.setup&&now>=test.expectedAt&&now-test.expectedAt<250&&before.basis){
        log("Cinematic PoC readback round=%d stage=%d A=%llu B=%llu yaw=%.2f pitch=%.2f roll=%.2f forward_dot_original=%.5f forward_dot_expected=%.5f up_dot_original=%.5f up_dot_expected=%.5f pos_error=%.3f",
            test.appliedRound+1,test.appliedStage,(unsigned long long)test.appliedA,(unsigned long long)test.appliedB,test.appliedYaw*57.2957795f,test.appliedPitch*57.2957795f,test.appliedRoll*57.2957795f,dot(before.f,test.originalForward),dot(before.f,test.expectedForward),dot(before.u,test.originalUp),dot(before.u,test.expectedUp),dist(before.pos,test.expectedPos));
    }
    if(take&&before.ok&&test.matrixEpoch==trace.setup&&test.expectedSetup==trace.setup){
        Mat view{};Vec secondary{};
        const bool viewOk=readAt(before.rp+0xeb8,view)&&std::all_of(view.begin(),view.end(),[](float x){return std::isfinite(x);});
        const bool second=readAt(before.rp+0x628,secondary)&&sane(secondary);
        const Vec right=cross(test.expectedForward,test.expectedUp);
        const Vec expectedView{-dot(right,test.matrixShift),-dot(test.expectedUp,test.matrixShift),dot(test.expectedForward,test.matrixShift)};
        const float viewError=viewOk?dist({view[12],view[13],view[14]},expectedView):-1.f;
        if(test.stage==3){
            ++test.coherenceSamples;
            if(viewOk)test.maxViewError=std::max(test.maxViewError,viewError);
            const bool consistent=viewOk&&second&&before.basis&&viewError<.035f&&dist(before.pos,test.expectedPos)<.035f&&dist(secondary,test.expectedPos)<.035f&&dot(before.f,test.expectedForward)>.995f&&dot(before.u,test.expectedUp)>.995f;
            test.coherenceFaults=consistent?0:test.coherenceFaults+1;
            if(test.coherenceFaults>=2){log("render coherence mismatch consecutive=%u samples=%u; native culling unchanged",test.coherenceFaults,test.coherenceSamples);leaveCinematic("render matrix readback mismatch",now);}
        }
        log("Cinematic PoC matrix readback round=%d stage=%d applied=%llu injected=%.4f,%.4f,%.4f view_valid=%d view_translation=%.4f,%.4f,%.4f primary_source_error=%.5f secondary_source_error=%.5f view_translation_error=%.5f",
            test.appliedRound+1,test.appliedStage,(unsigned long long)test.matrixApplied,test.matrixShift.x,test.matrixShift.y,test.matrixShift.z,int(viewOk),view[12],view[13],view[14],dist(before.pos,test.expectedPos),second?dist(secondary,test.expectedPos):-1.f,viewError);
    }
    if(take&&positionCodeVerified&&before.ok&&positionInputSetup==trace.setup&&trace.setupOwner==before.rp){
        Vec secondary{};
        const bool ok=readAt(before.rp+0x628,secondary)&&sane(secondary);
        log("position evidence source_component+0x40=%.3f,%.3f,%.3f renderer+0x61c_error=%.5f secondary+0x628_valid=%d secondary=%.3f,%.3f,%.3f secondary_delta=%.5f",
            positionInput.x,positionInput.y,positionInput.z,dist(positionInput,before.pos),int(ok),secondary.x,secondary.y,secondary.z,ok?dist(secondary,before.pos):-1.f);
    }
    if(testing)advanceTest(before,now);
    if(take&&testing&&(requested.load()||studioWanted.load()||test.studio)){
        log("custom camera round=%d stage=%d original_mode=%d native_mode=%d force=%d forced_calls=%llu hand_skipped=%llu player=%.3f,%.3f,%.3f focus=%.3f,%.3f,%.3f desired=%.3f,%.3f,%.3f blend=%.3f",
            test.round+1,test.stage,test.originalMode,nativePerspective.load(),int(forceAllowed()),(unsigned long long)forcedCalls.load(),(unsigned long long)handSkipped.load(),
            test.player.pos.x,test.player.pos.y,test.player.pos.z,test.orbitAnchor.x,test.orbitAnchor.y,test.orbitAnchor.z,test.orbitDesired.x,test.orbitDesired.y,test.orbitDesired.z,test.orbitBlend);
    }
}
bool entryBoundary(const Image& im,uintptr_t rva){
    const auto at=im.base+rva-4;
    if(!im.contains(at,4,PF_R|PF_X))return false;
    uint32_t w;std::memcpy(&w,reinterpret_cast<const void*>(at),4);
    // Previous instruction is RET, an unconditional B, or a padding NOP.
    return w==0xd65f03c0u||(w&0xfc000000u)==0x14000000u||w==0xd503201fu;
}
bool installProbe(const Image& im,uintptr_t rva,std::string_view sig,void* detour,void** originalSlot,void*& targetSlot,const char* name){
    const bool exact=verify(im,rva,sig);
    // Dev3 found 15 direct BL references. Require the exact observed predecessor
    // RET + BL and both known in-Setup call sites, not a broad boundary bypass.
    const bool knownTransform=cameraNative&&rva==cameraNative->transform&&
        verify(im,rva-8,cameraNative->transformPredecessor)&&
        verify(im,cameraNative->setup+0x134,cameraNative->callerA)&&
        verify(im,cameraNative->setup+0x3a0,cameraNative->callerB);
    const bool boundary=entryBoundary(im,rva)||knownTransform;
    log("probe %s rva=0x%llx exact=%d boundary=%d",name,(unsigned long long)rva,int(exact),int(boundary));
    if(!exact||!boundary)return false;
    auto* at=reinterpret_cast<void*>(im.base+rva);
    int rc=pl::memory::hook(at,detour,originalSlot);
    if(rc==0&&*originalSlot){targetSlot=at;log("probe %s installed; entry observation only",name);return true;}
    if(rc==0)pl::memory::unhook(at,detour);
    log("probe %s rejected rc=%d original=%d",name,rc,int(*originalSlot!=nullptr));
    return false;
}

std::mutex lifecycleMutex;
std::thread fadeWorker;bool fadeRegistered=false;
void syncArmed(){const bool on=runtime.load()&&exactIdentity.load()&&ready.load()&&(requested.load()||beatRequested.load()||studioWanted.load()||fresh(studioExit.load(),millis(),lyra_studio::exitMs+160))&&active.load();if(armed.exchange(on)!=on){acknowledgedInput=lastInput.load();drawnLyricVisibility=0;clearTrack();forceThird=false;fadeAlpha=0;letterboxAmount=0;playerHeartbeat=0;renderHeartbeat=0;lastForcedAt=0;testFinished=false;++sessionGeneration;}}
}
namespace lyra_camera {
void configureLog(std::string path){std::lock_guard lock(logMutex);reportPath=std::move(path);}
void configureOwner(std::string id){std::lock_guard lock(lifecycleMutex);ownerModId=std::move(id);}
void configureIdentity(bool exact){exactIdentity=exact;if(!exact){studioCancel();beatRequested=false;if(requested.exchange(false))clearCue();syncArmed();}}
bool compatible(){return exactIdentity.load();}
const char* status(){
 if(!available())return cameraStatus.load();
 const int cur=diagBarCurrentPct.load(),tgt=diagBarTargetPct.load();
 if(cur<=0)return "Ready";
 thread_local char buf[96];
 snprintf(buf,sizeof(buf),"Ready · letterbox %.1f%%→%.1f%%",cur*.01f,tgt*.01f);
 return buf;
}
void letterboxDiagnostics(int& currentPctX100,int& targetPctX100){currentPctX100=diagBarCurrentPct.load();targetPctX100=diagBarTargetPct.load();}
bool available(){return exactIdentity.load()&&ready.load()&&active.load();}
bool cameraNeeded(){return requested.load()||beatRequested.load()||studioWanted.load()||fresh(studioExit.load(),millis(),lyra_studio::exitMs+160);}
bool studioRequest(bool on){
 if(on){
  if(!available())return false;
  if(testFinished.load()){studioState=4;return false;}
  if(studioWanted.load()&&studioState.load()<3)return true;
  studioExit=0;studioProofAt=0;studioRequestAt=millis();studioState=1;studioTurn=0;studioZoom=0;studioWanted=true;studioSpin=true;syncArmed();return true;
 }
 if(studioWanted.load()){studioExit=millis();studioWanted=false;}
 return true;
}
void studioCancel(){studioWanted=false;studioExit=0;studioProofAt=0;studioTurn=0;studioState=0;if(studioOwned.exchange(false)){forceThird=false;++sessionGeneration;}syncArmed();}
void studioOrbit(bool on){studioSpin=on;}
void studioRotate(int degrees){if(studioWanted.load()){int old=studioTurn.load();while(!studioTurn.compare_exchange_weak(old,std::clamp(old+std::clamp(degrees,-45,45),-120,120))){} }}
void studioZoomLevel(int level){studioZoom=std::clamp(level,-1,1);}
void studioAspect(float aspect){if(std::isfinite(aspect))studioRatio=std::clamp(aspect,.55f,3.f);}
int studioStatus(){
 const auto now=millis();int status=studioState.load();
 if(status==4)return 4;
 if(!studioWanted.load())return 0;
 if(testFinished.load())return 4;
 if(status==1&&!fresh(studioRequestAt.load(),now,6500)){studioState.compare_exchange_strong(status,3);return studioState.load();}
 if(status==2&&!fresh(studioProofAt.load(),now,500)){int live=2;if(studioState.compare_exchange_strong(live,1))studioRequestAt=now;return studioState.load();}
 return status;
}
void requestManual(){if(available()&&requested.load()&&cineManual.load())manualRequest=millis();}
bool set(std::string_view key,int value){
 if(key=="cineEnabled"){const bool on=exactIdentity.load()&&value!=0;const bool was=requested.exchange(on);if(!on){manualRequest=0;if(was&&!beatRequested.load())clearCue();}syncArmed();return true;}
 if(key=="cineGameplayBeat"){const bool on=exactIdentity.load()&&value!=0;const bool was=beatRequested.exchange(on);if(!on&&was&&!requested.load())clearCue();syncArmed();return true;}
 if(key=="cineGameplayBeatStrength"){cineGameplayBeatStrength=std::clamp(value,0,100);return true;}
 if(key=="cineGameplayBeatReduced"){cineGameplayBeatReduced=std::clamp(value,0,1);return true;}
 if(key=="cineDelay"){cineDelay=std::clamp(value,10,180);return true;}
 if(key=="cineStyle"){cineStyle=std::clamp(value,0,4);return true;}
 if(key=="cineMoodStyle"){cineMoodStyle=std::clamp(value,0,5);return true;}
 if(key=="cinePredictBeat"){cinePredictBeat=std::clamp(value,0,1);return true;}
 if(key=="cineOrchestrate"){cineOrchestrate=std::clamp(value,0,1);return true;}
 if(key=="cineSmartType"){cineSmartType=std::clamp(value,0,1);return true;}
 if(key=="cineSpeed"){cineSpeed=std::clamp(value,50,200);return true;}
 if(key=="cineSmoothing"){cineSmoothing=std::clamp(value,0,100);return true;}
 if(key=="cinePlacement"){cinePlacement=std::clamp(value,0,4);return true;}
 if(key=="cineWorldChance"){cineWorldChance=std::clamp(value,0,100);return true;}
 if(key=="cineSpatialSpread"){cineSpatialSpread=std::clamp(value,50,150);return true;}
 if(key=="cineComposeSmooth"){cineComposeSmooth=std::clamp(value,0,100);return true;}
 if(key=="cineAware"){cineAware=std::clamp(value,0,1);return true;}
 if(key=="cineAudioAware"){cineAudioAware=std::clamp(value,0,1);return true;}
 if(key=="cineSmartTiming"){cineSmartTiming=std::clamp(value,0,1);return true;}
 if(key=="cineDynamics"){cineDynamics=std::clamp(value,0,100);return true;}
 if(key=="cineDirector"){cineDirector=std::clamp(value,0,1);return true;}
 if(key=="cineTypeFlyby"){cineTypeFlyby=std::clamp(value,0,1);return true;}
 if(key=="cineTypography"){cineTypography=std::clamp(value,0,1);return true;}
 if(key=="cineTypeSpatial"){cineTypeSpatial=std::clamp(value,0,1);return true;}
 if(key=="cineTypeMotion"){cineTypeMotion=std::clamp(value,0,100);return true;}
 if(key=="cineTypeProtect"){cineTypeProtect=std::clamp(value,0,1);return true;}
 if(key=="cineDynamicBars"){cineDynamicBars=std::clamp(value,0,1);return true;}
 if(key=="cineInstrumentDirector"){cineInstrumentDirector=std::clamp(value,0,1);return true;}
 if(key=="cineVisualSync"){cineVisualSync=std::clamp(value,0,1);return true;}
 if(key=="cineAdaptiveComposition"){cineAdaptiveComposition=std::clamp(value,0,1);return true;}
 if(key=="cineFx"){cineFx=std::clamp(value,0,1);return true;}
 if(key=="cineFxScale"){cineFxScale=std::clamp(value,0,1);return true;}
 if(key=="cineFxIntensity"){cineFxIntensity=std::clamp(value,0,200);return true;}
 if(key=="cineInstrumentIntensity"){cineInstrumentIntensity=std::clamp(value,0,200);return true;}
 if(key=="cineBeatMotion"){cineBeatMotion=std::clamp(value,0,100);return true;}
 if(key=="cineProcedural"){cineProcedural=std::clamp(value,0,1);return true;}
 if(key=="cineVariation"){cineVariation=std::clamp(value,0,100);return true;}
 if(key=="cineRhythmRoll"){cineRhythmRoll=std::clamp(value,0,100);return true;}
 if(key=="cineBassImpact"){cineBassImpact=std::clamp(value,0,100);return true;}
 if(key=="cineBeatSway"){cineBeatSway=std::clamp(value,0,100);return true;}
 if(key=="cineContinuity"){cineContinuity=std::clamp(value,0,1);return true;}
 if(key=="cinePredictAim"){cinePredictAim=std::clamp(value,0,1);return true;}
 if(key=="cineManual"){cineManual=std::clamp(value,0,1);if(!cineManual.load())manualRequest=0;return true;}
 if(key=="cineBeatDelay"){cineBeatDelay=std::clamp(value,0,500);return true;}
 if(key=="cineEnvironmentAware"){cineEnvironmentAware=std::clamp(value,0,1);return true;}
 if(key=="cineRollStrength"){cineRollStrength=std::clamp(value,0,100);return true;}
 if(key=="cineLetterLyrics"){cineLetterLyrics=std::clamp(value,0,1);return true;}
 if(key=="cineLetterSize"){cineLetterSize=std::clamp(value,50,150);return true;}
 if(key=="cineLetterRoman"){cineLetterRoman=std::clamp(value,40,100);return true;}
 if(key=="cineLetterKaraoke"){cineLetterKaraoke=std::clamp(value,0,1);return true;}
 if(key=="cineLetterOpacity"){cineLetterOpacity=std::clamp(value,20,100);return true;}
 if(key=="cineLetterDuration"){cineLetterDuration=std::clamp(value,0,1);return true;}
 if(key=="cineBarBreath"){cineBarBreath=std::clamp(value,0,1);return true;}
 if(key=="cineTransitionMs"){cineTransitionMs=std::clamp(value,400,5000);return true;}
 if(key=="cineDuration"){cineDuration=std::clamp(value,8,60);return true;}
 if(key=="cineMusicOnly"){cineMusicOnly=std::clamp(value,0,1);return true;}
 if(key=="cineResume"){cineResume=std::clamp(value,0,1);return true;}
 if(key=="cineFade"){cineFade=std::clamp(value,0,1);return true;}
 if(key=="cineBars"){cineBars=std::clamp(value,0,1);return true;}
 if(key=="cineBarSize"){cineBarSize=std::clamp(value,3,15);return true;}
 if(key=="cineFadeMs"){cineFadeMs=std::clamp(value,300,2000);return true;}
 if(key=="cineRadius"){cineRadius=std::clamp(value,25,50);return true;}
 if(key=="cineHeight"){cineHeight=std::clamp(value,-3,30);return true;}
 if(key=="cineRoll"){cineRoll=std::clamp(value,0,1);return true;}
 if(key=="cineComposition"){cineComposition=std::clamp(value,0,3);return true;}
 if(key=="cineLyrics"){cineLyrics=std::clamp(value,0,1);return true;}
 if(key=="cineLyricSize"){cineLyricSize=std::clamp(value,50,1000);return true;}
 if(key=="cineLyricAdaptive"){cineLyricAdaptive=std::clamp(value,0,1);return true;}
 if(key=="cineLyricTarget"){cineLyricTarget=std::clamp(value,2,12);return true;}
 if(key=="cineLyricLens"){cineLyricLens=std::clamp(value,45,110);return true;}
 if(key=="cineTrackStyle"){cineTrackStyle=std::clamp(value,0,2);return true;}
 if(key=="cineTrackTransition"){cineTrackTransition=std::clamp(value,0,1);return true;}
 if(key=="cineTrackDuration"){cineTrackDuration=std::clamp(value,1000,6000);return true;}
 if(key=="cineTrackCover"){cineTrackCover=std::clamp(value,50,150);return true;}
 if(key=="cineTrackAmbient"){cineTrackAmbient=std::clamp(value,0,100);return true;}
 if(key=="cineHideHud"){cineHideHud=std::clamp(value,0,1);return true;}
 return false;
}
int get(std::string_view key){if(key=="cineEnabled")return exactIdentity.load()&&requested.load();
 if(key=="cineGameplayBeat")return exactIdentity.load()&&beatRequested.load();
 if(key=="cineGameplayBeatStrength")return cineGameplayBeatStrength.load();
 if(key=="cineGameplayBeatReduced")return cineGameplayBeatReduced.load();
 if(key=="cineDelay")return cineDelay.load();
 if(key=="cineStyle")return cineStyle.load();
 if(key=="cineMoodStyle")return cineMoodStyle.load();
 if(key=="cinePredictBeat")return cinePredictBeat.load();
 if(key=="cineOrchestrate")return cineOrchestrate.load();
 if(key=="cineSmartType")return cineSmartType.load();
 if(key=="cineSpeed")return cineSpeed.load();
 if(key=="cineSmoothing")return cineSmoothing.load();
 if(key=="cinePlacement")return cinePlacement.load();
 if(key=="cineWorldChance")return cineWorldChance.load();
 if(key=="cineSpatialSpread")return cineSpatialSpread.load();
 if(key=="cineComposeSmooth")return cineComposeSmooth.load();
 if(key=="cineAware")return cineAware.load();
 if(key=="cineAudioAware")return cineAudioAware.load();
 if(key=="cineSmartTiming")return cineSmartTiming.load();
 if(key=="cineDynamics")return cineDynamics.load();
 if(key=="cineDirector")return cineDirector.load();
 if(key=="cineTypeFlyby")return cineTypeFlyby.load();
 if(key=="cineTypography")return cineTypography.load();
 if(key=="cineTypeSpatial")return cineTypeSpatial.load();
 if(key=="cineTypeMotion")return cineTypeMotion.load();
 if(key=="cineTypeProtect")return cineTypeProtect.load();
 if(key=="cineDynamicBars")return cineDynamicBars.load();
 if(key=="cineInstrumentDirector")return cineInstrumentDirector.load();
 if(key=="cineVisualSync")return cineVisualSync.load();
 if(key=="cineAdaptiveComposition")return cineAdaptiveComposition.load();
 if(key=="cineFx")return cineFx.load();
 if(key=="cineFxScale")return cineFxScale.load();
 if(key=="cineFxIntensity")return cineFxIntensity.load();
 if(key=="cineInstrumentIntensity")return cineInstrumentIntensity.load();
 if(key=="cineBeatMotion")return cineBeatMotion.load();
 if(key=="cineProcedural")return cineProcedural.load();
 if(key=="cineVariation")return cineVariation.load();
 if(key=="cineRhythmRoll")return cineRhythmRoll.load();
 if(key=="cineBassImpact")return cineBassImpact.load();
 if(key=="cineBeatSway")return cineBeatSway.load();
 if(key=="cineContinuity")return cineContinuity.load();
 if(key=="cinePredictAim")return cinePredictAim.load();
 if(key=="cineManual")return cineManual.load();
 if(key=="cineBeatDelay")return cineBeatDelay.load();
 if(key=="cineEnvironmentAware")return cineEnvironmentAware.load();
 if(key=="cineRollStrength")return cineRollStrength.load();
 if(key=="cineLetterLyrics")return cineLetterLyrics.load();
 if(key=="cineLetterSize")return cineLetterSize.load();
 if(key=="cineLetterRoman")return cineLetterRoman.load();
 if(key=="cineLetterKaraoke")return cineLetterKaraoke.load();
 if(key=="cineLetterOpacity")return cineLetterOpacity.load();
 if(key=="cineLetterDuration")return cineLetterDuration.load();
 if(key=="cineBarBreath")return cineBarBreath.load();
 if(key=="cineTransitionMs")return cineTransitionMs.load();
 if(key=="cineDuration")return cineDuration.load();
 if(key=="cineMusicOnly")return cineMusicOnly.load();
 if(key=="cineResume")return cineResume.load();
 if(key=="cineFade")return cineFade.load();
 if(key=="cineBars")return cineBars.load();
 if(key=="cineBarSize")return cineBarSize.load();
 if(key=="cineFadeMs")return cineFadeMs.load();
 if(key=="cineRadius")return cineRadius.load();
 if(key=="cineHeight")return cineHeight.load();
 if(key=="cineRoll")return cineRoll.load();
 if(key=="cineComposition")return cineComposition.load();
 if(key=="cineLyrics")return cineLyrics.load();
 if(key=="cineLyricSize")return cineLyricSize.load();
 if(key=="cineLyricAdaptive")return cineLyricAdaptive.load();
 if(key=="cineLyricTarget")return cineLyricTarget.load();
 if(key=="cineLyricLens")return cineLyricLens.load();
 if(key=="cineTrackStyle")return cineTrackStyle.load();
 if(key=="cineTrackTransition")return cineTrackTransition.load();
 if(key=="cineTrackDuration")return cineTrackDuration.load();
 if(key=="cineTrackCover")return cineTrackCover.load();
 if(key=="cineTrackAmbient")return cineTrackAmbient.load();
 if(key=="cineHideHud")return cineHideHud.load();
 return 0;
}
void runtimeStart(){std::lock_guard lock(lifecycleMutex);runtime=true;if(!exactIdentity.load()||fadeRegistered)return;
 {std::lock_guard logs(logMutex);if(!reportPath.empty()&&!report)report=fopen(reportPath.c_str(),"w");}
 fadeRegistered=pl::modmenu::ModuleBuilder(std::string(FadeModule),"Cinematic overlay").modId(ownerModId).defaultEnabled(true).hideInHudEditor().registerModule();
 log("cinematic overlay registration=%d",int(fadeRegistered));
 if(!fadeRegistered)cameraStatus="Overlay registration failed; restart game";
 if(fadeRegistered){
                fadeWorker=std::thread([]{
                    int previous=-1,previousBars=-1,previousTrack=-1;uint64_t previousTrackRevision=0;float oldW=0,oldH=0;
                    uint64_t previousRevision=0;bool previousFresh=false;std::array<int,6> previousSettings{};
                    // Beta13 dynamic letterbox: slow easer over a song-driven
                    // target (LetterboxLayout.hpp). Seeded at the full base
                    // size whenever not live, so AFK entry animates from full
                    // bars to the dynamic target, synced with letterboxAmount.
                    lyra_letterbox::BarEaser barEaser;uint64_t barAt=0;lyra_cine_type::Director barDirector;
                    float breathSmooth=0.f,progressSmooth=-1.f;int previousDurationBucket=-2;
                    lyra_camera::TrackCard cachedTrack;int previousTrackStyle=-1,previousTrackCover=-1,previousTrackAmbient=-1;
                    // Letterbox lyric animation state: identity (line/line2/reading)
                    // changes drive enter/exit; karaoke sung-prefix updates do not.
                    lyra_camera::LetterCue displayedLetter,exitingLetter;bool hasExiting=false;
                    uint64_t seenRevision=0,enterAt=0,exitAt=0,titleAt=0;int previousPulse=-1;bool previousUltra=false,previousTitle=false;
                    std::string retainedTitle;float retainedTitleWidth=1.f;
                    std::array<uint32_t,3> cardPalette{},paletteFrom{},paletteTarget{};float paletteMs=400.f;bool paletteReady=false;
                    while(runtime.load()){
                        const auto size=pl::modmenu::getHudSurfaceSize();
                        overlayReady=size.width>0&&size.height>0&&std::isfinite(size.width)&&std::isfinite(size.height);
                        const auto now=millis();
                        const bool live=armed.load()&&(requested.load()||studioWanted.load()||studioOwned.load()||letterboxAmount.load()>0||fadeAlpha.load()>0)&&!uiBlocked.load()&&!testFinished.load()&&fresh(renderHeartbeat.load(),now,PresentationGraceMs)&&overlayReady.load();
                        const int alpha=live&&cineFade.load()?std::clamp(fadeAlpha.load(),0,255):0;
                        const float barDt=barAt&&now>=barAt?float(std::min<uint64_t>(now-barAt,100)):0.f;barAt=now;
                        const auto barCue=live?currentCue(now):lyra_cine_smart::Cue{};
                        const auto barDirection=barDirector.update(barCue,barDt,!live);
                        const int cardAlpha=live?int(transitionAlpha(now)*255.f):0;
                        const auto cardRevision=trackRevision.load();const int cardStyle=cineTrackStyle.load(),cardCover=cineTrackCover.load(),cardAmbient=cineTrackAmbient.load();
                        if(cardAlpha>0&&(cardRevision!=previousTrackRevision||previousTrack<=0)){
                            std::lock_guard lock(trackMutex);cachedTrack=trackCard;
                            if(!paletteReady){cardPalette=paletteFrom=paletteTarget=cachedTrack.palette;paletteMs=400.f;paletteReady=true;}
                            else if(paletteTarget!=cachedTrack.palette){paletteFrom=cardPalette;paletteTarget=cachedTrack.palette;paletteMs=0.f;}
                        }
                        const auto oldPalette=cardPalette;
                        if(paletteReady&&paletteMs<400.f){ // keep blending after the card so karaoke/duration accents settle
                            paletteMs=std::min(400.f,paletteMs+barDt);const float t=paletteMs/400.f;
                            for(size_t i=0;i<cardPalette.size();++i)cardPalette[i]=lyra_cine_adaptive::blendRgb(paletteFrom[i],paletteTarget[i],t*t*(3.f-2.f*t));
                        }
                        // Ultra = globalVisualQuality==4, published to this TU via
                        // setVisualBudget(globalVisualQuality, pressure) in LeviMusic.
                        const bool ultra=cameraQuality.load()==4;
                        if(cardAlpha>0&&!cachedTrack.title.empty()){retainedTitle=cachedTrack.title;retainedTitleWidth=cachedTrack.titleWidth;}
                        if(cardAlpha==0&&previousTrack>0&&!retainedTitle.empty())titleAt=now;
                        const bool wasLyrics=letterboxVisible.load();
                        const auto revision=letterRevision.load();
                        // Freshness without the bar gate: letter state must
                        // update (and stale text exit) even while bars are
                        // still growing/shrinking with letterboxAmount.
                        const bool freshLetter=live&&cineLetterLyrics.load()&&barCue.hudLyrics&&fresh(letterStamp.load(),now,750)&&playingMusic.load();
                        const auto hasText=[](const lyra_camera::LetterCue& c){return !c.line.empty()||!c.line2.empty()||!c.reading.empty();};
                        if(revision!=seenRevision){
                            seenRevision=revision;lyra_camera::LetterCue incoming;
                            {std::lock_guard lock(cueMutex);incoming=letterCue;}
                            const auto identity=[](const lyra_camera::LetterCue& c){return c.line+'\x1f'+c.line2+'\x1f'+c.reading;};
                            if(identity(incoming)!=identity(displayedLetter)){
                                if(hasText(displayedLetter)){exitingLetter=displayedLetter;hasExiting=true;exitAt=now;}
                                displayedLetter=std::move(incoming);enterAt=now;
                            }else displayedLetter=std::move(incoming);
                        }
                        // Long instrumental / pause: publisher sends an empty
                        // letter (identity change above) or the stamp goes
                        // stale -- either way the old line exits and is gone,
                        // never stale text over narrow bars.
                        if(!freshLetter&&hasText(displayedLetter)&&!fresh(letterStamp.load(),now,750)){
                            exitingLetter=displayedLetter;hasExiting=true;exitAt=now;displayedLetter={};
                        }
                        if(hasExiting&&now>=exitAt&&float(now-exitAt)>=lyra_letterbox::ExitMs){hasExiting=false;exitingLetter={};}
                        const bool hasCurrent=freshLetter&&hasText(displayedLetter);
                        // Fixed lyric layout (height + settings only) also
                        // yields the minimum bar height that contains it.
                        auto lyricInput=[&](const lyra_camera::LetterCue& c){
                            lyra_letterbox::LyricInput li;
                            li.width=size.width;li.height=size.height;
                            li.split=!c.line2.empty();li.reading=!c.reading.empty();
                            li.letterSize=cineLetterSize.load();li.romanSize=cineLetterRoman.load();
                            li.lineWidth=c.width;li.line2Width=c.width2;li.readingWidth=c.readingWidth;
                            return li;
                        };
                        float needPct=0.f;
                        if(hasCurrent)needPct=std::max(needPct,lyra_letterbox::lyricLayout(lyricInput(displayedLetter)).needPx/size.height*100.f);
                        if(hasExiting)needPct=std::max(needPct,lyra_letterbox::lyricLayout(lyricInput(exitingLetter)).needPx/size.height*100.f);
                        // Dynamic target: instrumental/quiet narrow,
                        // vocal/chorus wide, split+romanization slightly
                        // wider, short single line slimmer (pure logic in
                        // LetterboxLayout.hpp). Easer is slow + rate-capped.
                        lyra_letterbox::BarInput barIn;
                        barIn.basePct=float(cineBarSize.load());
                        barIn.dynamic=cineDynamicBars.load()!=0;
                        barIn.hasLyric=hasCurrent||hasExiting;
                        barIn.vocal=barCue.vocal;
                        barIn.energy=barDirection.energy;barIn.density=barDirection.density;
                        barIn.textLoad=barCue.hudTextLoad;barIn.anticipation=barDirection.anticipation;
                        barIn.split=hasCurrent&&!displayedLetter.line2.empty();
                        barIn.reading=hasCurrent&&!displayedLetter.reading.empty();
                        barIn.lineWidthEm=hasCurrent?displayedLetter.width:0.f;
                        barIn.needPct=needPct;
                        const float barTargetPct=lyra_letterbox::barTargetPct(barIn);
                        const int amount=letterboxAmount.load();
                        float barPct;
                        // Not live, or bars fully closed (before AFK entry /
                        // after exit): hold the easer at full base size so
                        // entry animates full -> dynamic and exit reverses.
                        if(!live||amount<=0){barEaser.reset(barIn.basePct);barPct=barEaser.pct;breathSmooth=0.f;progressSmooth=-1.f;diagBarCurrentPct=0;diagBarTargetPct=0;}
                        else{
                            barPct=barEaser.update(barTargetPct,barDt);
                            diagBarCurrentPct=int(std::round(barPct*100.f));
                            diagBarTargetPct=int(std::round(barTargetPct*100.f));
                        }
                        const float pulse=barCue.audioValid?std::clamp(barCue.onset,0.f,1.f):0.f;
                        breathSmooth=lyra_letterbox::breathStep(breathSmooth,pulse,barDt);
                        const float breathPct=live&&amount>=1000?lyra_letterbox::breathOffsetPct(breathSmooth,cineBarBreath.load()!=0):0.f;
                        const int bars=live&&cineBars.load()?int(std::round(size.height*(barPct+breathPct)*.01f*amount*.001f)):0;
                        const bool lyricsGate=bars>=8&&cineLetterLyrics.load()&&live&&cardAlpha<96;
                        const bool cueFresh=lyricsGate&&freshLetter;
                        const bool drawCurrent=cueFresh&&hasText(displayedLetter);
                        const bool drawExiting=hasExiting&&lyricsGate;
                        const bool lyrics=drawCurrent||drawExiting;
                        const int pulseBucket=drawCurrent&&cineLetterKaraoke.load()&&displayedLetter.timed?int(pulse*12.f):-1;
                        const bool titleVisible=titleAt&&float(bars)>=lyra_letterbox::titleNeedPx(size.height)&&live&&cardAlpha==0&&!retainedTitle.empty()&&now>=titleAt&&lyra_letterbox::titleAlpha(float(now-titleAt))>0.f;
                        const bool animating=(drawCurrent&&lyra_letterbox::animating(float(now-enterAt),lyra_letterbox::EnterMs))||drawExiting||titleVisible;
                        // Duration bar: elapsed/trackDuration already ride
                        // the cue (LeviMusic publishes both); smooth the
                        // progress so the dot glides, snap on seek.
                        const bool durationWanted=live&&cineBars.load()&&cineLetterDuration.load()&&bars>=10&&cardAlpha<96&&playingMusic.load()&&barCue.trackDuration>0;
                        lyra_letterbox::DurationBar duration;
                        if(durationWanted){
                            const float wanted=float(std::clamp(barCue.elapsed,0,barCue.trackDuration))/float(barCue.trackDuration);
                            progressSmooth=lyra_letterbox::smoothProgress(progressSmooth,wanted,barDt);
                            duration=lyra_letterbox::durationBar(size.width,size.height,progressSmooth*float(barCue.trackDuration),float(barCue.trackDuration));
                        }else progressSmooth=-1.f;
                        // Redraw bucket: dot x in px, plus a pulse tick in
                        // the near-end window; -1 when hidden.
                        const int durationBucket=duration.visible?int(duration.dotX)+(duration.nearEnd>0.f?int(now/100)%2*100000:0):-1;
                        const std::array<int,6> settings{cineLetterSize.load(),cineLetterRoman.load(),cineLetterKaraoke.load(),cineLetterOpacity.load(),cineLetterDuration.load(),cineBarBreath.load()};
                        if(cardAlpha!=previousTrack||oldPalette!=cardPalette||(cardAlpha&&(cardRevision!=previousTrackRevision||cardStyle!=previousTrackStyle||cardCover!=previousTrackCover||cardAmbient!=previousTrackAmbient))||alpha!=previous||bars!=previousBars||size.width!=oldW||size.height!=oldH||lyrics!=wasLyrics||animating||titleVisible!=previousTitle||pulseBucket!=previousPulse||ultra!=previousUltra||durationBucket!=previousDurationBucket||(lyrics&&(revision!=previousRevision||cueFresh!=previousFresh||settings!=previousSettings))){
                            // Worst case: 2 solid bars + two lyric stacks
                            // (shadow/base/glow/edge per line) + title +
                            // duration bar + fade + card.
                            std::array<pl::modmenu::DrawCommand,80> commands{};
                            size_t n=0;bool hasInk=false;
                            auto rect=[&](float y,float height,uint32_t color){
                                if(n>=commands.size()||height<=0.f)return;
                                auto& command=commands[n++];command.type=pl::modmenu::DrawCommandType::RectFilled;
                                command.x=0;command.y=y;command.w=size.width;command.h=height;command.color=color;
                            };
                            auto rectXY=[&](float x,float y,float w,float h,uint32_t color,float radius=0.f){
                                if(n>=commands.size()||w<=0.f||h<=0.f)return;
                                auto& command=commands[n++];command.type=pl::modmenu::DrawCommandType::RectFilled;
                                command.x=x;command.y=y;command.w=w;command.h=h;command.x3=radius;command.color=color;
                            };
                            auto label=[&](const std::string& value,float width,float fs,float x,float y,uint32_t rgb,float a){
                                if(value.empty()||width<=0||fs<=0||a<=.004f||n>=commands.size())return;
                                auto& c=commands[n++];c.type=pl::modmenu::DrawCommandType::Text;c.x=x;c.y=y;c.size=fs;c.text=value;
                                c.color=(uint32_t(std::clamp(a,0.f,1.f)*255.f)<<24)|rgb;
                            };
                            if(bars>0){
                                // Solid black bars, hard edge: exactly two
                                // opaque black rects, no gradient, feather
                                // or album tint (Ana, Beta13).
                                for(const auto& bar:lyra_letterbox::solidBars(size.width,size.height,float(bars)))
                                    rectXY(bar.x,bar.y,bar.w,bar.h,bar.color);
                            }
                            if(titleVisible){
                                // Top bar stays clean except a small title briefly
                                // after a track-change card (only if one was seen).
                                // Fixed size/position from screen height,
                                // never tracking the moving bar height.
                                const float tf=lyra_letterbox::titleFont(size.height,retainedTitleWidth);
                                const float a=lyra_letterbox::titleAlpha(float(now-titleAt))*.85f;
                                const float x=size.height*.028f,y=lyra_letterbox::titleBaseline(size.height);
                                label(retainedTitle,retainedTitleWidth,tf,x+tf*.045f,y+tf*.055f,0x000000u,a*.55f);
                                label(retainedTitle,retainedTitleWidth,tf,x,y,0xE8EAF2u,a);
                            }
                            auto drawCue=[&](const lyra_camera::LetterCue& cue,float animAlpha,float rise01){
                                // Publisher alpha already fades line ends; lift its
                                // mid-range so it does not double-dim the enter anim.
                                const float base=std::pow(std::clamp(cue.alpha,0.f,1.f),.65f);
                                // Fixed layout: no bar height input, so
                                // size/position cannot move as bars move.
                                // Coverage only fades the lyric in/out
                                // while bars grow/shrink past it on
                                // AFK enter/exit (steady state = 1).
                                const auto li=lyricInput(cue);
                                const auto lay=lyra_letterbox::lyricLayout(li);
                                if(lay.font<=0.f)return;
                                const float opacity=base*cineLetterOpacity.load()*.01f*lyra_cine_adaptive::lyricHandoff(cardAlpha)*animAlpha*lyra_letterbox::lyricCoverage(float(bars),lay.needPx);
                                if(opacity<=.004f)return;
                                hasInk=hasInk||opacity>.025f;
                                const float rise=rise01*lay.font*.38f;
                                const bool karaoke=cineLetterKaraoke.load()&&cue.timed;
                                const uint32_t accent=lyra_letterbox::accentRgb(cardPalette[2],pulse,ultra);
                                auto line=[&](const std::string& value,const std::string& sung,float w,float sw,float baseline){
                                    const float x=(size.width-w*lay.font)*.5f,y=baseline+rise;
                                    label(value,w,lay.font,x+lay.font*.045f,y+lay.font*.055f,0x000000u,opacity*.55f); // shadow
                                    if(!karaoke){label(value,w,lay.font,x,y,0xFFFFFFu,opacity);return;}
                                    label(value,w,lay.font,x,y,0xAEB4C2u,opacity*.62f); // unsung, softer
                                    if(sung.empty())return;
                                    const float glowA=opacity*(ultra?.30f:.20f)*(1.f+pulse*(ultra?1.1f:.45f));
                                    const float g=lay.font*.035f;
                                    label(sung,sw,lay.font,x-g,y,accent,glowA);
                                    label(sung,sw,lay.font,x+g,y,accent,glowA);
                                    if(ultra){label(sung,sw,lay.font,x,y-g,accent,glowA*.8f);label(sung,sw,lay.font,x,y+g,accent,glowA*.8f);}
                                    label(sung,sw,lay.font,x+lay.font*.022f,y,accent,opacity*.38f); // softened leading edge
                                    label(sung,sw,lay.font,x,y,accent,opacity);
                                };
                                // Main lyric in the bottom bar, romanization beneath it.
                                line(cue.line,cue.sung,cue.width,cue.sungWidth,lay.lineY);
                                if(li.split)line(cue.line2,cue.sung2,cue.width2,cue.sungWidth2,lay.line2Y);
                                if(li.reading){
                                    const float x=(size.width-cue.readingWidth*lay.romanFont)*.5f,y=lay.romanY+rise;
                                    label(cue.reading,cue.readingWidth,lay.romanFont,x+lay.romanFont*.045f,y+lay.romanFont*.055f,0x000000u,opacity*.5f);
                                    label(cue.reading,cue.readingWidth,lay.romanFont,x,y,0xC9CEDAu,opacity*.78f);
                                }
                            };
                            if(drawExiting){const auto a=lyra_letterbox::exitAnim(float(now-exitAt));drawCue(exitingLetter,a.alpha,a.rise);}
                            if(drawCurrent){const auto a=lyra_letterbox::enterAnim(float(now-enterAt));drawCue(displayedLetter,a.alpha,a.rise);}
                            if(duration.visible){
                                // Thin accent progress line at the very
                                // bottom edge + position dot; last-10s
                                // cue brightens/pulses the dot subtly.
                                const float fade=float(amount)*.001f*lyra_cine_adaptive::lyricHandoff(cardAlpha);
                                const float phase=.5f+.5f*std::sin(float(now)*.00628f/1.4f);
                                const uint32_t accent=lyra_letterbox::accentRgb(cardPalette[2],pulse,ultra);
                                auto withA=[&](uint32_t rgb,float a){return (uint32_t(std::clamp(a,0.f,1.f)*255.f)<<24)|rgb;};
                                rectXY(duration.trackX,duration.trackY,duration.trackW,duration.trackH,withA(0xFFFFFFu,.20f*fade),duration.trackH*.5f);
                                rectXY(duration.trackX,duration.trackY,duration.fillW,duration.trackH,withA(accent,(.55f+.35f*duration.nearEnd*phase)*fade),duration.trackH*.5f);
                                const float dotR=duration.dotR*(1.f+.30f*duration.nearEnd*phase);
                                rectXY(duration.dotX-dotR,duration.dotY-dotR,dotR*2.f,dotR*2.f,withA(accent,(.85f+.15f*duration.nearEnd*phase)*fade),dotR);
                            }
                            if(alpha>0)rect(0,size.height,uint32_t(alpha)<<24);
                            if(cardAlpha>0){
                                const auto& card=cachedTrack;
                                const auto dark=[&](uint32_t rgb,float gain){const float k=cardStyle==2?0.f:gain*cardAmbient*.01f;return (uint32_t(cardAlpha)<<24)|(uint32_t(8+((rgb>>16)&255)*k)<<16)|(uint32_t(9+((rgb>>8)&255)*k)<<8)|uint32_t(13+(rgb&255)*k);};
                                rect(0,size.height,dark(cardPalette[0],.38f));
                                // Soft layered ambient bands use only proven draw commands.
                                for(int i=0;i<(cardStyle==2?0:4)&&n<commands.size();++i){auto& b=commands[n++];b.type=pl::modmenu::DrawCommandType::RectFilled;b.x=0;b.y=size.height*(.45f+.14f*i);b.w=size.width;b.h=size.height*.55f;b.color=(uint32_t(cardAlpha*(.08f+.035f*i))<<24)|(dark(cardPalette[1],.35f)&0xffffffu);}
                                const float envelope=float(cardAlpha)/255.f;
                                const float zoom=cardStyle==2?1.f:(cardStyle==1?.90f+.10f*envelope:.96f+.04f*envelope);
                                const auto layout=lyra_cine_smart::cardLayout(size.width,size.height,cardCover,zoom,envelope);
                                const float side=layout.side,y=layout.y;
                                if(n<commands.size()){auto& backing=commands[n++];backing.type=pl::modmenu::DrawCommandType::RectFilled;backing.x=(size.width-side)*.5f-3;backing.y=y-3;backing.w=side+6;backing.h=side+6;backing.x3=side*.09f;backing.color=dark(cardPalette[2],.65f);}
                                if(n<commands.size()){auto& image=commands[n++];image.type=pl::modmenu::DrawCommandType::Image;image.imageId=card.image.empty()?"levimusic.icon.disc-3":card.image;image.x=(size.width-side)*.5f;image.y=y;image.w=side;image.h=side;image.color=(uint32_t(cardAlpha)<<24)|0xffffffu;}
                                auto cardLabel=[&](const std::string& value,float width,float scale,float baseline,uint32_t rgb){if(value.empty()||n>=commands.size())return;auto& t=commands[n++];t.type=pl::modmenu::DrawCommandType::Text;t.size=std::min(size.height*scale,size.width*.82f/std::max(1.f,width));t.x=(size.width-width*t.size)*.5f;t.y=baseline;t.text=value;t.color=(uint32_t(cardAlpha)<<24)|rgb;};
                                cardLabel(card.title,card.titleWidth,.047f,layout.titleY,0xffffffu);
                                cardLabel(card.artist,card.artistWidth,.033f,layout.artistY,0xccccddu);
                            }
                            if(!cardAlpha&&previousTrack>0){
                                cachedTrack={};
                                // Palette/title are retained for the karaoke/duration
                                // accents and top-bar title; release finished card metadata only if
                                // the same revision is still current. Keep readiness
                                // timing for the director until the next track/session.
                                std::lock_guard lock(trackMutex);
                                if(trackRevision.load()==cardRevision&&transitionAlpha(now)<=0.f&&(trackReady.load()||!trackStart.load()||now>=trackDeadline.load()))trackCard={};
                            }
                            previousTrack=cardAlpha;previousTrackRevision=cardRevision;previousTrackStyle=cardStyle;previousTrackCover=cardCover;previousTrackAmbient=cardAmbient;
                            pl::modmenu::submitDrawCommands(FadeModule,std::span<const pl::modmenu::DrawCommand>(commands.data(),n));
                            previous=alpha;previousBars=bars;oldW=size.width;oldH=size.height;
                            previousRevision=revision;previousFresh=cueFresh;previousSettings=settings;letterboxVisible=lyrics;letterboxInk=hasInk;
                            previousPulse=pulseBucket;previousUltra=ultra;previousTitle=titleVisible;previousDurationBucket=durationBucket;
                        }
                        std::this_thread::sleep_for(std::chrono::milliseconds(live?25:(armed.load()&&(requested.load()||studioWanted.load()||studioOwned.load())?50:200)));
                    }
                    overlayReady=false;letterboxVisible=false;letterboxInk=false;pl::modmenu::submitDrawCommands(FadeModule,{});
                });

 }
 active=ready.load()&&fadeRegistered;syncArmed();
}
void prepare(){
 auto im=locate();const auto* native=cameraProfile(im.profile);if(!native)return;
 configureIdentity(true);if(!runtime.load())return;
 runtimeStart();
 std::lock_guard lock(lifecycleMutex);if(ready.load()||!runtime.load())return;
 cameraStatus="Validating native camera signatures";
 lyra_probe::ReadableMaps maps;const bool mapsOk=maps.refresh(0);if(!mapsOk){cameraStatus="Readable maps unavailable";log("camera maps unavailable");return;}
        profile=im.profile;gameBase=im.base;cameraNative=native;const bool v66=false;
        forwardOffset=v66?0x1178:lyra_26703::cameraForward;
        upOffset=v66?0x1184:lyra_26703::cameraUp;
        basisVerified=v66?verify(im,0xb7d02a8,Basis66)&&verify(im,0xb7d02bc,"77 82 11 BD 67 86 11 BD 70 8A 11 BD")&&verify(im,0xb7d02cc,"71 8E 11 BD"):
            verify(im,(native->setup+0x47c),Basis70)&&verify(im,(native->setup+0x47c)+0x14,"77 8A 11 BD 67 8E 11 BD 70 92 11 BD")&&verify(im,(native->setup+0x47c)+0x24,"71 96 11 BD");
        log("profile=%s basis_verified=%d old_setup_exact=%d old_transform_exact=%d",profile->name.data(),int(basisVerified),int(v66&&verify(im,0xB7CFDC8,Setup66)),int(v66&&verify(im,0x9C75AA8,Transform66)));
        matrixCodeVerified=!v66&&verify(im,native->setup+0x4bc,"80 08 20 1E 64 32 46 BD 67 BA 0E BD")&&
            verify(im,native->setup+0x55c,"87 02 40 BD 67 FA 0E BD 87 06 40 BD 67 FE 0E BD");
        log("matrix writer signature=%d",int(matrixCodeVerified));
        // Both caller instructions pass a stack output and component+0x30 input.
        // The transform's final RET and the audited quaternion-load pattern must match.
        inputCodeVerified=!v66&&matrixCodeVerified&&
            verify(im,native->setup+0x134,native->callerA)&&
            verify(im,native->setup+0x3a0,native->callerB)&&
            verify(im,native->transform+0x70,"20 88 40 2D 23 08 20 1E 21 08 22 1E 60 08 20 1E")&&
            verify(im,native->transform+0x1e0,"00 28 00 BD C0 03 5F D6");
        log("input caller and transform signature=%d",int(inputCodeVerified));
        // Full Dev8 runtime dump, 122 instructions through RET: no SP access,
        // calls or retained pointers. The post-call assembly wrapper is allowed
        // only for this exact leaf and the audited A caller.
        leafVerified=inputCodeVerified&&verify(im,native->transform,"28 00 80 52 E0 03 22 1E E1 03 22 1E 02 01 22 1E E3 03 22 1E 49 00 80 52 E4 03 22 1E 00 04 01 2D 00 01 22 1E E1 03 22 1E 02 0C 00 2D E2 03 22 1E E3 03 22 1E 04 00 02 2D E0 03 22 1E 04 01 22 1E 01 08 03 2D E1 03 22 1E E2 03 22 1E 03 00 04 2D E3 03 22 1E E0 03 22 1E 04 04 05 2D 04 01 22 1E 21 01 22 1E 02 0C 06 2D 00 10 07 2D 04 01 22 1E 20 88 40 2D 23 08 20 1E 21 08 22 1E 60 08 20 1E 21 08 22 1E 80 38 20 1E 00 38 21 1E 21 01 22 1E 00 00 00 BD 24 00 41 2D 22 0C 40 2D 20 08 20 1E 22 08 22 1E 00 08 24 1E 41 08 23 1E 20 28 20 1E 21 01 22 1E 00 04 00 BD 22 0C 40 2D 20 0C 40 BD 20 08 20 1E 22 08 22 1E 21 08 40 BD 1F 0C 00 B9 00 08 23 1E 41 08 21 1E 20 38 20 1E 21 01 22 1E 00 08 00 BD 24 00 41 2D 22 0C 40 2D 20 08 20 1E 22 08 22 1E 00 08 24 1E 41 08 23 1E 20 38 20 1E 21 01 22 1E 00 10 00 BD 20 00 40 BD 23 08 40 BD 22 08 20 1E 21 08 23 1E 40 08 20 1E 02 01 22 1E 21 08 23 1E 40 38 20 1E 00 38 21 1E 21 01 22 1E 00 14 00 BD 23 08 40 2D 20 0C 40 BD 20 08 20 1E 22 08 22 1E 21 08 40 BD 1F 1C 00 B9 00 08 23 1E 41 08 21 1E 20 28 20 1E 21 01 22 1E 00 18 00 BD 22 0C 40 2D 20 0C 40 BD 20 08 20 1E 22 08 22 1E 21 08 40 BD 00 08 23 1E 41 08 21 1E 20 28 20 1E 21 01 22 1E 00 20 00 BD 23 08 40 2D 20 0C 40 BD 20 08 20 1E 22 08 22 1E 21 08 40 BD 00 08 23 1E 41 08 21 1E 20 38 20 1E 21 01 22 1E 00 24 00 BD 20 08 40 2D 1F 40 03 F8 1F C0 02 F8 23 08 20 1E 21 08 22 1E 60 08 20 1E 03 01 22 1E 21 08 22 1E 08 F0 A7 52 08 3C 00 B9 60 38 20 1E 00 38 21 1E 00 28 00 BD C0 03 5F D6");
        log("full transform leaf fingerprint=%d instructions=122",int(leafVerified));
        if(!leafVerified){armed=false;log("Cinematic PoC unavailable: full leaf fingerprint mismatch");}
        // Dev6 dump: LDR D0,[X22,#0x40]; LDR S1,[X22,#0x48];
        // STR D0,[X26]; STR S1,[X19,#0x624]; X26=X19+0x61c.
        positionCodeVerified=inputCodeVerified&&verify(im,native->setup+0x27c,"C0 22 40 FD C1 4A 40 BD 40 03 00 FD 61 26 06 BD")&&verify(im,native->setup+0x7c,"7A 72 18 91")&&verify(im,native->setup+0x130,"36 21 AA 9B");
        log("native position writer signature=%d; read-only",int(positionCodeVerified));
        if(!inputCodeVerified){armed=false;log("Input PoC unavailable: exact input code not verified");}

 const bool setupCallerVerified=native->setupCaller.empty()||verify(im,native->setupReturn-20,native->setupCaller);
 if(!basisVerified||!inputCodeVerified||!leafVerified||!positionCodeVerified||!setupCallerVerified){cameraStatus="Native camera signature rejected";log("camera fingerprints rejected");return;}
            auto installExact=[&](uintptr_t rva,std::string_view sig,void* detour,void** slot,void*& dst,const char* name){
                if(!verify(im,rva,sig)){log("custom hook %s rejected: exact signature",name);return;}
                auto* at=reinterpret_cast<void*>(im.base+rva);
                const int rc=pl::memory::hook(at,detour,slot);
                if(rc==0&&*slot){dst=at;log("custom hook %s installed rva=0x%llx",name,(unsigned long long)rva);}
                else {if(rc==0)pl::memory::unhook(at,detour);log("custom hook %s failed rc=%d",name,rc);}
            };
            installExact(native->perspective,"FD 7B BF A9 FD 03 00 91 00 04 40 F9 08 00 40 F9 08 55 42 F9 00 01 3F D6 08 00 40 F9 01 DD 41 F9 FD 7B C1 A8 20 00 1F D6",reinterpret_cast<void*>(&perspective),reinterpret_cast<void**>(&originalPerspective),perspectiveTarget,"GetPerspective");
            installExact(native->hand,"FF C3 07 D1 EF 3B 15 6D ED 33 16 6D EB 2B 17 6D E9 23 18 6D FD 7B 19 A9 FC 6F 1A A9 FA 67 1B A9 F8 5F 1C A9 F6 57 1D A9 F4 4F 1E A9 FD 43 06 91 56 D0 3B D5 F7 03 03 2A F3 03 02 AA C8 16 40 F9",reinterpret_cast<void*>(&firstPersonHand),reinterpret_cast<void**>(&originalHand),handTarget,"FirstPersonHand");

 if(!perspectiveTarget||!handTarget){cameraStatus="Perspective/hand hook unavailable";return;}
 installProbe(im,native->setup,Setup70,reinterpret_cast<void*>(&finder_setup_probe),&finder_setup_origin,setupTarget,"setup70");
 installProbe(im,native->transform,Transform66,reinterpret_cast<void*>(&finder_transform_probe),&finder_transform_origin,transformTarget,"transform70");
 if(!setupTarget||!transformTarget){cameraStatus="Camera transform hook unavailable";return;}
 ready=true;active=runtime.load()&&fadeRegistered;cameraStatus=active.load()?"Ready":"Overlay unavailable";syncArmed();log("integrated exact %s camera ready",profile->name.data());
}
void observe(void* p,float x,float y,float z,float pitch,float yaw,uintptr_t world){acceptPose(p,x,y,z,pitch,yaw,world);}
void beforeRender(void* renderer){render(renderer);}
View view(){const auto now=millis();if(test.studio||!active.load()||!armed.load()||!test.expectedAt||!fresh(test.expectedAt,now,250)||test.matrixEpoch!=trace.setup||test.expectedSetup!=trace.setup||test.stage!=3)return {};
 const auto p=test.orbitDesired,f=test.expectedForward,u=test.expectedUp;return {p.x,p.y,p.z,f.x,f.y,f.z,u.x,u.y,u.z,test.scene,true,test.frameCue,cineEnvironmentAware.load()&&cineDirector.load()&&cineStyle.load()==0?lyra_cosmos_director::readObservation(cosmosObservation.load(),now).mask:0U,test.sceneProgress};}
void setPlayback(bool playing,bool blocked){const bool was=playingMusic.exchange(playing);uiBlocked=blocked;if(!blocked&&(studioWanted.load()||studioOwned.load()))studioCancel();if(!studioWanted.load()&&studioExit.load()&&!fresh(studioExit.load(),millis(),lyra_studio::exitMs+160))studioCancel();if(was&&!playing){drawnLyricVisibility=0;clearCue();++transportEpoch;}if(blocked){drawnLyricVisibility=0;clearTrack();}}
void publishEnvelopeBeat(uint64_t serial,uint64_t beatAt,float strength,uint64_t updated){envelopeBeatSerial=serial;envelopeBeatAt=beatAt;envelopeBeatStrength=std::clamp(strength,0.f,1.f);envelopeBeatUpdated=updated;}
void expectTrackChange(){const auto now=millis();std::lock_guard lock(trackMutex);if(presentationLive(now)&&forceThird.load()&&!uiBlocked.load())trackDeadline=now+1500;}
void beginTrackChange(TrackCard card){const auto now=millis();std::lock_guard lock(trackMutex);if(!presentationLive(now)||!forceThird.load()||uiBlocked.load())return;trackCard=std::move(card);trackReady=0;trackDeadline=now+12000;trackStart=now;++trackRevision;}
void finishTrackChange(){std::lock_guard lock(trackMutex);if(!trackStart.load()||trackReady.load())return;const auto now=millis();trackDeadline=now+1000;trackReady=now;++trackRevision;}
void cancelTrackChange(){if(trackStart.load()||trackDeadline.load())clearTrack();}
void notifySeek(){drawnLyricVisibility=0;clearCue();++transportEpoch;}
void updateTrackCard(TrackCard card){if(!trackStart.load()||transitionAlpha(millis())<=0.f)return;std::lock_guard lock(trackMutex);if(!trackStart.load()||transitionAlpha(millis())<=0.f||card.key!=trackCard.key)return;if(card.image==trackCard.image&&card.title==trackCard.title&&card.artist==trackCard.artist&&card.titleWidth==trackCard.titleWidth&&card.artistWidth==trackCard.artistWidth&&card.palette==trackCard.palette)return;trackCard=std::move(card);++trackRevision;}
bool trackTransitionVisible(){const auto now=millis();return presentationLive(now)&&transitionAlpha(now)>.001f;}
void targetLyrics(float x,float y,float z,float visibility){if(test.stage!=3||!armed.load()||!sane({x,y,z})||!std::isfinite(visibility))return;const auto now=millis();if(visibility<=0.f){test.lyricTargetAt=0;test.lyricVisibility=0;test.lead.reset();return;}test.lyricTarget={x,y,z};test.lyricVisibility=std::clamp(visibility,0.f,1.f);test.lyricTargetAt=now;if(cinePredictAim.load()&&cameraPressure.load()<2)test.lead.observe(x,y,z,now);else test.lead.reset();}
void publishCosmos(unsigned mask,float x,float y,float z){cosmosObservation=lyra_cosmos_director::observation(mask,{x,y,z},millis());}
void publishSpecialFocus(const SpecialFocus& focus){
 std::lock_guard lock(specialFocusMutex);
 specialFocus=focus;specialFocusAt=millis();
}
void publishLyricVisibility(float opacity){if(armed.load()&&requested.load()&&playingMusic.load()&&!uiBlocked.load())drawnLyricVisibility=lyra_cine_adaptive::visibilityStamp(opacity,millis());}
void setVisualBudget(int quality,int pressure){cameraQuality=std::clamp(quality,0,4);cameraPressure=std::clamp(pressure,0,2);}
void setCue(const lyra_cine_smart::Cue& cue,LetterCue text){std::lock_guard lock(cueMutex);if((!requested.load()&&!beatRequested.load())||!playingMusic.load())return;songCue=cue;cueAt=millis();if(!(letterCue==text)){letterCue=std::move(text);letterRevision.fetch_add(1);}letterStamp=cueAt;}
bool letterboxLyrics(){return cineBars.load()&&cineLetterLyrics.load()&&presentationLive(millis());}
void activity(){if(armed.load()){lastActivityAt=millis();lastInput.fetch_add(1,std::memory_order_acq_rel);if(trackStart.load()||trackDeadline.load())clearTrack();}}
bool hideHud(){return (cineHideHud.load()||cineBars.load()||trackTransitionVisible())&&presentationLive(millis());}
void shutdown(){std::lock_guard lock(lifecycleMutex);runtime=false;active=false;armed=false;beatRequested=false;lastActivityAt=0;studioWanted=false;studioOwned=false;studioExit=0;studioProofAt=0;studioState=0;playingMusic=false;clearCue();clearTrack();{std::lock_guard lock(specialFocusMutex);specialFocus={};specialFocusAt=0;}forceThird=false;fadeAlpha=0;letterboxAmount=0;overlayReady=false;++sessionGeneration;if(fadeWorker.joinable())fadeWorker.join();if(fadeRegistered){pl::modmenu::unregisterModule(FadeModule);fadeRegistered=false;}{std::lock_guard logs(logMutex);if(report){fclose(report);report=nullptr;}}}
bool unload(){shutdown();std::lock_guard lock(lifecycleMutex);bool ok=true;
 if(handTarget){if(pl::memory::unhook(handTarget,reinterpret_cast<void*>(&firstPersonHand)))handTarget=nullptr;else ok=false;}
 if(perspectiveTarget){if(pl::memory::unhook(perspectiveTarget,reinterpret_cast<void*>(&perspective)))perspectiveTarget=nullptr;else ok=false;}
 if(transformTarget){if(pl::memory::unhook(transformTarget,reinterpret_cast<void*>(&finder_transform_probe)))transformTarget=nullptr;else ok=false;}
 if(setupTarget){if(pl::memory::unhook(setupTarget,reinterpret_cast<void*>(&finder_setup_probe)))setupTarget=nullptr;else ok=false;}
 ready=false;return ok;}
}
extern "C" __attribute__((visibility("hidden"))) void finder_record_setup(uintptr_t a,uintptr_t,uintptr_t caller) noexcept {
    if(!active.load(std::memory_order_relaxed)||!armed.load(std::memory_order_relaxed))return;
    ++trace.setup;trace.setupAt=millis();trace.setupOwner=a;trace.setupCaller=caller;
    setupTotal.fetch_add(1,std::memory_order_relaxed);
}
struct TransformDecision {uintptr_t input,post;};
extern "C" __attribute__((visibility("hidden"))) TransformDecision finder_record_transform(uintptr_t a,uintptr_t b,uintptr_t caller) noexcept {
    if(!active.load(std::memory_order_relaxed)||!armed.load(std::memory_order_relaxed))return {b,0};
    ++trace.transform;trace.transformAt=millis();trace.transformArg0=a;trace.transformArg1=b;trace.transformCaller=caller;
    transformTotal.fetch_add(1,std::memory_order_relaxed);
    bool post=false;
    const auto input=chooseInput(a,b,caller,post);
    return {input,post?1u:0u};
}
extern "C" __attribute__((visibility("hidden"))) void finder_post_transform(uintptr_t output) noexcept {
    afterNativeTransform(output);
}
