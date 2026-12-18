#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace lyra_cine {
inline constexpr int shotCount=40;
inline constexpr const char* names[shotCount]={
"Classic Orbit","Elevated Orbit","Low Angle Orbit","Wide Orbit","Elliptical Orbit","Spiral Orbit",
"Hero Reveal","Slow Push In","Slow Pull Out","Dutch Angle Orbit","Ground-Up Reveal","Side Arc",
"Crane Shot","Aerial Sweep","Overhead Orbit","Landscape Reveal","Rising Panorama","Diagonal Flyaround",
"Figure Eight","Floating Drift","Pendulum Arc","Over Shoulder Reveal","Vertical Parallax","Dreamlike Drift","Sunrise Arc","Slow Side Glide","High Portrait","Orbit Pullback","Skyward Reveal","Low Side Track","Gentle S Curve","Evening Panorama",
"Velvet Orbit","Low Angle Portrait","Sky Reveal 2.0","Dynamic Side Tracking","Hologram Orbit","Hologram Dolly","Wide Celestial Reveal","Resonant Swoop"};
inline int family(int shot){return shot<24?shot/6:(shot-24)%4;}
inline constexpr float pi=3.14159265358979323846f;
inline constexpr uint64_t fadeMs=800,blackHoldMs=160,transitionMs=2*fadeMs+2*blackHoldMs;
inline float ease(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
inline float cinemaEase(float t){
    const double x=std::clamp(double(t),0.0,1.0);
    // Evaluate the small half of the polynomial and mirror it to avoid
    // cancellation/overshoot near the endpoint, then round only once.
    const double u=x<=0.5?x:1.0-x;
    const double y=u*u*u*(u*(6.0*u-15.0)+10.0);
    return float(std::clamp(x<=0.5?y:1.0-y,0.0,1.0));
}
struct Timeline{float progress,black;};
inline Timeline timeline(uint64_t age,uint64_t duration,uint64_t fade=fadeMs){
 fade=std::max<uint64_t>(1,fade);
 if(age<blackHoldMs)return {0,1};
 age-=blackHoldMs;
 if(age<fade)return {0,1-ease(float(age)/float(fade))};
 age-=fade;
 if(age<duration)return {cinemaEase(float(age)/float(std::max<uint64_t>(1,duration))),0};
 return {1,ease(float(age-duration)/float(fade))};
}
inline uint32_t randomNext(uint32_t& state){if(!state)state=0x7c39251du;state^=state<<13;state^=state>>17;state^=state<<5;return state;}
struct Director {
 std::array<int,shotCount> bag{};int cursor=0,last=-1,count=0,activeGroup=-1;
 int next(uint32_t& seed,int group=0,int preferred=-1){
  group=std::clamp(group,0,4);
  if(group!=activeGroup||cursor>=count){
   activeGroup=group;count=0;
   for(int i=0;i<shotCount;++i)if(group==0||family(i)==group-1)bag[count++]=i;
   for(int i=count-1;i>0;--i)std::swap(bag[i],bag[randomNext(seed)%uint32_t(i+1)]);
   cursor=0;
  }
  int choice=cursor;
  if(last>=0){
   for(int i=cursor;i<count;++i)if(bag[i]!=last&&(group!=0||family(bag[i])!=family(last))){choice=i;break;}
   if(bag[choice]==last)for(int i=cursor+1;i<count;++i)if(bag[i]!=last){choice=i;break;}
  }
  if(group==0&&preferred>=0&&(last<0||family(last)!=preferred))for(int i=cursor;i<count;++i)if(bag[i]!=last&&family(bag[i])==preferred){choice=i;break;}
  std::swap(bag[cursor],bag[choice]);last=bag[cursor++];return last;
 }
};
struct Shot{float x,y,z,framing,aimY,roll;};
struct Variation{float radius=1,height=0,travel=1,phase=0,side=1;};
inline Shot path(int style,float p,float base,int direction,Variation v={}){
 const float t=std::clamp(p,0.f,1.f),w=std::sin(pi*t),d=direction<0?-1.f:1.f;
 float radius=3.5f,height=1.1f,angle=base+d*2*pi*t*v.travel,framing=0,aimY=0,roll=0,xScale=1,zScale=1;
 switch(style){
 case 0: height=.95f+.15f*w;break;
 case 1: radius=4.3f;height=2.9f;framing=.15f;break;
 case 2: radius=3.55f;height=-.35f+.2f*w;aimY=.15f;break;
 case 3: radius=4.9f;height=1.8f;framing=.38f;break;
 case 4: radius=4.1f;xScale=1.12f;zScale=.78f;height=1.2f;break;
 case 5: radius=3.2f+1.05f*t;height=.2f+2.5f*t;break;
 case 6: radius=4.5f-1.35f*t;height=-.2f+1.15f*t;angle=base+d*.65f*pi*t;aimY=.18f;break;
 case 7: radius=3.9f-1.15f*t;height=.45f;angle=base+d*.22f*pi*t;framing=.12f;break;
 case 8: radius=2.9f+1.9f*t;height=1.05f+.55f*t;angle=base+d*.3f*pi*t;framing=.28f*t;break;
 case 9: radius=3.8f;height=.65f;angle=base+d*1.4f*pi*t;roll=.067f*w*v.side;framing=.15f;break;
 case 10: radius=3.9f;height=-.35f+1.6f*t;angle=base+d*.55f*pi*t;aimY=.15f;break;
 case 11: radius=3.7f;height=1.2f;angle=base+d*(t-.5f)*1.2f*pi;framing=.24f;break;
 case 12: radius=3.6f;height=.1f+3.f*t;angle=base+d*.6f*pi*t;break;
 case 13: radius=4.3f;height=3.f-1.55f*t;angle=base+d*1.1f*pi*t;framing=.24f;break;
 case 14: radius=2.85f;height=3.1f;angle=base+d*2*pi*t;break;
 case 15: radius=3.1f+1.8f*t;height=1.25f+1.1f*t;angle=base+d*.48f*pi*t;framing=.45f*t;aimY=.24f*t;break;
 case 16: radius=4.3f;height=.7f+2.4f*t;angle=base+d*1.3f*pi*t;framing=.32f;aimY=.12f;break;
 case 17: radius=4.05f+.4f*w;height=.5f+2.2f*t;angle=base+d*1.55f*pi*t;framing=.16f;break;
 case 18: radius=3.8f+.55f*std::sin(2*pi*t);height=.9f+.65f*std::sin(2*pi*t);angle=base+d*(2*pi*t+.32f*std::sin(4*pi*t));break;
 case 19: radius=2.9f+.15f*std::sin(2*pi*t);height=.35f+.2f*w;angle=base+d*.35f*pi*t;framing=.22f;break;
 case 20: radius=3.9f;height=1.2f+.4f*w;angle=base+d*.7f*pi*std::sin(2*pi*t);framing=.18f;break;
 case 21: radius=3.1f+1.3f*t;height=1.15f+.65f*t;angle=base+d*.6f*pi*t;framing=.4f*(1-.4f*t);break;
 case 22: radius=3.5f+.65f*w;height=.25f+2.7f*t;angle=base+d*.4f*pi*t;framing=.21f;break;
 case 23: radius=4.f+.5f*std::sin(2*pi*t);height=1.3f+.6f*w;angle=base+d*(1.7f*pi*t+.2f*std::sin(2*pi*t));framing=.28f;roll=.035f*w*v.side;break;
 case 24: radius=4.1f;height=.3f+2.3f*t;angle=base+d*.85f*pi*t;framing=.30f;break;
 case 25: radius=3.7f;height=.95f+.12f*w;angle=base+d*.5f*pi*t;framing=.38f;break;
 case 26: radius=2.85f;height=1.15f+.45f*w;angle=base+d*.5f*pi*t;aimY=.12f;break;
 case 27: radius=3.1f+1.75f*t;height=1.1f+.4f*t;angle=base+d*1.3f*pi*t;break;
 case 28: radius=4.5f;height=.45f+2.6f*t;angle=base+d*.32f*pi*t;framing=.42f;aimY=.24f*t;break;
 case 29: radius=3.45f;height=-.25f+.3f*w;angle=base+d*.8f*pi*t;aimY=.12f;break;
 case 30: radius=3.7f+.25f*w;height=1.15f+.4f*std::sin(2*pi*t);angle=base+d*(.75f*pi*t+.2f*std::sin(2*pi*t));break;
 case 31: radius=4.65f;height=1.6f+.5f*w;angle=base+d*.7f*pi*t;framing=.40f;break;
 case 32: radius=3.45f+.15f*w;height=1.15f+.20f*w;angle=base+d*.68f*pi*t;framing=.12f*w;break;
 case 33: radius=3.6f-.60f*t;height=-.25f+.55f*t;angle=base+d*.36f*pi*t;framing=.18f;aimY=.16f;break;
 case 34: radius=4.2f+.55f*t;height=.20f+2.65f*t;angle=base+d*.44f*pi*t;framing=.40f*t;aimY=.27f*t;break;
 case 35: radius=3.7f+.38f*w;height=.65f+.55f*w;angle=base+d*(1.05f*pi*t+.10f*std::sin(2*pi*t));framing=.32f*w;break;
 case 36: radius=3.5f+.35f*t;height=1.1f+.18f*w;angle=base+d*.45f*pi*t;framing=.30f;break;
 case 37: radius=4.4f-1.35f*t;height=.85f+.45f*t;angle=base+d*.18f*pi*t;framing=.28f*(1.f-.50f*t);aimY=.08f;break;
 case 38: radius=3.2f+1.7f*t;height=1.f+1.7f*t;angle=base+d*.58f*pi*t;framing=.43f*t;aimY=.23f*t;break;
 case 39: radius=4.2f-.55f*w;height=.75f+1.3f*w;angle=base+d*(1.15f*pi*t+.13f*std::sin(2*pi*t));framing=.32f*w;roll=.035f*w*v.side;break;
 default:break;
 }
 const float drift=.07f*w*w*std::sin(2*pi*t+v.phase);
 radius=std::clamp(radius*v.radius+drift,2.75f,5.f);
 height=std::clamp(height+v.height+drift,-.35f,3.15f);
 const float lx=radius*xScale*std::sin(angle-base),lz=radius*zScale*std::cos(angle-base);
 float x=lx*std::cos(base)+lz*std::sin(base),z=lz*std::cos(base)-lx*std::sin(base);
 const float length=std::hypot(x,z);
 if(length>5.f){x*=5.f/length;z*=5.f/length;}
 if(length<2.65f){x*=2.65f/std::max(.001f,length);z*=2.65f/std::max(.001f,length);}
 return {x,height,z,framing*v.side,aimY,roll};
}
inline float safeScale(float nativeToFocus,float offsetLength){
 if(!std::isfinite(nativeToFocus)||!std::isfinite(offsetLength)||offsetLength<=0)return 0;
 const float available=9.65f-nativeToFocus;
 if(available<2.75f)return 0;
 return std::clamp(available/offsetLength,0.f,1.f);
}
inline int barPixels(float height,int permille){return int(std::round(std::max(0.f,height)*.09f*std::clamp(permille,0,1000)/1000.f));}
}
