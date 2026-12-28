#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdint>
namespace lm_lyrics_layout {
struct Slot{float x=0,y=0,z=0,scale=1;};
inline constexpr float motionHeadroom=1.45f;
inline constexpr float safeX=.49f,safeY=.33f;
// Distinct angular templates. Fit glyphs to the topology, never flatten the
// topology to a common grid. Real pages contain at most eight primary words.
inline std::vector<Slot> pack(int mode,const std::vector<float>& widths,float gap,bool smartDepth,const std::vector<float>& heights={},uint64_t seed=0,float variation=0.f,float depthVariation=0.f){
 const int n=int(widths.size());std::vector<Slot> out(widths.size());if(!n)return out;
 gap=std::clamp(gap,.025f,.10f);
 auto h=[&](int i){return heights.size()==widths.size()?std::max(.035f,heights[size_t(i)]):.12f;};
 auto w=[&](int i){return std::max(.045f,widths[size_t(i)]);};
 constexpr float pi=3.14159265359f;
 if(mode==10){ // Line: one full row, sequential measured widths, common scale.
  // Scale down first; wrap to two balanced rows only when a single row
  // would shrink below readability. y stays above the crosshair band.
  float total=gap*float(n-1);for(int i=0;i<n;++i)total+=w(i);
  const float fit=std::min(1.f,.94f/std::max(.01f,total));
  const int rows=(fit<.55f&&n>3)?2:1;
  const int first=rows==1?n:(n+1)/2;
  for(int r=0;r<rows;++r){
   const int begin=r?first:0,end=r?n:first;
   float rowTotal=gap*float(std::max(0,end-begin-1));
   float maxH=.035f;
   for(int i=begin;i<end;++i){rowTotal+=w(i);maxH=std::max(maxH,h(i));}
   const float scale=std::min({1.f,.94f/std::max(.01f,rowTotal),
       .30f/(motionHeadroom*maxH)});
   float x=-rowTotal*scale*.5f;
   const float y=rows==1?.18f:(r?.07f:.25f);
   for(int i=begin;i<end;++i){
    Slot& s=out[size_t(i)];s.x=x+w(i)*scale*.5f;s.y=y;s.z=0;
    s.scale=scale;x+=(w(i)+gap)*scale;
   }
  }
  return out;
 }
 for(int i=0;i<n;++i){
  Slot s;const float f=n==1?0.f:2.f*float(i)/float(n-1)-1.f;
  if(n<=8){
   switch(mode){
   case 1:{ // Scatter: irregular alternating islands, not aligned rows.
    constexpr float xy[8][2]={{-.30f,.17f},{.24f,.22f},{-.08f,-.05f},{.35f,-.14f},{-.35f,-.20f},{.06f,.12f},{.13f,-.25f},{-.35f,.015f}};
    s.x=xy[i][0];s.y=xy[i][1];s.z=.06f*std::sin(float(i)*2.39996f);break;}
   case 2:{ // Visible elliptical orbit; near/far depth is real world depth.
    const float a=pi*.5f-2.f*pi*float(i)/float(n);
    s.x=.35f*std::cos(a);s.y=.235f*std::sin(a);s.z=.16f*std::sin(a);break;}
   case 3:{ // Pronounced curved arch, second arc for a long page.
    const int first=n<=5?n:(n+1)/2,row=i>=first?1:0,at=row?i-first:i,count=row?n-first:first;
    const float u=count==1?0.f:2.f*float(at)/float(count-1)-1.f;
    s.x=.35f*u;s.y=(n<=5?.16f:row?-.10f:.21f)-.16f*u*u;s.z=.12f*u*u;break;}
   case 4:s.x=0;s.y=-.25f*f;break;
   case 5:{ // Ground: a low, perspective-staggered strip.
    const int cols=std::min(4,n),row=i/cols,at=i%cols,count=std::min(cols,n-row*cols);
    const float u=count==1?0.f:2.f*float(at)/float(count-1)-1.f;
    s.x=.35f*u;s.y=-.22f+float(row)*.16f+.025f*u*u;s.z=.17f*float(row);break;}
   case 6:{ // Cinematic: asymmetric diagonal arrangement with depth.
    constexpr float xy[8][2]={{-.32f,.20f},{-.09f,.12f},{.25f,.035f},{.34f,-.19f},{-.29f,-.10f},{.05f,-.23f},{.33f,.22f},{-.07f,.27f}};
    s.x=xy[i][0];s.y=xy[i][1];s.z=.14f*std::sin(float(i)*1.4f);s.scale=(i%3==0?1.f:.87f);break;}
   case 8:{ // Spatial Flow: staggered ribbon with alternating depth.
    constexpr float xy[8][2]={{-.28f,.24f},{.18f,.18f},{-.09f,.035f},{.31f,-.05f},{-.32f,-.14f},{.04f,-.23f},{.33f,.25f},{-.31f,.025f}};
    s.x=xy[i][0];s.y=xy[i][1];s.z=.16f*std::sin(float(i)*1.7f);break;}
   case 9:{const float u=n==1?.5f:float(i)/float(n-1);const float step=std::floor(u*4.f)/4.f;s.x=-.40f+.80f*u;s.y=.14f+.16f*step+.05f*std::sin(u*pi);s.z=.10f*step+.04f*std::sin(float(i)*1.7f);s.scale=.82f+.36f*std::sin(u*pi)+.06f*std::sin(float(i)*2.39996f);break;}
   default:{const int cols=std::min(3,n),rows=(n+cols-1)/cols,row=i/cols,at=i%cols,count=std::min(cols,n-row*cols);
    s.x=count==1?0.f:.35f*(2.f*float(at)/float(count-1)-1.f);
    s.y=rows==1?0.f:.22f*(1.f-2.f*float(row)/float(rows-1));break;}
   }
  }else{ // Bounded dense fallback for host tests / future callers.
   const int cols=mode==4?1:mode==5?4:mode==7?3:mode==9?4:5,rows=(n+cols-1)/cols,row=i/cols,at=i%cols,count=std::min(cols,n-row*cols);
   const float u=count==1?0.f:2.f*float(at)/float(count-1)-1.f;
   s.x=.35f*u;s.y=rows==1?0.f:.25f*(1.f-2.f*float(row)/float(rows-1));
   const float variation=std::min(.035f,.10f/float(rows));
   if(mode==1||mode==6)s.y+=variation*std::sin(float(i)*2.4f);
   if(mode==2||mode==3)s.y-=variation*u*u;
   if(mode==5)s.y-=.035f;
   if(mode==2||mode==3||mode==6||mode==8||mode==9)s.z=.10f*std::sin(float(i)*1.9f);
  }
  if(n==1&&mode!=1&&mode!=5&&mode!=6)s.x=0;
  // Cue-specific mirrored and gently varied topology, stable for the
  // lifetime of a cue. Stack and Ground retain their semantic anchors.
  if(seed&&n>1&&n<=8){
    const float phase=float(seed%251)*2.399963f;
    if(mode==1||mode==2||mode==3||mode==6||mode==7||mode==8){
      if(seed&1U)s.x=-s.x;
      if(mode==1||mode==6){s.x+=.025f*std::sin(phase+float(i)*1.7f);s.y+=.018f*std::cos(phase+float(i)*2.1f);}
      if(mode==2)s.y*=.94f+.06f*std::sin(phase);
      if(mode==3)s.y+=.014f*std::sin(phase);
      if(mode==7)s.y*=.96f+.04f*std::cos(phase);
    }
  }
  // Apply deterministic variation before the existing measured collision solver.
  const float amount=std::clamp(variation,0.f,1.f),depth=std::clamp(depthVariation,0.f,1.f);
  if(mode==1||mode==6||mode==8){const float phase=float(seed%251)*2.399963f+float(i)*1.73f;s.x=std::clamp(s.x*(1.f+.12f*amount)+.025f*amount*std::sin(phase),-.42f,.42f);s.y=std::clamp(s.y+.025f*amount*std::cos(phase),-.28f,.28f);s.scale*=1.f-.09f*amount*(.5f+.5f*std::cos(phase));}
  if(smartDepth)s.z=std::clamp(s.z*(1.f+.75f*depth),-.28f,.32f);else s.z=0;
  const float sx=(safeX-std::abs(s.x))*2.f/(motionHeadroom*w(i));
  const float sy=(safeY-std::abs(s.y))*2.f/(motionHeadroom*h(i));
  s.scale=std::max(.0001f,std::min({s.scale,sx,sy}));out[size_t(i)]=s;
 }
 // Pairwise monotonic reduction: every solved pair stays solved because
 // subsequent passes can only shrink extents. No positional clamping or pile-up.
 for(int i=0;i<n;++i)for(int j=0;j<i;++j){
  auto& a=out[size_t(i)];auto& b=out[size_t(j)];
  const float dx=std::abs(a.x-b.x),dy=std::abs(a.y-b.y);
  const float ex=.5f*motionHeadroom*(w(i)*a.scale+w(j)*b.scale);
  const float ey=.5f*motionHeadroom*(h(i)*a.scale+h(j)*b.scale);
  const float gx=std::min(gap,dx*.27f),gy=std::min(gap,dy*.27f);
  const float factor=std::clamp(std::max((dx-gx)/ex,(dy-gy)/ey),.0001f,1.f);
  a.scale*=factor;b.scale*=factor;
 }
 // A vertical stack uses one common scale, so apparent line spacing stays even.
 if(mode==4){float scale=1.f;for(const auto& s:out)scale=std::min(scale,s.scale);for(auto& s:out)s.scale=scale;}
 return out;
}
}
