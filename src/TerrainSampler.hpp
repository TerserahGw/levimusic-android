#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cmath>

namespace lyra_terrain {
struct BlockPos { int x=0,y=0,z=0; };
enum class Kind { Unknown, Open, Covered, Room, Cave, Underwater };
struct Budget { int radius, depth, queries, intervalMs, refreshMs; };
inline Budget budget(int pressure,bool moving){
    pressure=std::clamp(pressure,0,2);
    if(pressure==2)return {4,8,20,300,900};
    if(pressure==1||moving)return {6,10,32,150,650};
    return {8,12,48,100,1200};
}
inline bool nearby(BlockPos a,BlockPos b,int horizontal=3,int vertical=2){
    return std::abs(int64_t(a.x)-b.x)<=horizontal&&std::abs(int64_t(a.z)-b.z)<=horizontal&&std::abs(int64_t(a.y)-b.y)<=vertical;
}
// Complete an in-flight scan promptly; only new scans use the slower
// refresh interval. A changed block invalidates stationary cache reuse.
inline int refreshInterval(const Budget& b,bool sameBlock){
    return sameBlock?b.refreshMs:std::min(b.refreshMs,b.intervalMs*2);
}
struct Result {
    Kind kind=Kind::Unknown;
    BlockPos feet{};
    int roof=0,walls=0,groundHits=0,queries=0,positives=0;
    bool groundKnown=false;
    int groundY=0; // upper surface of center-column solid; never inferred from nearby columns
    std::array<int,5> surface{};
    std::array<bool,5> surfaceKnown{};
    // Exact positive block samples, indexed by ray. Negative results are not proof of air.
    std::array<BlockPos,26> hitBlocks{};
    std::array<bool,26> hitKnown{};
};
// Intersect a bounded camera segment with known solid voxel boxes. This is a
// conservative positive-evidence guard, not a full raycast or proof of clearance.
inline bool cameraObstructed(const Result& r,float ax,float ay,float az,float bx,float by,float bz){
    const std::array<float,3> a{ax,ay,az},b{bx,by,bz};
    for(int k=0;k<3;++k)if(!std::isfinite(a[k])||!std::isfinite(b[k]))return true;
    constexpr double margin=.15;
    for(size_t i=0;i<r.hitKnown.size();++i){
        if(!r.hitKnown[i])continue;
        const auto p=r.hitBlocks[i];const std::array<int,3> block{p.x,p.y,p.z};
        double enter=0.,exit=1.;bool intersects=true;
        for(int k=0;k<3;++k){
            const double start=a[k],delta=double(b[k])-start,lo=double(block[k])-margin,hi=double(block[k])+1.+margin;
            if(std::abs(delta)<1e-8){if(start<lo||start>hi){intersects=false;break;}continue;}
            double t0=(lo-start)/delta,t1=(hi-start)/delta;if(t0>t1)std::swap(t0,t1);
            enter=std::max(enter,t0);exit=std::min(exit,t1);if(enter>exit){intersects=false;break;}
        }
        if(intersects)return true;
    }
    return false;
}
// Enter on a completed positive enclosure scan. Require two consecutive
// non-enclosed known scans to leave; unknown is immediately neutral.
struct EnclosureLatch {
    bool enclosed=false;
    int clearCount=0;
    bool update(Kind kind){
        if(kind==Kind::Unknown||kind==Kind::Underwater){enclosed=false;clearCount=0;}
        else if(kind==Kind::Room||kind==Kind::Cave){enclosed=true;clearCount=0;}
        else if(enclosed&&++clearCount>=2){enclosed=false;clearCount=0;}
        return enclosed;
    }
};
struct Scan {
    static constexpr std::array<std::array<int,2>,5> columns{{{0,0},{2,0},{-2,0},{0,2},{0,-2}}};
    static constexpr std::array<std::array<int,2>,8> directions{{{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}}};
    Result result{};
    Budget limits=budget(0,false);
    int ray=0,step=0;
    bool active=false,done=false;
    void begin(BlockPos p,Budget b){*this=Scan{};result.feet=p;limits=b;active=true;}
    template<class Query> int advance(Query&& query,int cap){
        return advance(query,cap,[]{return false;});
    }
    template<class Query,class Stop> int advance(Query&& query,int cap,Stop&& stop){
        int calls=0;cap=std::clamp(cap,0,48);
        while(active&&!done&&calls<cap){
            // Cooperative time limit; an individual native call cannot be preempted.
            if(calls>0&&calls%4==0&&stop())break;
            auto p=result.feet;int length=0;
            if(ray<5){
                p.x+=columns[ray][0];p.z+=columns[ray][1];p.y-=step+1;length=limits.depth;
            }else if(ray<10){
                p.x+=columns[ray-5][0];p.z+=columns[ray-5][1];p.y+=step+2;length=limits.depth;
            }else{
                // Independent lower/upper rays preserve evidence at both heights.
                // Worst-case total query budget is unchanged from interleaved rays.
                const int wallRay=ray-10;const auto d=directions[wallRay/2];const int r=step+1;
                p.x+=d[0]*r;p.z+=d[1]*r;p.y+=wallRay%2;length=limits.radius;
            }
            const bool hit=query(p);++calls;++result.queries;
            if(hit){
                ++result.positives;result.hitBlocks[ray]=p;result.hitKnown[ray]=true;
                if(ray<5){++result.groundHits;result.surfaceKnown[ray]=true;result.surface[ray]=p.y+1;if(ray==0){result.groundKnown=true;result.groundY=p.y+1;}}
                else if(ray<10)++result.roof;
                else if((ray-10)%2==0||!result.hitKnown[ray-1])++result.walls;
            }
            if(hit||++step>=length){step=0;if(++ray==26){
                active=false;done=true;
                // Native isSolid returns only bool: all negatives may mean unavailable chunks.
                // Positive evidence near the player is required before inferring openness.
                if(result.roof>=3&&result.walls>=3)result.kind=result.walls>=6?Kind::Cave:Kind::Room;
                else if(result.roof>=3)result.kind=Kind::Covered;
                else if(result.groundKnown||result.groundHits>=2)result.kind=Kind::Open;
                else result.kind=Kind::Unknown;
            }}
        }
        return calls;
    }
};
inline const char* name(Kind kind){
    switch(kind){case Kind::Open:return "open-candidate";case Kind::Covered:return "covered";case Kind::Room:return "room-candidate";case Kind::Cave:return "cave-candidate";case Kind::Underwater:return "underwater";default:return "unknown";}
}
}
