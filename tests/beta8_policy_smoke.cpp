#include "../src/ImmersiveTransition.hpp"
#include "../src/CelestialVisuals.hpp"
#include <cassert>
int main(){
 lyra_immersive::Transition t;
 assert(t.update(2,true,false,100)==0);assert(t.update(0,true,false,200)==0);
 assert(t.update(2,true,false,300)==0);assert(t.update(2,true,false,490)==2);
 assert(t.update(1,true,false,500)==2);assert(t.update(1,true,false,1200)==1);
 assert(t.update(2,true,true,1210)==2);assert(t.update(0,false,false,1220)==0);
 assert(lyra_sky::compositions.size()==14);
 for(size_t i=0;i<lyra_sky::compositions.size();++i){
  lyra_sky::Composition c{};assert(lyra_sky::decodeComposition(lyra_sky::encodeComposition(lyra_sky::compositions[i]),c));assert(lyra_sky::compositionId(c)==int(i+1));
 }
}
