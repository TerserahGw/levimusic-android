#include "../src/MusicReactivity.hpp"
#include "../src/NativeCandidate26703.hpp"
#include <cassert>
#include <limits>
int main(){
 lyra_music::Response r;lyra_music::Input s{.8f,.4f,.6f,.9f,.7f,1,true};
 r.update(s,.1f,2,100,50,50);
 assert(r.bass>0&&r.energy>0&&r.beat==0);
 s.serial=2;r.update(s,.1f,2,100,50,50);assert(r.beat>.5f);
 auto b=r.beat;r.update(s,.1f,2,100,50,50);assert(r.beat<b);
 s.serial=0;r.update(s,.01f,2,100,50,50);assert(r.beat==0.f);
 s.serial=1;r.update(s,.01f,2,100,50,50);assert(r.beat>0.f);
 r.update(s,.01f,2,0,50,50);assert(r.beat==0.f);
 assert(r.effect(1,0,2)==0&&r.effect(1,100,0)==0);
 assert(r.effect(1,100,1)>=r.effect(1,100,2));
 s.fresh=false;for(int i=0;i<100;++i)r.update(s,.1f,2,100,50,50);
 assert(r.bass<.001f&&r.beat<.001f&&r.energy<.001f);
 s.fresh=true;s.bass=std::numeric_limits<float>::quiet_NaN();
 r.update(s,.1f,0,100,50,50);assert(std::isfinite(r.bass)&&r.effect(0,100,0)==0);
 lyra_music::Response lowStrength;
 s.fresh=true;s.energy=.95f;s.serial=10;
 for(int i=0;i<50;++i)lowStrength.update(s,.1f,1,20,50,50);
 assert(lowStrength.energy<.21f&&lowStrength.analysisEnergy>.9f);
 using Phase=lyra_music::SongPhase;
 assert(lyra_music::songPhase(1000,180000,0,true)==Phase::Intro);
 assert(lyra_music::songPhase(50000,180000,1,true)==Phase::VocalCue);
 assert(lyra_music::songPhase(50000,180000,0,true)==Phase::InstrumentalGap);
 assert(lyra_music::songPhase(178000,180000,0,true)==Phase::Outro);
 assert(lyra_music::songPhase(1000,180000,-1,true)==Phase::Unknown);
 assert(lyra_music::phaseGain(Phase::Intro,0,100)==1.f);
 assert(lyra_music::autoStyle(7,7,.8f,true)==5&&lyra_music::autoStyle(5,7,.55f,true)==5);
 assert(lyra_music::autoStyle(3,7,.35f,true)==7&&lyra_music::autoStyle(5,7,.9f,false)==7);
 assert(lyra_music::vocalProtection(1.f,false,1.f)==1.f&&lyra_music::vocalProtection(1.f,true,0.f)==1.f);
 assert(std::abs(lyra_music::vocalProtection(1.f,true,1.f)-.76f)<.001f);
 lyra_music::SceneDirector director;
 for(int i=0;i<20;++i)director.update(true,.05f,.1f,1);
 assert(director.current==lyra_music::EnergyScene::Quiet&&director.gain<1.f);
 for(int i=0;i<20;++i)director.update(true,.9f,.1f,1);
 assert(director.current==lyra_music::EnergyScene::Peak&&director.gain>1.f);
 for(int i=0;i<30;++i)director.update(false,.9f,.1f,1);
 assert(director.current==lyra_music::EnergyScene::Unknown&&std::abs(director.gain-1.f)<.01f);
 assert(lyra_26703::bindings.size()==7&&lyra_26703::buildId.size()==40&&lyra_26703::sha256.size()==64);
 assert(lyra_26703::hookReady);
 assert(lyra_26703::profile.rendererPlayer==0x440&&lyra_26703::profile.camera==0x61c);
 assert(lyra_26703::profile.tessellator==0xb0&&lyra_26703::profile.rotation==0x240&&lyra_26703::profile.level==0x1f0);
 assert(lyra_26703::stateVector==0x230&&lyra_26703::solidVtableSlot==0x1c0);
 for(auto b:lyra_26703::bindings)assert(b.rva%4==0&&lm_world3d::patternBytes(b.pattern)>=32);
 for(auto p:lm_world3d::profiles)assert(p.buildId!=lyra_26703::buildId);
}
