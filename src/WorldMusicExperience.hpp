#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>
namespace lyra_world_music {
inline float unit(float x){return std::clamp(std::isfinite(x)?x:0.f,0.f,1.f);}
inline float approach(float x,float target,float dt,float speed){
    return x+(target-x)*(1.f-std::exp(-std::clamp(dt,0.f,.2f)*speed));
}
inline int style(int requested,int tier,int pressure){
    return std::min(std::clamp(requested,0,3),std::max(0,std::clamp(tier,0,3)-std::clamp(pressure,0,2)));
}
inline int coverGrid(int s){return s==0?0:s==1?12: s==2?16:24;}
inline int resolutionTier(int global,int custom,int manual,int pressure){
    const int requested=global==4?3:global==3?(manual?manual-1:custom):global;
    return std::max(0,std::clamp(requested,0,3)-std::clamp(pressure,0,2));
}
// Beta8 doubles each Beta7 linear artwork resolution.
inline constexpr int coverThumbnailDimension=96,coverSourceDimension=192;
// HD decoding is only required for the pinned track with no cached HD cover.
inline bool needsHdCover(uint64_t key,uint64_t pinned,bool known){return key!=0&&key==pinned&&!known;}
inline std::vector<unsigned char> thumbnail(std::span<const unsigned char> rgba,int dim){
    if(dim!=coverSourceDimension||rgba.size()!=size_t(dim)*dim*4)return {};
    std::vector<unsigned char> out(size_t(coverThumbnailDimension)*coverThumbnailDimension*4);
    for(int y=0;y<coverThumbnailDimension;++y)for(int x=0;x<coverThumbnailDimension;++x){
        unsigned a=0;std::array<unsigned,3> rgb{};
        for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx){
            const size_t i=(size_t(y*2+dy)*dim+x*2+dx)*4;const unsigned weight=rgba[i+3];a+=weight;
            for(int ch=0;ch<3;++ch)rgb[ch]+=unsigned(rgba[i+ch])*weight;
        }
        const size_t index=(size_t(y)*coverThumbnailDimension+x)*4;
        for(int ch=0;ch<3;++ch)out[index+ch]=a?static_cast<unsigned char>((rgb[ch]+a/2)/a):0;
        out[index+3]=static_cast<unsigned char>((a+2)/4);
    }
    return out;
}
inline int resolutionGrid(int tier){return std::array<int,4>{48,72,96,144}[std::clamp(tier,0,3)];}
// One cached run per group of identical horizontal pixels. Exact colors,
 // including partially transparent boundaries, are preserved.
