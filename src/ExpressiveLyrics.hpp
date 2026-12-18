#pragma once
#include <algorithm>
#include <cmath>
namespace lyra_expressive {
inline float unit(float x){return std::clamp(std::isfinite(x)?x:0.f,0.f,1.f);}
inline float smooth(float x){x=unit(x);return x*x*(3.f-2.f*x);}
struct Motion{float scale=1.f,lift=0.f,lateral=0.f,tilt=0.f;};
inline Motion sample(int style,float age,int part,float bass,float mid,float treble,float onset,float strength,float damping){
    if(style<=0||style>5)return {};
    const float a=std::max(0.f,std::isfinite(age)?age:0.f)*.001f;
    const float g=unit(strength)*unit(damping),b=unit(bass),m=unit(mid),t=unit(treble),o=unit(onset);
    const float phase=a*(1.1f+m*.55f)+float(part%12)*.55f;
    const float intro=1.f-smooth(a/.55f);
    switch(style){
        case 1:return {1.f+g*(.035f*b-.035f*intro),g*.045f*std::sin(phase),g*.028f*std::sin(phase*.65f),g*.009f*std::sin(phase)};
        case 2:return {1.f+g*(.065f*b+.055f*o),g*.055f*o,0.f,g*.007f*std::sin(phase)};
        case 3:return {1.f+g*(.065f*intro+.035f*t),g*.055f*(1.f-intro),0.f,g*.008f*std::sin(phase)};
        case 4:return {1.f+g*.025f*m,g*.075f*std::sin(phase*.65f),g*.06f*std::cos(phase*.55f),g*.014f*std::sin(phase*.55f)};
        default:return {1.f+g*(.085f*intro+.065f*o),g*(.07f*intro+.05f*o),0.f,g*.012f*std::sin(phase)*intro};
    }
}
inline float wordWeight(float position,int begin,int end){
    if(end<=begin)return position>=begin?1.f:0.f;
    return smooth((position-float(begin))/float(end-begin));
}
inline float wordScale(float emphasis,float strength,float damping){
    return 1.f+.075f*unit(emphasis)*unit(strength)*unit(damping);
}
}
