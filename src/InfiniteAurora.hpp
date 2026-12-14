#pragma once
// Deterministic open aurora curtains; no player-relative center, terrain writes,
// global allocations or stored world-sized grid. Coordinates stay in double.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>

namespace lyra_cosmos {
constexpr double tile=128., laneWidth=224., worldLimit=30000000.;
constexpr double pi=3.14159265358979323846;
inline double smooth(double x){x=std::clamp(x,0.,1.);return x*x*(3.-2.*x);}
inline std::uint64_t mix(std::uint64_t x){
    x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);
}
inline double random(std::int64_t a,std::int64_t b,std::uint64_t seed){
    return double(mix(std::uint64_t(a)*0x9e3779b97f4a7c15ULL^std::uint64_t(b)*0xd1b54a32d192ed03ULL^seed)>>11)*0x1p-53;
}
inline double noise(double x,std::int64_t lane,std::uint64_t seed){
    const auto i=std::int64_t(std::floor(x));
    const double f=smooth(x-double(i));
    return std::lerp(random(i,lane,seed),random(i+1,lane,seed),f);
}
struct Config{int seed=0,distance=384,altitude=150,height=70,density=75,layers=3,length=100,width=100,ray=100,intensity=100;};
// Fixed setting-dependent world grid. Audio never moves the lane coordinates.
inline double laneSpacing(const Config& c){return laneWidth*std::lerp(1.45,.60,std::clamp(c.intensity,0,200)/200.);}
struct Edge{double x,y,z,rise,alpha;};
// Use the area-weighted quad normal (both triangles), not one corner
// of a potentially twisted curtain. Positive winding faces the eye.
template<class V> inline bool reverseForEye(const V& a,const V& b,const V& c,const V& d,const V& eye){
    const double x=double(b.x)-d.x,y=double(b.y)-d.y,z=double(b.z)-d.z;
    const double u=double(c.x)-a.x,v=double(c.y)-a.y,w=double(c.z)-a.z;
    const double ex=double(eye.x)-(double(a.x)+b.x+c.x+d.x)*.25;
    const double ey=double(eye.y)-(double(a.y)+b.y+c.y+d.y)*.25;
    const double ez=double(eye.z)-(double(a.z)+b.z+c.z+d.z)*.25;
    return (y*w-z*v)*ex+(z*u-x*w)*ey+(x*v-y*u)*ez<0.;
}
inline Edge baseSample(double x,std::int64_t lane,const Config& c){
    const auto seed=std::uint64_t(std::clamp(c.seed,0,9999));
    const double length=std::clamp(c.length,50,200)*.01;
    const double width=std::clamp(c.width,25,150)*.01;
    const double broad=noise(x/(360.*length),lane,seed+41);
    const double fold=noise(x/54.,lane,seed+83);
    const double fine=noise(x/15.,lane,seed+97);
    const double activity=noise(x/(280.*length),lane,seed+151);
    const double cutoff=1.-std::clamp(c.density,10,100)*.01;
    const double envelope=std::lerp(.16*std::clamp(c.density,10,100)*.01,1.,smooth((activity-cutoff)/.34));
    return {x,double(std::clamp(c.altitude,40,400))+(broad-.5)*19.,
        double(lane)*laneSpacing(c)+(random(0,lane,seed+31)-.5)*46.*laneSpacing(c)/laneWidth+((broad-.5)*95.+(fold-.5)*30.)*width,
        double(std::clamp(c.height,20,200))*(.70+.28*fold+.10*fine),
        envelope*(1.-.40*std::clamp(c.ray,0,100)*.01*(1.-fine))};
}
inline Edge animated(Edge e,std::int64_t lane,int layer,const Config& c,double phase,double reaction=0.,double waveStrength=1.){
    const auto seed=std::uint64_t(std::clamp(c.seed,0,9999));
    const double offset=random(0,lane,seed+19)*2.*pi;
    const double wave=std::sin(e.x*.017+offset+phase)*5.+std::sin(e.x*.043+offset-phase*2.)*2.;
    e.z+=wave*std::clamp(waveStrength,0.,2.)*(1.+.20*std::clamp(reaction,0.,1.))+layer*7.*laneSpacing(c)/laneWidth;
    e.y+=layer*3.;
    e.alpha*=layer==0?1.:layer==1?.36:.18;
    return e;
}
inline Edge sample(double x,std::int64_t lane,int layer,const Config& c,double phase,double reaction=0.){
    return animated(baseSample(x,lane,c),lane,layer,c,phase,reaction);
}
struct Chunk{std::int64_t x{},lane{};double distance{};};
struct Chunks{std::array<Chunk,512> entries{};std::size_t count=0;};
inline bool valid(double v){return std::isfinite(v)&&std::abs(v)<=worldLimit;}
inline double distanceToChunk(double x,double z,std::int64_t tx,std::int64_t lane,const Config& c){
    // Conservative bounds include folds and parallel layers.
    const double dx=std::max({double(tx)*tile-x,0.,x-double(tx+1)*tile});
    const double dz=std::max(0.,std::abs(z-double(lane)*laneSpacing(c))-200.);
    return std::hypot(dx,dz);
}
inline Chunks nearby(double x,double z,const Config& c){
    Chunks out;
    if(!valid(x)||!valid(z))return out;
    const double radius=std::clamp(c.distance,128,768);
    const auto tx=std::int64_t(std::floor(x/tile)),tz=std::int64_t(std::floor(z/laneSpacing(c)));
    const int nx=int(std::ceil(radius/tile))+1,nz=int(std::ceil((radius+200.)/laneSpacing(c)))+1;
    for(int dz=-nz;dz<=nz;++dz)for(int dx=-nx;dx<=nx;++dx){
        const auto a=tx+dx,b=tz+dz;
        const double d=distanceToChunk(x,z,a,b,c);
        if(d>=radius||out.count>=out.entries.size())continue;
        out.entries[out.count++]={a,b,d};
    }
    std::sort(out.entries.begin(),out.entries.begin()+out.count,[](const Chunk& a,const Chunk& b){
        if(a.distance!=b.distance)return a.distance<b.distance;
        if(a.lane!=b.lane)return a.lane<b.lane;
        return a.x<b.x;
    });
    return out;
}
// Budget selection uses distance to the actual curtain axis, not its broad
// culling bounds (many overlapping bounds otherwise tie at zero).
// Retain recent choices across small camera movements and fade new tiles in.
class StableSelection {
    struct Active {std::int64_t x{},lane{};double alpha{};};
    std::array<Active,512> previous_{};
    std::size_t count_=0;
    int seed_=-1,intensity_=-1;
    double x_=0.,z_=0.;
    static bool keyLess(const Active& a,const Active& b){return a.lane==b.lane?a.x<b.x:a.lane<b.lane;}
    double lookup(const Chunk& k)const{
        const Active key{k.x,k.lane,0.};
        const auto end=previous_.begin()+count_;
        const auto it=std::lower_bound(previous_.begin(),end,key,keyLess);
        return it!=end&&it->x==k.x&&it->lane==k.lane?it->alpha:-1.;
    }
public:
    void update(Chunks& chunks,std::size_t quota,double x,double z,const Config& c,double dt){
        if(seed_!=c.seed||intensity_!=c.intensity||std::hypot(x-x_,z-z_)>256.)count_=0;
        seed_=c.seed;intensity_=c.intensity;x_=x;z_=z;
        auto old=[&](const Chunk& k){return lookup(k);};
        for(std::size_t i=0;i<chunks.count;++i){
            auto& k=chunks.entries[i];
            const double dx=std::max({double(k.x)*tile-x,0.,x-double(k.x+1)*tile});
            const double dz=std::abs(z-double(k.lane)*laneSpacing(c));
            k.distance=std::hypot(dx,dz)-(old(k)>=0.?24.:0.);
        }
        std::sort(chunks.entries.begin(),chunks.entries.begin()+chunks.count,[](const Chunk& a,const Chunk& b){
            if(a.distance!=b.distance)return a.distance<b.distance;
            return a.lane==b.lane?a.x<b.x:a.lane<b.lane;
        });
        std::array<Active,512> next{};
        const auto n=std::min({quota,chunks.count,next.size()});
        const double step=std::clamp(dt,0.,.2)/.35;
        for(std::size_t i=0;i<n;++i){
            const auto& k=chunks.entries[i];const double a=old(k);
            next[i]={k.x,k.lane,std::min(1.,std::max(0.,a)+step)};
        }
        std::sort(next.begin(),next.begin()+n,keyLess);
        std::copy_n(next.begin(),n,previous_.begin());count_=n;
    }
    double gain(const Chunk& k)const{
        return smooth(std::max(0.,lookup(k)));
    }
};
// Highest-resolution static samples are shared by every LOD and all curtain
// layers. Only the small, time-dependent deformation is evaluated each frame.
class ChunkCache {
public:
    static constexpr std::size_t capacity=96;
    using Samples=std::array<Edge,33>;
private:
    struct Entry{std::int64_t x{},lane{};std::uint64_t used{};Samples points{};};
    std::array<Entry,capacity> items_{};
    std::array<int,8> signature_{-1,-1,-1,-1,-1,-1,-1,-1};
    std::uint64_t clock_=0;
    std::size_t size_=0;
    void configure(const Config& c){
        const std::array<int,8> next{c.seed,c.altitude,c.height,c.density,c.length,c.width,c.ray,c.intensity};
        if(next==signature_)return;
        signature_=next;size_=0;clock_=0;
        for(auto& e:items_)e.used=0;
    }
public:
    std::size_t size()const{return size_;}
    bool contains(const Chunk& key,const Config& c){
        configure(c);
        for(const auto& e:items_)if(e.used&&e.x==key.x&&e.lane==key.lane)return true;
        return false;
    }
    const Samples& get(const Chunk& key,const Config& c){
        configure(c);
        Entry* victim=&items_[0];
        for(auto& e:items_){
            if(e.used&&e.x==key.x&&e.lane==key.lane){e.used=++clock_;return e.points;}
            if(e.used<victim->used)victim=&e;
        }
        if(!victim->used)++size_;
        victim->x=key.x;victim->lane=key.lane;victim->used=++clock_;
        for(std::size_t i=0;i<victim->points.size();++i)
            victim->points[i]=baseSample(double(key.x)*tile+tile*double(i)/32.,key.lane,c);
        return victim->points;
    }
    // At most two new chunks per call; callers throttle frequency. The
    // extra samples anticipate Elytra travel without growing the cache.
    int prefetch(double x,double z,double vx,double vz,const Config& c){
        const double speed=std::hypot(vx,vz);
        if(!valid(x)||!valid(z)||!std::isfinite(speed)||speed<12.)return 0;
        const double lead=std::min(128.,speed*2.);
        const auto upcoming=nearby(x+vx/speed*lead,z+vz/speed*lead,c);
        int prepared=0;
        for(std::size_t i=0;i<upcoming.count&&prepared<2;++i){
            const auto& k=upcoming.entries[i];
            const double dx=(double(k.x)+.5)*tile-x,dz=double(k.lane)*laneSpacing(c)-z;
            if(dx*vx+dz*vz<=0.||distanceToChunk(x,z,k.x,k.lane,c)<c.distance*.6||contains(k,c))continue;
            get(k,c);++prepared;
        }
        return prepared;
    }
};
inline double distanceFade(const Edge& p,double x,double z,int radius){
    const double r=std::clamp(radius,128,768);
    return 1.-smooth((std::hypot(p.x-x,p.z-z)-r*.68)/(r*.32));
}
// Fade an unpaired tile endpoint instead of leaving a visibly cut strip.
inline double boundaryFade(int j,int n,bool previous,bool next){
    const double t=double(j)/std::max(1,n);
    return (previous?1.:smooth(t/.35))*(next?1.:smooth((1.-t)/.35));
}
inline int segments(int tier){return 4<<std::clamp(tier,0,3);}
// Allocate whole strips, never spend the last few quads on an incomplete
// vertical gradient. Global LOD keeps adjacent chunks on a shared sample grid.
struct DrawPlan{int segments,bands;std::size_t primaryChunks;};
inline DrawPlan drawPlan(int tier,int bands,std::size_t visible,std::size_t quota){
    bands=std::clamp(bands,2,5);
    if(!visible||quota<std::size_t(bands*4))return {4,bands,0};
    int n=segments(tier);
    while(n>4&&std::size_t(n*bands)>quota/visible)n/=2;
    return {n,bands,std::min(visible,quota/std::size_t(n*bands))};
}
// Stable subdivision morph: retain a common coarse grid when detail rises.
// A decrease is immediate to respect pressure limits; its coarser vertices
// were already present in the old grid. Higher detail fades in over time.
struct LodMorph{
    int level=4;double blend=1.;bool ready=false;
    void update(int wanted,double dt){
        wanted=std::clamp(wanted,4,32);
        if(!ready||wanted<level){level=wanted;blend=1.;ready=true;return;}
        if(wanted>level&&blend>=1.){level=std::min(wanted,level*2);blend=0.;}
        blend=std::min(1.,blend+std::clamp(dt,0.,.2)/.45);
    }
    Edge sample(const ChunkCache::Samples& points,int index)const{
        const int step=32/level,i=index*step;
        const auto a=points[std::size_t(i)];
        if(index%2==0||blend>=1.)return a;
        const auto& lo=points[std::size_t(i-step)];const auto& hi=points[std::size_t(i+step)];
        auto interp=[&](double x,double y,double v){return std::lerp((x+y)*.5,v,blend);};
        return {a.x,interp(lo.y,hi.y,a.y),interp(lo.z,hi.z,a.z),interp(lo.rise,hi.rise,a.rise),interp(lo.alpha,hi.alpha,a.alpha)};
    }
};
inline double phase(std::int64_t nowMs,int speed){
    // Absolute clock avoids restarting the shape on pose/track/renderer resets.
    // Fixed period with integer harmonics gives a seamless wrap.
    constexpr std::int64_t period=120000;
    const double cycles=double(nowMs)/period*std::clamp(speed,0,200)*.01;
    return std::remainder(cycles,1.)*2.*pi;
}
// Relative conversion subtracts in double before sending float vertices.
struct Relative{float x,y,z;};
inline Relative relative(const Edge& e,double v,double cx,double cy,double cz){
    return {float(e.x-cx),float(e.y+e.rise*v-cy),float(e.z-cz)};
}
struct WaveClock{
    std::int64_t last=0;double value=0.;bool initialized=false;
    double update(std::int64_t now,int speed){
        if(!initialized||now<last){value=phase(now,speed);initialized=true;}
        else value=std::remainder(value+double(now-last)/120000.*2.*pi*std::clamp(speed,0,200)*.01,2.*pi);
        last=now;return value;
    }
};
// A broad emissive underside joins the vertical sheets into a genuinely
// three-dimensional open ribbon. No camera-facing plane or closed ring.
inline double thickness(int percent){return 6.*std::clamp(percent,10,300)*.01;}
inline Relative volumePoint(const Edge& e,double v,double side,double halfWidth,double cx,double cy,double cz){
    const double taper=1.-.65*std::clamp(v,0.,1.);
    return {float(e.x-cx),float(e.y+e.rise*v-cy),float(e.z+side*halfWidth*taper-cz)};
}
inline double opacity(double v){
    v=std::clamp(v,0.,1.);
    return smooth(v/.10)*(1.-smooth((v-.18)/.82))*(.70+.30*std::exp(-5.*v));
}
}
