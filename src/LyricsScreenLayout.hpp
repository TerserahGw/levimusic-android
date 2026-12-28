#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdint>
namespace lm_lyrics_layout {
struct Slot{float x=0,y=0,z=0,scale=1;};
inline constexpr float motionHeadroom=1.45f;
inline constexpr float safeX=.49f,safeY=.33f;
// Beta22 spacing: one key (lyricSpacing, default 25, range 0-100)
// drives the literal Line gap, the anchor spread of every other
// placement and the anti-overlap clearance. All three helpers are
// exactly 1.0 / the historical gap at the default 25, so existing
// installs that never touched the slider keep identical geometry.
inline float spacingGap(int spacing){const int s=std::clamp(spacing,0,100);return s==25?.047f:.032f+.0006f*float(s);}
inline float spacingRatio(int spacing){return spacingGap(spacing)/.047f;}
inline float spacingSpread(int spacing){return std::clamp(std::sqrt(spacingRatio(spacing)),.82f,1.35f);}
// Line (mode 10) geometry, shared by every consumer: screen pack, flight
// motion slots, front-view pack and the romanization row. One measured
// row, sequential centres, one common scale, consistent gaps. Slot
// extents reserve lineDrawHeadroom for the settled draw multipliers that
// act on a single word (word emphasis, karaoke/ultra scale, spring
// overshoot, focus) so the active word cannot grow into its neighbours;
// the visible gap between headroom extents is exactly gap*scale.
inline constexpr float lineDrawHeadroom=1.18f;
inline constexpr float lineCenterY=.18f;
inline constexpr float lineSafeHalfWidth=.47f;
inline float lineWidth(float w){return std::max(.015f,w);}
inline float lineHeight(float h){return std::max(.02f,h);}
// Sequential row at a caller-chosen common scale and centre height.
inline std::vector<Slot> lineRow(const std::vector<float>& widths,float gap,float scale,float y,size_t begin=0,size_t end=0){
 if(!end||end>widths.size())end=widths.size();
 if(begin>end)begin=end;
 std::vector<Slot> out(end-begin);
 float total=gap*float(end>begin?end-begin-1:0);
 for(size_t i=begin;i<end;++i)total+=lineWidth(widths[i])*lineDrawHeadroom;
 float x=-total*scale*.5f;
 for(size_t i=begin;i<end;++i){
  Slot& s=out[i-begin];
  const float extent=lineWidth(widths[i])*lineDrawHeadroom;
  s.x=x+extent*scale*.5f;s.y=y;s.z=0;s.scale=scale;
  x+=(extent+gap)*scale;
 }
 return out;
}
inline std::vector<Slot> packLine(const std::vector<float>& widths,const std::vector<float>& heights,float gap){
 const int n=int(widths.size());std::vector<Slot> out(widths.size());if(!n)return out;
 gap=std::clamp(gap,.025f,.10f);
 auto h=[&](int i){return lineHeight(heights.size()==widths.size()?heights[size_t(i)]:.12f);};
 float maxH=.02f,total=gap*float(n-1);
 for(int i=0;i<n;++i){maxH=std::max(maxH,h(i));total+=lineWidth(widths[size_t(i)])*lineDrawHeadroom;}
 const float heightCap=.30f/(motionHeadroom*maxH);
 const float singleScale=std::min({1.f,lineSafeHalfWidth*2.f/std::max(.01f,total),heightCap});
 // Scale down first; wrap to two balanced rows only when one row would
 // shrink below readability and wrapping actually buys scale back
 // (a single dominant word gains nothing from a second row). The split
 // balances measured row widths, not word counts.
 int split=n;float scale=singleScale;
 if(n>=2&&singleScale<.55f){
  float prefix=0.f;float bestMax=1e9f;int bestSplit=n;
  for(int k=1;k<n;++k){
   prefix+=lineWidth(widths[size_t(k-1)])*lineDrawHeadroom;
   const float rowA=prefix+gap*float(k-1);
   const float rowB=total-prefix-gap*float(k); // total gap count n-1, rows use n-2
   const float worst=std::max(rowA,rowB);
   if(worst<bestMax-.0001f){bestMax=worst;bestSplit=k;}
  }
  // Two rows share one common scale; height fit keeps both rows and
  // their headroom extents inside the safe band around lineCenterY.
  const float twoHeightCap=.1425f/(lineDrawHeadroom*maxH);
  const float wrapScale=std::min({1.f,lineSafeHalfWidth*2.f/std::max(.01f,bestMax),twoHeightCap});
  if(wrapScale>singleScale*1.08f){split=bestSplit;scale=wrapScale;}
 }
 if(split>=n){
  auto row=lineRow(widths,gap,scale,lineCenterY);
  std::copy(row.begin(),row.end(),out.begin());
  return out;
 }
 const float separation=std::clamp(maxH*scale*lineDrawHeadroom+.035f,.10f,.20f);
 const float centerY=lineCenterY-.01f;
 auto top=lineRow(widths,gap,scale,centerY+separation*.5f,0,size_t(split));
 auto bottom=lineRow(widths,gap,scale,centerY-separation*.5f,size_t(split),size_t(n));
 std::copy(top.begin(),top.end(),out.begin());
 std::copy(bottom.begin(),bottom.end(),out.begin()+split);
 return out;
}
// Romanization row: same sequential geometry, never larger than the
// primary common scale, fitted to the same safe width on its own
// measured widths (reading words do not inherit a parent word's x).
inline std::vector<Slot> packLineRow(const std::vector<float>& widths,const std::vector<float>& heights,float gap,float scaleCap,float y){
 const int n=int(widths.size());if(!n)return {};
 gap=std::clamp(gap,.025f,.10f);
 float maxH=.02f,total=gap*float(n-1);
 for(int i=0;i<n;++i){
  maxH=std::max(maxH,lineHeight(heights.size()==widths.size()?heights[size_t(i)]:.08f));
  total+=lineWidth(widths[size_t(i)])*lineDrawHeadroom;
 }
 const float scale=std::min({std::max(.0001f,scaleCap),lineSafeHalfWidth*2.f/std::max(.01f,total),
     .16f/(lineDrawHeadroom*maxH)});
 return lineRow(widths,gap,scale,y);
}
inline float lineReadingY(float bottomY,float primaryMaxH,float primaryScale,float readingMaxH,float readingScale){
 return bottomY-(lineHeight(primaryMaxH)*primaryScale*lineDrawHeadroom*.5f
     +lineHeight(readingMaxH)*readingScale*lineDrawHeadroom*.5f+.028f);
}
// Third-person projection of a Line slot height. The old transform
// compressed slot y by .57 and clamped each word independently, which
// merged the two wrapped rows (and the reading row) into one band.
// Preserve row separation exactly; shift the whole composition once.
inline float lineThirdY(float baseY,float slotY){return baseY+lineCenterY*.57f+(slotY-lineCenterY);}
inline float lineThirdShift(float baseY,float minSlotY,float maxSlotY){
 const float lo=lineThirdY(baseY,minSlotY),hi=lineThirdY(baseY,maxSlotY);
 float shift=0.f;
 if(hi+shift>.28f)shift=.28f-hi;
 if(lo+shift<-.40f)shift=-.40f-lo;
 return shift;
}
// Draw-time expansion for the per-camera/global scale factor: anchors
// spread around the composition centre by the same factor the glyphs
// grow, capped by the measured composition size (headroom extents
// included), never by where the centre currently sits on screen.
// Beta20: capping against the centre's distance to the safe edge made
// a composition near the screen edge (World tracking, or the lagging
// centre after a fast player/camera move) shrink drastically and stay
// small/far-looking after stopping. Size-based capping keeps the user
// factor whenever the composition itself fits the safe width/height,
// wherever it is; a full-width composition still grows only until it
// fills the safe area instead of overlapping. Bounds are angular, at
// factor 1, floored at nominal size so a full composition never
// shrinks below 1x. Shared by Line and every ordinary placement.
inline float compositionExpansion(float minX,float maxX,float minY,float maxY,float factor){
 float k=std::clamp(factor,.05f,6.f);
 const float width=maxX-minX,height=maxY-minY;
 if(width>.0001f)k=std::min(k,2.f*safeX/width);
 if(height>.0001f)k=std::min(k,.68f/height);
 return std::clamp(std::max(k,std::min(factor,1.f)),.10f,6.f);
}
inline float lineExpansion(float,float minX,float maxX,float,float minY,float maxY,float factor){
 return compositionExpansion(minX,maxX,minY,maxY,factor);
}
// Distinct angular templates. Fit glyphs to the topology, never flatten the
// topology to a common grid. Real pages contain at most eight primary words.
inline std::vector<Slot> pack(int mode,const std::vector<float>& widths,float gap,bool smartDepth,const std::vector<float>& heights={},uint64_t seed=0,float variation=0.f,float depthVariation=0.f,float spread=1.f){
 const int n=int(widths.size());std::vector<Slot> out(widths.size());if(!n)return out;
 gap=std::clamp(gap,.025f,.10f);
 auto h=[&](int i){return heights.size()==widths.size()?std::max(.035f,heights[size_t(i)]):.12f;};
 auto w=[&](int i){return std::max(.045f,widths[size_t(i)]);};
 constexpr float pi=3.14159265359f;
 if(mode==10)return packLine(widths,heights,gap);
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
  out[size_t(i)]=s;
 }
 // Beta22 spacing spread (modes 0-9; Line returned above and uses the
 // literal gap instead): move anchors away from / toward the template
 // centroid, fitted per axis back inside the safe anchor bounds so a
 // large spacing can never push a word off screen or shrink it to
 // nothing in the glyph fit below. Per-axis (not uniform) because
 // Sky Horizon's template already sits above the y bound: a uniform
 // fit would make spacing 100 tighter than the default there. An
 // axis never shrinks below its default extent when spread>1, the
 // centroid is preserved exactly, and the effective spread stays
 // monotonic in the slider. spread==1 (default 25) is skipped
 // entirely, keeping the historical geometry bit-identical.
 if(spread!=1.f&&n>1){
  float cx=0.f,cy=0.f;
  for(const auto& s:out){cx+=s.x;cy+=s.y;}
  cx/=float(n);cy/=float(n);
  const float want=std::clamp(spread,.5f,1.5f);
  float fitX=want,fitY=want;
  for(const auto& s:out){
   const float dx=s.x-cx,dy=s.y-cy;
   if(dx>.0001f)fitX=std::min(fitX,(.43f-cx)/dx);
   if(dx<-.0001f)fitX=std::min(fitX,(-.43f-cx)/dx);
   if(dy>.0001f)fitY=std::min(fitY,(.29f-cy)/dy);
   if(dy<-.0001f)fitY=std::min(fitY,(-.29f-cy)/dy);
  }
  if(want>1.f){fitX=std::max(fitX,1.f);fitY=std::max(fitY,1.f);}
  fitX=std::max(fitX,.05f);fitY=std::max(fitY,.05f);
  for(auto& s:out){s.x=cx+(s.x-cx)*fitX;s.y=cy+(s.y-cy)*fitY;}
 }
 for(int i=0;i<n;++i){
  Slot& s=out[size_t(i)];
  const float sx=(safeX-std::abs(s.x))*2.f/(motionHeadroom*w(i));
  const float sy=(safeY-std::abs(s.y))*2.f/(motionHeadroom*h(i));
  s.scale=std::max(.0001f,std::min({s.scale,sx,sy}));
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
