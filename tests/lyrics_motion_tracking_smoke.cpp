#include "../src/LyricsMotionTracking.hpp"
#include <cassert>
struct V{float x=0,y=0,z=0;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,float n){return {a.x*n,a.y*n,a.z*n};}
int main(){
 using namespace lm_lyrics_motion;
 MotionState<V> m; m.observe({},1000);
 for(int i=1;i<=20;++i)m.observe({0,0,float(i)*2.f},1000+50*i);
 assert(m.speed>38.f&&m.speed<41.f);
 const float speed=m.speed;
 assert(!m.observe({0,0,40},2000)&&m.speed==speed);
 assert(length(m.prediction(2045,45))<=.651f);
 assert(m.freshSpeed(2500)==0&&length(m.prediction(2500,45))==0);
 assert(blendTarget(0,70,0,false)==0&&blendTarget(6,70,0,false)>.4f);
 assert(blendTarget(25,70,0,false)==1&&blendTarget(25,70,1,false)==0);
 assert(blendTarget(6,70,2,false)==0&&blendTarget(0,70,3,false)==1);
 float b=0;for(int i=0;i<30;++i){b=blendStep(b,1,16);}
 assert(b>.98f);
 for(int i=0;i<160;++i){b=blendStep(b,0,16);}
 assert(b==0);
 V p{};for(int i=0;i<200;++i){V target{0,0,float(i)*2};p=follow(p,target,.1f,.3f);assert(length(p-target)<=.301f);}
 m.observe({1000,0,1000},2050);assert(m.discontinuity&&m.speed==0&&length(m.velocity)==0);
 m.observe({1000,0,1000},3000);assert(m.discontinuity&&m.speed==0);
 assert(effectFraction(1)==.25f&&visualMotion(1)<.23f);
 assert(supportedLayout(1)&&supportedLayout(7)&&!supportedLayout(0)&&!supportedLayout(5));
}
