#include "../src/InfiniteAurora.hpp"
#include "../src/InfiniteMeteor.hpp"
#include "../src/AstronomicalSky.hpp"
#include <cassert>
#include <set>
#include <string_view>
int main(){
 using namespace lyra_cosmos;
 Config c;
 auto a=sample(32.,1,0,c,0.),b=sample(64.,1,0,c,0.);
 auto p=volumePoint(a,.06,-1.,thickness(100),0,0,0),q=volumePoint(b,.06,-1.,thickness(100),0,0,0),r=volumePoint(b,.12,0.,thickness(100),0,0,0);
 // Nonzero XZ projected area when looking from directly below.
 assert(std::abs((q.x-p.x)*(r.z-p.z)-(q.z-p.z)*(r.x-p.x))>1.);
 assert(thickness(300)>thickness(100));
 Config dense=c;dense.length=200;dense.width=150;
 assert(baseSample(123.,1,dense).z!=baseSample(123.,1,c).z);
 bool found=false;
 for(int i=0;i<20&&!found;++i)for(int j=0;j<20&&!found;++j)for(int t=1000;t<8900&&!found;t+=100){
   Meteor m{},n{};
   if(!meteorAt(i,j,0,t,100,15,m)||!meteorAt(i,j,0,t+20,100,15,n))continue;
   assert(n.progress>m.progress&&n.y<m.y);
   auto again=m;assert(meteorAt(i,j,0,t,100,15,again)&&m.x==again.x&&m.z==again.z);
   found=true;
 }
 assert(found);
 for(auto t:{1000LL,9000LL,180000LL})assert(nearbyMeteors(-6000,8000,t,768,100,15).count<=128);
 using namespace lyra_astronomy;
 assert(stars.size()==5044&&lines.size()==743&&names.size()==89);
 std::set<std::string_view> unique;
 for(auto& n:names)unique.insert(n.name);
 assert(unique.size()==88);
 Observer eq(0,0);auto zenith=eq.project({1,0,0});
 assert(std::abs(zenith.y-1)<1e-6);
 Observer north(90,0);assert(std::abs(north.project({0,1,0}).y-1)<1e-6);
 auto east=eq.project({0,0,1});assert(east.x>.99f);
 for(auto& star:stars){auto v=eq.project(star.v);assert(std::abs(v.x*v.x+v.y*v.y+v.z*v.z-1)<.001f);}
 assert(std::abs(sidereal(946728000,0)-wrap(280.46061837*lyra_astronomy::rad))<1e-6);
 assert(magnitudeAlpha(0)>magnitudeAlpha(5));
 auto center=galactic(0,0);assert(std::abs(center.x+.05487556f)<1e-5f&&std::abs(center.y+.483835f)<1e-5f);
 assert(galacticGlow(0)>galacticGlow(lyra_astronomy::pi));
 for(unsigned mask=1;mask<32;++mask){auto budget=skyBudget(3,mask,900,true);std::size_t used=0;for(unsigned i=0;i<5;++i)used+=starShare(budget,mask,i);assert(used==budget&&budget<=900);}

}
