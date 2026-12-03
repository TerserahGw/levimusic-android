#pragma once
#include "LyricsMotionTracking.hpp"
namespace lm_flight {
using lm_lyrics_motion::length;
using lm_lyrics_motion::unit;
using lm_lyrics_motion::mix;
using lm_lyrics_motion::projection;
using lm_lyrics_motion::response;
template<class V> inline float horizontal(V v){return std::hypot(v.x,v.z);}
template<class V> inline bool vertical(V v,bool latched=false){
    return std::abs(v.y)>(latched?2.4f:3.1f)&&std::abs(v.y)>horizontal(v)*(latched?1.05f:1.35f);
}
template<class V> inline float activation(V v,float speed,int sensitivity,int mode,bool latched,bool verticalEnabled){
    float target=lm_lyrics_motion::blendTarget(speed,sensitivity,mode,latched);
    if(verticalEnabled&&mode!=1&&vertical(v,latched)&&speed>2.4f){
        const float threshold=mode==2?6.f:2.8f;
        if(std::abs(v.y)>=threshold*(latched?.85f:1.f))target=std::max(target,std::clamp(.55f+(std::abs(v.y)-threshold)*.07f,.55f,1.f));
    }
    return target;
}
inline float distance(float speed,int time,int maximum,float nearDistance){
    return std::clamp(2.f+std::max(0.f,speed)*float(std::clamp(time,3,12))*.1f,
        std::max(4.f,nearDistance),float(std::clamp(maximum,12,64)));
}
// Low posture is an estimate, not a native isGliding flag.
template<class V> inline float lowPosture(V velocity,V cameraOffset,int mode){
    if(mode==1)return 0.f;
    if(mode==2)return 1.f;
    const float h=horizontal(velocity);
    const float speedWeight=std::clamp((h-9.f)/8.f,0.f,1.f);
    const float cameraWeight=1.f-std::clamp((cameraOffset.y-.65f)/.95f,0.f,1.f);
    // Horizontal speed alone is not proof of a gliding posture. Require
    // low camera evidence at creative-flight speeds; at very high speed
    // retain a conservative estimate for offset third-person cameras.
    const float lowEvidence=std::clamp((1.15f-cameraOffset.y)/.70f,0.f,1.f);
    const float highSpeed=std::clamp((h-25.f)/15.f,0.f,1.f);
    return std::max(speedWeight*cameraWeight*lowEvidence,highSpeed*.45f);
}
template<class V> inline int perspective(V camera,V measured,V predicted,V facing,float posture,int previous){
    // Test both tick and extrapolated positions; choose the closest point
    // on their segment. Camera offset can be low during gliding.
    const V segment=predicted-measured;
    const float n=projection(segment,segment);
    const float t=n>.0001f?std::clamp(projection(camera-measured,segment)/n,0.f,1.f):0.f;
    const V delta=camera-(measured+segment*t);
    const float along=projection(delta,facing);
    const float eyeHeight=1.6f-1.15f*posture;
    const float d=length(delta-V{0,eyeHeight,0});
    // A horizontal camera near the player is more reliable than the
    // standing-eye sphere during flight.
    if(posture>.4f&&horizontal(delta)<1.75f&&std::abs(delta.y)<2.1f)return 0;
    const float threshold=previous>0?2.1f:3.0f;
    if(d<threshold)return 0;
    if(std::abs(along)<.55f&&previous>0)return previous;
    return along>0?2:1;
}
template<class V> inline V travelDirection(V velocity,V gaze,V previous,float dt,float stability){
    const V desired=unit(velocity,unit(gaze,V{0,0,1}));
    return unit(mix(previous,desired,response(dt,45.f+100.f*stability)),desired);
}
template<class V> struct ConeBasis{V forward,right,up;};
template<class V> inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
template<class V> inline ConeBasis<V> basis(V forward,V referenceRight){
    forward=unit(forward,V{0,0,1});
    // Project camera right onto the plane perpendicular to travel. This
    // stays well-defined even for a fully vertical trajectory.
    V right=referenceRight-forward*projection(referenceRight,forward);
    if(length(right)<.01f)right=cross(forward,V{0,1,0});
    if(length(right)<.01f)right=cross(forward,V{0,0,1});
    right=unit(right,V{1,0,0});
    return {forward,right,unit(cross(right,forward),V{0,1,0})};
}
template<class V> inline V coneOffset(ConeBasis<V> b,float d,float x,float y,float z,int angle,int variation,float radiusLimit){
    const float depth=d*std::clamp(1.f+z*float(variation)*.01f,.55f,1.10f);
    const float radius=std::min(std::max(.35f,radiusLimit),depth*std::tan(float(std::clamp(angle,10,36))*.00872664626f));
    const float len=std::hypot(x,y);const float k=len>1.f?1.f/len:1.f;
    return b.forward*depth+b.right*(x*k*radius)+b.up*(y*k*radius);
}
// Camera-relative conservative frustum, not a native projection matrix.
template<class V> inline V safeLocal(V p,float nearDistance,float farDistance,float width,float height,float yOffset=0.f){
    const float far=std::max(nearDistance,farDistance);
    p.z=std::clamp(p.z,nearDistance,far);
    const float maxX=std::max(.05f,.43f-std::max(0.f,width)*.5f);
    const float maxY=std::max(.05f,.26f-std::max(0.f,height)*.5f);
    p.x=std::clamp(p.x,-p.z*maxX,p.z*maxX);
    p.y=std::clamp(p.y+yOffset*p.z,-p.z*maxY,p.z*maxY);
    return p;
}
// Stable angular composition: a common center and depth, with the
// prepacked word coordinates preserved. World units are derived only
// after interpolation, so changing distance cannot alter apparent size.
template<class V> struct Composition {
    V center{};bool known=false;
    V update(V desired,float dt,bool reset,float stability){
        if(!known||reset){center=desired;known=true;}
        else{
            const float weight=response(dt,105.f+100.f*stability);
            const float depthWeight=response(dt,160.f+120.f*stability);
            center.x+=(desired.x-center.x)*weight;
            center.y+=(desired.y-center.y)*weight;
            center.z+=(desired.z-center.z)*depthWeight;
        }
        return center;
    }
};
template<class V> inline V packedLocal(V center,float x,float y,float z,float spread,float depthVariation,bool vertical){
    const float horizontal=std::clamp(spread,.55f,1.f);
    const float verticalScale=vertical?.32f:.76f;
    const float depth=center.z*std::clamp(1.f+z*depthVariation,.86f,1.14f);
    const float sx=std::clamp(center.x+x*horizontal,-.39f,.39f);
    const float sy=std::clamp(center.y+y*verticalScale,-.24f,.24f);
    return {sx*depth,sy*depth,depth};
}
inline float animationGain(float blend,float frameMs){
    // Do not suppress entrance/exit entirely; damp geometry only.
    return 1.f-std::clamp(blend,0.f,1.f)*(.42f+.16f*std::clamp((frameMs-25.f)/35.f,0.f,1.f));
}
inline float scaleAtDepth(float depth,float reference){return std::clamp(depth/std::max(.5f,reference),.25f,24.f);}
}
