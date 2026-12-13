#include "../src/ReactiveAtmosphere.hpp"
#include <cassert>
int main(){
 using namespace lyra_atmosphere;
 lyra_cine_smart::Cue c{};c.timed=true;c.vocal=true;c.audioValid=true;c.energy=.9f;
 assert(target(c,100,true).aurora>1.f);
 assert(target(c,100,false).aurora==1.f);
 assert(target(c,0,true).aurora==1.f);
 Director d;assert(d.update(c,100,true,0,true).aurora>1.f);
 c.energy=.1f;auto a=d.update(c,100,true,.016f,false);assert(a.aurora>1.f);
 c.elapsed=5000;assert(d.update(c,100,false,.016f,false).aurora==1.f);
 Waves w;w.update(1,true,.8f,0,0,0,.1f,false);
 w.update(2,true,.8f,1,2,3,.1f,false);assert(w.waves[0].energy>.7f);
 w.update(2,true,.8f,1,2,3,.1f,false);assert(Waves::opacity(w.waves[0])>0.f);
 w.update(3,false,.8f,0,0,0,.1f,false);assert(Waves::opacity(w.waves[0])==0.f);
 assert(waveReserve(3,true)==144&&waveReserve(0,false)==0);
}
