#include "../src/InfiniteAurora.hpp"
#include "../src/CosmosDirector.hpp"
#include "../src/InfiniteMeteor.hpp"
#include "../src/DeepSpaceWorld.hpp"
#include "../src/AstronomicalSky.hpp"
#include <cassert>
#include <set>
#include <string_view>
int main(){
 using namespace lyra_cosmos;
 using namespace lyra_cosmos_director;
 const auto observation=stamp(Aurora|lyra_cosmos_director::Meteor,1000);
 assert(fresh(observation,1200)==(Aurora|lyra_cosmos_director::Meteor)&&fresh(observation,1400)==0);
 assert(preferred(Aurora,false,false,0,.5f)==2&&preferred(Aurora,true,false,0,.5f)==-1);
 assert(preferred(lyra_cosmos_director::Meteor,false,true,0,.9f)==-1&&skyAim(Aurora,false,false,.5f)>0.f);
 assert(skyAim(Aurora,true,false,1.f)==0.f);
 assert(preferred(lyra_cosmos_director::Meteor,false,false,0,.8f)==3);
 assert(preferred(Constellation,false,false,2,.2f)==1);
 assert(targetWeight(lyra_cosmos_director::Meteor,false,false,.5f)>targetWeight(Aurora,false,false,.5f));
 assert(targetWeight(Aurora,true,false,1.f)==0.f&&targetWeight(Aurora,false,true,1.f)==0.f);
 const auto encoded=decode(encode({.3f,.8f,-.2f})),expected=unit({.3f,.8f,-.2f});
 assert(std::abs(encoded.x-expected.x)<.02f&&std::abs(encoded.y-expected.y)<.02f&&std::abs(encoded.z-expected.z)<.02f);
 const auto zero=decode(encode({}));assert(zero.x==0.f&&zero.y==0.f&&zero.z==0.f);
 const auto packet=lyra_cosmos_director::observation(Aurora,{.3f,.8f,-.2f},0xffffff00ULL);
 const auto snapshot=readObservation(packet,0x100000020ULL);
 assert(snapshot.mask==Aurora&&std::abs(snapshot.direction.y-expected.y)<.02f);
 assert(readObservation(packet,0x100000100ULL).mask==0);
 assert(readObservation(packet,0xfffffeffULL).mask==0);
 assert(trailWidth(.5f,0.f)>trailWidth(0.f,0.f)&&trailWidth(.5f,1.f)>trailWidth(.5f,0.f));
 assert(lyricRowOffset(Aurora,true,false)<0.f&&lyricRowOffset(Aurora,true,true)==0.f&&lyricRowOffset(Aurora,false,false)==0.f);
 const auto t0=trail(0.f,.5f,2,8.f,1.4f),t1=trail(6.2831853f,.5f,2,8.f,1.4f);
 assert(std::abs(t0.x-t1.x)<.001f&&std::abs(t0.y-t1.y)<.001f&&std::abs(t0.z-t1.z)<.001f);
 assert(trailAlpha(0.f,1.f)==0.f&&trailAlpha(1.f,1.f)==0.f&&trailAlpha(.5f,1.f)>trailAlpha(.5f,0.f));
 Config c;
 Config quiet=c,loud=c;quiet.intensity=25;loud.intensity=200;
 assert(laneSpacing(quiet)>laneSpacing(c)&&laneSpacing(c)>laneSpacing(loud));
 assert(std::abs(baseSample(128.,5,loud).z-baseSample(128.,4,loud).z)<std::abs(baseSample(128.,5,quiet).z-baseSample(128.,4,quiet).z));
 assert(boundaryFade(0,8,false,true)==0.&&boundaryFade(8,8,true,false)==0.);
 assert(boundaryFade(0,8,true,true)==1.&&boundaryFade(8,8,true,true)==1.);
 assert(boundaryFade(4,8,false,false)==1.);
 const auto nearDense=nearby(10000.,-10000.,loud);assert(nearDense.count>0&&nearDense.count<=nearDense.entries.size());
 StableSelection stable;
 auto selection=nearby(0.,0.,loud);
 stable.update(selection,8,0.,0.,loud,.1);
 const auto first=selection.entries[0];const double firstGain=stable.gain(first);
 assert(firstGain>0.&&firstGain<1.);
 selection=nearby(1.,1.,loud);stable.update(selection,8,1.,1.,loud,.1);
 assert(stable.gain(first)>firstGain);
 selection=nearby(1000.,1000.,loud);stable.update(selection,8,1000.,1000.,loud,.1);
 assert(stable.gain(first)==0.);
 ChunkCache densityCache;const auto initial=densityCache.get({0,3,0},quiet)[0].z;
 assert(densityCache.get({0,3,0},loud)[0].z!=initial);
 auto a=sample(32.,1,0,c,0.),b=sample(64.,1,0,c,0.);
 auto p=volumePoint(a,.06,-1.,thickness(100),0,0,0),q=volumePoint(b,.06,-1.,thickness(100),0,0,0),r=volumePoint(b,.12,0.,thickness(100),0,0,0);
 // Nonzero XZ projected area when looking from directly below.
 assert(std::abs((q.x-p.x)*(r.z-p.z)-(q.z-p.z)*(r.x-p.x))>1.);
 assert(thickness(300)>thickness(100));
 Config dense=c;dense.length=200;dense.width=150;
 assert(baseSample(123.,1,dense).z!=baseSample(123.,1,c).z);
 EventClock eventClock;
 assert(eventClock.update(10000,100)==10000);
 assert(eventClock.update(10100,200)==10200);
 assert(eventClock.update(10200,0)==10200);
 assert(eventClock.update(10300,50)==10250);
 bool found=false;
 for(int i=0;i<20&&!found;++i)for(int j=0;j<20&&!found;++j)for(int t=1000;t<8900&&!found;t+=100){
   lyra_cosmos::Meteor m{},n{};
   if(!meteorAt(i,j,0,t,100,15,m)||!meteorAt(i,j,0,t+20,100,15,n))continue;
   assert(n.progress>m.progress&&n.y<m.y&&m.id==n.id);
   auto again=m;assert(meteorAt(i,j,0,t,100,15,again)&&m.x==again.x&&m.z==again.z);
   found=true;
 }
 assert(found);
 for(auto t:{1000LL,9000LL,180000LL})assert(nearbyMeteors(-6000,8000,t,768,100,15).count<=128);
 const auto clouds=cloudsNear(-6200.,8000.,660,15,7);
 const auto moved=cloudsNear(-6190.,8010.,660,15,7);
 assert(clouds.count>0&&clouds.count<=64);
 bool common=false;
 for(std::size_t i=0;i<clouds.count;++i)for(std::size_t j=0;j<moved.count;++j){
   if(clouds.items[i].id!=moved.items[j].id)continue;
   common=true;assert(clouds.items[i].x==moved.items[j].x&&clouds.items[i].z==moved.items[j].z&&clouds.items[i].y==moved.items[j].y);
 }
 assert(common);
 const auto stream=streamPoint(128.,-7,25.,.4,7),same=streamPoint(128.,-7,25.,.4,7);
 assert(stream.x==same.x&&stream.z==same.z&&stream.y==same.y);
 ChunkCache cache;const auto& points=cache.get({0,0,0},c);
 LodMorph lod;lod.update(4,0.);lod.update(8,0.);
 assert(lod.level==8&&lod.blend==0.);
 auto coarse=lod.sample(points,1);
 assert(std::abs(coarse.z-(points[0].z+points[8].z)*.5)<1e-8);
 for(int i=0;i<4;++i)lod.update(8,.15);
 assert(lod.blend==1.&&lod.sample(points,1).z==points[4].z);
 lod.update(4,.01);assert(lod.level==4);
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
 V low{.5f,-.5f,.5f},high{.5f,.5f,.5f};
 assert(clipHorizon(low,high,0.f)&&low.y==0.f&&high.y==.5f);
 V below{0.f,-.2f,1.f},below2{1.f,-.1f,0.f};
 assert(!clipHorizon(below,below2,0.f));
 V behind{-.4f,.5f,-.6f},ahead{.5f,.5f,.8f},forward{0.f,0.f,1.f};
 assert(clipForward(behind,ahead,forward,.015f)&&std::abs(behind.z-.015f)<.00001f);
 V hiddenA{0.f,.1f,-1.f},hiddenB{.3f,.5f,-.2f};
 assert(!clipForward(hiddenA,hiddenB,forward,.015f));
 assert(std::abs(lineHalfWidth(80.f,100)-80.f*.0012f/3.f)<.00001f);
 assert(lineHalfWidth(80.f,25)<lineHalfWidth(80.f,100)&&lineHalfWidth(80.f,300)>lineHalfWidth(80.f,100));
 assert(lineOpacity(0)==0.f&&lineOpacity(100)==1.f);
 assert(lineBudget(300,true,62)==180&&lineBudget(2000,true,62)==448);
 assert(lineBudget(300,true,0)==0&&lineBudget(300,false,62)==0);
 assert(angularCoverage(1.f,0.f,0.f)>angularCoverage(1.f,1.f,0.f));
 assert(angularCoverage(.01f,1.f,0.f)==0.f&&angularCoverage(-1.f,0.f,0.f)==0.f);
 assert(linePriority(.7f,true)>linePriority(.73f,false));
 const V screenRight{1,0,0},screenUp{0,1,0};
 assert(segmentCoverage({-10,0,1},{1,0,1},forward,screenRight,screenUp)>.99f);
 assert(segmentCoverage({-20,10,1},{20,10,1},forward,screenRight,screenUp)==0.f);
 assert(segmentCoverage({-10,.2f,1},{1,.2f,1},forward,screenRight,screenUp)>.9f);
 const lyra_cosmos::Relative qa{0,0,0},qb{1,0,0},qc{1,1,.1f},qd{0,1,0};
 assert(!reverseForEye(qa,qb,qc,qd,lyra_cosmos::Relative{.5f,.5f,5}));
 assert(reverseForEye(qa,qb,qc,qd,lyra_cosmos::Relative{.5f,.5f,-5}));
 assert(!reverseForEye(qb,qa,qd,qc,lyra_cosmos::Relative{.5f,.5f,-5}));
 assert(magnitudeAlpha(0)>magnitudeAlpha(5));
 auto center=galactic(0,0);assert(std::abs(center.x+.05487556f)<1e-5f&&std::abs(center.y+.483835f)<1e-5f);
 assert(galacticGlow(0)>galacticGlow(lyra_astronomy::pi));
 for(std::size_t cap:{300U,900U,1600U,3600U}){
   const auto v=protectCatalog(cap,{cap/2,cap/2,cap/5,cap/12},true);
   assert(v.ground+v.ribbon+v.wave+v.trail<=cap-std::min(cap/4,std::size_t(320)));
   assert(v.ground>0&&v.ribbon>0);
   const auto unchanged=protectCatalog(cap,{cap/2,cap/2,0,0},false);
   assert(unchanged.ground==cap/2&&unchanged.ribbon==cap/2);
 }
 for(unsigned mask=1;mask<32;++mask){auto budget=skyBudget(3,mask,900,true);std::size_t used=0;for(unsigned i=0;i<5;++i)used+=starShare(budget,mask,i);assert(used==budget&&budget<=900);}

}
