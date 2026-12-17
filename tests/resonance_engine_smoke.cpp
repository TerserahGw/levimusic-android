#include "../src/SharedMusicSignal.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lyra_music_signal;
 Bus b(true);
 auto a=b.publish(.9f,.3f,.1f,.8f,.7f,120,.8f,1,1000);
 assert(a.valid&&a.bass>0&&a.bass<.9f&&a.bass>a.mid&&a.mid>a.treble);
 auto repeat=b.publish(.9f,.3f,.1f,.8f,.7f,120,.8f,1,1000);
 assert(repeat.bass==a.bass&&repeat.energy==a.energy);
 auto peak=b.publish(.95f,.5f,.2f,.9f,.8f,120,.8f,2,1033);
 assert(peak.bass>a.bass&&peak.beatAt==1033&&peak.onset>0);
 auto silence=b.publish(0,0,0,0,0,120,.8f,2,1066);
 assert(silence.bass<peak.bass&&silence.bass>0);
 assert(!b.read().fresh(1500));
 b.clear();assert(!b.read().valid);
 auto quiet=b.publish(NAN,0,0,0,0,0,0,0,2000);
 assert(quiet.bass==0&&quiet.energy==0);
 resonanceEnabled=false;auto raw=b.publish(.8f,.4f,.1f,.7f,.5f,0,0,0,2033);
 assert(raw.bass==.8f&&raw.energy==.5f);
 resonanceEnabled=true;auto restart=b.publish(.8f,.4f,.1f,.7f,.5f,0,0,0,2066);
 assert(restart.bass<raw.bass);
 resonanceIntensity=0;
 auto zero=b.publish(.8f,.4f,.1f,.7f,.5f,0,0,0,2099);
 assert(zero.energy>0);
 assert(zero.bass==0&&zero.onset==0);
 resonanceIntensity=75;b.clear();
 auto first=b.publish(.7f,.3f,.2f,.8f,.6f,120,.8f,8,4000);
 auto stale=b.publish(.7f,.3f,.2f,.8f,.6f,120,.8f,8,3999);
 assert(first.stamp==stale.stamp&&first.bass==stale.bass);
 auto fresh=b.publish(.7f,.3f,.2f,.8f,.6f,120,.8f,0,4500);
 assert(fresh.beatAt==0&&fresh.serial==0&&fresh.bass<.7f);
 // A slow frame must not refresh the old beat; rate-independent smoothing stays bounded.
 for(int i=1;i<=150;++i){
  auto f=b.publish(i%2?.95f:0.f,.2f,.3f,.8f,.6f,180,.8f,unsigned(i/8),4500+uint64_t(i)*16);
  assert(std::isfinite(f.bass)&&f.bass>=0&&f.bass<=1&&f.onset>=0&&f.onset<=1);
 }
}
