#include "../src/InfiniteAurora.hpp"
#include <cassert>
#include <limits>
using namespace lyra_cosmos;
int main(){
    Config c;
    auto a=sample(128.,-2,0,c,.6),b=sample(1.*tile,-2,0,c,.6);
    assert(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.alpha==b.alpha);
    auto left=sample(-128.,-1,0,c,.2),right=sample(-128.+1e-5,-1,0,c,.2);
    assert(std::abs(left.z-right.z)<.001&&std::abs(left.alpha-right.alpha)<.001);
    assert(sample(10,0,0,c,0).x==10&&sample(200,0,0,c,0).x==200);
    assert(sample(50,0,0,c,0).y==sample(50,0,0,c,2).y);
    auto old=sample(512.,3,0,c,.3);auto far=nearby(5000.,-5000.,c);
    assert(far.count>0&&far.count<=far.entries.size());
    auto back=sample(512.,3,0,c,.3);
    assert(old.z==back.z&&old.y==back.y&&old.alpha==back.alpha);
    Config other=c;other.seed=123;
    assert(sample(512.,3,0,other,.3).z!=old.z);
    for(auto x:{-29999900.,-128.,0.,127.999,128.,29999900.}){
        auto chunks=nearby(x,x,c);assert(chunks.count>0);
        for(std::size_t i=1;i<chunks.count;++i)assert(chunks.entries[i-1].distance<=chunks.entries[i].distance);
        auto e=sample(x,std::int64_t(std::floor(x/laneWidth)),2,c,.1);
        assert(std::isfinite(e.z)&&std::isfinite(e.y)&&e.alpha>=0&&e.alpha<=1);
    }
    c.distance=768;assert(nearby(0,0,c).count<=225);
    assert(nearby(std::numeric_limits<double>::quiet_NaN(),0,c).count==0);
    assert(distanceFade({0,150,0,70,1},0,0,384)==1);
    assert(distanceFade({384,150,0,70,1},0,0,384)==0);
    assert(opacity(0)==0&&opacity(1)==0&&opacity(.25)>.5);
    assert(segments(0)==4&&segments(3)==32);
    // The old modulo-before-speed implementation jumped at 120s.
    auto p=sample(500,0,0,c,phase(119999,65));
    auto q=sample(500,0,0,c,phase(120001,65));
    assert(std::abs(p.z-q.z)<.01);
    auto low=sample(1000,3,0,c,1),upper=sample(1000,3,1,c,1);
    assert(upper.z!=low.z&&upper.alpha<=low.alpha);
    Config dense=c;dense.density=100;Config sparse=c;sparse.density=10;
    assert(sample(300,1,0,dense,1).alpha>=sample(300,1,0,sparse,1).alpha);
}
