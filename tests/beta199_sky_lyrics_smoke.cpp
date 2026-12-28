#include "../src/LyricsSky.hpp"
#include "../src/LyricsPlacement.hpp"
#include "../src/LyricsScreenLayout.hpp"
#include "../src/LyricsMotionTracking.hpp"
#include "../src/LyricsUniversalScale.hpp"
#include "../src/LyricsFlightDynamics.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
int main(){
 using namespace lm_lyrics_sky;
 // Sky Horizon stepped, varied, crosshair clear, monotonic terraces
 float prevY=-1;bool varied=false;float firstScale=slot(0,8).scale;
 for(int i=0;i<8;++i){auto s=slot(i,8);assert(crosshairClear(s));assert(s.y>=prevY-.06f);prevY=s.y;if(std::abs(s.scale-firstScale)>.05f)varied=true;assert(s.x>=-.41f&&s.x<=.41f);}
 assert(varied);
 assert(lm_lyrics_placement::layout(9)==lm_lyrics_placement::Layout::SkyHorizon);
 assert(lm_lyrics_scale::placement(9)==9&&lm_lyrics_motion::supportedLayout(9));
 // Beta17 Line (mode 10) + Beta19 wiring regression. Beta17 smoke only
 // checked pack() in isolation; on device the settled words overlapped
 // because draw multiplied glyph scale by the per-camera factor
 // (1.35 first person / 1.50 third by default) while Line anchors were
 // excluded from expansion, romanization panels stacked at a parent x
 // at unscaled size, and the third-person transform compressed/clamped
 // wrapped rows into one band. Simulate the actual panel positions
 // through each of those paths below.
 assert(lm_lyrics_placement::layout(10)==lm_lyrics_placement::Layout::Line);
 assert(lm_lyrics_placement::layout(99)==lm_lyrics_placement::Layout::Line);
 assert(lm_lyrics_scale::placement(10)==10&&lm_lyrics_motion::supportedLayout(10));
 {
   using namespace lm_lyrics_layout;
   const float H=lineDrawHeadroom;
   // Settled draw multiplier on one word: emphasis + spring + focus.
   const float anim=1.14f;
   auto noOverlap=[&](const std::vector<Slot>& slots,
                      const std::vector<float>& widths,
                      const std::vector<float>& heights,float glyphK){
     for(size_t i=0;i<slots.size();++i)for(size_t j=0;j<i;++j){
       const float dx=std::abs(slots[i].x-slots[j].x);
       const float dy=std::abs(slots[i].y-slots[j].y);
       const float needX=.5f*(widths[i]+widths[j])*slots[i].scale*glyphK*anim;
       const float needY=.5f*(heights[i]+heights[j])*slots[i].scale*glyphK*anim;
       assert(dx>=needX-.001f||dy>=needY-.001f);
     }
   };
   std::vector<float> widths{.18f,.12f,.22f,.10f,.16f};
   std::vector<float> heights{.055f,.05f,.06f,.05f,.055f};
   auto line=pack(10,widths,.04f,true,heights);
   assert(line.size()==5);
   for(size_t i=0;i<line.size();++i){
     assert(line[i].y>.10f&&line[i].y==line[0].y); // one straight row
     assert(line[i].scale==line[0].scale); // common scale
     if(i){
       assert(line[i].x>line[i-1].x); // sequential order
       // Consistent gaps: headroom extents are separated by gap*scale.
       const float gapI=(line[i].x-line[i-1].x)
         -.5f*(widths[i-1]+widths[i])*H*line[i].scale;
       assert(std::abs(gapI-.04f*line[i].scale)<.001f);
     }
   }
   noOverlap(line,widths,heights,1.f);
   assert(std::abs(line.front().x+line.back().x)<.05f); // centred row
   // Latin + romanization widths: same geometry contract.
   auto roma=pack(10,{.30f,.08f,.26f},.04f,false);
   assert(roma[0].y==roma[1].y&&roma[1].y==roma[2].y);
   // Device regression: expansion spreads anchors by the same capped
   // factor glyphs grow by, at the default per-camera factors and
   // beyond. The old wiring (anchors k=1, glyphs k=factor) overlaps
   // for these widths; assert both that fact and the fixed geometry.
   for(float factor:{.5f,1.35f,1.50f,2.0f,4.0f}){
     float cx=0,cy=0,minX=1e6f,maxX=-1e6f,minY=1e6f,maxY=-1e6f;
     for(size_t i=0;i<line.size();++i){
       cx+=line[i].x;cy+=line[i].y;
       const float hw=.5f*widths[i]*line[i].scale*H;
       const float hh=.5f*heights[i]*line[i].scale*H;
       minX=std::min(minX,line[i].x-hw);maxX=std::max(maxX,line[i].x+hw);
       minY=std::min(minY,line[i].y-hh);maxY=std::max(maxY,line[i].y+hh);
     }
     cx/=float(line.size());cy/=float(line.size());
     const float k=lineExpansion(cx,minX,maxX,cy,minY,maxY,factor);
     assert(k<=factor+.001f);
     std::vector<Slot> spread=line;
     for(auto&sl:spread){sl.x=cx+(sl.x-cx)*k;sl.y=cy+(sl.y-cy)*k;}
     noOverlap(spread,widths,heights,k);
     for(size_t i=0;i<spread.size();++i){
       assert(std::abs(spread[i].x)+.5f*widths[i]*spread[i].scale*k*H<=safeX+.001f);
       assert(spread[i].y==spread[0].y); // still one straight line
     }
     if(factor>1.3f){
       // Beta17 geometry: raw widths, no headroom reserve, anchors
       // fixed while glyphs grew by the per-camera factor.
       float rawTotal=.04f*float(widths.size()-1);
       for(float w:widths)rawTotal+=w;
       const float oldScale=std::min(1.f,.94f/rawTotal);
       bool oldOverlaps=false;
       for(size_t i=1;i<widths.size();++i){
         const float separation=(.5f*(widths[i-1]+widths[i])+.04f)*oldScale;
         const float need=.5f*(widths[i-1]+widths[i])*oldScale*factor;
         if(separation<need)oldOverlaps=true;
       }
       assert(oldOverlaps); // the Beta17 device failure, reproduced
     }
   }
   // Short line keeps the full user factor; full-width line is capped.
   {
     auto shortLine=packLine({.10f,.12f},{.05f,.05f},.04f);
     assert(shortLine[0].scale==1.f);
     const float k=lineExpansion(0,-.16f,.16f,.18f,.14f,.22f,1.35f);
     assert(std::abs(k-1.35f)<.001f);
     const float capped=lineExpansion(0,-.47f,.47f,.18f,.14f,.22f,1.35f);
     assert(capped>1.f&&capped<1.1f);
     // Beta20: centre at/past the screen edge (World tracking, lagging
     // centre after a fast move) must not shrink the composition: the
     // cap is by measured size, not centre position.
     const float edge=lineExpansion(.48f,.32f,.64f,.18f,.14f,.22f,1.35f);
     assert(std::abs(edge-1.35f)<.001f);
     const float edgeFar=lineExpansion(2.5f,2.34f,2.66f,-1.2f,-1.24f,-1.16f,1.50f);
     assert(std::abs(edgeFar-1.50f)<.001f);
     const float huge=compositionExpansion(-.16f,.16f,.14f,.22f,6.f);
     assert(huge>2.9f&&huge<3.1f);
   // Beta20: large size in every placement. Anchors spread by exactly
   // the capped glyph factor, so no placement overlaps at factor 6
   // (the old sqrt-capped spacing path overlapped beyond ~1.8).
   for(int mode=0;mode<=10;++mode){
     auto slots=pack(mode,widths,.04f,true,heights,12345,0.f,0.f);
     float cx=0,cy=0,minX=1e6f,maxX=-1e6f,minY=1e6f,maxY=-1e6f;
     const float head=mode==10?H:motionHeadroom;
     for(size_t i=0;i<slots.size();++i){
       cx+=slots[i].x;cy+=slots[i].y;
       const float hw=.5f*widths[i]*slots[i].scale*head;
       const float hh=.5f*heights[i]*slots[i].scale*head;
       minX=std::min(minX,slots[i].x-hw);maxX=std::max(maxX,slots[i].x+hw);
       minY=std::min(minY,slots[i].y-hh);maxY=std::max(maxY,slots[i].y+hh);
     }
     cx/=float(slots.size());cy/=float(slots.size());
     const float k=compositionExpansion(minX,maxX,minY,maxY,6.f);
     assert(k>.1f&&k<=6.f);
     for(auto&sl:slots){sl.x=cx+(sl.x-cx)*k;sl.y=cy+(sl.y-cy)*k;}
     noOverlap(slots,widths,heights,k);
   }
   }
   // Long line: scale down first, then balanced two-row wrap only
   // when one row is too small. Split balances measured widths.
   {
     std::vector<float> wide(12,.30f),wideH(12,.055f);
     auto wrapped=packLine(wide,wideH,.04f);
     int rows=0;float seenY[2]={-9,-9};
     for(auto&sl:wrapped){bool known=false;
       for(float y:seenY)if(std::abs(sl.y-y)<.001f)known=true;
       if(!known&&rows<2)seenY[rows++]=sl.y;
       assert(sl.y>.05f);assert(sl.scale==wrapped[0].scale);}
     assert(rows==2);
     noOverlap(wrapped,wide,wideH,1.f);
     // Uneven widths: count split (4/4) is unbalanced, width split is not.
     std::vector<float> uneven{.34f,.34f,.34f,.12f,.12f,.12f,.12f,.12f};
     std::vector<float> unevenH(8,.055f);
     auto balanced=packLine(uneven,unevenH,.04f);
     int split=0;while(split<8&&balanced[size_t(split)].y==balanced[0].y)++split;
     assert(split==3); // 1.02 vs .60, not count-split 1.14 vs .48
     noOverlap(balanced,uneven,unevenH,1.f);
     // One dominant word: wrapping buys no scale, stay on one line.
     auto dominant=packLine({2.6f,.05f,.05f},{.06f,.05f,.05f},.04f);
     assert(dominant[0].y==dominant[1].y&&dominant[1].y==dominant[2].y);
     // Two huge words wrap instead of shrinking to unreadable.
     auto two=packLine({.9f,.9f},{.06f,.06f},.04f);
     assert(two[0].y>two[1].y&&two[0].x==0.f&&two[1].x==0.f);
     // Single word and one very long word stay centred, no wrap.
     auto one=packLine({.2f},{.05f},.04f);
     assert(std::abs(one[0].x)<.001f&&one[0].y>.10f);
     auto longOne=packLine({2.2f},{.06f},.04f);
     assert(std::abs(longOne[0].x)<.001f);
     assert(2.2f*longOne[0].scale*H<=.94f+.001f);
   }
   // Romanization row: more reading words than primary words, longer
   // total width. Sequential own row at/below primary scale, clear of
   // the primary row (old wiring stacked these at parent x values).
   {
     std::vector<float> readW{.20f,.16f,.22f,.14f,.18f,.12f,.20f};
     std::vector<float> readH(7,.034f);
     auto read=packLineRow(readW,readH,.04f,line[0].scale,0.f);
     assert(read.size()==7&&read[0].scale<=line[0].scale);
     const float ry=lineReadingY(line[0].y,.06f,line[0].scale,.034f,read[0].scale);
     for(auto&sl:read)sl.y=ry;
     for(size_t i=1;i<read.size();++i)assert(read[i].x>read[i-1].x);
     noOverlap(read,readW,readH,1.f);
     std::vector<Slot> both=line;both.insert(both.end(),read.begin(),read.end());
     std::vector<float> bothW=widths;bothW.insert(bothW.end(),readW.begin(),readW.end());
     std::vector<float> bothH=heights;bothH.insert(bothH.end(),readH.begin(),readH.end());
     // Reading scale differs from primary; check cross-row clearance
     // directly with each panel's own scale.
     for(size_t i=0;i<line.size();++i)for(size_t j=0;j<read.size();++j){
       const float dy=line[i].y-read[j].y;
       const float need=.5f*(heights[i]*line[i].scale+readH[j]*read[j].scale)*anim;
       assert(dy>=need-.001f);
     }
     (void)both;(void)bothW;(void)bothH;
   }
   // Third-person projection: row separation preserved exactly and
   // the composition shifts as one piece (old .57 compression plus
   // per-word clamp merged wrapped rows at high base heights).
   {
     std::vector<float> wide(12,.30f),wideH(12,.055f);
     auto wrapped=packLine(wide,wideH,.04f);
     float minY=wrapped[0].y,maxY=wrapped[0].y;
     for(auto&sl:wrapped){minY=std::min(minY,sl.y);maxY=std::max(maxY,sl.y);}
     for(float base:{-.35f,-.1f,0.f,.15f,.35f}){
       const float shift=lineThirdShift(base,minY-.13f,maxY);
       std::vector<Slot> third=wrapped;
       for(auto&sl:third)sl.y=lineThirdY(base,sl.y)+shift;
       assert(std::abs((third[0].y-third[11].y)-(wrapped[0].y-wrapped[11].y))<.001f);
       for(auto&sl:third)assert(sl.y>=-.40f-.001f&&sl.y<=.28f+.001f);
       noOverlap(third,wide,wideH,1.f);
     }
   }
   // Flight + front view: front pack is the identical line geometry;
   // composedLocal fit compresses positions no more than glyphs, and
   // the guardian group fit is uniform, so neither can overlap.
   {
     std::vector<float> wide(12,.30f),wideH(12,.055f);
     auto front=lm_flight::packFront(wide,wideH,10,7,50);
     auto direct=packLine(wide,wideH,.025f+.00075f*50.f);
     for(size_t i=0;i<wide.size();++i){
       assert(std::abs(front[i].x-direct[i].x)<.001f);
       assert(std::abs(front[i].y-direct[i].y)<.001f);
       assert(std::abs(front[i].scale-direct[i].scale)<.001f);
     }
     struct V{float x,y,z;};
     for(int view:{0,1,2})for(float speed:{0.f,8.f,24.f}){
       const V center{.03f,.05f,6.f};
       const auto fit=lm_flight::spatialFit(center,1.6f,.1f,2.f,.2f,.3f,view,speed,.4f,100);
       std::vector<Slot> flown=direct;
       for(auto&sl:flown){
         const V local=lm_flight::composedLocal(center,sl.x,sl.y,0.f,fit,.2f);
         sl.x=local.x/local.z;sl.y=local.y/local.z;
       }
       noOverlap(flown,wide,wideH,fit.scale);
       const auto group=lm_flight::groupFit(-.5f,.5f,-.1f,.3f,.43f,.27f);
       std::vector<Slot> guarded=direct;
       for(auto&sl:guarded){sl.x=sl.x*group.scale+group.x;sl.y=sl.y*group.scale+group.y;}
       noOverlap(guarded,wide,wideH,group.scale);
     }
   }
 }
 // Beta22 part C: 3D Lyrics Spacing. One slider (default 25) drives
 // the Line gap, anchor spread in modes 0-9, flight/front geometry
 // and anti-overlap clearance; at 25 every path is the historical
 // geometry exactly, so untouched installs do not move.
 {
   using namespace lm_lyrics_layout;
   assert(std::abs(spacingGap(0)-.032f)<1e-6f);
   assert(spacingGap(25)==.047f&&spacingRatio(25)==1.f&&spacingSpread(25)==1.f);
   assert(std::abs(spacingGap(100)-.092f)<1e-6f);
   assert(spacingRatio(0)<1.f&&spacingRatio(100)>1.9f);
   assert(spacingSpread(0)>.82f&&spacingSpread(0)<.83f);
   assert(spacingSpread(100)==1.35f); // sqrt(ratio) clamped
   assert(spacingGap(-5)==spacingGap(0)&&spacingGap(500)==spacingGap(100));
   std::vector<float> w8{.18f,.12f,.22f,.10f,.16f,.14f,.20f,.11f},h8(8,.055f);
   std::vector<float> widths{.18f,.12f,.22f,.10f,.16f};
   std::vector<float> heights{.055f,.05f,.06f,.05f,.055f};
   auto noOverlap=[&](const std::vector<Slot>& slots,
                      const std::vector<float>& ws,
                      const std::vector<float>& hs,float glyphK){
     for(size_t a=0;a<slots.size();++a)for(size_t b=0;b<a;++b){
       const float dx=std::abs(slots[a].x-slots[b].x);
       const float dy=std::abs(slots[a].y-slots[b].y);
       const float needX=.5f*(ws[a]+ws[b])*slots[a].scale*glyphK*1.14f;
       const float needY=.5f*(hs[a]+hs[b])*slots[a].scale*glyphK*1.14f;
       assert(dx>=needX-.001f||dy>=needY-.001f);
     }
   };
   // Identity at the default in every placement, screen + front.
   for(int mode=0;mode<=10;++mode){
     auto now=pack(mode,widths,spacingGap(25),true,heights,12345,0.f,0.f,spacingSpread(25));
     auto before=pack(mode,widths,.047f,true,heights,12345,0.f,0.f);
     assert(now.size()==before.size());
     for(size_t i=0;i<now.size();++i){
       assert(now[i].x==before[i].x&&now[i].y==before[i].y);
       assert(now[i].z==before[i].z&&now[i].scale==before[i].scale);
     }
     auto frontNow=lm_flight::packFront(widths,heights,mode,7,50,spacingSpread(25),spacingRatio(25));
     auto frontBefore=lm_flight::packFront(widths,heights,mode,7,50);
     for(size_t i=0;i<widths.size();++i){
       assert(frontNow[i].x==frontBefore[i].x&&frontNow[i].y==frontBefore[i].y);
       assert(frontNow[i].scale==frontBefore[i].scale);
     }
   }
   // Line front branch ignores spread/ratio entirely (literal gap).
   {
     auto lineFront=lm_flight::packFront(w8,h8,10,7,50,spacingSpread(100),spacingRatio(100));
     auto lineDirect=packLine(w8,h8,.0625f);
     for(size_t i=0;i<w8.size();++i){
       assert(lineFront[i].x==lineDirect[i].x&&lineFront[i].y==lineDirect[i].y);
       assert(lineFront[i].scale==lineDirect[i].scale);
     }
   }
   // Monotonic anchor spread + unmoved centroid, modes 1-9 (and the
   // mode 0 grid), at a full page and a short page.
   auto meanPair=[](const std::vector<Slot>& v){
     double total=0;int count=0;
     for(size_t i=0;i<v.size();++i)for(size_t j=0;j<i;++j){
       total+=std::hypot(v[i].x-v[j].x,v[i].y-v[j].y);++count;}
     return count?total/count:0.0;
   };
   for(const auto& page:{w8,widths}){
     const std::vector<float> pageH(page.size(),.055f);
     for(int mode=0;mode<=9;++mode){
       double mean[3];float cx[3],cy[3];int at=0;
       for(int spacing:{0,25,100}){
         auto v=pack(mode,page,spacingGap(spacing),true,pageH,0,0.f,0.f,spacingSpread(spacing));
         mean[at]=meanPair(v);cx[at]=0;cy[at]=0;
         for(const auto& slot:v){cx[at]+=slot.x;cy[at]+=slot.y;
           assert(std::abs(slot.x)<=.45f&&slot.y>=-.31f&&slot.y<=.31f);
           assert(slot.scale>.01f);} // never shrunk to nothing
         cx[at]/=float(v.size());cy[at]/=float(v.size());++at;
       }
       assert(mean[0]<mean[1]&&mean[1]<mean[2]);
       assert(std::abs(cx[0]-cx[1])<1e-5f&&std::abs(cx[2]-cx[1])<1e-5f);
       assert(std::abs(cy[0]-cy[1])<1e-5f&&std::abs(cy[2]-cy[1])<1e-5f);
     }
   }
   // Line: literal gap at 0/25/100, one straight row, wrap <= 2 rows
   // even at maximum spacing on a long line.
   for(int spacing:{0,25,100}){
     auto v=pack(10,widths,spacingGap(spacing),true,heights);
     for(size_t i=0;i<v.size();++i){
       assert(v[i].y==v[0].y&&v[i].scale==v[0].scale);
       if(i){
         assert(v[i].x>v[i-1].x);
         const float gapI=(v[i].x-v[i-1].x)
           -.5f*(widths[i-1]+widths[i])*lineDrawHeadroom*v[i].scale;
         assert(std::abs(gapI-spacingGap(spacing)*v[i].scale)<.001f);
       }
     }
     noOverlap(v,widths,heights,1.f);
   }
   {
     std::vector<float> wide(12,.30f),wideH(12,.055f);
     auto wrapped=packLine(wide,wideH,spacingGap(100));
     int rows=0;float seenY[2]={-9,-9};
     for(const auto& slot:wrapped){bool known=false;
       for(float y:seenY)if(std::abs(slot.y-y)<.001f)known=true;
       if(!known&&rows<2)seenY[rows++]=slot.y;}
     assert(rows==2);
     noOverlap(wrapped,wide,wideH,1.f);
   }
   // Anti-overlap at large size + maximum spacing: gap .092, spread
   // 1.35, draw factors 1.35 / 1.50 / 6 in every placement, plus a
   // narrow page where the expansion factor really exceeds 1.
   for(const auto& page:{widths,std::vector<float>{.07f,.05f,.08f,.04f,.06f}}){
     const std::vector<float> pageH(page.size(),.05f);
     for(int mode=0;mode<=10;++mode)for(float factor:{1.35f,1.50f,6.f}){
       auto slots=pack(mode,page,spacingGap(100),true,pageH,12345,0.f,0.f,spacingSpread(100));
       float cx=0,cy=0,minX=1e6f,maxX=-1e6f,minY=1e6f,maxY=-1e6f;
       const float head=mode==10?lineDrawHeadroom:motionHeadroom;
       for(size_t i=0;i<slots.size();++i){
         cx+=slots[i].x;cy+=slots[i].y;
         const float hw=.5f*page[i]*slots[i].scale*head;
         const float hh=.5f*pageH[i]*slots[i].scale*head;
         minX=std::min(minX,slots[i].x-hw);maxX=std::max(maxX,slots[i].x+hw);
         minY=std::min(minY,slots[i].y-hh);maxY=std::max(maxY,slots[i].y+hh);
       }
       cx/=float(slots.size());cy/=float(slots.size());
       const float k=compositionExpansion(minX,maxX,minY,maxY,factor);
       assert(k>.1f&&k<=factor+.001f);
       for(auto& slot:slots){slot.x=cx+(slot.x-cx)*k;slot.y=cy+(slot.y-cy)*k;}
       noOverlap(slots,page,pageH,k);
     }
   }
   // Front view: mean |x| grows with spacing in modes 1-9.
   for(int mode=1;mode<=9;++mode){
     double meanX[3];int at=0;
     for(int spacing:{0,25,100}){
       auto v=lm_flight::packFront(w8,h8,mode,7,50,spacingSpread(spacing),spacingRatio(spacing));
       double total=0;for(const auto& slot:v)total+=std::abs(slot.x);
       meanX[at++]=total/double(v.size());
     }
     assert(meanX[0]<meanX[1]&&meanX[1]<meanX[2]);
   }
 }
 auto packed=lm_lyrics_layout::pack(9,{.2f,.3f,.15f,.25f,.2f,.3f,.15f,.25f},.04f,true);
 assert(packed.size()==8);for(auto&s:packed){assert(s.y>.05f);assert(s.scale>0.f);}
 // per-letter karaoke fill monotonic in progress and letter position
 assert(letterFill(0.f,0.f)<.1f&&letterFill(1.f,1.f)>.9f);
 assert(letterFill(.5f,.1f)>letterFill(.5f,.9f));
 assert(wordProgress(1500,1000,2000)==.5f);
 // staggered spring delay + pop-settle
 assert(springDelayMs(3,3000)>springDelayMs(1,3000));
 assert(springScale(0,0,3000)==.80f&&springScale(5000,0,3000)==1.f);
 bool overshoot=false;for(int t=0;t<900;t+=10)if(springScale(float(t),0,3000)>1.005f)overshoot=true;
 assert(overshoot);
 assert(springAlpha(0,2,3000)==0.f&&springAlpha(5000,2,3000)==1.f);
 // hopping note arc
 auto h0=hop(-1,1,0),h1=hop(-1,1,.5f),h2=hop(-1,1,1);
 assert(h0.lift==0.f&&h1.lift>h0.lift&&h2.x==1.f);
 // intensity profiles Chill<Normal<Hype, Minimal hop off
 assert(intensity(0).motion<intensity(1).motion&&intensity(1).motion<intensity(2).motion);
 assert(intensity(2).split>0.f&&intensity(0).shake==0.f&&intensity(4).hop==0.f);
 // darkness default off, capped thin
 assert(darknessAlpha(0)==0.f&&darknessAlpha(40)<=.23f&&darknessAlpha(99)==darknessAlpha(40));
 // speed-aware: context fades more than active
 assert(speedFade(24.f,false)<speedFade(24.f,true)&&speedFade(0.f,false)==1.f);
 // instrumental bob/title return
 assert(instrumentalBob(0.f)>=0.f&&titleReturn(0.f)==0.f&&titleReturn(9000.f)==1.f);
 // Beta13 wiring: Latin word bounds sweep (not East-Asian denominator)
 {
   // "hello" pixel x centres across one word span 0..40
   auto b=wordBounds(std::array<float,5>{0.f,10.f,20.f,30.f,40.f});
   assert(b.known&&letterFraction(0.f,b.left,b.right)==0.f);
   assert(std::abs(letterFraction(20.f,b.left,b.right)-.5f)<.001f);
   assert(letterFraction(40.f,b.left,b.right)==1.f);
   // At 25% word progress early letters lit, late letters pending:
   // a sweep, not dark-until-90% then all at once.
   assert(letterFill(.25f,letterFraction(0.f,b.left,b.right))>.5f);
   assert(letterFill(.25f,letterFraction(40.f,b.left,b.right))<.1f);
   assert(letterFill(.5f,.25f)>letterFill(.5f,.75f));
   auto pending=karaokeColor(0.f,.5f),sung=karaokeColor(1.f,.5f);
   assert(sung.r>pending.r&&pending.r>.35f); // readable pending
   assert(coverageCurve(0.f)==0.f&&coverageCurve(1.f)==1.f&&coverageCurve(.25f)>.25f);
 }
 // Beta13 romanization: exactly one hop owner (primary, not reading)
 {
   int owners=0;
   // primary panel + reading panel sharing partIndex (JP/KR romanization)
   if(hopEligible(false,true,2,2,0,true,1.f))++owners;
   if(hopEligible(true,true,2,2,0,true,1.f))++owners;
   if(hopEligible(false,true,3,2,0,true,1.f))++owners;
   assert(owners==1);
   assert(!hopEligible(false,true,2,2,0,false,1.f));
   assert(!hopEligible(false,true,2,2,0,true,0.f));
 }
 // Beta13 motion gate: strength 0 / Classic / Minimal disable spring+fade
 {
   assert(motionGate(0,1,false)==0.f&&motionGate(60,1,true)==0.f);
   assert(gatedSpringScale(0,0,3000,motionGate(0,1,false))==1.f);
   assert(gatedSpeedFade(24.f,false,motionGate(0,1,false))==1.f);
   assert(motionGate(10,4,false)<motionGate(60,1,false));
   assert(motionGate(100,2,false)==1.f&&motionGate(60,5,false)==.6f);
   assert(gatedSpringScale(0,0,3000,motionGate(60,1,false))<1.f);
   assert(gatedSpringAlpha(0,0,3000,0.f)==1.f);
 }
 // Beta13 inventory unchanged: exact extra quad counts + note shapes
 {
   assert(skyExtraQuads(0,false,0)==0&&skyExtraQuads(2,true,1)==48);
   assert(hopNoteShape().size()==10&&instrumentalNoteShape().size()==14);
   bool stem=false;for(auto&q:hopNoteShape())if(q.h>3.f)stem=true;assert(stem);
 }
 // Beta14 finished tint hierarchy + contour gate + animation
 {
   assert(wordState(500,1000,2000)==WordState::Pending);
   assert(wordState(1500,1000,2000)==WordState::Active);
   assert(wordState(2500,1000,2000)==WordState::Finished);
   auto pend=karaokeHierarchyColor(WordState::Pending,0,.5f);
   auto fin=karaokeHierarchyColor(WordState::Finished,1,.5f);
   auto act=karaokeHierarchyColor(WordState::Active,1,0.f);
   assert(fin.r>pend.r&&fin.g>pend.g&&act.r>fin.r);
   assert(!contourEnabled(0,true)&&contourEnabled(0,false)&&contourEnabled(1)&&contourEnabled(2)&&!contourEnabled(3)&&!contourEnabled(99));
   assert(idleBreath(1.f,0,0.f,1.f).scale==1.f&&idleBreath(1.f,0,0.f,1.f).lift==0.f);
   assert(std::abs(idleBreath(1.f,0,1.f,0.f).scale-1.f)<.02f);
   assert(exitEase(0.f,1.f)==0.f&&exitEase(1.f,1.f)==1.f&&exitEase(.5f,0.f)==.5f);
   auto hm=hop(-1,1,.25f);assert(hm.x<-0.5f&&hm.lift>0.f); // eased travel
 }
 // Beta15 Karaoke Continuity + zero-duration + exit dip + coverage LUT
 {
   // Zero-duration cue finishes when reached, pending before.
   assert(wordState(999,1000,1000)==WordState::Pending);
   assert(wordState(1000,1000,1000)==WordState::Finished);
   assert(wordState(1500,1000,900)==WordState::Finished);
   // Settle: brightest at end, monotonic down to exact finished level,
   // no pop across the gap; gate 0 is the exact Beta14 static colour.
   auto atEnd=continuityColor(2000,1000,2000,false,1.f,.5f);
   auto mid=continuityColor(2110,1000,2000,false,1.f,.5f);
   auto done=continuityColor(2400,1000,2000,false,1.f,.5f);
   auto fin=karaokeHierarchyColor(WordState::Finished,1,.5f);
   assert(atEnd.r>.9f&&mid.r<atEnd.r&&mid.r>fin.r);
   assert(std::abs(done.r-fin.r)<.001f&&std::abs(done.g-fin.g)<.001f);
   auto gate0=continuityColor(2000,1000,2000,false,0.f,.5f);
   assert(gate0.r==fin.r&&gate0.g==fin.g&&gate0.b==fin.b);
   // Anticipation: only the next word, rises before start, stays
   // below finished on every channel; gate 0 stays pending.
   auto pend=karaokeHierarchyColor(WordState::Pending,0,.5f);
   auto early=continuityColor(700,1000,2000,true,1.f,.5f);
   auto late=continuityColor(990,1000,2000,true,1.f,.5f);
   assert(std::abs(early.r-pend.r)<.001f);
   assert(late.r>pend.r&&late.r<fin.r&&late.g<fin.g&&late.b<fin.b);
   assert(continuityColor(990,1000,2000,false,1.f,.5f).r==pend.r);
   assert(continuityColor(990,1000,2000,true,0.f,.5f).r==pend.r);
   // Active sweep unchanged by continuity.
   auto act=continuityColor(1500,1000,2000,false,1.f,0.f);
   assert(act.r>fin.r);
   // Exit dip scales with gate.
   assert(exitDip(1.f,0.f)==0.f);
   assert(std::abs(exitDip(1.f,1.f)-.12f)<.001f);
   assert(std::abs(exitDip(1.f,.25f)-.03f)<.001f);
   assert(exitDip(.5f,.25f)<exitDip(.5f,1.f));
   // Coverage LUT identical to pow() for every byte value.
   for(int i=0;i<256;++i){
     float c=float(i)/255.f;
     float want=i==0?0.f:i==255?1.f:std::pow(c,.85f);
     assert(std::abs(coverageCurve(c)-want)<1e-6f);
   }
 }
 std::puts("beta199_sky_lyrics_smoke OK Beta15");
 return 0;
}
