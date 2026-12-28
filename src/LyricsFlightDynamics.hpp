#pragma once
#include "LyricsMotionTracking.hpp"
#include "LyricsScreenLayout.hpp"
#include <vector>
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
    const V forward=unit(gaze,V{0,0,1});
    // Retain the last meaningful trajectory while decelerating. A noisy
    // near-zero sample must not suddenly turn the flight composition.
    const float speed=length(velocity);
    const V desired=speed>1.5f?unit(velocity,forward):speed>.25f?unit(previous,forward):forward;
    const float amount=response(dt,45.f+100.f*stability);
    return unit(mix(previous,desired,amount),desired);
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
// Immutable per-page slots for front view: pack against the actual glyph
// dimensions, not a slot size calculated for the unrelated orbit layout.
struct FrontSlot{float x=0,y=0,scale=1;};
inline std::vector<FrontSlot> packFront(const std::vector<float>& widths,const std::vector<float>& heights,int mode=0,uint64_t seed=0,int spacing=50,float spread=1.f,float ratio=1.f){
    std::vector<FrontSlot> result(widths.size());
    const int n=int(widths.size()),rows=std::max(1,(n+1)/2);
    if(mode==10){ // Line front view: identical geometry to the screen
        // pack (balanced two-row wrap, common scale, headroom extents),
        // never a separate single row that shrinks without bound.
        const float gap=.025f+.00075f*float(std::clamp(spacing,0,100));
        const auto line=lm_lyrics_layout::packLine(widths,heights,gap);
        for(int i=0;i<n;++i)result[size_t(i)]={line[size_t(i)].x,line[size_t(i)].y,line[size_t(i)].scale};
        return result;
    }
    for(int i=0;i<n;++i){
        auto& s=result[size_t(i)];
        // Keep a central avatar corridor but give each style its own
        // left/right sequence, profile, and height. No per-frame reseeding.
        int rank=i;
        if(mode==1||mode==6)rank=i%2?n-1-i/2:i/2;
        if(mode==2)rank=i<rows?2*i:2*(n-1-i)+1;
        if(mode==4)rank=i<rows?2*i:2*(i-rows)+1;
        if(mode==3&&n%2==0)rank=i^1;
        const float lane=float(rank%2?1:-1)*((seed&1U)?-1.f:1.f);
        const float row=rows==1?0.f:1.f-2.f*float(rank/2)/float(rows-1);
        const float wave=std::sin(float(rank)*1.7f+float(seed%251)*2.39996f);
        float radius=.29f,height=.19f,shift=0.f;
        switch(mode){
          case 1:radius=.29f+.035f*wave;shift=.018f*wave;break;
          case 2:radius=.26f+.07f*(1.f-row*row);height=.21f;break;
          case 3:radius=.28f+.045f*std::abs(row);shift=.025f*(1.f-row*row);break;
          case 4:radius=.28f;height=.22f;break;
          case 5:radius=.32f;height=.09f;shift=-.13f;break;
          case 6:radius=.30f+.025f*wave;shift=.035f*lane;break;
          case 7:radius=.31f;height=.17f;break;
          case 8:radius=.30f+.025f*wave;height=.20f;shift=.018f*lane;break;
          default:break;
        }
        // Beta22: lyricSpacing spread/ratio (1.0 at the default 25,
        // so front geometry is unchanged until the slider moves).
        // Line returned above and never reaches this branch.
        radius*=spread;height*=spread;shift*=spread;
        s.x=lane*radius;s.y=row*height+shift;
        const float w=std::max(.001f,widths[size_t(i)]);
        const float h=std::max(.001f,heights.size()==widths.size()?heights[size_t(i)]:.12f);
        // Reserve room for the avatar and animation in both columns.
        const float gap=(.045f+.0006f*float(std::clamp(spacing,0,100)))*ratio;
        const float maxWidth=.20f,maxHeight=rows==1?.15f:std::min(.15f,std::max(.035f,(2.f*height-gap)/float(rows-1)));
        s.scale=std::clamp(std::min(maxWidth/w,maxHeight/h)/1.35f,.0001f,1.f);
    }
    return result;
}
struct PackedFit{float x=1,y=1,scale=1;};
template<class V> inline PackedFit compositionFit(V center,float spread,float verticalWeight,float compact,bool front){
    // Fit the whole page uniformly before solving any individual word.
    // Independent clamping piles words together and destroys spacing.
    const float x=std::min(std::clamp(spread,.55f,1.f),std::max(.35f,(.38f-std::abs(center.x))/.35f));
    const float y=std::min(1.f-.30f*std::clamp(verticalWeight,0.f,1.f),std::max(.33f,(.22f-std::abs(center.y))/.27f));
    const float compress=1.f-.14f*std::clamp(compact,0.f,1.f);
    return {x,y,std::min(x,y)*(front?.94f:.93f)*compress};
}
// Preserve apparent spacing as the camera-to-lyric distance increases.
// Existing radius and cone still influence the composition, but no longer
// collapse a distant page to the minimum .55 spread.
template<class V> inline PackedFit spatialFit(V center,float spread,float cone,float radius,float verticalWeight,float compact,int view,float speed,float posture,int verticalSpread=100){
    const float energy=std::clamp((speed-3.f)/22.f,0.f,1.f);
    const float preference=std::clamp((spread-1.f)*.5f,0.f,1.f);
    const float room=std::clamp(radius/std::max(1.f,center.z)*3.8f,.0f,1.f);
    const float coneWeight=std::clamp(cone*3.8f,0.f,1.f);
    const float wanted=.93f+.22f*preference+.12f*energy+.04f*room+.03f*coneWeight;
    const float xLimit=view==2?.39f:.42f;
    const float yLimit=view==0?.29f:.275f;
    const float x=std::clamp(std::min(wanted,(xLimit-std::abs(center.x))/.35f),.55f,1.18f);
    const float targetY=(.96f+.15f*preference+.05f*std::clamp(posture,0.f,1.f))*(1.f-.20f*std::clamp(verticalWeight,0.f,1.f))*float(std::clamp(verticalSpread,60,130))*.01f;
    const float y=std::clamp(std::min(targetY,(yLimit-std::abs(center.y))/.27f),.48f,1.10f);
    // Size is independent from layout expansion; keep the tested headroom.
    const float scale=std::min({1.f,x,y})*(.96f-.10f*std::clamp(compact,0.f,1.f));
    return {x,y,scale};
}
inline float spatialDepth(int index,int view,float intensity,float original){
    const float phase=float(std::max(0,index))*2.399963f;
    return original+std::clamp(intensity,0.f,1.f)*(view==2?.13f:.18f)*std::sin(phase);
}
inline float spatialTilt(int index,int view,float amount){
    return std::sin(float(std::max(0,index))*2.399963f+.6f)*std::clamp(amount,0.f,1.f)*(view==2?.065f:.085f);
}
template<class V> inline V spreadPlayerOffset(V offset,float blend,float preference){
    const float gain=1.f+.30f*std::clamp(blend,0.f,1.f)*std::clamp(preference,0.f,1.f);
    return {offset.x*gain,offset.y,offset.z*gain};
}
template<class V> inline V composedLocal(V center,float x,float y,float z,PackedFit fit,float variation){
    const float depth=std::max(1.f,center.z*std::clamp(1.f+z*variation,.86f,1.14f));
    return {(center.x+x*fit.x)*depth,(center.y+y*fit.y)*depth,depth};
}
template<class V> inline V packedLocal(V center,float x,float y,float z,float spread,float depthVariation,bool vertical){
    const float horizontal=std::clamp(spread,.55f,1.f);
    const float verticalScale=vertical?.32f:.76f;
    const float depth=center.z*std::clamp(1.f+z*depthVariation,.86f,1.14f);
    const float sx=std::clamp(center.x+x*horizontal,-.39f,.39f);
    const float sy=std::clamp(center.y+y*verticalScale,-.24f,.24f);
    return {sx*depth,sy*depth,depth};
}
// Limit optional geometry only. The vocal clock is never slowed down.
inline float angularScale(float depth,float reference,float packedScale,float commonScale){
    return std::clamp(depth/std::max(.5f,reference),.25f,24.f)*std::max(.0001f,packedScale)*std::clamp(commonScale,.15f,1.f);
}
inline float thirdPersonLowering(int view,float speed,float posture){
    if(view==0)return 0.f;
    return std::clamp((speed-5.f)/20.f,0.f,1.f)*(.055f+.050f*std::clamp(posture,0.f,1.f));
}
template<class V> inline V smoothAngular(V current,V target,float dt,float stability,float lag){
    const float xy=response(dt,105.f+105.f*stability+45.f*lag);
    const float z=response(dt,170.f+110.f*stability);
    return {current.x+(target.x-current.x)*xy,current.y+(target.y-current.y)*xy,current.z+(target.z-current.z)*z};
}
// Shared frustum fit preserves relative spacing. Inputs are angular
// centers, with a conservative glyph margin. A uniform fit cannot make
// different words pile up at the same screen edge.
struct GroupFit {float x=0.f,y=0.f,scale=1.f;};
inline GroupFit groupFit(float minX,float maxX,float minY,float maxY,float halfX=.38f,float halfY=.23f){
    halfX=std::clamp(halfX,.20f,.45f);halfY=std::clamp(halfY,.15f,.30f);
    const float cx=(minX+maxX)*.5f,cy=(minY+maxY)*.5f;
    const float k=std::min({1.f,(2.f*halfX-.04f)/std::max(.001f,maxX-minX),(2.f*halfY-.04f)/std::max(.001f,maxY-minY)});
    const float hx=(maxX-minX)*k*.5f,hy=(maxY-minY)*k*.5f;
    const float x=std::clamp(cx,-halfX+hx,halfX-hx);
    const float y=std::clamp(cy,-halfY+hy,halfY-hy);
    return {x-cx*k,y-cy*k,k};
}
// Conservative screen-slope bounds, including measured glyph extents.
struct ScreenBounds{
    float minX=1e6f,maxX=-1e6f,minY=1e6f,maxY=-1e6f;bool any=false;
    void add(float x,float y,float halfW,float halfH){
        minX=std::min(minX,x-halfW);maxX=std::max(maxX,x+halfW);
        minY=std::min(minY,y-halfH);maxY=std::max(maxY,y+halfH);any=true;
    }
    GroupFit fit(float x=.43f,float y=.27f)const{return any?groupFit(minX,maxX,minY,maxY,x,y):GroupFit{};}
};
template<class V> inline V screenTarget(V local,float sx,float sy,float fallbackDepth){
    // Behind/near-plane text uses a stable layout slot, never a divided negative depth.
    const float z=std::max(.8f,local.z),nearWeight=std::clamp((local.z-.8f)/1.2f,0.f,1.f);
    const float w=nearWeight*nearWeight*(3.f-2.f*nearWeight);
    return {sx+(std::clamp(local.x/z,-1.1f,1.1f)-sx)*w,sy+(std::clamp(local.y/z,-.75f,.75f)-sy)*w,
        std::max(1.2f,fallbackDepth)+(z-std::max(1.2f,fallbackDepth))*w};
}
// Optional outline/effects LOD. Do not subsample primary glyph pixels.
inline int detailTier(int old,float frameMs,float distance){
    if(old==2)return frameMs<39.f&&distance<23.f?1:2;
    if(old==1){if(frameMs>52.f||distance>32.f)return 2;if(frameMs<27.f&&distance<12.f)return 0;return 1;}
    return frameMs>52.f||distance>32.f?2:frameMs>34.f||distance>17.f?1:0;
}
inline float animationGain(float blend,float frameMs,int strength=85){
    // Do not suppress entrance/exit entirely; damp geometry only.
    const float configured=float(std::clamp(strength,30,100))*.01f;
    const float pressure=.12f*std::clamp((frameMs-25.f)/35.f,0.f,1.f);
    return 1.f-std::clamp(blend,0.f,1.f)*(1.f-std::max(.30f,configured-pressure));
}
inline float scaleAtDepth(float depth,float reference){return std::clamp(depth/std::max(.5f,reference),.25f,24.f);}
}
