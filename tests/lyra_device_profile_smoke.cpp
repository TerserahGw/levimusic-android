#include "../src/LyraDeviceProfile.hpp"
#include <cassert>
int main(){
 using namespace lyra_device;
 assert(classify(3072,8)==Tier::Low&&classify(6000,4)==Tier::Low);
 assert(classify(5800,8)==Tier::Mid&&classify(0,0)==Tier::Mid);
 assert(classify(7500,8)==Tier::Mid);
 assert(classify(7500,8,"SM8550")==Tier::High);
 assert(classify(12000,8,"SM6225")==Tier::Low);
 assert(classify(12000,8,"SM7635")==Tier::Mid);
 assert(classify(3072,8,"SM8650")==Tier::Low);
 assert(classify(0,0,"SM8650")==Tier::Mid);
 assert(classify(12000,8,"unknown-future-chip")==Tier::Mid);
 assert(!modernDefault(Tier::Low,true)&&!modernDefault(Tier::High,false)&&modernDefault(Tier::Mid,true));
 assert(qualityFloor(Tier::Low)==2&&qualityFloor(Tier::Mid)==1&&qualityFloor(Tier::High)==0);
}
