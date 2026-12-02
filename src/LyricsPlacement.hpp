#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace lm_lyrics_placement {
enum class Layout:int { Legacy=0,Scatter=1,Orbit=2,Arc=3,Stack=4,Ground=5,Cinematic=6,Front=7 };
enum class Tracking:int { Legacy=0,Player=1,Camera=2,World=3,Elastic=4 };
inline Layout layout(int n){return static_cast<Layout>(std::clamp(n,0,7));}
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
      case Layout::Front:{const int cols=std::min(3,n);const int row=i/cols,col=i%cols;const int inRow=std::min(cols,n-row*cols);o={ (float(col)-float(inRow-1)*.5f)*width, (float((n-1)/cols)*.5f-float(row))*.38f,0.f};break;}
    }
    if(!depth)o.depth=0.f;
    return o;
}
inline float followWeight(float dt,int smoothness,bool elastic){
    const float tau=70.f+float(std::clamp(smoothness,0,100))*(elastic?5.f:2.2f);
    return 1.f-std::exp(-std::clamp(dt,0.f,200.f)/tau);
}
inline float exitFade(float elapsed){float x=std::clamp(elapsed/620.f,0.f,1.f);return 1.f-x*x*(3.f-2.f*x);}
}
