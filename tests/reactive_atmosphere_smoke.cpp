#include "../src/ReactiveAtmosphere.hpp"
#include <cassert>
#include "../src/CelestialVisuals.hpp"
#include "../src/AmbientEnvironment.hpp"
struct V{float x=0,y=0,z=0; V operator-(V o)const{return {x-o.x,y-o.y,z-o.z};}};
int main(){
 using namespace lyra_atmosphere;
 lyra_cine_smart::Cue c{};c.timed=true;c.vocal=true;c.audioValid=true;c.energy=.9f;
 assert(target(c,100,true).aurora>1.f);
 assert(target(c,100,false).aurora==1.f);
 assert(target(c,0,true).aurora==1.f);
 Director d;assert(d.update(c,100,true,0,true).aurora>1.f);
 c.energy=.1f;auto a=d.update(c,100,true,.016f,false);assert(a.aurora>1.f);
 c.elapsed=5000;assert(d.update(c,100,false,.016f,false).aurora==1.f);
 using P=lyra_cine_smart::Phase;
 PhaseHold latch;assert(latch.update(P::Quiet,0,true)==P::Quiet);
 assert(latch.update(P::Climax,.1f,false)==P::Quiet);
 assert(latch.update(P::Quiet,.1f,false)==P::Quiet);
 for(int i=0;i<5;++i)latch.update(P::Climax,.1f,false);
 assert(latch.current==P::Climax);
 c.energy=.3f;c.futureEnergy=.7f;assert(anticipation(c)>.9f);
 c.audioValid=false;assert(anticipation(c)==0.f);
 const auto look=phaseLook(P::Climax,100,true);
 assert(effectGain(look.aurora,0)==1.f&&effectAmount(look.palette,0)==0.f);
 assert(effectGain(look.aurora,100)==look.aurora);
 assert(effectGain(.72f,50)>.72f&&effectGain(.72f,50)<1.f);
 assert(motionDetail(0,true)==1.f&&motionDetail(42,true)<motionDetail(42,false));
 assert(motionDetail(150,true)>=.44f);
 assert(secondaryDetail(1.f,1.f)==1.f&&secondaryDetail(.45f,1.f)==0.f);
 assert(secondaryDetail(1.f,0.f)==0.f&&secondaryDetail(NAN,1.f)==0.f);
 assert(secondaryDetail(motionDetail(42,true),1.f)<secondaryDetail(motionDetail(42,false),1.f));
 TravelDetail travel;
 const float flightDetail=travel.update(42.f,true,true,.1f,false);
 assert(flightDetail<1.f&&flightDetail>motionDetail(42.f,true));
 for(int i=0;i<15;++i)travel.update(42.f,true,true,.1f,false);
 const float beforeLand=travel.value;
 const float afterLand=travel.update(0.f,false,true,.1f,false);
 assert(afterLand>beforeLand&&afterLand<.7f);
 for(int i=0;i<40;++i)travel.update(0.f,false,true,.1f,false);
 assert(travel.value>.99f);
 assert(travel.update(42.f,true,false,.1f,false)==1.f);
 for(int style=0;style<8;++style)for(unsigned i=0;i<560;++i)
  assert(lyra_sky::particle(lyra_sky::fallback,style,i)==lyra_sky::particle(lyra_sky::fallback,style,i%21));
 assert(clockGain(1,look,.5f,.5f)>clockGain(0,look,.5f,.5f));
 assert(shotFocus(12,0,0)>shotFocus(6,1,1));
 assert(std::abs(effectClock(1,look,.5f,.5f,0.f)-1.275f)<.0001f);
 for(unsigned i=0;i<5;++i){
  const auto off=celestialPose(i,1,1,0);
  assert(off.size==1&&off.arc==1&&off.glow==1);
  const auto on=celestialPose(i,1,1,1);
  assert(on.size>=1&&on.size<=1.16f&&on.arc>=1&&on.arc<=1.17f&&on.glow>=1&&on.glow<=1.17f);
 }
 assert(celestialPose(3,1,0,1).arc>celestialPose(2,1,0,1).arc);
 const auto g=groundLook(look,1,1,1,1);
 assert(g.radius>1&&g.radius<1.12f&&g.height>1&&g.width>1);
 const auto neutral=groundLook(look,1,1,1,0);
 assert(neutral.radius==1&&neutral.height==1&&neutral.width==1&&neutral.rotation==1);
 assert(clockStep(2,.1f,1)>2&&clockStep(2,0,1)==2);
 assert(timelineJump(100,3000)&&timelineJump(1000,200)&&!timelineJump(100,200));
 assert(std::abs(auroraFold(1,2,1,24,1,1))<=.0491f);
 assert(waveGroundY(10,9.5f,true)>9.5f&&waveGroundY(10,4,true)>10);
 const auto base=lyra_sky::fallback;
 assert(lyra_sky::harmonicPalette(base,0,0,1)==base);
 const auto graded=lyra_sky::harmonicPalette(base,0,.5f,.5f);
 assert(graded!=base);
 for(size_t i=0;i<3;++i)assert(lyra_sky::hsv(graded[i]).v<=lyra_sky::hsv(base[i]).v+.0001f);
 for(size_t quota=0;quota<=600;++quota){
  const auto plan=lyra_sky::nebulaPlan(quota,6,5,8,true);
  assert(plan.cost<=quota&&plan.clouds<=6&&plan.layers<=5);
 }
 assert(lyra_sky::nebulaPlan(96,3,2,8,true).rings==2);
 lyra_ambient::AuroraFollow<V> slow,fast;
 slow.update({0,5,0},0);fast.update({0,5,0},0);
 const auto slowP=slow.update({20,100,0},.1f,0);
 const auto fastP=fast.update({20,100,0},.1f,40);
 assert(fastP.x>slowP.x&&fastP.x<20&&fastP.y==5);
 const auto wide=shotLook(12,0,0,1);
 const auto close=shotLook(6,1,1,1);
 assert(wide.sky>1&&close.sky<1&&close.particles<wide.particles);
 assert(shotLook(6,0,1,1).particles==shotLook(6,0,0,1).particles);
 const auto neutralShot=shotLook(6,1,1,0);
 assert(neutralShot.sky==1&&neutralShot.particles==1&&neutralShot.ground==1);
 ShotBlend shot;
 assert(shot.update(wide,0,true).sky==wide.sky);
 const auto transition=shot.update(close,.1f,false);
 assert(transition.sky<wide.sky&&transition.sky>close.sky);
 Director song;
 lyra_cine_smart::Cue songCue{};songCue.audioValid=true;songCue.energy=.9f;
 const auto oldLook=song.update(songCue,100,true,0,true);
 songCue.energy=.1f;
 const auto newLook=song.update(songCue,100,true,.1f,true,true);
 assert(newLook.aurora<oldLook.aurora&&newLook.aurora>.83f);
 TrackTransition track;
 assert(!track.changed(trackKey("first")));
 assert(!track.changed(0)&&!track.changed(trackKey("first")));
 assert(track.changed(trackKey("second")));
 assert(track.update(.1f)<1.f);
 for(int i=0;i<30;++i)track.update(.1f);
 assert(track.gain>.98f);
 assert(trackKey("first")!=trackKey("second")&&trackKey("")==0);
 Waves w;w.update(1,true,.8f,0,0,0,.1f,false);
 w.update(2,true,.8f,1,2,3,.1f,false);assert(w.waves[0].energy>.7f);assert(activeWaveReserve(2,w)==32);
 w.update(2,true,.8f,1,2,3,.1f,false);assert(Waves::opacity(w.waves[0])>0.f);
 w.update(3,false,.8f,0,0,0,.1f,false);assert(Waves::opacity(w.waves[0])==0.f);
 w.update(20,true,.8f,0,0,0,.1f,false);w.update(21,true,.8f,0,0,0,.1f,false);assert(activeWaves(w)==1);
 w.update(1,true,.8f,0,0,0,.1f,false);assert(activeWaves(w)==0);
 assert(waveReserve(3,true)==144&&waveReserve(0,false)==0);
 assert(lyra_atmosphere::motionDetail(NAN,true)==1.f);
}
