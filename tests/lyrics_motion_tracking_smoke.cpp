#include "../src/LyricsMotionTracking.hpp"
#include <cassert>
#include <limits>
struct V{float x=0,y=0,z=0;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,float n){return {a.x*n,a.y*n,a.z*n};}
int main(){
 using namespace lm_lyrics_motion;
 assert(glideStability(0,1,6,16)==0.f&&glideStability(40,1,6,16)==1.f);
 assert(glideStability(18,1,10,22)>glideStability(18,0,10,22));
 for(int i=0;i<100;++i){const float v=float(i)*.5f;assert(glideStability(v+.5f,.8f,6,16)>=glideStability(v,.8f,6,16));assert(glideStability(v+.5f,.8f,6,16)-glideStability(v,.8f,6,16)<.05f);}
 FinalProjection<V> finalProjection;
 auto final=finalProjection.update({0,0,4},1.f,16.f,0.f,false);assert(final.z==4.f);
 final=finalProjection.update({.8f,.6f,20},.35f,16.f,0.f,false);
 assert(std::hypot(final.x,final.y)<.04f&&final.z<4.2f&&finalProjection.scale>.95f);
 for(int i=0;i<200;++i)final=finalProjection.update({.8f,.6f,20},.35f,16.f,0.f,false);
 assert(length(final-V{.8f,.6f,20})<.001f&&std::abs(finalProjection.scale-.35f)<.001f);
 final=finalProjection.update({-.5f,0,2},1.f,16.f,0.f,true);assert(final.x==-.5f&&final.z==2.f&&finalProjection.scale==1.f);
 // Beta20: fast move then stop must recover scale/depth smoothly and
 // never stick small/far: monotonic, no overshoot, settled < 1 s.
 {FinalProjection<V> fast;fast.update({0,0,12},.10f,16.f,30.f,false);
  float prev=fast.scale;int settled=-1;
  for(int i=0;i<60;++i){auto v=fast.update({0,0,4},1.35f,16.f,0.f,false);
   assert(fast.scale>=prev&&fast.scale<=1.35f);prev=fast.scale;
   if(settled<0&&std::abs(fast.scale-1.35f)<.001f&&std::abs(v.z-4.f)<.05f)settled=i;}
  assert(settled>=0&&settled<60);}
 MotionState<V> m; m.observe({},1000);
 for(int i=1;i<=20;++i)m.observe({0,0,float(i)*2.f},1000+50*i);
 assert(m.speed>38.f&&m.speed<41.f);
 const float speed=m.speed;
 assert(!m.observe({0,0,40},2000)&&m.speed==speed);
 assert(!m.observe({0,std::numeric_limits<float>::quiet_NaN(),40},2025)&&m.time==2000&&m.speed==speed);
 assert(m.freshSpeed(1999)==speed&&length(m.renderPrediction(1999,45))==0.f);
 assert(!m.observe({0,0,38},1950)&&m.time==2000);
 // 20 Hz samples against uneven 60/30 Hz render cadence and vertical flight.
 RenderPosition<V> continuous;V prior{};int elapsed=0;float maxCorrection=0.f;
 for(int i=0;i<240;++i){const int dt=i%3==0?33:16;elapsed+=dt;const float tick=float(elapsed/50*50)*.001f;const V target{0,15.f*tick,40.f*tick};const V v{0,15,40};const auto next=continuous.update(target,v,float(dt),i==0);if(i>0){maxCorrection=std::max(maxCorrection,length(next-prior-v*(float(dt)*.001f)));assert(length(next-target)<4.f);}prior=next;}
 assert(maxCorrection<.7f);
 assert(continuous.update({500,100,0},{},16,true).x==500.f);
 const V held=continuous.value;
 assert(length(continuous.update({0,0,0},{},std::numeric_limits<float>::quiet_NaN(),false)-held)==0.f);
 auto finite=continuous.update(held,{0,std::numeric_limits<float>::quiet_NaN(),0},16,false);
 assert(std::isfinite(finite.y));
 assert(length(m.prediction(2045,45))<=.651f);
 assert(length(m.renderPrediction(2045,45))>1.6f&&length(m.renderPrediction(2045,45))<1.9f);
 assert(m.freshSpeed(2500)==0&&length(m.prediction(2500,45))==0);
 assert(blendTarget(0,70,0,false)==0&&blendTarget(6,70,0,false)>.4f);
 assert(blendTarget(25,70,0,false)==1&&blendTarget(25,70,1,false)==0);
 assert(blendTarget(6,70,2,false)==0&&blendTarget(0,70,3,false)==1);
 float b=0;for(int i=0;i<30;++i){b=blendStep(b,1,16);}
 assert(b>.95f);
 for(int i=0;i<220;++i){b=blendStep(b,0,16);}
 assert(b==0);
 V p{};for(int i=0;i<200;++i){V target{0,0,float(i)*2};p=follow(p,target,.1f,.3f);assert(length(p-target)<=.301f);}
 m.observe({1000,0,1000},2050);assert(m.discontinuity&&m.speed==0&&length(m.velocity)==0);
 m.observe({1000,0,1000},3000);assert(m.discontinuity&&m.speed==0);
 assert(effectFraction(1)>.79f&&effectFraction(1,20)<.21f&&visualMotion(1)>.70f);
 assert(continuityResponse(16,800)<continuityResponse(16,100));
 MotionState<V> gap;gap.observe({0,0,0},1000);gap.observe({1,0,0},1450);assert(gap.discontinuity&&!gap.teleport);gap.observe({1000,0,0},1500);assert(gap.teleport);
 assert(forwardDistance(40,4,24,3.f)==18.f);
 assert(forwardDistance(100,8,24,3.f)==24.f);
 ApproachAnchor<V> anchor;
 auto z=anchor.update({},V{0,0,18},V{0,0,1},3.f,16,true,false);
 assert(z.z==18.f);
 for(int i=1;i<10;++i){z=anchor.update({0,0,float(i)},V{0,0,18.f+float(i)},V{0,0,1},3.f,16,true,false);}
 assert(z.z==18.f); // fixed world anchor, not a follower
 for(int i=10;i<45;++i){z=anchor.update({0,0,float(i)},V{0,0,18.f+float(i)},V{0,0,1},3.f,16,true,false);}
 assert(z.z>44.f&&z.z<62.f);
 VisualPlayer<V> visual;V old{};
 for(int i=0;i<100;++i){
     const float cam=float(i)*.64f;const float tick=std::floor(float(i)*16.f/50.f)*2.f;
     auto player=visual.update({0,0,cam},{0,0,tick},{0,0,cam-tick},16,i==0,.75f);
     const auto local=player-V{0,0,cam};
     assert(length(local)<.01f);old=local;
 }
 assert(length(old)<.01f);
 V offset{};for(int i=0;i<100;++i){offset=softFollow(offset,V{0,0,18},16,.75f,.3f);}
 assert(std::abs(offset.z-18.f)<.1f);
 auto direction=flightDirection(V{0,0,40},V{0,0,1},V{0,0,1},16,.75f);
 assert(direction.z>.99f);
 // Camera flicks, wraparound, frame cadence and a full reversal.
 CameraMotion<V> camera;camera.update({0,0,1},{1,0,0},179,16,.65f,true);
 camera.update({.2f,0,.9797959f},{1,0,0},-179,16,.65f,false);
 assert(camera.gaze.x>0.f&&camera.gaze.x<.12f);
 assert(std::abs(wrapDegrees(camera.yaw-179.f))<2.f);
 const auto parallax=cameraParallax(camera.gaze,V{.2f,0,.9797959f},V{.9797959f,0,-.2f},V{0,1,0});
 assert(parallax.x<0.f&&std::abs(parallax.x)<=.0651f);
 for(int i=0;i<100;++i)camera.update({.2f,0,.9797959f},{1,0,0},-179,16,.65f,false);
 assert(projection(camera.gaze,V{.2f,0,.9797959f})>.9999f);
 camera.update({-.2f,0,-.9797959f},{1,0,0},1,50,.65f,false);
 assert(std::isfinite(camera.gaze.x)&&projection(camera.gaze,V{-.2f,0,-.9797959f})>.95f);
 CameraMotion<V> cadenceA,cadenceB;cadenceA.update({0,0,1},{1,0,0},0,16,.5f,true);cadenceB=cadenceA;
 for(int i=0;i<10;++i)cadenceA.update({.15f,0,.988686f},{1,0,0},8,16,.5f,false);
 for(int i=0;i<5;++i)cadenceB.update({.15f,0,.988686f},{1,0,0},8,32,.5f,false);
 assert(length(cadenceA.gaze-cadenceB.gaze)<.002f);
 camera.update({0,1,0},{1,0,0},90,16,.5f,true);assert(camera.gaze.y>.999f);
 Spring<V> springA,springB;
 springA.update({},16,260,true);springB=springA;
 for(int i=0;i<10;++i)springA.update({.065f,-.04f,0},16,260);
 for(int i=0;i<5;++i)springB.update({.065f,-.04f,0},32,260);
 assert(length(springA.value-springB.value)<.0001f);
 for(int i=0;i<60;++i){auto v=springA.update({-.065f,.04f,0},16,260);assert(std::isfinite(v.x)&&v.x>=-.0651f&&v.x<=.0651f);}
 assert(springA.value.x<-.064f);
 RenderAngles angles;angles.update(179,0,1000,1000,16,true);
 angles.update(-179,3,1050,1050,16,false);
 float before=angles.yaw;angles.update(-179,3,1050,1066,16,false);
 assert(std::abs(wrapDegrees(angles.yaw-before))<10.f);
 angles.update(90,15,2000,2000,16,true);assert(angles.yaw==90&&angles.pitch==15);
 FlightStabilizer<V> stabilizer;stabilizer.update({0,0,24},16,.8f,true);
 float peak=0;for(int i=0;i<120;++i){auto v=stabilizer.update({i%2?.008f:-.008f,i%2?.012f:-.012f,24.f+(i%2?.2f:-.2f)},16,.8f,false);peak=std::max(peak,std::abs(v.y));}
 assert(peak<.006f);auto v=stabilizer.update({.1f,.1f,8},16,.8f,true);assert(v.z==8.f);
 assert(stabilizerLevel(1,80,10,.5f)<stabilizerLevel(3,80,10,.5f));
 assert(stabilizerLevel(0,80,40,1.f)>stabilizerLevel(0,80,0,0));
 TrajectoryPredictor<V> path;path.update({0,0,20},1000,16,.8f,true);
 for(int i=1;i<20;++i){auto v=path.update({float(i)*.4f,-float(i)*.2f,20},1000+50*i,16,.8f,false);assert(std::isfinite(v.x)&&length(v)<40.f);}
 auto stop=path.update({},3000,16,.8f,true);assert(length(stop)==0.f);
 AnchorContinuity<V> continuity;continuity.record({0,0,3});auto next=continuity.update({.3f,-.2f,18},16,1,false);assert(next.x>0&&next.x<.03f&&next.z<5.f);for(int i=0;i<100;++i)next=continuity.update({.3f,-.2f,18},16,.5f,false);assert(length(next-V{.3f,-.2f,18})<.01f);
 assert(transitionWeight(.2f,0,0,16)>.9f&&transitionWeight(.2f,.2f,1,16)<1.f);
 PlayerFollow<V> player,elastic;player.update({},16,0,.8f,false,true);elastic.update({},16,0,.8f,true,true);auto pa=player.update({0,0,10},16,30,.8f,false,false);auto ea=elastic.update({0,0,10},16,30,.8f,true,false);assert(pa.z>ea.z&&pa.z<=10.f&&ea.z>=6.f);
 assert(supportedLayout(1)&&supportedLayout(7)&&!supportedLayout(0)&&!supportedLayout(5));
 RelativeContinuity<V> relative;relative.update({0,0,2},1.f,16,0,300,false);auto mid=relative.update({1,0,6},2.f,16,1,300,false);assert(mid.x>0&&mid.x<.1f&&relative.scale>1.f&&relative.scale<1.1f);for(int i=0;i<150;++i)mid=relative.update({1,0,6},2.f,16,.2f,300,false);assert(length(mid-V{1,0,6})<.01f&&std::abs(relative.scale-2.f)<.01f);
 RenderFollow<V> rf,ef;rf.update({}, {}, {},16,.8f,350,false,true,true);ef.update({}, {}, {},16,.8f,350,true,true,true);
 for(int i=1;i<160;++i){const V cam{0,0,float(i)*.5f};const V tick{0,0,float(i/5)*2.5f};const auto p=rf.update(cam,tick,{0,0,50},10,.8f,350,false,true,false);const auto e=ef.update(cam,tick,{0,0,50},10,.8f,350,true,true,false);assert(std::isfinite(p.z)&&std::isfinite(e.z));if(i>40){assert(length(p-cam)<3.f&&length(e-cam)<4.f&&e.z<p.z);}}
 for(int i=0;i<150;++i){rf.update({0,0,80},{0,0,80},{},16,.8f,350,false,true,false);}
 assert(length(rf.residual)<.01f&&length(rf.inertia)<.01f);
 RenderFollow<V> orbit;const V stationary{100,65,200};orbit.updateView({100,66.6f,205},stationary,stationary,{},16,.8f,350,true,true,true,true);
 for(int n=0;n<200;++n){const float a=float(n)*.06f;const auto p=orbit.updateView(stationary+V{5.f*std::sin(a),1.6f,5.f*std::cos(a)},stationary,stationary,{},16,.8f,350,true,true,true,false);assert(length(p-stationary)<.001f);}
 for(int n=0;n<100;++n){const V actual=stationary+V{0,0,float(n)*.48f};const auto p=orbit.updateView(actual+V{0,1.6f,5},actual,actual,{0,0,30},16,.8f,350,false,true,true,false);assert(length(p-actual)<3.f);}
 RenderFollow<V> jitter;const V rest{10,65,20};
 jitter.updateView(rest+V{0,1.6f,5},rest,rest,{},16,1.f,350,false,true,true,true);
 V prev=rest;
 for(int i=0;i<120;++i){const V noisy=rest+V{(i%2?1.f:-1.f)*.03f,0,0};auto p=jitter.updateView(rest+V{0,1.6f,5},noisy,noisy,{},16,1.f,350,false,true,true,false);assert(length(p-prev)<.03f&&length(p-rest)<.04f);prev=p;}
 auto corrected=jitter.updateView(rest+V{0,1.6f,5},rest,rest+V{2,0,0},{},16,1.f,350,false,true,true,false);
 assert(length(corrected-prev)<.08f);
 // Large stationary correction must converge gradually, not snap on the first render.
 RenderFollow<V> delayed;delayed.updateView(rest,rest,rest,{},16,1.f,350,false,true,true,true);
 auto first=delayed.updateView(rest,rest,rest+V{6,0,0},{},16,1.f,350,false,true,true,false);
 assert(length(first-rest)<.055f);
 for(int i=0;i<300;++i)first=delayed.updateView(rest,rest,rest+V{6,0,0},{},16,1.f,350,false,true,true,false);
 assert(length(first-(rest+V{6,0,0}))<.1f);
 ProjectionOrigin<V> eye;eye.update({}, {},16,.85f,true);for(int i=0;i<100;++i){auto p=eye.update({0,0,float(i)*.48f},{0,0,30},16,.85f,false);assert(std::isfinite(p.z)&&length(p-V{0,0,float(i)*.48f})<=1.101f);}
}
