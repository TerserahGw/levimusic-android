#include "../src/CinematicSmart.hpp"
#include <cassert>
int main(){
 using namespace lyra_cine_smart;
 lyra_terrain::Result t;
 t.kind=lyra_terrain::Kind::Underwater;
 assert(!cameraTerrainRestricted(t)); // ambiguous contact alone is insufficient
 t.kind=lyra_terrain::Kind::Room;assert(cameraTerrainRestricted(t));
 t.kind=lyra_terrain::Kind::Covered;assert(cameraTerrainRestricted(t));
 t.kind=lyra_terrain::Kind::Cave;assert(cameraTerrainRestricted(t));
 t.kind=lyra_terrain::Kind::Open;assert(!cameraTerrainRestricted(t));
 assert(trackCardAlpha(1000,1000,0,3000,true)==0.f);
 assert(trackCardAlpha(1350,1000,0,3000,true)==1.f);
 assert(trackCardAlpha(2000,1000,1800,3000,true)==1.f);
 assert(trackCardAlpha(4600,1000,1800,3000,true)>0.f);
 assert(trackCardAlpha(4800,1000,1800,3000,true)==0.f);
 assert(trackCardAlpha(17500,1000,0,3000,true)==0.f);
 assert(trackCardAlpha(1350,1000,0,3000,false)==0.f);
 assert(trackCardAlpha(16750,1000,12000,6000,true)>0.f);
 assert(trackCardAlpha(16750,1000,12000,6000,true)<1.f);
 assert(trackCardAlpha(17000,1000,12000,6000,true)==0.f);
 assert(trackCardAlpha(2000,1000,500,1000,true)==1.f); // stale readiness is not current
 assert(trackCardAlpha(999,1000,0,3000,true)==0.f);
 assert(trackCardAlpha(1600,1000,1800,3000,true)==1.f);
}
