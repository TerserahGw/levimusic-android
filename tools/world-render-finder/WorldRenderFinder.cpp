#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>
#include "CinematicScenes.hpp"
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
#include "NativeCandidate26703.hpp"
#include "NativeProbeGuard.hpp"

// Assembly probes preserve AAPCS64 arguments and tail-call the original;
// no guessed C++ prototype. Dev13 retains the validated Dev12 AFK controller with a 24-shot director and letterbox.
extern "C" {
__attribute__((visibility("hidden"))) void* finder_setup_origin=nullptr;
__attribute__((visibility("hidden"))) void* finder_transform_origin=nullptr;
void finder_setup_probe();
void finder_transform_probe();
}
namespace {
constexpr char Tag[]="AurelisWorldRenderFinder";
constexpr std::string_view Setup66="FF 03 04 D1 EE 3B 00 FD ED 33 08 6D EB 2B 09 6D E9 23 0A 6D FD 7B 0B A9 FA 67 0C A9 F8 5F 0D A9 F6 57 0E A9 F4 4F 0F A9";
constexpr std::string_view Transform66="28 00 80 52 E0 03 22 1E E1 03 22 1E 02 01 22 1E E3 03 22 1E 49 00 80 52";
constexpr std::string_view Basis66="75 7A 11 BD 72 12 43 FD 10 2A 33 1E 76 7E 11 BD";
constexpr std::string_view Basis70="75 82 11 BD 72 16 43 FD 10 2A 33 1E 76 86 11 BD";
constexpr uintptr_t Setup70Rva=0xad74c0c,Transform70Rva=0x8f5ab20;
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
void log(const char* fmt,...){
    char buf[1024];va_list args;va_start(args,fmt);vsnprintf(buf,sizeof(buf),fmt,args);va_end(args);
    __android_log_print(ANDROID_LOG_INFO,Tag,"%s",buf);
    std::lock_guard lock(logMutex);
    if(report){fprintf(report,"%s\n",buf);fflush(report);}
}
std::atomic<bool> active{false};
std::atomic<bool> armed{false},testFinished{false};
std::atomic<uint64_t> lastSample{0},frames{0};
using Render=void(*)(void*,void*,void*);
Render original=nullptr;
void* target=nullptr;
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
using TickFn=void(*)(void*);
using PerspectiveFn=int(*)(void*);
using HandFn=void(*)(void*,void*,void*,int);
TickFn originalTick=nullptr;
PerspectiveFn originalPerspective=nullptr;
HandFn originalHand=nullptr;
void* tickTarget=nullptr;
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
constexpr std::string_view FadeModule="aurelis.world.render.finder.fade";
bool fresh(uint64_t stamp,uint64_t now,uint64_t limit){return stamp&&now>=stamp&&now-stamp<=limit;}
bool forceAllowed(){
    const auto now=millis();
    return active.load()&&armed.load()&&!testFinished.load()&&forceThird.load()
        &&fresh(playerHeartbeat.load(),now,750)&&fresh(renderHeartbeat.load(),now,250);
}
void playerTick(void* player){
    if(originalTick)originalTick(player);
    if(!active.load()||!armed.load()||!player)return;
    const auto actor=reinterpret_cast<uintptr_t>(player);const auto now=millis();
    uintptr_t state=0,rotation=0,world=0,ecs=0;Vec p{};float pitch=0,yaw=0;
    const bool valid=readAt(actor+lyra_26703::stateVector,state)&&readAt(state,p)&&sane(p)&&std::abs(p.y)<4096.f
        &&readAt(actor+lyra_26703::rotation,rotation)&&readAt(rotation,pitch)&&readAt(rotation+4,yaw)
        &&std::isfinite(pitch)&&std::abs(pitch)<=180.f&&std::isfinite(yaw)
        &&readAt(actor+lyra_26703::level,world)&&world>0x10000&&readAt(actor+0x10,ecs)&&ecs>0x10000;
    std::lock_guard lock(poseMutex);
    if(!valid){pose={};playerHeartbeat=0;return;}
    if(pose.actor!=actor||pose.world!=world||!fresh(pose.stamp,now,1000)){
        pose={};pose.actor=actor;pose.world=world;pose.since=now;
    }
    pose.pos=p;pose.yaw=std::remainder(yaw,360.f);pose.pitch=pitch;pose.stamp=now;
    pose.ticks=std::min(100u,pose.ticks+1);
    playerHeartbeat=(pose.ticks>=4&&now-pose.since>=750)?now:0;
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
constexpr uint64_t IdleMs=10000,EnterMs=2600,ExitMs=650;
constexpr float Tau=6.28318530718f;
struct InputTest {
    uintptr_t owner=0;
    uint64_t start=0,lastRender=0,validFrames=0,lastSetup=0,pairSetup=0,lastReject=0;
    int stage=-1,round=-1,appliedStage=-1,appliedRound=-1;
    float yaw=0,pitch=0,roll=0,shift=0,appliedYaw=0,appliedPitch=0,appliedRoll=0;
    uintptr_t pendingOutput=0;
    uint64_t pendingEpoch=0,matrixEpoch=0,matrixApplied=0,matrixRejected=0;
    Vec matrixShift{}, requestedShift{}, anchorPos{}, anchorForward{}, anchorUp{};
    bool anchorValid=false;
    PlayerPose player{};
    Vec orbitAnchor{},orbitDesired{};
    float orbitAngle=0,orbitBlend=0;
    uint64_t forcedStart=0;
    int originalMode=-1;
    uint64_t idleSince=0,phaseSince=0,sceneSince=0,sceneMs=0;
    PlayerPose activityPose{};
    Vec rawPos{},rawForward{},rawUp{},idleCam{},idleForward{},idleUp{};
    bool rawValid=false,idleValid=false;
    int idleMode=-1,scene=-1;
    unsigned session=0;
    uint32_t randomState=0x7c39251du;
    lyra_cine::Director director{};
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
    forceThird=false;fadeAlpha=0;letterboxAmount=0;testFinished=true;test.stage=4;clearAngles();
    log("AFK fatal stop: %s A=%llu B=%llu matrix_applied=%llu matrix_rejected=%llu input_rejects=%llu; renderer position writes=0",why,(unsigned long long)test.appliedA,(unsigned long long)test.appliedB,(unsigned long long)test.matrixApplied,(unsigned long long)test.matrixRejected,(unsigned long long)test.rejected);
}
void leaveCinematic(const char* why,uint64_t now,bool fade=true){
    const bool wasActive=test.stage==1||test.stage==3;
    forceThird=false;clearAngles();test.anchorValid=false;test.expectedAt=0;test.idleValid=false;
    test.idleSince=now;test.start=0;test.phaseSince=now;
    test.stage=wasActive&&fade?4:0;
    // Give control back immediately; reveal gameplay after a short black cover.
    test.exitBars=letterboxAmount.load();
    fadeAlpha=wasActive&&fade?255:0;
    if(!wasActive||!fade)letterboxAmount=0;
    test.coherenceFaults=0;
    if(wasActive)log("AFK exit session=%u reason=%s; perspective restored; auto-resume after %llu ms",test.session,why,(unsigned long long)IdleMs);
}
uint32_t randomNext(){return lyra_cine::randomNext(test.randomState);}
float randomUnit(){return float(randomNext()%10001)/10000.f;}
void selectScene(uint64_t now){
    test.scene=test.director.next(test.randomState);
    test.sceneSince=now;test.sceneMs=18000+randomNext()%17001;
    test.sceneAzimuth=Tau*randomUnit();test.sceneDirection=(randomNext()&1)?1:-1;
    test.variation={.92f+.16f*randomUnit(),-.16f+.32f*randomUnit(),.92f+.16f*randomUnit(),Tau*randomUnit(),(randomNext()&1)?1.f:-1.f};
    log("AFK scene session=%u style=%s duration_ms=%llu direction=%d bag=%d/%d radius_scale=%.3f height_bias=%.3f",test.session,lyra_cine::names[test.scene],(unsigned long long)test.sceneMs,test.sceneDirection,test.director.cursor,lyra_cine::shotCount,test.variation.radius,test.variation.height);
}
bool poseMoved(const PlayerPose& a,const PlayerPose& b){
    return a.actor!=b.actor||a.world!=b.world||dist(a.pos,b.pos)>.035f||
        std::abs(std::remainder(a.yaw-b.yaw,360.f))>.45f||std::abs(a.pitch-b.pitch)>.45f;
}
void advanceTest(const Sample& s,uint64_t now){
    if(!armed.load()||testFinished.load()||!inputCodeVerified||!setupTarget||!transformTarget||!profile||profile->name!="1.26.70.3")return;
    {std::lock_guard lock(poseMutex);test.player=pose;}
    const bool playerOk=fresh(playerHeartbeat.load(),now,750)&&fresh(test.player.stamp,now,750)
        &&test.player.actor&&test.player.world&&dist(s.pos,test.player.pos)<12.f;
    const bool valid=playerOk&&tickTarget&&perspectiveTarget&&handTarget&&s.ok&&s.basis&&std::abs(dot(s.f,s.u))<.035f&&s.rp==trace.setupOwner&&trace.setupAt&&now>=trace.setupAt&&now-trace.setupAt<250&&trace.setupCaller==gameBase+0x9287794&&trace.setup!=test.lastSetup;
    test.lastSetup=trace.setup;
    if(!valid||(test.owner&&test.owner!=s.rp)){
        if(test.stage==1||test.stage==3)++test.pauses;
        leaveCinematic("world/owner/frame guard",now,false);
        test.validFrames=0;test.owner=0;test.lastRender=0;test.rawValid=false;
        renderHeartbeat=0;letterboxAmount=0;return;
    }
    renderHeartbeat=now;test.owner=s.rp;test.lastRender=now;test.lastPos=s.pos;
    if(test.validFrames<120){++test.validFrames;test.idleValid=false;return;}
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
            fadeAlpha=int(255.f*smooth01(float(age)/800.f));
            letterboxAmount=int(1000.f*smooth01(float(age)/800.f));
            if(!test.start&&(nativePerspective.load()!=test.idleMode||dist(test.idleCam,test.rawPos)>.065f||dot(test.idleForward,test.rawForward)<.99985f||dot(test.idleUp,test.rawUp)<.99985f)){
                leaveCinematic("camera activity during entry",now);return;
            }
            if(age>=800&&!forceThird.load()){
                if(test.start){leaveCinematic("perspective override lost during entry",now);return;}
                const int mode=nativePerspective.load();
                if(mode<0||mode>2||!perspectiveOwner.load()||!fresh(perspectiveAt.load(),now,2000)){
                    leaveCinematic("perspective getter unavailable",now);return;
                }
                test.originalMode=mode;test.forcedStart=forcedCalls.load();expectedNativeMode=mode;lastForcedAt=0;
                test.start=now;forceThird=true;
            }
            if(age>=EnterMs){
                if(!forceThird.load()||forcedCalls.load()==test.forcedStart||!fresh(lastForcedAt.load(),now,2000)){
                    leaveCinematic("perspective override not observed",now);return;
                }
                test.stage=3;test.anchorValid=false;test.orbitBlend=1;selectScene(now);
            }else return;
        }
        if(!forceThird.load()||!fresh(lastForcedAt.load(),now,2000)){
            leaveCinematic("native perspective changed or override stale",now);return;
        }
        auto age=now-test.sceneSince;
        if(age>=test.sceneMs+lyra_cine::transitionMs){
            selectScene(now);age=0;
        }
        const auto scene=lyra_cine::timeline(age,test.sceneMs);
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
        test.idleValid=false;return;
    }
    if(!test.idleValid||poseMoved(test.activityPose,test.player)||test.idleMode!=mode||
        dist(test.idleCam,test.rawPos)>.035f||dot(test.idleForward,test.rawForward)<.99996f||dot(test.idleUp,test.rawUp)<.99996f){
        test.activityPose=test.player;test.idleCam=test.rawPos;test.idleForward=test.rawForward;test.idleUp=test.rawUp;
        test.idleMode=mode;test.idleSince=now;test.idleValid=true;return;
    }
    if(now-test.idleSince>=IdleMs){
        // Do not enter a black-cut cinematic unless the overlay is registered
        // and its surface is live. Keep normal gameplay otherwise.
        if(!overlayReady.load()){test.idleSince=now;log("AFK entry postponed: fade overlay unavailable");return;}
        ++test.session;test.round=int(test.session)-1;test.stage=1;test.phaseSince=now;test.start=0;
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
    if(trace.setupOwner!=test.owner||trace.setupCaller!=gameBase+0x9287794||now<test.lastRender||now-test.lastRender>250)return;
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

uintptr_t chooseInput(uintptr_t a,uintptr_t b,uintptr_t caller,bool& post){
    resetThreadSession();
    const bool siteA=caller==gameBase+0xad74d4c;
    const bool siteB=caller==gameBase+0xad74fb8;
    if(!siteA&&!siteB)return b;
    auto& counter=siteA?setupTransformA:setupTransformB;
    const auto count=counter.fetch_add(1,std::memory_order_relaxed)+1;
    const bool eligible=active.load()&&armed.load()&&!testFinished.load()&&inputCodeVerified&&test.start&&test.owner==trace.setupOwner&&trace.setupCaller==gameBase+0x9287794;
    if(!eligible&&!armed.load()&&count!=1&&count%2400!=0&&siteA)return b;
    if(!eligible&& !armed.load() && count!=1&&count%2400!=0)return b;
    // Only seven known floats are read from game memory. The eighth in our
    // scratch buffer remains zero padding; the verified transform reads x1+0..12.
    std::array<float,7> raw{};
    const bool readable=readAt(b,raw);
    Input input{};if(readable)std::copy(raw.begin(),raw.end(),input.begin());
    const bool valid=readable&&validQuat(input);
    if(count==1||count%2400==0)log("setup input site=%c calls=%llu valid=%d q=%.5f,%.5f,%.5f,%.5f xyz=%.3f,%.3f,%.3f",siteA?'A':'B',(unsigned long long)count,int(valid),input[0],input[1],input[2],input[3],input[4],input[5],input[6]);
    if(siteA&&valid&&trace.setupCaller==gameBase+0x9287794){test.rawPos={input[4],input[5],input[6]};test.rawForward=forward(input);test.rawUp=up(input);test.rawValid=true;}
    if(siteB&&valid&&positionCodeVerified){positionInput={input[4],input[5],input[6]};positionInputSetup=trace.setup;}
    if(!eligible)return b;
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
        const auto shot=lyra_cine::path(test.scene,test.sceneProgress,test.sceneAzimuth,test.sceneDirection,test.variation);
        const float scale=lyra_cine::safeScale(dist(p,focus),std::sqrt(shot.x*shot.x+shot.y*shot.y+shot.z*shot.z));
        if(scale<=0){leaveCinematic("native camera too distant for safe cinematic",now);return b;}
        const Vec desired{focus.x+shot.x*scale,focus.y+shot.y*scale,focus.z+shot.z*scale};
        if(dist(p,desired)>9.8f){leaveCinematic("scene exceeds verified translation bounds",now);return b;}
        const float horizontal=std::max(.01f,std::hypot(shot.x,shot.z));
        const float frame=shot.framing*scale;
        const Vec aim{focus.x-desired.x+shot.z/horizontal*frame,focus.y-desired.y+shot.aimY*scale,focus.z-desired.z-shot.x/horizontal*frame};
        const auto targetQ=rotated(lookAt(input,aim),0,0,shot.roll);
        test.roll=shot.roll;
        scratch=blendQuat(input,targetQ,test.orbitBlend);
        if(!validQuat(scratch)){++test.rejected;stopTest("invalid cinematic quaternion");return b;}
        test.requestedShift={(desired.x-p.x)*test.orbitBlend,(desired.y-p.y)*test.orbitBlend,(desired.z-p.z)*test.orbitBlend};
        test.orbitDesired={p.x+test.requestedShift.x,p.y+test.requestedShift.y,p.z+test.requestedShift.z};
        test.pendingOutput=a;test.pendingEpoch=trace.setup;post=true;++test.appliedA;
    }else{
        // Use identical quaternion for both native calls in the same epoch.
        if(test.matrixEpoch!=trace.setup){++test.rejected;stopTest("combined output epoch mismatch");return b;}
        scratch=test.scratchA;
        ++test.appliedB;test.expectedAt=now;
        test.originalForward=f0;test.expectedForward=forward(scratch);
        test.originalUp=u0;test.expectedUp=up(scratch);test.expectedSetup=trace.setup;
        test.appliedStage=test.stage;test.appliedRound=test.round;
        test.appliedYaw=test.yaw;test.appliedPitch=test.pitch;test.appliedRoll=test.roll;
        test.expectedPos=p;
    }
    return reinterpret_cast<uintptr_t>(scratch.data());
}
// Dev1: renderer telemetry only. No writes to visibility, terrain, chunk state or actor.
void worldSample(const char* phase,uint64_t frame,const Sample& s){
    if(!s.ok||!basisVerified||!matrixCodeVerified||!profile||profile->name!="1.26.70.3")return;
    Vec secondary{};Mat view{},projection{};
    const bool sec=readAt(s.rp+0x628,secondary)&&sane(secondary);
    const auto allFinite=[](const Mat& m){return std::all_of(m.begin(),m.end(),[](float x){return std::isfinite(x);});};
    const bool vm=readAt(s.rp+0xeb8,view)&&allFinite(view);
    const bool pm=readAt(s.rp+0xef8,projection)&&allFinite(projection);
    PlayerPose player{};{std::lock_guard lock(poseMutex);player=pose;}
    const bool playerFresh=player.actor&&fresh(player.stamp,millis(),750);
    log("WR frame=%llu phase=%s t=%llu setup=%llu stage=%d scene=%d player_valid=%d player=%.3f,%.3f,%.3f yaw=%.2f pitch=%.2f camera=%.3f,%.3f,%.3f basis=%d forward=%.5f,%.5f,%.5f up=%.5f,%.5f,%.5f secondary_valid=%d secondary=%.3f,%.3f,%.3f desired=%.3f,%.3f,%.3f blend=%.3f",
        (unsigned long long)frame,phase,(unsigned long long)millis(),(unsigned long long)trace.setup,test.stage,test.scene,int(playerFresh),player.pos.x,player.pos.y,player.pos.z,player.yaw,player.pitch,s.pos.x,s.pos.y,s.pos.z,int(s.basis),s.f.x,s.f.y,s.f.z,s.u.x,s.u.y,s.u.z,int(sec),secondary.x,secondary.y,secondary.z,test.orbitDesired.x,test.orbitDesired.y,test.orbitDesired.z,test.orbitBlend);
    if(vm)log("WR view frame=%llu phase=%s %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g",
        (unsigned long long)frame,phase,view[0],view[1],view[2],view[3],view[4],view[5],view[6],view[7],view[8],view[9],view[10],view[11],view[12],view[13],view[14],view[15]);
    if(pm)log("WR projection frame=%llu phase=%s %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g",
        (unsigned long long)frame,phase,projection[0],projection[1],projection[2],projection[3],projection[4],projection[5],projection[6],projection[7],projection[8],projection[9],projection[10],projection[11],projection[12],projection[13],projection[14],projection[15]);
    // Adjacent words are raw candidates, not established visibility fields.
    // The range ends before the already-audited camera basis at +0x1180.
    std::array<uint32_t,12> words{};
    if(readAt(s.rp+0x1150,words))
        log("WR candidate_raw frame=%llu phase=%s offset=0x1150 %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x",
            (unsigned long long)frame,phase,words[0],words[1],words[2],words[3],words[4],words[5],words[6],words[7],words[8],words[9],words[10],words[11]);
}
void render(void* owner,void* ctx,void* arg){
    auto orig=original;if(!orig)return;
    resetThreadSession();
    const auto frame=frames.fetch_add(1,std::memory_order_relaxed)+1;
    auto now=millis(),prev=lastSample.load(std::memory_order_relaxed);
    const bool take=active.load()&&now-prev>=1000&&lastSample.compare_exchange_strong(prev,now);
    Sample before;
    const bool testing=active.load()&&armed.load()&&!testFinished.load();
    if(take||testing)before=sample(owner);
    if(take)worldSample("before",frame,before);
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
    if(take&&testing){
        log("custom camera round=%d stage=%d original_mode=%d native_mode=%d force=%d forced_calls=%llu hand_skipped=%llu player=%.3f,%.3f,%.3f focus=%.3f,%.3f,%.3f desired=%.3f,%.3f,%.3f blend=%.3f",
            test.round+1,test.stage,test.originalMode,nativePerspective.load(),int(forceAllowed()),(unsigned long long)forcedCalls.load(),(unsigned long long)handSkipped.load(),
            test.player.pos.x,test.player.pos.y,test.player.pos.z,test.orbitAnchor.x,test.orbitAnchor.y,test.orbitAnchor.z,test.orbitDesired.x,test.orbitDesired.y,test.orbitDesired.z,test.orbitBlend);
    }
    orig(owner,ctx,arg);
    if(take&&active.load()){
        const auto after=sample(owner);
        worldSample("after",frame,after);
        log("frame=%llu setup=%llu transform=%llu A=%llu B=%llu camera_ok=%d basis=%d xyz=%.3f,%.3f,%.3f forward=%.5f,%.5f,%.5f",
            (unsigned long long)frame,(unsigned long long)setupTotal.load(),(unsigned long long)transformTotal.load(),(unsigned long long)setupTransformA.load(),(unsigned long long)setupTransformB.load(),int(after.ok),int(after.basis),after.pos.x,after.pos.y,after.pos.z,after.f.x,after.f.y,after.f.z);
    }
}
// Read-only scan, 4-byte aligned AArch64 instructions; bounded and cancellable.
// Compare all occurrences, not just first match; matches are candidates only.
void scan(const Image& im,const char* name,std::string_view pattern){
    constexpr size_t chunk=1024*1024,budget=384*1024*1024;
    const size_t n=lm_world3d::patternBytes(pattern);
    if(n<4||n>128)return;
    lyra_probe::ReadableMaps maps;
    if(!maps.refresh(0)){log("scan %s skipped: /proc/self/maps unavailable",name);return;}
    std::vector<uint8_t> bytes(chunk+n);size_t scanned=0,hits=0;bool complete=true;
    // All supplied research patterns begin with a fixed hex byte.
    unsigned first=0;auto h=[](char c){return c>='A'?unsigned(c-'A'+10):unsigned(c-'0');};
    first=h(pattern[0])*16+h(pattern[1]);
    size_t expected=0,skipped=0;
    for(size_t i=0;i<im.count&&active.load();++i){
        const auto& p=im.ph[i];
        if(p.p_type!=PT_LOAD||(p.p_flags&(PF_R|PF_X))!=(PF_R|PF_X))continue;
        const uintptr_t lo=im.base+p.p_vaddr,hi=lo+p.p_memsz;
        expected+=p.p_memsz;
        for(const auto& range:maps.ranges){
            if(!range.executable||range.end<=lo||range.begin>=hi)continue;
            const auto begin=std::max(lo,range.begin),end=std::min(hi,range.end);
            for(auto at=begin;at<end&&active.load();){
                if(scanned>=budget){complete=false;break;}
                const size_t main=std::min({chunk,size_t(end-at),budget-scanned});
                const size_t len=std::min(main+n-1,size_t(end-at));
                if(!im.contains(at,len,PF_R|PF_X)||!maps.contains(at,len,true)){complete=false;skipped+=main;at+=main;continue;}
                std::memcpy(bytes.data(),reinterpret_cast<const void*>(at),len);
                scanned+=main;
                for(size_t j=0;j<main&&j+n<=len;){
                    const auto* hit=static_cast<const uint8_t*>(memchr(bytes.data()+j,int(first),main-j));
                    if(!hit)break;
                    j=size_t(hit-bytes.data());
                    if((at+j)%4==0&&j+n<=len&&lm_world3d::matchesPattern({hit,n},pattern)){
                        ++hits;
                        if(hits<=12)log("candidate %s rva=0x%llx",name,(unsigned long long)(at+j-im.base));
                    }
                    ++j;
                }
                at+=main;
            }
        }
    }
    complete=complete&&scanned==expected;
    log("coverage %s expected=%zu scanned=%zu unmapped_or_budget=%zu skipped=%zu",name,expected,scanned,expected>=scanned?expected-scanned:0,skipped);
    log("scan %s hits=%zu bytes=%zu complete=%d; candidate only",name,hits,scanned,int(complete&&active.load()));
}
// Record bounded instructions around the already audited camera basis writer.
// The nearby code is evidence, not a verified function entry.
void cameraEvidence(const Image& im,bool v66){
    const auto rva=v66?uintptr_t(0xb7d02a8):lyra_26703::cameraEvidenceRva;
    const auto pattern=v66?Basis66:Basis70;
    if(!verify(im,rva,pattern)){log("camera evidence signature rejected");return;}
    const auto start=im.base+rva-0x600;
    constexpr size_t length=0x700;
    lyra_probe::ReadableMaps maps;
    if(!im.contains(start,length,PF_R|PF_X)||!maps.refresh(0)||!maps.contains(start,length,true)){
        log("camera evidence window unavailable");return;
    }
    std::array<uint32_t,length/4> words{};
    std::memcpy(words.data(),reinterpret_cast<const void*>(start),length);
    log("camera evidence begin rva=0x%llx length=%zu; instructions only",(unsigned long long)(start-im.base),length);
    for(size_t i=0;i<words.size();i+=8){
        log("code +0x%llx %08x %08x %08x %08x %08x %08x %08x %08x",
            (unsigned long long)(start-im.base+i*4),words[i],words[i+1],words[i+2],words[i+3],words[i+4],words[i+5],words[i+6],words[i+7]);
    }
    log("camera evidence end");
}
void minsa(const Image& im,const std::filesystem::path& path,bool v66){
    if(!std::filesystem::exists(path)){log("Minsa not installed in resources; using built-in scanner");return;}
    if(sysconf(_SC_PAGESIZE)!=4096){log("Minsa skipped: supplied library has 4 KiB alignment");return;}
    // User-supplied SDK only; exact exported C++ ABI for the supplied ARM64 binary.
    void* handle=dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL);
    if(!handle){log("Minsa dlopen failed: %s",dlerror());return;}
    using Resolve=uintptr_t(*)(std::string_view,std::string_view,uint32_t);
    auto resolve=reinterpret_cast<Resolve>(dlsym(handle,"_ZN5minsa6memory16resolveSignatureENSt6__ndk117basic_string_viewIcNS1_11char_traitsIcEEEES5_NS0_4ScanE"));
    if(resolve&&active.load()){
        auto pattern=v66?Basis66:Basis70;
        auto rva=v66?uintptr_t(0xb7d02a8):lyra_26703::cameraEvidenceRva;
        auto a=resolve("libminecraftpe.so",pattern,1u);
        log("Minsa basis found=%d executable=%d audited_match=%d rva=0x%llx",int(a!=0),int(im.contains(a,pattern.size()/3+1,PF_R|PF_X)),int(a==im.base+rva&&verify(im,rva,pattern)),(unsigned long long)(a>=im.base?a-im.base:0));
    }else log("Minsa scanner export unavailable");
    dlclose(handle);
}
// Scan direct AArch64 BL call sites, without asserting the signature/ABI of the caller.
void directCallers(const Image& im){
    lyra_probe::ReadableMaps maps;
    if(!maps.refresh(0))return;
    size_t setupHits=0,transformHits=0,bytes=0;
    constexpr size_t limit=384*1024*1024;
    for(size_t i=0;i<im.count&&active.load()&&bytes<limit;++i){
        const auto& p=im.ph[i];
        if(p.p_type!=PT_LOAD||(p.p_flags&(PF_R|PF_X))!=(PF_R|PF_X))continue;
        const uintptr_t lo=im.base+uintptr_t(p.p_vaddr),hi=lo+uintptr_t(p.p_memsz);
        for(const auto& r:maps.ranges){
            if(!r.executable||r.end<=lo||r.begin>=hi)continue;
            const auto begin=(std::max(lo,r.begin)+3)&~uintptr_t(3),end=std::min(hi,r.end);
            for(auto at=begin;at+4<=end&&bytes<limit&&active.load();at+=4){
                uint32_t insn;std::memcpy(&insn,reinterpret_cast<const void*>(at),4);bytes+=4;
                if((insn&0xfc000000u)!=0x94000000u)continue;
                const int64_t delta=int64_t(int32_t(insn<<6)>>6)*4;
                const auto dst=uintptr_t(int64_t(at)+delta);
                const bool setup=dst==im.base+Setup70Rva,transform=dst==im.base+Transform70Rva;
                if(setup&&++setupHits<=32)log("direct BL setup caller_rva=0x%llx",(unsigned long long)(at-im.base));
                if(transform&&++transformHits<=32)log("direct BL transform caller_rva=0x%llx",(unsigned long long)(at-im.base));
            }
        }
    }
    log("direct BL summary setup=%zu transform=%zu scanned_bytes=%zu; indirect callers not included",setupHits,transformHits,bytes);
}
void dumpWindow(const Image& im,uintptr_t rva,const char* name,size_t before=32,size_t after=128){
    lyra_probe::ReadableMaps maps;
    auto start=im.base+rva-before;
    if(!maps.refresh(0)||!im.contains(start,before+after,PF_R|PF_X)||!maps.contains(start,before+after,true))return;
    log("window %s rva=0x%llx",name,(unsigned long long)rva);
    for(size_t i=0;i+16<=before+after;i+=16){
        uint32_t w[4];std::memcpy(w,reinterpret_cast<const void*>(start+i),sizeof(w));
        log("window code +0x%llx %08x %08x %08x %08x",(unsigned long long)(start+i-im.base),w[0],w[1],w[2],w[3]);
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
    const bool knownTransform=rva==Transform70Rva&&
        verify(im,rva-8,"C0 03 5F D6 8E CD 29 95")&&
        verify(im,0xad74d48,"76 97 87 97")&&verify(im,0xad74fb4,"DB 96 87 97");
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
class Finder {
    std::thread worker,fadeWorker;
    std::filesystem::path resource;
    std::string modId;
    bool fadeRegistered=false;
public:
    bool load(pl::mod::ModContext& c){
        std::error_code ec;std::filesystem::create_directories(c.dataDir(),ec);
        resource=c.resourceDir()/"libminsa.so";
        std::filesystem::create_directories(c.configDir(),ec);
        modId=c.id();
        std::filesystem::create_directories(c.resourceDir(),ec);
        auto path=c.dataDir()/"WorldRenderDebug.txt";
        {std::lock_guard lock(logMutex);report=fopen(path.c_str(),"w");}
        log("World Render Finder Dev1 | report=%s | optional Minsa=%s",path.c_str(),resource.c_str());
        return true;
    }
    bool enable(){
        if(active.exchange(true))return true;
        ++sessionGeneration;
        armed=true;testFinished=false;forceThird=false;perspectiveOwner=0;nativePerspective=-1;perspectiveAt=0;forcedCalls=0;handSkipped=0;lastForcedAt=0;expectedNativeMode=-1;playerHeartbeat=0;renderHeartbeat=0;fadeAlpha=0;letterboxAmount=0;overlayReady=false;
        {std::lock_guard lock(poseMutex);pose={};}
        log("AFK auto-enabled on mod enable; idle 10s; no CameraTest.txt required");
        lyra_probe::ReadableMaps maps;
        const bool mapsOk=maps.refresh(0);
        log("readable maps=%d ranges=%zu page_size=%ld; no /proc/self/mem dependency",int(mapsOk),maps.ranges.size(),sysconf(_SC_PAGESIZE));
        auto im=locate();
        if(!im.profile||im.profile->name!="1.26.70.3"){
            log("unsupported or not loaded: exact 26.70.3 only; no hook");return true;
        }
        profile=im.profile;gameBase=im.base;bool v66=profile->name=="1.26.66.1";
        forwardOffset=v66?0x1178:lyra_26703::cameraForward;
        upOffset=v66?0x1184:lyra_26703::cameraUp;
        basisVerified=v66?verify(im,0xb7d02a8,Basis66)&&verify(im,0xb7d02bc,"77 82 11 BD 67 86 11 BD 70 8A 11 BD")&&verify(im,0xb7d02cc,"71 8E 11 BD"):
            verify(im,lyra_26703::cameraEvidenceRva,Basis70)&&verify(im,lyra_26703::cameraEvidenceRva+0x14,"77 8A 11 BD 67 8E 11 BD 70 92 11 BD")&&verify(im,lyra_26703::cameraEvidenceRva+0x24,"71 96 11 BD");
        log("profile=%s basis_verified=%d old_setup_exact=%d old_transform_exact=%d",profile->name.data(),int(basisVerified),int(v66&&verify(im,0xB7CFDC8,Setup66)),int(v66&&verify(im,0x9C75AA8,Transform66)));
        matrixCodeVerified=!v66&&verify(im,0xad750c8,"80 08 20 1E 64 32 46 BD 67 BA 0E BD")&&
            verify(im,0xad75168,"87 02 40 BD 67 FA 0E BD 87 06 40 BD 67 FE 0E BD");
        log("matrix writer signature=%d",int(matrixCodeVerified));
        // Both caller instructions pass a stack output and component+0x30 input.
        // The transform's final RET and the audited quaternion-load pattern must match.
        inputCodeVerified=!v66&&matrixCodeVerified&&
            verify(im,0xad74d40,"F8 83 00 91 C1 C2 00 91 76 97 87 97")&&
            verify(im,0xad74fac,"E0 83 00 91 C1 C2 00 91 DB 96 87 97")&&
            verify(im,0x8f5ab90,"20 88 40 2D 23 08 20 1E 21 08 22 1E 60 08 20 1E")&&
            verify(im,0x8f5ad00,"00 28 00 BD C0 03 5F D6");
        log("input caller and transform signature=%d",int(inputCodeVerified));
        // Full Dev8 runtime dump, 122 instructions through RET: no SP access,
        // calls or retained pointers. The post-call assembly wrapper is allowed
        // only for this exact leaf and the audited A caller.
        leafVerified=inputCodeVerified&&verify(im,Transform70Rva,"28 00 80 52 E0 03 22 1E E1 03 22 1E 02 01 22 1E E3 03 22 1E 49 00 80 52 E4 03 22 1E 00 04 01 2D 00 01 22 1E E1 03 22 1E 02 0C 00 2D E2 03 22 1E E3 03 22 1E 04 00 02 2D E0 03 22 1E 04 01 22 1E 01 08 03 2D E1 03 22 1E E2 03 22 1E 03 00 04 2D E3 03 22 1E E0 03 22 1E 04 04 05 2D 04 01 22 1E 21 01 22 1E 02 0C 06 2D 00 10 07 2D 04 01 22 1E 20 88 40 2D 23 08 20 1E 21 08 22 1E 60 08 20 1E 21 08 22 1E 80 38 20 1E 00 38 21 1E 21 01 22 1E 00 00 00 BD 24 00 41 2D 22 0C 40 2D 20 08 20 1E 22 08 22 1E 00 08 24 1E 41 08 23 1E 20 28 20 1E 21 01 22 1E 00 04 00 BD 22 0C 40 2D 20 0C 40 BD 20 08 20 1E 22 08 22 1E 21 08 40 BD 1F 0C 00 B9 00 08 23 1E 41 08 21 1E 20 38 20 1E 21 01 22 1E 00 08 00 BD 24 00 41 2D 22 0C 40 2D 20 08 20 1E 22 08 22 1E 00 08 24 1E 41 08 23 1E 20 38 20 1E 21 01 22 1E 00 10 00 BD 20 00 40 BD 23 08 40 BD 22 08 20 1E 21 08 23 1E 40 08 20 1E 02 01 22 1E 21 08 23 1E 40 38 20 1E 00 38 21 1E 21 01 22 1E 00 14 00 BD 23 08 40 2D 20 0C 40 BD 20 08 20 1E 22 08 22 1E 21 08 40 BD 1F 1C 00 B9 00 08 23 1E 41 08 21 1E 20 28 20 1E 21 01 22 1E 00 18 00 BD 22 0C 40 2D 20 0C 40 BD 20 08 20 1E 22 08 22 1E 21 08 40 BD 00 08 23 1E 41 08 21 1E 20 28 20 1E 21 01 22 1E 00 20 00 BD 23 08 40 2D 20 0C 40 BD 20 08 20 1E 22 08 22 1E 21 08 40 BD 00 08 23 1E 41 08 21 1E 20 38 20 1E 21 01 22 1E 00 24 00 BD 20 08 40 2D 1F 40 03 F8 1F C0 02 F8 23 08 20 1E 21 08 22 1E 60 08 20 1E 03 01 22 1E 21 08 22 1E 08 F0 A7 52 08 3C 00 B9 60 38 20 1E 00 38 21 1E 00 28 00 BD C0 03 5F D6");
        log("full transform leaf fingerprint=%d instructions=122",int(leafVerified));
        if(armed.load()&&!leafVerified){armed=false;log("Cinematic PoC unavailable: full leaf fingerprint mismatch");}
        // Dev6 dump: LDR D0,[X22,#0x40]; LDR S1,[X22,#0x48];
        // STR D0,[X26]; STR S1,[X19,#0x624]; X26=X19+0x61c.
        positionCodeVerified=inputCodeVerified&&verify(im,0xad74e88,"C0 22 40 FD C1 4A 40 BD 40 03 00 FD 61 26 06 BD")&&verify(im,0xad74c88,"7A 72 18 91")&&verify(im,0xad74d3c,"36 21 AA 9B");
        log("native position writer signature=%d; read-only",int(positionCodeVerified));
        if(armed.load()&&!inputCodeVerified){armed=false;log("Input PoC unavailable: exact input code not verified");}
        const auto& b=profile->bindings[lm_world3d::Render];
        // Refuse already patched or unverified entries; use standalone without Lyra.
        const bool entryOk=verify(im,b.rva,b.pattern);
        log("RenderLevel rva=0x%llx entry_signature=%d maps=%d",(unsigned long long)b.rva,int(entryOk),int(mapsOk));
        if(mapsOk&&entryOk){
            target=reinterpret_cast<void*>(im.base+b.rva);
            const int rc=pl::memory::hook(target,reinterpret_cast<void*>(&render),reinterpret_cast<void**>(&original));
            if(rc==0&&original)log("RenderLevel observation hook installed; no camera writes");
            else {if(rc==0)pl::memory::unhook(target,reinterpret_cast<void*>(&render));target=nullptr;log("RenderLevel hook failed rc=%d original=%d; scanner only",rc,int(original!=nullptr));}
        }else log("RenderLevel not installed: %s; scanner independent",!mapsOk?"readable maps unavailable":"entry signature mismatch");
        // These two signatures were independently located uniquely in the user's
        // SHA-256-pinned 26.70.3 ELF from BedrockTools MIT signature candidates.
        // Match full concrete entry bytes, not a wildcard at runtime.
        if(!v66&&mapsOk&&armed.load()){
            const auto& tick=profile->bindings[lm_world3d::Tick];
            auto installExact=[&](uintptr_t rva,std::string_view sig,void* detour,void** slot,void*& dst,const char* name){
                if(!verify(im,rva,sig)){log("custom hook %s rejected: exact signature",name);return;}
                auto* at=reinterpret_cast<void*>(im.base+rva);
                const int rc=pl::memory::hook(at,detour,slot);
                if(rc==0&&*slot){dst=at;log("custom hook %s installed rva=0x%llx",name,(unsigned long long)rva);}
                else {if(rc==0)pl::memory::unhook(at,detour);log("custom hook %s failed rc=%d",name,rc);}
            };
            installExact(tick.rva,tick.pattern,reinterpret_cast<void*>(&playerTick),reinterpret_cast<void**>(&originalTick),tickTarget,"local player tick");
            installExact(0x7d4004c,"FD 7B BF A9 FD 03 00 91 00 04 40 F9 08 00 40 F9 08 55 42 F9 00 01 3F D6 08 00 40 F9 01 DD 41 F9 FD 7B C1 A8 20 00 1F D6",reinterpret_cast<void*>(&perspective),reinterpret_cast<void**>(&originalPerspective),perspectiveTarget,"GetPerspective");
            installExact(0xadb9f2c,"FF C3 07 D1 EF 3B 15 6D ED 33 16 6D EB 2B 17 6D E9 23 18 6D FD 7B 19 A9 FC 6F 1A A9 FA 67 1B A9 F8 5F 1C A9 F6 57 1D A9 F4 4F 1E A9 FD 43 06 91 56 D0 3B D5 F7 03 03 2A F3 03 02 AA C8 16 40 F9",reinterpret_cast<void*>(&firstPersonHand),reinterpret_cast<void**>(&originalHand),handTarget,"FirstPersonHand");
            if(!tickTarget||!perspectiveTarget||!handTarget||!target){armed=false;log("custom camera unavailable: required hooks not ready");}
        }
        // Capture original instructions before installing a probe.
        if(!v66&&mapsOk&&basisVerified){
            // Dev12 already proved the setup/leaf pair. Keep bounded evidence.
            dumpWindow(im,0xad75168,"setup-tail",32,96);
            // Bounded code evidence; these candidate RVAs are not hooks or verified ABIs.
            dumpWindow(im,0xad7523c,"candidate-post-setup",32,768);
            dumpWindow(im,0x9f1dbe0,"candidate-frustum",32,256);
            dumpWindow(im,0x9f30edc,"candidate-visibility-rebuild",32,256);
            dumpWindow(im,0xad8f574,"candidate-occluders",32,256);
            dumpWindow(im,0xadbfc08,"candidate-chunk-build",32,256);
            dumpWindow(im,0xadc42ec,"candidate-chunk-schedule",32,256);
            dumpWindow(im,0xad42240,"candidate-build-caller",32,256);
            dumpWindow(im,0xacd4984,"candidate-render-position-consumer",32,256);
            installProbe(im,Setup70Rva,Setup70,reinterpret_cast<void*>(&finder_setup_probe),&finder_setup_origin,setupTarget,"setup70");
            installProbe(im,Transform70Rva,Transform66,reinterpret_cast<void*>(&finder_transform_probe),&finder_transform_origin,transformTarget,"transform70");
        }
        if(armed.load()&&tickTarget&&perspectiveTarget&&handTarget&&target&&setupTarget&&transformTarget){
            fadeRegistered=pl::modmenu::ModuleBuilder(std::string(FadeModule),"Aurelis Cinematic Fade")
                .modId(modId).description("Black scene transitions and cinematic letterbox")
                .defaultEnabled(true).hideInHudEditor().registerModule();
            log("AFK overlay registered=%d; black fade + animated 9%% letterbox per edge; native Hide UI not bound",int(fadeRegistered));
            if(fadeRegistered){
                fadeWorker=std::thread([]{
                    int previous=-1,previousBars=-1;float oldW=0,oldH=0;
                    while(active.load()){
                        const auto size=pl::modmenu::getHudSurfaceSize();
                        overlayReady=size.width>0&&size.height>0&&std::isfinite(size.width)&&std::isfinite(size.height);
                        const auto now=millis();
                        const bool live=armed.load()&&!testFinished.load()&&fresh(renderHeartbeat.load(),now,250)&&overlayReady.load();
                        const int alpha=live?std::clamp(fadeAlpha.load(),0,255):0;
                        const int bars=live?lyra_cine::barPixels(size.height,letterboxAmount.load()):0;
                        if(alpha!=previous||bars!=previousBars||size.width!=oldW||size.height!=oldH){
                            std::array<pl::modmenu::DrawCommand,3> commands{};
                            size_t n=0;
                            auto rect=[&](float y,float height,uint32_t color){
                                auto& command=commands[n++];command.type=pl::modmenu::DrawCommandType::RectFilled;
                                command.y=y;command.w=size.width;command.h=height;command.color=color;
                            };
                            if(bars>0){rect(0,float(bars),0xff000000u);rect(size.height-float(bars),float(bars),0xff000000u);}
                            if(alpha>0)rect(0,size.height,uint32_t(alpha)<<24);
                            pl::modmenu::submitDrawCommands(FadeModule,std::span<const pl::modmenu::DrawCommand>(commands.data(),n));
                            previous=alpha;previousBars=bars;oldW=size.width;oldH=size.height;
                        }
                        std::this_thread::sleep_for(std::chrono::milliseconds(25));
                    }
                    overlayReady=false;pl::modmenu::submitDrawCommands(FadeModule,{});
                });
            }
        }
        worker=std::thread([im,v66,path=resource]{
            if(v66&&active.load())cameraEvidence(im,v66);
            // Dev3 already completed full executable coverage. Skip repeated large scans on exact 26.70.3.
            if(v66)scan(im,"CameraBasis",Basis66);
            if(active.load())minsa(im,path,v66);
            log("WR Dev1 diagnostics ready; auto AFK camera; native culling unchanged; candidate instructions only; no activation command");
        });
        return true;
    }
    bool disable(){
        forceThird=false;active=false;armed=false;testFinished=true;fadeAlpha=0;letterboxAmount=0;
        if(fadeWorker.joinable())fadeWorker.join();
        if(fadeRegistered){pl::modmenu::unregisterModule(FadeModule);fadeRegistered=false;}
        if(worker.joinable())worker.join();
        if(handTarget&&!pl::memory::unhook(handTarget,reinterpret_cast<void*>(&firstPersonHand)))return false;
        handTarget=nullptr;
        if(perspectiveTarget&&!pl::memory::unhook(perspectiveTarget,reinterpret_cast<void*>(&perspective)))return false;
        perspectiveTarget=nullptr;
        if(tickTarget&&!pl::memory::unhook(tickTarget,reinterpret_cast<void*>(&playerTick)))return false;
        tickTarget=nullptr;
        if(transformTarget&&!pl::memory::unhook(transformTarget,reinterpret_cast<void*>(&finder_transform_probe))){log("transform unhook failed; restart");return false;}
        transformTarget=nullptr;
        if(setupTarget&&!pl::memory::unhook(setupTarget,reinterpret_cast<void*>(&finder_setup_probe))){log("setup unhook failed; restart");return false;}
        setupTarget=nullptr;
        if(target&&!pl::memory::unhook(target,reinterpret_cast<void*>(&render))){
            log("unhook failed; keep library loaded and restart game");return false;
        }
        target=nullptr;
        log("capture stopped");return true;
    }
    bool unload(){
        if(!disable())return false;
        std::lock_guard lock(logMutex);
        if(report){fclose(report);report=nullptr;}
        return true;
    }
};
Finder finder;
}
extern "C" __attribute__((visibility("hidden"))) void finder_record_setup(uintptr_t a,uintptr_t,uintptr_t caller) noexcept {
    if(!active.load(std::memory_order_relaxed))return;
    ++trace.setup;trace.setupAt=millis();trace.setupOwner=a;trace.setupCaller=caller;
    setupTotal.fetch_add(1,std::memory_order_relaxed);
}
struct TransformDecision {uintptr_t input,post;};
extern "C" __attribute__((visibility("hidden"))) TransformDecision finder_record_transform(uintptr_t a,uintptr_t b,uintptr_t caller) noexcept {
    if(!active.load(std::memory_order_relaxed))return {b,0};
    ++trace.transform;trace.transformAt=millis();trace.transformArg0=a;trace.transformArg1=b;trace.transformCaller=caller;
    transformTotal.fetch_add(1,std::memory_order_relaxed);
    bool post=false;
    const auto input=chooseInput(a,b,caller,post);
    return {input,post?1u:0u};
}
extern "C" __attribute__((visibility("hidden"))) void finder_post_transform(uintptr_t output) noexcept {
    afterNativeTransform(output);
}
PL_REGISTER_MOD(Finder,finder)
