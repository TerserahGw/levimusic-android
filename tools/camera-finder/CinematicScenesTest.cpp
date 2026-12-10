#include "CinematicScenes.hpp"
#include <cassert>
#include <cmath>
#include <cstring>
int main(){
    using namespace lyra_cine;
    assert(timeline(0,20000).black==1);
    assert(timeline(800,20000).black==0);
    assert(timeline(20800,20000).progress==1);
    assert(timeline(21600,20000).black==1);
    for(int i=0;i<8;i++) for(int k=0;k<=100;k++){
        auto v=path(i,k/100.f,.7f,1);
        assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));
        assert(std::hypot(v.x,v.z)>=2.9f&&std::hypot(v.x,v.z)<=5.01f);
        assert(v.y>=-.66f&&v.y<=3.11f);
    }
}
