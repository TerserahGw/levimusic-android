#include "../src/NativeFlightState.hpp"
#include <cassert>
int main(){
    using namespace lm_native_flight;
    GlideLatch g;
    assert(!g.update(false,false,false,1000,1000));
    assert(g.update(true,true,false,1000,1000));
    assert(g.update(true,false,false,1050,1050));
    assert(!g.update(true,false,false,1350,1350));
    assert(g.update(true,true,false,1400,1400));
    assert(!g.update(true,true,true,1450,1450));
    assert(!g.update(true,false,false,1500,1500));
    assert(!g.update(true,true,false,1500,1900));
    assert(posture(0,true,false,.8f)==0.f);
    assert(posture(0,true,true,.1f)==1.f);
    assert(posture(0,false,false,.7f)==.7f);
    assert(posture(1,true,true,1.f)==0.f);
    assert(posture(2,true,false,0.f)==1.f);
}
