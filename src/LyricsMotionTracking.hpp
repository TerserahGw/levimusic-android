#pragma once
// Pure motion math, independent of Minecraft memory or block access.
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace lm_lyrics_motion {
template<class V> inline float length(V v){return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);}
template<class V> inline V limit(V v,float cap){const float n=length(v);return n>cap&&n>0.f?v*(cap/n):v;}
template<class V> struct MotionState{
    V sample{},velocity{};int64_t time=0;float speed=0.f;bool discontinuity=false,teleport=false;
    // A render frame may observe the same player tick repeatedly. Never
    // divide by frame time or decay velocity on duplicate samples.
    bool observe(V p,int64_t stamp){
        discontinuity=false;teleport=false;
        if(stamp<=0||!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||stamp<=time)return false;
        const auto elapsed=stamp-time;
        if(!time||elapsed<=0||elapsed>350){teleport=time&&length(p-sample)>std::max(8.f,float(std::max<int64_t>(elapsed,0))*.10f);sample=p;time=stamp;velocity={};speed=0;discontinuity=elapsed>350;return true;}
        const float dt=float(elapsed)*.001f;
        const V delta=p-sample;
        sample=p;time=stamp;
        // Reject teleport-like displacements, while allowing fast Elytra
        // samples (up to 100 blocks/s, with a small tick jitter allowance).
        if(length(delta)>std::max(8.f,dt*100.f)){velocity={};speed=0;discontinuity=true;teleport=true;return true;}
        const V raw=limit(delta*(1.f/dt),100.f);
        const float blend=1.f-std::exp(-float(elapsed)/(length(raw)>speed?70.f:130.f));
        velocity=velocity+(raw-velocity)*blend;
        speed=length(velocity);
        return true;
    }
    float freshSpeed(int64_t now)const{
        // A newer tick can be published while a render frame is in flight.
        // Use its measured speed, but never extrapolate into negative time.
        const auto age=std::max<int64_t>(0,now-time);
        return time?speed*std::clamp(1.f-float(std::max<int64_t>(0,age-100))/200.f,0.f,1.f):0.f;
    }
    V renderPrediction(int64_t now,int lead)const{
        if(!time||now<time||now-time>150||discontinuity)return {};
        const float ms=float(std::clamp<int64_t>(now-time,0,std::clamp(lead,0,75)));
        return limit(velocity*(ms*.001f),3.5f);
    }
    V prediction(int64_t now,int lead)const{
        if(!time||now<time||now-time>150||discontinuity)return {};
        const float ms=float(std::clamp<int64_t>(now-time,0,std::clamp(lead,0,75)));
        return limit(velocity*(ms*.001f),.65f);
    }
};
// Continuous render-space player estimate. Tick corrections must not be
// applied as instantaneous displacements, especially during Elytra pitch changes.
// Integrate measured velocity once per frame; bound measurement correction
// separately from real travel. The caller resets only on identity/teleport.
template<class V> struct RenderPosition {
    V value{};bool known=false;
    V update(V target,V velocity,float dt,bool reset,float strength=.7f){
        if(!std::isfinite(target.x)||!std::isfinite(target.y)||!std::isfinite(target.z))return value;
        if(!known||reset){value=target;known=true;return value;}
        if(!std::isfinite(dt)||dt<=0.f)return value;
        if(!std::isfinite(velocity.x)||!std::isfinite(velocity.y)||!std::isfinite(velocity.z))velocity={};
        const float seconds=std::clamp(dt,0.f,100.f)*.001f;
        const float speed=length(velocity);
        const V integrated=value+velocity*seconds;
        const V error=target-integrated;
        const float distance=length(error);
        const float tau=(95.f+85.f*std::clamp(strength,0.f,1.f))/(1.f+std::min(2.f,distance*.23f));
        const float gain=1.f-std::exp(-seconds*1000.f/tau);
        const float cap=(1.6f+std::min(32.f,speed*.22f+distance*1.8f))*seconds;
        value=integrated+limit(error*gain,cap);
        return value;
    }
};
// Smooth onset of render prediction and depth stabilization during glide.
// Ground movement keeps the Beta6 thresholds; low posture only nudges them.
inline float glideStability(float speed,float posture,float start,float span){
    const float t=std::clamp((speed-start+2.f*std::clamp(posture,0.f,1.f))/std::max(1.f,span),0.f,1.f);
    return t*t*(3.f-2.f*t);
}
inline bool supportedLayout(int mode){return mode>=1&&mode<=10&&mode!=5;}
inline float blendTarget(float speed,int sensitivity,int mode,bool latched){
    if(mode==3)return 1.f;
    const float factor=1.35f-.50f*float(std::clamp(sensitivity,0,100))*.01f;
    const float sprint=4.5f*factor,fast=8.f*factor,flight=16.f*factor;
    const float threshold=(mode==2?fast:sprint)*(latched?.82f:1.f);
    if(speed<threshold)return 0.f;
    if(mode==1&&speed>fast*1.25f)return 0.f;
    if(mode==1)return .65f;
    if(mode==2)return std::clamp(.52f+.48f*(speed-fast)/std::max(1.f,flight-fast),.52f,1.f);
    return std::clamp(.48f+.52f*(speed-sprint)/std::max(1.f,flight-sprint),.48f,1.f);
}
inline float blendStep(float current,float target,float dt){
    const float tau=target>current?150.f:200.f; // Beta20: fast release after stopping
    float next=current+(target-current)*(1.f-std::exp(-std::clamp(dt,0.f,200.f)/tau));
    return target==0.f&&next<.003f?0.f:std::clamp(next,0.f,1.f);
}
template<class V> inline V follow(V current,V target,float weight,float maxLag){
    const V next=current+(target-current)*std::clamp(weight,0.f,1.f);
    return target+limit(next-target,std::clamp(maxLag,.1f,1.f));
}
// Work in camera-relative coordinates so the rendered camera translation
// is applied once, not added again as a second follow correction.
inline float response(float dt,float tau){return 1.f-std::exp(-std::clamp(dt,0.f,200.f)/std::max(1.f,tau));}
template<class V> inline V mix(V a,V b,float x){return a+(b-a)*std::clamp(x,0.f,1.f);}
template<class V> inline V softFollow(V value,V target,float dt,float stability,float lag){
    const float error=length(target-value);
    const float tau=35.f+75.f*std::clamp(stability,0.f,1.f);
    // A soft knee increases correction speed, instead of snapping a panel
    // onto a hard sphere every time its target passes the lag threshold.
    const float gain=1.f+std::min(5.f,error/std::max(.1f,lag));
    return mix(value,target,response(dt,tau/gain));
}
template<class V> inline V unit(V value,V fallback){float n=length(value);return n>.0001f?value*(1.f/n):fallback;}
template<class V> inline float projection(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
// Camera orientation is an independent, frame-rate-correct follower.
inline float wrapDegrees(float a){return std::remainder(a,360.f);}
inline float softAngle(float current,float target,float dt,float stability){
    const float error=wrapDegrees(target-current);
    const float excess=std::max(0.f,std::abs(error)-.45f);
    const float step=std::copysign(excess*response(dt,155.f+115.f*std::clamp(stability,0.f,1.f)),error);
    const float lag=std::clamp(error-step,-17.f,17.f);
    return wrapDegrees(target-lag);
}
template<class V> inline V rotateToward(V from,V to,float step,V fallback){
    from=unit(from,to);to=unit(to,from);
    const float d=std::clamp(projection(from,to),-1.f,1.f);
    const float angle=std::acos(d);
    if(angle<.0001f||step>=angle)return to;
    V tangent=to-from*d;
    if(length(tangent)<.0001f){
        tangent=fallback-from*projection(fallback,from);
        if(length(tangent)<.0001f)tangent=V{0,1,0}-from*from.y;
    }
    tangent=unit(tangent,V{1,0,0});
    return unit(from*std::cos(step)+tangent*std::sin(step),to);
}
template<class V> struct CameraMotion {
    V gaze{0,0,1};float yaw=0.f;bool known=false;
    void update(V target,V right,float targetYaw,float dt,float stability,bool reset){
        target=unit(target,V{0,0,1});
        if(!known||reset){gaze=target;yaw=targetYaw;known=true;return;}
        const float angle=std::acos(std::clamp(projection(gaze,target),-1.f,1.f));
        // Ignore sub-degree noise; limit residual lag for fast flicks.
        const float step=std::max(std::max(0.f,angle-.008f)*response(dt,165.f+115.f*std::clamp(stability,0.f,1.f)),angle-.29f);
        if(step>0.f)gaze=rotateToward(gaze,target,step,right);
        yaw=softAngle(yaw,targetYaw,dt,stability);
    }
};
// Exact critically damped step. Independent of the render cadence;
// prevent residual velocity from crossing a newly reversed target.
inline void springAxis(float& value,float& velocity,float target,float dt,float settleMs){
    const float t=std::clamp(dt,0.f,200.f)*.001f;
    const float omega=4000.f/std::max(40.f,settleMs);
    const float error=value-target, term=velocity+omega*error;
    const float decay=std::exp(-omega*t);
    const float next=target+(error+term*t)*decay;
    const float nextVelocity=(velocity-omega*term*t)*decay;
    if((error<0.f&&next>target)||(error>0.f&&next<target)){value=target;velocity=0.f;}
    else{value=next;velocity=nextVelocity;}
}
template<class V> struct Spring {
    V value{},velocity{};bool known=false;
    V update(V target,float dt,float settleMs,bool reset=false){
        if(!known||reset){value=target;velocity={};known=true;return value;}
        springAxis(value.x,velocity.x,target.x,dt,settleMs);
        springAxis(value.y,velocity.y,target.y,dt,settleMs);
        springAxis(value.z,velocity.z,target.z,dt,settleMs);
        return value;
    }
};
// Tick input may arrive at 20 Hz. Estimate angular velocity only when
// a new sample arrives; render a continuous, bounded prediction between ticks.
// No extrapolation across stalls, perspective changes or teleport resets.
struct RenderAngles {
    float yaw=0,pitch=0,lastYaw=0,lastPitch=0,yawRate=0,pitchRate=0,yawVelocity=0,pitchVelocity=0;
    int64_t stamp=0;bool known=false;
    void update(float y,float p,int64_t sample,int64_t now,float dt,bool reset,float strength=.8f){
        if(!known||reset||sample<stamp||sample-stamp>250){
            yaw=lastYaw=y;pitch=lastPitch=p;yawRate=pitchRate=yawVelocity=pitchVelocity=0;stamp=sample;known=true;return;
        }
        if(sample>stamp){
            const float ms=float(sample-stamp);
            const float w=response(ms,85.f);
            yawRate+=(std::clamp(wrapDegrees(y-lastYaw)/ms,-1.5f,1.5f)-yawRate)*w;
            pitchRate+=(std::clamp((p-lastPitch)/ms,-1.f,1.f)-pitchRate)*w;
            lastYaw=y;lastPitch=p;stamp=sample;
        }
        const float age=float(std::max<int64_t>(0,now-stamp));
        const float lead=std::min(age,35.f)*std::clamp(1.f-(age-70.f)/90.f,0.f,1.f);
        const float desiredYaw=lastYaw+std::clamp(yawRate*lead,-12.f,12.f);
        const float desiredPitch=std::clamp(lastPitch+std::clamp(pitchRate*lead,-8.f,8.f),-89.f,89.f);
        // Shorter response to a deliberate turn, longer response to tick noise.
        const float error=std::abs(wrapDegrees(desiredYaw-yaw))+std::abs(desiredPitch-pitch);
        const float settle=(95.f+85.f*std::clamp(strength,0.f,1.f))/(1.f+std::min(1.6f,error/24.f));
        springAxis(yaw,yawVelocity,yaw+wrapDegrees(desiredYaw-yaw),dt,settle);
        yaw=wrapDegrees(yaw);
        springAxis(pitch,pitchVelocity,desiredPitch,dt,settle);
        pitch=std::clamp(pitch,-89.f,89.f);
    }
};
// Presets are deliberately independent from saved custom strength.
inline float stabilizerLevel(int preset,int custom,float speed,float posture){
    const float base=preset==1?.36f:preset==2?.72f:preset==3?.92f:float(std::clamp(custom,0,100))*.01f;
    return std::clamp(base+(1.f-base)*.50f*std::clamp((speed-8.f)/24.f,0.f,1.f)*(.55f+.45f*posture),0.f,1.f);
}
template<class V> struct TrajectoryPredictor {
    V last{},acceleration{},filtered{};int64_t stamp=0;bool known=false;
    V update(V velocity,int64_t sample,float dt,float strength,bool reset){
        if(!known||reset||sample<stamp||sample-stamp>250){
            last=filtered=velocity;acceleration={};stamp=sample;known=true;return velocity;
        }
        if(sample>stamp){
            const float elapsed=float(sample-stamp);
            const V raw=limit((velocity-last)*(1000.f/std::max(1.f,elapsed)),55.f);
            acceleration=mix(acceleration,raw,response(elapsed,140.f));
            last=velocity;stamp=sample;
        }
        const float speed=length(velocity);
        const float lead=.12f*std::clamp((speed-3.f)/15.f,0.f,1.f);
        // No inertial extrapolation at a stop; bound acceleration contribution.
        const V desired=velocity+limit(acceleration*lead,speed*.22f);
        filtered=mix(filtered,desired,response(dt,65.f+95.f*strength));
        return filtered;
    }
};
// Continuous shared angular center, not a per-word correction. A tiny
// dead band suppresses pose sampling noise without accumulating drift.
template<class V> struct FlightStabilizer {
    Spring<V> center;
    V update(V target,float dt,float strength,bool reset){
        strength=std::clamp(strength,0.f,1.f);
        if(center.known&&!reset){
            auto soft=[](float current,float goal,float band){const float e=goal-current;return current+std::copysign(std::max(0.f,std::abs(e)-band),e);};
            target.x=soft(center.value.x,target.x,.003f*strength);
            target.y=soft(center.value.y,target.y,.004f*strength);
            target.z=soft(center.value.z,target.z,.035f*strength);
        }
        if(!center.known||reset)return center.update(target,dt,180.f,reset);
        // Independent response for depth and angles, with a soft gain on
        // large deliberate changes instead of snapping to the new target.
        const float angular=std::hypot(target.x-center.value.x,target.y-center.value.y);
        const float settle=(200.f+300.f*strength)/(1.f+std::min(1.4f,angular*9.f));
        const float depthSettle=(245.f+340.f*strength)/(1.f+std::min(1.5f,std::abs(target.z-center.value.z)/7.f));
        springAxis(center.value.x,center.velocity.x,target.x,dt,settle);
        springAxis(center.value.y,center.velocity.y,target.y,dt,settle*(1.f+.22f*strength));
        springAxis(center.value.z,center.velocity.z,target.z,dt,depthSettle);
        return center.value;
    }
};
// Continuous camera-plane transform during transitions between placement
// solvers. Angular coordinates avoid world translation at high speeds.
template<class V> struct AnchorContinuity {
    V value{};bool known=false;
    V update(V target,float dt,float weight,bool reset){
        if(!known||reset){value=target;known=true;return value;}
        const float k=response(dt,75.f+180.f*std::clamp(weight,0.f,1.f));
        value=mix(value,target,k);
        return value;
    }
    void record(V target){value=target;known=true;}
};
// Final projection guard: bound only discontinuous screen-space corrections,
// never world travel. Small normal motion passes through unchanged.
template<class V> struct FinalProjection {
    V value{};float scale=1.f;bool known=false;
    V update(V target,float wantedScale,float dt,float turn,bool reset){
        if(!std::isfinite(target.x)||!std::isfinite(target.y)||!std::isfinite(target.z)||!std::isfinite(wantedScale)){
            return value;
        }
        if(!known||reset){value=target;scale=wantedScale;known=true;return value;}
        const float seconds=std::clamp(dt,0.f,50.f)*.001f;
        const float speed=2.4f+std::clamp(turn,0.f,30.f)*.06f;
        const V angular=limit(V{target.x-value.x,target.y-value.y,0.f},speed*seconds);
        value.x+=angular.x;value.y+=angular.y;
        // Relative depth allowance keeps long-range Elytra movement responsive.
        const float depthStep=(8.f+.8f*std::max(1.f,value.z))*seconds;
        value.z+=std::clamp(target.z-value.z,-depthStep,depthStep);
        const float scaleStep=2.5f*seconds;
        scale+=std::clamp(wantedScale-scale,-scaleStep,scaleStep);
        return value;
    }
};
// Filter relative placement, not absolute world travel. Retain a separate
// rendered scale so speed changes cannot restart the vocal animation.
template<class V> struct RelativeContinuity {
    V offset{};float scale=1.f;bool known=false;
    V update(V target,float wantedScale,float dt,float envelope,int duration,bool reset){
        if(!known||reset){offset=target;scale=wantedScale;known=true;return offset;}
        const float w=response(dt,float(std::clamp(duration,100,800))*(.35f+.65f*std::clamp(envelope,0.f,1.f)));
        offset=mix(offset,target,w);scale+=(wantedScale-scale)*w;return offset;
    }
};
inline float transitionWeight(float current,float previous,float old,float dt,int duration=300){
    const float impulse=std::clamp(std::abs(current-previous)*14.f,0.f,1.f);
    return std::max(impulse,old*std::exp(-std::clamp(dt,0.f,200.f)/float(std::clamp(duration,100,800))));
}
// World-space follow is independent of camera translation and yaw.
// Limit positional lag continuously instead of snapping at a speed threshold.
template<class V> struct PlayerFollow {
    Spring<V> origin;
    V update(V target,float dt,float speed,float strength,bool elastic,bool reset){
        const float settle=(elastic?240.f:120.f)+(elastic?170.f:95.f)*std::clamp(strength,0.f,1.f);
        V v=origin.update(target,dt,settle,reset);
        const float lag=(elastic?.55f:.25f)+std::clamp(speed,0.f,80.f)*(elastic?.10f:.045f);
        const V delta=target-v;
        if(length(delta)>lag){v=target-limit(delta,lag);origin.value=v;}
        return v;
    }
};
// Render-space origin: the camera already moves every render frame. Only
// filter the residual player offset and intentional inertia, not world travel.
// This removes the extra tick-position spring from player-follow modes.
template<class V> struct RenderFollow {
    V residual{},inertia{},worldOrigin{},lastOrigin{};bool known=false,worldKnown=false,lastKnown=false;
    float worldWeight=0.f;
    V update(V camera,V visualPlayer,V velocity,float dt,float strength,int duration,bool elastic,bool damping,bool reset){
        const V target=visualPlayer-camera;
        const float s=std::clamp(strength,0.f,1.f);
        const V wanted=limit(velocity*(-(elastic?.065f:.012f)*s),elastic?1.65f:.28f);
        if(!known||reset){residual=target;inertia={};known=true;}
        else {const float tau=damping?65.f+95.f*s:45.f;
            residual=mix(residual,target,response(dt,tau));
            inertia=mix(inertia,wanted,response(dt,float(std::clamp(duration,100,800))*(elastic?1.f:.55f)));
        }
        return camera+residual+inertia;
    }
    // A third-person camera orbits independently of player translation.
    // Integrate velocity once per render frame, then correct gently to the
    // predicted tick position. Blend reference frames when perspective changes.
    V updateView(V camera,V visualPlayer,V predictedPlayer,V velocity,float dt,float strength,int duration,bool elastic,bool damping,bool thirdPerson,bool reset){
        const V cameraOrigin=update(camera,visualPlayer,velocity,dt,strength,duration,elastic,damping,reset);
        const float s=std::clamp(strength,0.f,1.f);
        if(!worldKnown||reset){worldOrigin=visualPlayer;worldKnown=true;worldWeight=thirdPerson?1.f:0.f;}
        else {
            const V integrated=worldOrigin+velocity*(std::clamp(dt,0.f,100.f)*.001f);
            const float error=length(predictedPlayer-integrated);
            const float tau=(damping?100.f+100.f*s:70.f)/(1.f+std::min(3.f,error*.55f));
            // Keep normal world travel separate from measurement correction.
            // Stationary third-person tick jitter must not produce a fast visible slide.
            const float speed=length(velocity);
            const float seconds=std::clamp(dt,0.f,100.f)*.001f;
            const float band=damping&&thirdPerson&&speed<.6f?.025f*s:0.f;
            const float gain=error>band?(error-band)/std::max(error,.0001f):0.f;
            const V correction=(predictedPlayer-integrated)*(gain*response(dt,tau));
            // At rest, a delayed position sample may be large without being a teleport.
            // Limit only third-person measurement correction; retain actual velocity integration.
            const float correctionRate=damping&&thirdPerson&&speed<.6f?
                .9f+std::min(2.5f,error*.85f):.9f+std::min(22.f,speed*.40f+error*1.4f);
            const float cap=correctionRate*seconds;
            worldOrigin=integrated+limit(correction,cap);
            worldWeight+=(float(thirdPerson)-worldWeight)*response(dt,180.f);
        }
        lastOrigin=mix(cameraOrigin,worldOrigin+inertia,worldWeight);lastKnown=true;return lastOrigin;
    }
};
// Independent eye origin for the third-person fallback camera basis.
// Do not use camera orbit translation as a proxy for player travel.
template<class V> struct ProjectionOrigin {
    V value{};bool known=false;
    V update(V target,V velocity,float dt,float strength,bool reset){
        if(!known||reset){value=target;known=true;return value;}
        const V advance=value+velocity*(std::clamp(dt,0.f,100.f)*.001f);
        const V error=target-advance;
        const float gain=1.f+std::min(2.f,length(error)*.8f);
        value=mix(advance,target,response(dt,(70.f+100.f*std::clamp(strength,0.f,1.f))/gain));
        // Soft-limit prediction lag to a small eye displacement.
        value=target+limit(value-target,1.1f);return value;
    }
};
// Shared parallax shift in angular space. Keep the whole packed page
// together and avoid independent per-word visibility corrections.
template<class V> inline V cameraParallax(V smoothed,V forward,V right,V up){
    const float depth=std::max(.8f,projection(smoothed,forward));
    return {std::clamp(projection(smoothed,right)/depth,-.065f,.065f),
            std::clamp(projection(smoothed,up)/depth,-.040f,.040f),0.f};
}
template<class V> struct VisualPlayer {
    V offset{};bool valid=false;
    V update(V camera,V measured,V prediction,float dt,bool reset,float stability){
        const V target=measured+prediction-camera;
        if(!valid||reset||length(target-offset)>8.f){offset=target;valid=true;}
        else offset=mix(offset,target,response(dt,45.f+85.f*std::clamp(stability,0.f,1.f)));
        return camera+offset;
    }
};
inline float forwardDistance(float speed,int tenths,int maximum,float nearDistance){
    const float cap=float(std::clamp(maximum,6,24));
    return std::clamp(std::max(nearDistance+1.f,2.f+std::max(0.f,speed)*float(std::clamp(tenths,1,8))*.1f),nearDistance,cap);
}
template<class V> inline V flightDirection(V velocity,V gaze,V old,float dt,float stability){
    const V forward=unit(gaze,V{0,0,1});
    const V travel=unit(velocity,forward);
    // Keep forward travel direction when it is visible; looking sideways or
    // backwards must not send the composition offscreen.
    const float alignment=projection(travel,forward);
    const float amount=.82f*std::clamp((alignment-.20f)/.65f,0.f,1.f);
    const V desired=unit(mix(forward,travel,amount),forward);
    return unit(mix(old,desired,response(dt,55.f+100.f*stability)),desired);
}
template<class V> struct ApproachAnchor{
    V world{};bool valid=false;
    V update(V origin,V desired,V forward,float nearDistance,float dt,bool latch,bool reseed){
        if(!valid||reseed){world=desired;valid=latch;return world;}
        // The anchor is stationary while the player approaches. At the near
        // plane it begins moving forward smoothly, preserving the vocal.
        const float depth=projection(world-origin,forward);
        const float safe=nearDistance+.65f;
        const float correction=std::max(0.f,safe-depth);
        if(correction>0.f)world=world+forward*(correction*response(dt,22.f));
        const V delta=world-origin;
        const V lateral=delta-forward*projection(delta,forward);
        const float allowed=std::max(1.2f,projection(delta,forward)*.44f);
        if(length(lateral)>allowed)
            world=world-(lateral-limit(lateral,allowed))*response(dt,95.f);
        // Sharp turns or passed anchors smoothly approach a new readable
        // target rather than teleporting/restarting the cue.
        if(depth<0.f||length(delta)>std::max(30.f,length(desired-origin)+12.f))world=mix(world,desired,response(dt,65.f));
        return world;
    }
};
inline float effectFraction(float blend,int strength=80){return 1.f-(1.f-float(std::clamp(strength,20,100))*.01f)*std::clamp(blend,0.f,1.f); }
inline float visualMotion(float blend){return 1.f-.25f*std::clamp(blend,0.f,1.f);}
inline float continuityResponse(float dt,int duration){return response(dt,float(std::clamp(duration,100,800)));}
}
