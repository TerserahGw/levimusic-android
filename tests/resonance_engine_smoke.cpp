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
 resonanceEnabled=true;resonanceIntensity=0;b.clear();
 auto zero=b.publish(.8f,.4f,.1f,.7f,.5f,0,0,0,3000);
 assert(zero.bass==0&&zero.onset==0);
}