struct CoverRun{uint16_t x,y,length,height;uint32_t argb;};
struct CoverLevel{int grid=0;std::vector<uint32_t> pixels;std::vector<CoverRun> runs;};
// Exact vertical coalescing preserves every sample and alpha boundary, without
// needing a larger native texture ABI or blending extra overlapping quads.
inline void buildRuns(CoverLevel& out){
    out.runs.clear();
    const int grid=out.grid;
    if(grid<=0||grid>144||out.pixels.size()!=size_t(grid)*grid)return;
    std::array<int,144> previous{},current{};previous.fill(-1);
    for(int y=0;y<grid;++y){
        current.fill(-1);
        for(int x=0;x<grid;){
            const uint32_t color=out.pixels[size_t(y)*grid+x];int end=x+1;
            while(end<grid&&out.pixels[size_t(y)*grid+end]==color)++end;
            if(color>>24){
                int i=previous[size_t(x)];
                if(i>=0&&out.runs[size_t(i)].length==end-x&&out.runs[size_t(i)].argb==color){
                    ++out.runs[size_t(i)].height;
                }else{
                    i=int(out.runs.size());
                    out.runs.push_back({uint16_t(x),uint16_t(y),uint16_t(end-x),1,color});
                }
                current[size_t(x)]=i;
            }
            x=end;
        }
        previous=current;
    }
}
inline CoverLevel coverLevel(std::span<const unsigned char> rgba,int dim,int tier){
    CoverLevel out;
    if(dim<=0||dim>512||rgba.size()!=size_t(dim)*dim*4)return out;
    const int grid=resolutionGrid(tier);out.grid=grid;out.pixels.resize(size_t(grid)*grid);
    for(int y=0;y<grid;++y)for(int x=0;x<grid;++x){
        uint64_t r=0,g=0,b=0,a=0,n=0;
        // Alpha-weighted RGB avoids dark borders around rounded covers.
        for(int j=y*dim/grid;j<std::max(y*dim/grid+1,(y+1)*dim/grid);++j)
            for(int i=x*dim/grid;i<std::max(x*dim/grid+1,(x+1)*dim/grid);++i){
                const size_t k=(size_t(j)*dim+i)*4;const unsigned w=rgba[k+3];
                r+=rgba[k]*w;g+=rgba[k+1]*w;b+=rgba[k+2]*w;a+=w;++n;
            }
        out.pixels[size_t(y)*grid+x]=a?uint32_t(((a+n/2)/n<<24)|((r+a/2)/a<<16)|((g+a/2)/a<<8)|((b+a/2)/a)):0;
    }
    buildRuns(out);
    return out;
}
inline uint32_t blendArgb(uint32_t a,uint32_t b,float t){
    t=unit(t);const float aa=float(a>>24),ba=float(b>>24),alpha=aa+(ba-aa)*t;
    if(alpha<.5f)return 0;
    uint32_t out=uint32_t(std::clamp(std::round(alpha),0.f,255.f))<<24;
    for(int shift:{0,8,16}){
        const float ca=float((a>>shift)&255),cb=float((b>>shift)&255);
        out|=uint32_t(std::clamp(std::round((ca*aa*(1.f-t)+cb*ba*t)/alpha),0.f,255.f))<<shift;
    }
    return out;
}
struct CoverBlend{
    int level=-1,previous=-1;float mix=1.f;
    void update(int next,float dt){
        next=std::clamp(next,0,3);
        if(level<0){level=previous=next;mix=1.f;}
        else if(level!=next){previous=level;level=next;mix=0.f;}
        mix=std::min(1.f,mix+std::clamp(dt,0.f,.2f)*5.f);
    }
};
// The transition cache rebuilds only at discrete blend steps and reuses the
// same merged quads across frames. Endpoints use the original cached levels.
struct BlendedCover{
    int from=-1,to=-1,step=-1;
    CoverLevel level;
    const CoverLevel& get(const CoverLevel& old,const CoverLevel& next,int source,int target,float mix){
        const int frame=std::clamp(int(std::round(unit(mix)*8.f)),0,8);
        if(frame==8||old.grid<=0||next.grid<=0)return next;
        if(from==source&&to==target&&step==frame)return level;
        from=source;to=target;step=frame;
        const int grid=next.grid;level.grid=grid;level.pixels.resize(size_t(grid)*grid);
        for(int y=0;y<grid;++y)for(int x=0;x<grid;++x){
            const auto a=old.pixels[size_t(y*old.grid/grid)*old.grid+x*old.grid/grid];
            const size_t i=size_t(y)*grid+x;
            level.pixels[i]=blendArgb(a,next.pixels[i],float(frame)/8.f);
        }
        buildRuns(level);return level;
    }
};
inline constexpr size_t quadBudget=32768;
inline constexpr size_t batchBudget=4096;
inline int spectrumBars(int s,int tier){return s<2?0:(s==2?12:20)+4*std::clamp(tier,0,3);}
inline int bars(int s){return s<2?0:s==2?12:20;}
inline float progress(int elapsed,int total){return total>0?unit(float(elapsed)/float(total)):0.f;}
struct Detail{
    int current=-1;float restored=0;
    int update(int wanted,float dt){
        wanted=std::clamp(wanted,0,3);
        if(current<0||wanted<current){current=wanted;restored=0;}
        else if(wanted>current){
            restored+=std::clamp(dt,0.f,.2f);
            if(restored>=1.2f){++current;restored=0;}
        }else restored=0;
        return current;
    }
};
struct Reveal{
    uint64_t track=0;float age=0,alpha=0,progress=0;bool vocalStarted=false;
    int lastPosition=-1;
    float update(uint64_t key,bool playing,bool always,bool intro,bool vocal,int elapsed,int total,int seconds,float dt){
        dt=std::clamp(std::isfinite(dt)?dt:0.f,0.f,.2f);
        const int window=1000*std::clamp(seconds,1,20);
        // Restart only on a new song or a genuine jump to its beginning.
        const bool restarted=key==track&&key&&lastPosition>=2500&&elapsed>=0&&elapsed<1000&&lastPosition-elapsed>=2000;
        if(key!=track||restarted){track=key;age=0;alpha=0;progress=0;vocalStarted=false;lastPosition=-1;}
        if(playing){age+=dt;vocalStarted=vocalStarted||vocal;lastPosition=elapsed;}
        bool outro=intro&&total>=3000&&elapsed>=0&&elapsed<=total&&total-elapsed<=1800;
        bool opening=intro&&elapsed>=0&&elapsed<window&&age<float(std::clamp(seconds,1,20))&&!vocalStarted;
        bool show=key&&playing&&(always||opening||outro);
        float target=show?1.f:0.f;
        // Beta9 smoother entry/exit: linear progress, smoothstep alpha.
        progress=unit(progress+std::clamp(target-progress,-dt*4.5f,dt*2.6f));
        alpha=progress*progress*(3.f-2.f*progress);
        return unit(alpha);
    }
};
}
