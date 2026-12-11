#include "../src/AmbientEnvironment.hpp"
#include <cassert>
int main(){
 using namespace lyra_ambient;
 assert(budget(0,0,0).count==48&&budget(1,0,0).radius==32.f&&budget(2,0,0).radius==50.f);
 assert(budget(2,2,0).count==48&&budget(2,0,50).count==160);
 assert(budget(3,0,0).count>budget(2,0,0).count&&budget(3,1,0).count==400);
 assert(budget(3,1,50).count==400&&budget(3,2,50).count==160);
 assert(budget(3,0,50).count==400);
 assert(std::abs(auroraRadius(50,0)-85.5f)<.001f&&auroraRadius(50,2)>auroraRadius(50,0));
 assert(curtainOpacity(0)==0&&curtainOpacity(1)==0&&curtainOpacity(.4f)>.5f);
 assert(curtainEnvelope(0,0)>.99f&&curtainEnvelope(3.14159265f,0)==0.f);
 assert(framePenalty(0,36,3)==1&&framePenalty(1,30,3)==1&&framePenalty(1,26,3)==0&&framePenalty(0,36,2)==0);
 for(int n:{10,24,48,64})for(int j=0;j<100;++j){float a=j*.063f;const float r=curtainRipple(a,10.f,2,n);assert(r>=0.f&&r<=1.f);assert(std::abs(r-curtainRipple(a+6.2831853f,10.f,2,n))<.00002f);}
 for(int tier=0;tier<4;++tier)for(bool blend:{false,true}){
  const auto plan=curtainPlan(tier,blend,true);
  assert(plan.reserve==size_t(3*plan.segments*(plan.bands+int(plan.glow))*(blend?2:1)));
  assert(plan.reserve+size_t(budget(tier,0,0).segments)*6<plan.cap);
 }
 Particle p{};const auto b=budget(2,0,0);
 for(unsigned i=0;i<100;++i){spawn(p,i,10,20,30,b);assert(std::hypot(p.x-10,p.z-30)<=50.001f);assert(std::abs(p.y-20)<=20.001f);assert(opacity(p,0,b.radius)==0.f);p.age=1;assert(opacity(p,0,b.radius)>.99f);assert(opacity(p,50,b.radius)==0.f);}
 assert(style(0,.1f)==3&&style(0,.9f)==5&&style(7,.1f)==7);
 assert(mixedStyle(0,0)==0&&mixedStyle(3,0)==1&&mixedStyle(3,1)==2&&mixedStyle(3,2)==1);
 std::array<float,12> bands{};bands[11]=1;assert(band(bands,0.f)==0&&band(bands,1.f)==1);
 float recovery=0;int q=adaptiveTier(2,0,recovery,.016f);assert(q==0);for(int i=0;i<12;++i)q=adaptiveTier(q,2,recovery,.2f);assert(q==1);
 for(unsigned i=0;i<100;++i){spawn(p,i,0,0,0,b);leadSpawn(p,0,0,40,12,b.radius);assert(std::hypot(p.x,p.z)<=b.radius+.001f);}
 assert(coverStyle(.8f,.2f,.4f,.4f)==2&&coverStyle(.1f,.2f,.8f,.4f)==1&&coverStyle(.4f,.4f,.4f,.4f)==6);
 assert(coverStyle(.8f,.2f,.4f,.9f)==5);
 assert((fadeCueWindow(0,0)==std::array<size_t,2>{0,0}));assert((fadeCueWindow(100,50)==std::array<size_t,2>{46,52}));assert((fadeCueWindow(100,100)==std::array<size_t,2>{96,100}));
 float vis=0;for(int i=0;i<6;++i)vis=visibility(vis,true,.1f);assert(vis==1);for(int i=0;i<8;++i)vis=visibility(vis,false,.1f);assert(vis==0);
 Palette x{},y{};y[0][0]=1;PaletteTransition transition;transition.update(x,0,4);transition.update(y,.2f,4);assert(transition.current[0][0]>0&&transition.current[0][0]<1);const auto current=transition.current;transition.update(x,0,4);assert(transition.current==current);for(int i=0;i<21;++i)transition.update(x,.2f,4);assert(transition.current==x);assert(beatEnvelope(0,1,.1f)==1&&beatEnvelope(1,0,.1f)<1);
 struct V{float x=0,y=0,z=0;V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}V operator*(float s)const{return{x*s,y*s,z*s};}};
 AuroraFollow<V> sky;sky.update({0,0,0},0);V previous{};
 for(int i=1;i<=600;++i){auto v=sky.update({i*.35f,10.f*std::sin(i*.04f),i*.05f},.01f);assert(v.y==0.f&&std::abs(v.x-previous.x)<.5f);previous=v;}
 FramePressure pressure;for(int i=0;i<3;++i)assert(pressure.update(50,3,.1f,true)==0);assert(pressure.update(50,3,.1f,true)==1);for(int i=0;i<10;++i)assert(pressure.update(20,3,.1f,true)==1);for(int i=0;i<12;++i)pressure.update(20,3,.1f,true);assert(pressure.penalty==0);assert(pressure.update(50,3,.1f,false)==0);assert(pressure.update(75,3,.16f,true)==1);
 AuroraFollow<V> secondSky;assert(secondSky.update({2,64,4},0).y==64.f);assert(secondSky.update({3,180,5},.1f).y==64.f);
 SpatialMotion<V> m;m.update({},0,0,0,true);for(int i=1;i<250;++i){V p{float(i)*2.f,10.f*std::sin(float(i)*.08f),0};auto prev=m.center;m.update(p,i*50,i*50,.05f,false);assert(std::abs(m.center.y-prev.y)<3.f&&std::abs(m.center.x-p.x)<15.f);}
 // Render faster than the game tick; verify the vertical field never jumps
 // to the raw tick position during a steep, high-speed glide.
 SpatialMotion<V> glide;V last{};int elapsed=0;
 for(int i=0;i<360;++i){const int step=i%4==0?33:16;elapsed+=step;const int tick=elapsed/50*50;const float seconds=float(tick)*.001f;const V p{35.f*seconds,18.f*seconds,20.f*seconds};glide.update(p,tick,elapsed,float(step)*.001f,i==0);if(i>30){assert(lm_lyrics_motion::length(glide.center-last)<2.2f);assert(lm_lyrics_motion::length(glide.center-p)<12.f);}last=glide.center;}
 glide.update({1000,1000,1000},elapsed+50,elapsed+50,.016f,false);assert(glide.center.x==1000.f);
 assert(!poseJump(V{20,0,0},250)&&poseJump(V{80,0,0},250));
 assert(sampleGain(150)==1.f&&sampleGain(225)==.5f&&sampleGain(300)==0.f);
 // Long fast-flight run: smooth horizontal anchor motion, no repeated
 // curtain reseeds at 40 blocks/s, no vertical drift.
 RibbonAnchor<V> fastRibbon;fastRibbon.update({0,64,0},150,0,40);
 V lastRibbon=fastRibbon.current;
 for(int i=1;i<=600;++i){fastRibbon.update({i*.64f,64.f,0},150,.016f,40);assert(fastRibbon.blend==1.f&&fastRibbon.current.y==64.f&&std::abs(fastRibbon.current.x-lastRibbon.x)<.65f);lastRibbon=fastRibbon.current;}
 assert(std::abs(lastRibbon.x-384.f)<15.f);
 GroundGate gate;for(int i=0;i<10;++i)gate.update(true,false,false,true,0,0,true,true,true,false,.1f);assert(gate.alpha<.001f);for(int i=0;i<13;++i)gate.update(false,false,true,true,0,0,true,true,true,false,.1f);assert(gate.alpha>.999f);for(int i=0;i<8;++i)gate.update(false,false,false,true,2,2,true,true,true,false,.1f);assert(!gate.hidden);for(int i=0;i<10;++i)gate.update(false,true,false,true,10,25,true,true,true,false,.1f);assert(gate.alpha<.001f);
 RibbonAnchor<V> ribbon;ribbon.update({0,0,0},50,0);ribbon.update({20,0,0},50,.05f);assert(ribbon.blend==0&&ribbon.previous.x==0&&ribbon.current.x==20);ribbon.update({21,0,0},50,.1f);assert(ribbon.blend>0&&ribbon.blend<1&&ribbon.current.x==20);assert(softView(20,0,0)>.99f&&softView(-2,0,0)==0&&lyricClearance(0,.1f)<.3f);assert(lyricClearance(0,.1f,0.f)==1.f&&lyricClearance(0,.1f,.5f)>.6f&&lyricClearance(0,.1f,.5f)<.7f);
 assert(recoverCount(400,48,.02f,true)==48);assert(recoverCount(48,400,.02f,true)>48&&recoverCount(48,400,.02f,true)<400);assert(recoverCount(48,400,.02f,false)==400);
 assert(verticalFade(0,20)==1&&verticalFade(20,20)==0&&verticalFade(18,20)<1);assert(nearDetail(0,1)==1&&nearDetail(14,1)==0);
 GroundGate sustained;for(int i=0;i<25;++i)sustained.update(false,false,false,true,0,0,true,true,true,false,.1f);assert(sustained.hidden&&sustained.alpha<.001f);for(int i=0;i<14;++i)sustained.update(false,false,true,true,0,0,true,true,true,false,.1f);assert(!sustained.hidden&&sustained.alpha>.999f);
 // Asynchronous 20Hz ticks and 100Hz frames, including climbs and dives.
 SpatialMotion<V> flight;V sample{};int64_t stamp=0;flight.update(sample,stamp,stamp,0,true);for(int i=1;i<600;++i){if(i%5==0){stamp=i*10;sample={float(i)*.44f,12.f*std::sin(float(i)*.012f),float(i)*.12f};}auto old=flight.center;flight.update(sample,stamp,i*10,.01f,false);assert(std::abs(flight.center.y-old.y)<.7f&&std::abs(flight.center.x-old.x)<1.2f);}
 p.age=.3f;p.life=8;assert(opacity(p,0,25,.14f)>opacity(p,0,25,.65f));
}
