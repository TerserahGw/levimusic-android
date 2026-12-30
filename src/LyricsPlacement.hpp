#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
namespace lm_lyrics_placement {
enum class Layout:int { Legacy=0,Scatter=1,Orbit=2,Arc=3,Stack=4,Ground=5,Cinematic=6,Front=7,SpatialFlow=8,SkyHorizon=9,Line=10 };
enum class Tracking:int { Legacy=0,Player=1,Camera=2,World=3,Elastic=4 };
inline Layout layout(int n){return static_cast<Layout>(std::clamp(n,0,10));}
inline Tracking tracking(int n){return static_cast<Tracking>(std::clamp(n,0,4));}
struct Offset {float right=0.f,up=0.f,depth=0.f;};
inline Offset offset(Layout mode,int index,int count,float spacing,float fov,uint64_t seed,bool depth){
    const int n=std::max(1,count),i=std::clamp(index,0,n-1);
    const float f=n<=1?0.f:float(i)/float(n-1)-.5f;
    const float a=f*std::clamp(fov*.0174532925f,.20f,2.6f);
    const float jitter=std::sin(float(seed%127+uint64_t(i)*31)*.71f);
    const float width=std::max(.25f,spacing);
    Offset o;
    switch(mode){
      case Layout::Legacy:break;
      case Layout::Scatter:o={std::sin(float(i)*2.4f)*width*1.65f,(float(i%3)-1.f)*.38f+jitter*.12f,jitter*.35f};break;
      case Layout::Orbit:o={std::sin(a)*width*2.2f,.25f*std::cos(a*2.f),(1.f-std::cos(a))*width};break;
      case Layout::Arc:o={std::sin(a)*width*2.f,(std::cos(a)-1.f)*width*.72f,(1.f-std::cos(a))*width*.5f};break;
      case Layout::Stack:o={0.f,-f*std::min(float(n-1)*width*.52f,3.2f),0.f};break;
      case Layout::Ground:o={std::sin(a)*width*2.2f,.12f+float(i/5)*.19f,(1.f-std::cos(a))*width};break;
      case Layout::Cinematic:o={std::sin(float(i)*2.39996f)*width*1.55f,(float(i%3)-1.f)*.49f,jitter*.42f};break;
      case Layout::SpatialFlow:o={std::sin(float(i)*2.39996f)*width*1.4f,.35f*std::cos(float(i)*1.8f),.28f*std::sin(float(i)*1.3f)};break;
      case Layout::SkyHorizon:{const float u=n==1?.5f:float(i)/float(n-1);o={(u-.5f)*width*2.6f,.42f+.38f*(std::floor(u*4.f)/4.f),.30f*u};break;}
      case Layout::Line:{const float u=n==1?.5f:float(i)/float(n-1);o={(u-.5f)*width*2.6f,.35f,0.f};break;}
      case Layout::Front:{const int cols=std::min(3,n);const int row=i/cols,col=i%cols;const int inRow=std::min(cols,n-row*cols);o={ (float(col)-float(inRow-1)*.5f)*width, (float((n-1)/cols)*.5f-float(row))*.38f,0.f};break;}
    }
    if(!depth)o.depth=0.f;
    return o;
}
// World placement uses one deterministic sector per word; full rings never
// duplicate the first and last angle. Each layout has its own topology.
struct SpatialSlot {float angle=0.f,radial=1.f,vertical=0.f;};
inline SpatialSlot spatialSlot(Layout mode,size_t index,size_t count,uint64_t seed,float spread){
    constexpr float tau=6.28318530718f,deg=.01745329252f;
    const size_t n=std::max<size_t>(1,count),i=std::min(index,n-1);
    const float phase=float((seed*2654435761ULL)%3600ULL)*.1f*deg;
    const float sweep=std::clamp(spread,60.f,360.f)*deg;
    const float u=n==1?.5f:float(i)/float(n-1);
    // Half-open full circle and closed partial arc, with a cue-rotated origin.
    auto angle=[&](float at){return phase+(sweep>=tau-.001f?(at/float(n)-.5f)*tau:(n==1?0.f:at/float(n-1)-.5f)*sweep);};
    // Beta5 guard: Line is one straight line, never a polar arc.
    // It does not enter the player-spatial ring in production; if a
    // future caller asks here, it gets a single fixed bearing rather
    // than silently sweeping into an arc.
    if(mode==Layout::Line)return {0.f,1.f,.35f};
    SpatialSlot s{angle(float(i)),1.f,0.f};
    switch(mode){
        case Layout::Scatter:{
            // Zigzag through sectors instead of laying consecutive words in a row.
            const size_t k=i%2?n-1-i/2:i/2;
            const float jitter=.12f*std::sin(float(i)*2.4f+phase);
            s.angle=angle(std::clamp(float(k)+jitter,0.f,float(n-1)));
            s.radial=.80f+.38f*(.5f+.5f*std::sin(float(i)*1.73f+phase));
            s.vertical=.46f*std::sin(float(i)*2.1f+phase);break;
        }
        case Layout::Orbit: // even, level ring
            s.vertical=.06f*std::sin(s.angle);break;
        case Layout::Arc: // ordered arch with a raised center
            s.vertical=.45f-.90f*(2.f*u-1.f)*(2.f*u-1.f);break;
        case Layout::Cinematic:{
            // Two alternating depth lanes with an asymmetrical flowing height.
            s.radial=i%2?.79f:1.18f;
            s.vertical=.32f*std::sin(float(i)*1.6f+phase)+.12f*(.5f-u);
            break;
        }
        case Layout::SpatialFlow:s.radial=.98f+.18f*std::sin(float(i)*2.39996f+phase);s.vertical=.38f*std::sin(float(i)*1.8f+phase);break;
        case Layout::SkyHorizon:{const float u=n==1?.5f:float(i)/float(n-1);s.vertical=.55f+.45f*(std::floor(u*4.f)/4.f);s.radial=1.f+.12f*u;break;}
        default:break;
    }
    return s;
}
// Radius is a maximum horizontal anchor radius, not the base distance.
inline float boundedRadius(float maximum,float factor){
    // Beta21: cap 12 so the player-spatial ring can follow the
    // 12-block distance slider (radius adds max(0,distance-4)).
    const float cap=std::clamp(maximum,.8f,12.f);
    return std::clamp(cap*std::clamp(factor,.65f,1.18f)/1.18f,.50f,cap);
}
inline float followWeight(float dt,int smoothness,bool elastic){
    const float tau=70.f+float(std::clamp(smoothness,0,100))*(elastic?5.f:2.2f);
    return 1.f-std::exp(-std::clamp(dt,0.f,200.f)/tau);
}
inline float exitFade(float elapsed){float x=std::clamp(elapsed/620.f,0.f,1.f);return 1.f-x*x*(3.f-2.f*x);}
}
