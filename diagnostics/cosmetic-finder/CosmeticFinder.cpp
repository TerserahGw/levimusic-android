// SPDX-License-Identifier: GPL-3.0-only
// Aurelis Cosmetic Finder 0.1.0 Dev1. Read-only local pose diagnostics.
#include <pl/Mod.hpp>
#include <pl/memory/Hook.hpp>
#include <android/log.h>
#include <link.h>
#include <atomic>
#include <array>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <cstdarg>
#include "NativeCandidate26711.hpp"
#include "NativeMaterialKey26703.hpp"
#include "NativeProbeGuard.hpp"
namespace finder {
using namespace std::chrono;
using lyra_probe::ReadableMaps;
using lm_world3d::matchesPattern;
using lm_world3d::patternBytes;
using lm_world3d::matchesBuildId;
using lyra_26711::bindings;
using V = struct Vec {float x,y,z;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,float b){return {a.x*b,a.y*b,a.z*b};}
float lensq(V v){return v.x*v.x+v.y*v.y+v.z*v.z;}
bool finite(V v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&std::abs(v.y)<4096.f&&lensq(v)<1e15f;}
bool plausible(uintptr_t p){return p>0x10000 && p%8==0;}
int64_t nowMs(){return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();}
std::string logPath;
std::mutex logMutex;
void log(const char* fmt,...){
 char line[600];va_list args;va_start(args,fmt);vsnprintf(line,sizeof(line),fmt,args);va_end(args);
 __android_log_print(ANDROID_LOG_INFO,"CosmeticFinder","%s",line);
 std::lock_guard lock(logMutex);
 if(auto* f=std::fopen(logPath.c_str(),"a")){if(std::fseek(f,0,SEEK_END)==0&&std::ftell(f)<524288)std::fprintf(f,"%lld %s\n",(long long)nowMs(),line);std::fclose(f);}
}
struct Image{
 uintptr_t base=0;const ElfW(Phdr)* ph=nullptr;size_t count=0;bool exact=false;
 bool contains(uintptr_t p,size_t n,unsigned flags) const{
  for(size_t i=0;i<count;i++){const auto& h=ph[i];auto a=base+h.p_vaddr;
   if(h.p_type==PT_LOAD&&(h.p_flags&flags)==flags&&p>=a&&p-a<=h.p_memsz&&n<=h.p_memsz-(p-a))return true;}
  return false;
 }
 bool verify(lm_world3d::Binding b)const{auto a=base+b.rva;auto n=patternBytes(b.pattern);return contains(a,n,PF_R|PF_X)&&matchesPattern({reinterpret_cast<const uint8_t*>(a),n},b.pattern);}
};
Image findImage(){
 Image out;dl_iterate_phdr([](dl_phdr_info* x,size_t,void* p){
  if(!x->dlpi_name)return 0;std::string_view n(x->dlpi_name);
  if(n.substr(n.find_last_of('/')+1)!="libminecraftpe.so")return 0;
  auto& i=*static_cast<Image*>(p);i={x->dlpi_addr,x->dlpi_phdr,x->dlpi_phnum,false};
  for(size_t j=0;j<i.count;j++){auto& h=i.ph[j];auto a=i.base+h.p_vaddr;
   if(h.p_type==PT_NOTE&&i.contains(a,h.p_memsz,PF_R)&&matchesBuildId({reinterpret_cast<const uint8_t*>(a),size_t(h.p_memsz)},lyra_26711::buildId))i.exact=true;}
  return 1;},&out);return out;
}
using Tick=void(*)(void*);
using Render=void(*)(void*,void*,void*);
using Begin=void(*)(void*,void*,int,int,int);
using Color=void(*)(void*,float,float,float,float);
using Vertex=void(*)(void*,float,float,float);
using Mesh=void(*)(void*,void*,void*,char*);
using Flag=bool(*)(const void*);
using Key=lyra_material26703::Key;
using Mat=std::shared_ptr<void>;
using Ctor=void(*)(void*,const char*,size_t);
using Del=void(*)(void*);
using Lookup=Mat(*)(void*,const void*);
Tick origTick=nullptr; Render origRender=nullptr; Begin begin=nullptr;Color color=nullptr;Vertex vertex=nullptr;Mesh mesh=nullptr;Flag glide=nullptr,ground=nullptr;
Ctor ctor=nullptr;Del del=nullptr;uintptr_t group=0,lookup=0;
void* tickTarget=nullptr;void* renderTarget=nullptr;
std::atomic<bool> requested{false},ready{false};std::thread installer;bool tickHooked=false,renderHooked=false;
std::atomic<unsigned> callbacks{0};struct Callback{Callback(){callbacks++;}~Callback(){callbacks--;}};
std::mutex poseMu;
struct Pose{uintptr_t actor=0,world=0;V pos{},prev{};float yaw=0,pitch=0;bool gliding=false,onGround=false;bool moving=false;float motionYaw=0;int64_t stamp=0,prevStamp=0;unsigned ticks=0;};
Pose pose;
void tick(void* actor){
 Callback cb;if(origTick)origTick(actor);if(!ready||!requested)return;
 static thread_local ReadableMaps maps;
 auto t=nowMs();auto a=reinterpret_cast<uintptr_t>(actor);uintptr_t rot=0,state=0,world=0,ecs=0;
 V pos{};float pitch=0,yaw=0;
 if(!maps.ensure(t)||!plausible(a)||!maps.read(a+0x240,rot)||!plausible(rot)||!maps.read(rot,pitch)||!maps.read(rot+4,yaw)||!maps.read(a+0x230,state)||!plausible(state)||!maps.read(state,pos)||!maps.read(a+0x1f0,world)||!plausible(world)||!maps.contains(world,8)||!maps.read(a+0x10,ecs)||!plausible(ecs)||!maps.contains(ecs,8)||!finite(pos)||!std::isfinite(pitch)||!std::isfinite(yaw)||std::abs(pitch)>180.f||std::abs(yaw)>100000.f){
  std::lock_guard lock(poseMu);pose={};return;
 }
 std::lock_guard lock(poseMu);
 bool same=pose.actor==a&&pose.world==world&&t>=pose.stamp&&t-pose.stamp<750&&lensq(pos-pose.pos)<100.f;
 Pose next;next.actor=a;next.world=world;next.pos=pos;next.yaw=std::remainder(yaw,360.f);next.pitch=pitch;next.stamp=t;next.ticks=same?std::min(100u,pose.ticks+1):1;
 next.prev=same?pose.pos:pos;next.prevStamp=same?pose.stamp:t;
 auto dx=pos-next.prev;next.moving=same&&(dx.x*dx.x+dx.z*dx.z)>.0009f;
 next.motionYaw=next.moving?std::atan2(-dx.x,dx.z)*57.29578f:next.yaw;
 if(next.ticks>=5){if(glide)next.gliding=glide(actor);if(ground)next.onGround=ground(actor);}
 pose=next;
}
bool materialReady(std::string_view name,ReadableMaps& maps){
 auto base=group-0x20;if(!maps.contains(base,0xa0)||!maps.contains(base+0x98,sizeof(std::mutex),false,true))return false;
 std::unique_lock<std::mutex> lock(*reinterpret_cast<std::mutex*>(base+0x98),std::try_to_lock);
 if(!lock)return false;
 uintptr_t node=0;size_t count=0;if(!maps.read(base+0x38,node)||!maps.read(base+0x40,count)||!count||count>16384)return false;
 auto wanted=lyra_material26703::hash(name);
 for(size_t i=0;node&&i<count;i++){
  uintptr_t next=0;uint64_t hash=0;if(!maps.read(node,next)||!maps.read(node+8,hash)||next==node)return false;
  if(hash==wanted){Key key{};if(!maps.read(node+0x10,key))return false;if(lyra_material26703::matches(key,name,maps)){
    uintptr_t p=0,c=0;return maps.read(node+0x40,p)&&maps.read(node+0x48,c)&&plausible(p)&&plausible(c)&&maps.contains(p,0x48)&&maps.contains(c,0x18);}}
  node=next;
 }
 return false;
}
Mat getMat(ReadableMaps& maps,int64_t t){
 uintptr_t table=0,target=0;if(!ctor||!del||!maps.read(group,table)||!plausible(table)||!maps.read(table+16,target)||target!=lookup||!maps.contains(target,8,true))return {};
 for(const char* name:{"name_tag_depth_tested","name_tag_depth_tested_with_backface","selection_box"}){
  if(!materialReady(name,maps))continue;
  struct alignas(16) Storage{Key key{};std::array<uint8_t,80> tail{};};Storage s;s.tail.fill(0xa5);
  auto intact=[&]{return std::all_of(s.tail.begin(),s.tail.end(),[](auto x){return x==0xa5;});};
  std::string_view n(name);ctor(&s.key,name,n.size());uintptr_t heap=0;
  if(s.key.discriminator==0&&(s.key.storage[0]&1)){std::memcpy(&heap,s.key.storage.data()+16,8);if(!maps.contains(heap,n.size()))maps.refresh(t);}
  if(!intact()||!lyra_material26703::constructed(s.key,n,maps)){log("Material key rejected; render disabled");ctor=nullptr;return {};}
  auto mat=reinterpret_cast<Lookup>(target)(reinterpret_cast<void*>(group),&s.key);
  if(!intact()){log("Material lookup storage rejected");ctor=nullptr;return {};}
  if(heap)del(reinterpret_cast<void*>(heap));
  if(mat)return mat;
 }
 return {};
}
struct RGB {float r,g,b;};
struct Marker{V p;float radius;RGB rgb;};
std::array<Marker,11> markers(Pose p){
 const float yaw=p.yaw*.01745329252f;V forward{-std::sin(yaw),0,std::cos(yaw)},right{-std::cos(yaw),0,-std::sin(yaw)};
 auto at=[&](float x,float y,float z){return p.pos+right*x+V{0,y,0}+forward*z;};
 // Explicit estimated upright landmarks. Not skeletal transforms.
 return {{{at(0,1.94f,0),.09f,{1,.86f,.10f}}, // crown
 {at(0,1.62f,.30f),.06f,{.15f,1,1}}, // face direction
 {at(0,1.15f,.27f),.08f,{.15f,1,.25f}}, // chest
 {at(0,1.30f,-.28f),.10f,{1,.16f,.75f}}, // back
 {at(-.44f,1.36f,0),.07f,{1,.24f,.20f}}, // left shoulder
 {at(.44f,1.36f,0),.07f,{.2f,.42f,1}}, // right shoulder
 {at(-.44f,.83f,0),.06f,{1,.42f,.15f}},
 {at(.44f,.83f,0),.06f,{.2f,.72f,1}},
 {at(-.16f,.10f,0),.07f,{1,.55f,.15f}},
 {at(.16f,.10f,0),.07f,{.25f,.6f,1}},
 {at(0,.05f,.40f),.06f,{1,1,1}}}}; // forward foot indicator
}
void drawCube(void* tess,V p,float r,RGB c){
 static constexpr int faces[6][4]={{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}};
 V v[8];for(int i=0;i<8;i++)v[i]=p+V{(i&1)?r:-r,(i&2)?r:-r,(i&4)?r:-r};
 color(tess,c.r,c.g,c.b,1.f);for(auto& face:faces)for(int j:face)vertex(tess,v[j].x,v[j].y,v[j].z);
}
void render(void* renderer,void* ctx,void* arg){
 Callback cb;if(origRender)origRender(renderer,ctx,arg);if(!ready||!requested)return;
 static thread_local ReadableMaps maps;
 static thread_local int64_t lastLog=0,lastMat=0;
 static thread_local bool announced=false;
 auto t=nowMs();Pose p;{std::unique_lock lock(poseMu,std::try_to_lock);if(!lock)return;p=pose;}
 if(p.ticks<5||t<p.stamp||t-p.stamp>300||!maps.ensure(t))return;
 uintptr_t rp=0,tess=0,col=0;V cam{};
 if(!maps.read(reinterpret_cast<uintptr_t>(renderer)+0x440,rp)||!plausible(rp)||!maps.read(rp+0x61c,cam)||!finite(cam)||lensq(cam-p.pos)>1024||!maps.read(reinterpret_cast<uintptr_t>(ctx)+0xb0,tess)||!plausible(tess)||!maps.contains(tess,8)||!maps.read(reinterpret_cast<uintptr_t>(ctx)+0x30,col)||!plausible(col)||!maps.contains(col,16,false,true))return;
 const float eyeDistance=std::sqrt(lensq(cam-(p.pos+V{0,1.6f,0})));
 if(t-lastLog>=1000){lastLog=t;log("pose yaw=%.2f pitch=%.2f moving=%d moveYaw=%.2f gliding=%d grounded=%d cameraDistance=%.2f cameraDelta=(%.2f,%.2f,%.2f)",p.yaw,p.pitch,int(p.moving),p.motionYaw,int(p.gliding),int(p.onGround),eyeDistance,cam.x-p.pos.x,cam.y-p.pos.y,cam.z-p.pos.z);}
 // Avoid obscuring first-person vision. Near-camera/world transition frames skipped.
 if(eyeDistance<1.8f||p.gliding)return;
 // Resolve only while actually drawing and do not retain material across world changes.
 static thread_local Mat mat;
 static thread_local uintptr_t lastWorld=0;
 if(lastWorld!=p.world){mat.reset();lastWorld=p.world;lastMat=0;announced=false;}
 if(!mat&&t-lastMat>=1000){lastMat=t;mat=getMat(maps,t);}
 if(!mat)return;
 if(!announced){log("MARKERS rendering: estimated upright anchors, not bone matrices");announced=true;}
 std::array<float,4> saved{};auto* colors=reinterpret_cast<float*>(col);std::memcpy(saved.data(),colors,16);for(int i=0;i<4;i++)colors[i]=1.f;
 auto all=markers(p);begin(reinterpret_cast<void*>(tess),nullptr,1,int(all.size()*24),0);
 for(auto& m:all)drawCube(reinterpret_cast<void*>(tess),m.p-cam,m.radius,m.rgb);
 alignas(8) char texture[0x58]{};mesh(ctx,reinterpret_cast<void*>(tess),&mat,texture);
 std::memcpy(colors,saved.data(),16);
}
bool install(Image im){
 using namespace lyra_26711;
 if(!im.exact){log("Unsupported Build ID; no hooks installed (requires 1.26.71.1)");return false;}
 for(auto b:bindings)if(!im.verify(b)){log("Required signature mismatch at %lx; stop, disable Lyra/other render mods",(unsigned long)b.rva);return false;}
 for(auto b:{renderCoordinates,tessContext,actorLayout,waterLayout,ctorThunk,lyra_26711::ctor,ctorLayout,keyDispatch,meshReturn,materialLookup,materialPointee,materialMap,materialUse,lyra_26711::del,delTarget,isGliding,onGround})if(!im.verify(b)){log("ABI mismatch at %lx",(unsigned long)b.rva);return false;}
 group=im.base+lyra_26711::materialGroup;if(!im.contains(group,8,PF_R))return false;
 lookup=im.base+materialLookup.rva;finder::ctor=reinterpret_cast<Ctor>(im.base+ctorThunk.rva);finder::del=reinterpret_cast<Del>(im.base+lyra_26711::del.rva);
 begin=reinterpret_cast<Begin>(im.base+bindings[2].rva);color=reinterpret_cast<Color>(im.base+bindings[3].rva);vertex=reinterpret_cast<Vertex>(im.base+bindings[4].rva);mesh=reinterpret_cast<Mesh>(im.base+bindings[5].rva);
 glide=reinterpret_cast<Flag>(im.base+isGliding.rva);ground=reinterpret_cast<Flag>(im.base+onGround.rva);
 tickTarget=reinterpret_cast<void*>(im.base+bindings[0].rva);renderTarget=reinterpret_cast<void*>(im.base+bindings[1].rva);
 if(pl::memory::hook(tickTarget,reinterpret_cast<void*>(&tick),reinterpret_cast<void**>(&origTick))!=0){log("Tick hook failed");return false;}tickHooked=true;
 if(pl::memory::hook(renderTarget,reinterpret_cast<void*>(&render),reinterpret_cast<void**>(&origRender))!=0){log("Render hook failed");return false;}renderHooked=true;
 ready=true;log("READY exact 1.26.71.1: tick + render + material + pose; body/head/bone XREFs NOT hooked");return true;
}
void start(){requested=true;installer=std::thread([]{
 for(int i=0;i<120&&requested;i++){auto im=findImage();if(im.ph){install(im);return;}std::this_thread::sleep_for(milliseconds(250));}
 if(requested)log("Timed out waiting for Minecraft library");
 });}
void stop(){requested=false;ready=false;if(installer.joinable())installer.join();ready=false;log("Disabled; restart game before enabling another native render mod");}
bool unhook(){
 stop();if(callbacks.load()!=0){log("Unload refused while callbacks active");return false;}
 if(renderHooked){pl::memory::unhook(renderTarget,reinterpret_cast<void*>(&render));renderHooked=false;}
 if(tickHooked){pl::memory::unhook(tickTarget,reinterpret_cast<void*>(&tick));tickHooked=false;}
 return callbacks.load()==0;
}
}
class CosmeticFinder{
 ll::mod::NativeMod& self_;
public:
 CosmeticFinder():self_(*ll::mod::NativeMod::current()){}
 static CosmeticFinder& instance(){static CosmeticFinder f;return f;}
 bool load(){try{auto dir=self_.getConfigDir();std::filesystem::create_directories(dir);finder::logPath=(dir/"CosmeticFinder.txt").string();if(auto*f=std::fopen(finder::logPath.c_str(),"w"))std::fclose(f);}catch(...){return false;}finder::log("Aurelis Cosmetic Finder 0.1.0 Dev1; estimated anchors; disable Lyra while testing");return true;}
 bool enable(){if(!finder::tickHooked&&!finder::renderHooked)finder::start();else{finder::requested=true;finder::ready=finder::tickHooked&&finder::renderHooked;}return true;}
 bool disable(){finder::stop();return true;}
 // Native callback code is retained until process exit, not hot-unloaded.
 bool unload(){finder::stop();return !finder::tickHooked&&!finder::renderHooked;}
};
PL_REGISTER_MOD(CosmeticFinder, CosmeticFinder::instance())
