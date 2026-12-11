#include "../src/TerrainSampler.hpp"
#include <cassert>
using namespace lyra_terrain;
template<class Q> Result run(Q q,int pressure=0){
    Scan s;s.begin({0,64,0},budget(pressure,false));int total=0;
    while(!s.done){const int n=s.advance(q,s.limits.queries);assert(n>0&&n<=s.limits.queries);total+=n;assert(total<=260);}
    assert(s.result.queries==total);return s.result;
}
int main(){
    auto empty=run([](BlockPos){return false;});assert(empty.kind==Kind::Unknown&&!empty.groundKnown);
    auto open=run([](BlockPos p){return p.y<=63;});assert(open.kind==Kind::Open&&open.groundKnown&&open.groundY==64&&open.groundHits==5);
    auto room=run([](BlockPos p){return p.y<=63||p.y>=68||p.x==3||p.x==-3||p.z==3||p.z==-3;});assert(room.kind==Kind::Cave&&room.roof==5&&room.walls==8);
    auto smallRoom=run([](BlockPos p){return p.y<=63||p.y==68||((p.x==3||p.x==-3)&&p.z==0)||(p.x==0&&p.z==3);});assert(smallRoom.kind==Kind::Room&&smallRoom.walls==3);
    auto covered=run([](BlockPos p){return p.y<=63||p.y==68;});assert(covered.kind==Kind::Covered);
    auto nearbyGround=run([](BlockPos p){return p.x!=0&&p.y==62;});assert(!nearbyGround.groundKnown&&nearbyGround.groundHits==2&&nearbyGround.kind==Kind::Open);
    // Camera clearance is positive-only and must not classify empty samples as solid.
    assert(!cameraObstructed(empty,0.5f,65.5f,0.5f,5.5f,65.5f,0.5f));
    assert(!cameraObstructed(open,0.5f,65.5f,0.5f,5.5f,65.5f,0.5f));
    assert(cameraObstructed(room,0.5f,64.5f,0.5f,5.5f,64.5f,0.5f));
    assert(cameraObstructed(room,0.5f,65.5f,0.5f,5.5f,65.5f,0.5f));
    assert(!cameraObstructed(room,0.5f,66.5f,0.5f,5.5f,66.5f,0.5f)); // no sampled solid at this height
    auto upperWall=run([](BlockPos p){return p.y<=63||(p.y==65&&p.x==3&&p.z==0);});
    assert(upperWall.walls==1&&cameraObstructed(upperWall,0.5f,65.5f,0.5f,5.5f,65.5f,0.5f));
    assert(!cameraObstructed(upperWall,0.5f,64.5f,0.5f,5.5f,64.5f,0.5f));
    assert(!cameraObstructed(room,0.5f,65.5f,0.5f,1.5f,65.5f,0.5f));
    assert(cameraObstructed(covered,0.5f,65.5f,0.5f,0.5f,69.5f,0.5f));
    assert(cameraObstructed(open,0.5f,65.5f,0.5f,0.5f,63.5f,0.5f));
    assert(cameraObstructed(room,5.5f,64.5f,0.5f,0.5f,64.5f,0.5f));
    auto low=run([](BlockPos){return false;},2);assert(low.queries<empty.queries);
    assert(budget(2,false).queries<budget(0,false).queries&&budget(0,true).radius<budget(0,false).radius);
    assert(budget(0,false).intervalMs>=100&&budget(2,false).intervalMs>=300);
    assert(refreshInterval(budget(0,false),true)>=1000&&refreshInterval(budget(0,false),false)<=200);
    assert(nearby({1,64,1},{3,66,3})&&!nearby({1,64,1},{1,67,1}));
    EnclosureLatch latch;assert(latch.update(Kind::Cave));assert(latch.update(Kind::Open));assert(!latch.update(Kind::Open));
    assert(latch.update(Kind::Room));assert(!latch.update(Kind::Unknown));
    Scan timed;timed.begin({0,64,0},budget(0,false));
    assert(timed.advance([](BlockPos){return false;},48,[]{return true;})==4&&timed.active);
    assert(timed.result.queries==4);
    Scan interrupted;interrupted.begin({0,64,0},budget(0,false));interrupted.advance([](BlockPos){return true;},2);interrupted.begin({100,80,100},budget(1,false));assert(interrupted.result.queries==0&&interrupted.result.feet.x==100);
}
