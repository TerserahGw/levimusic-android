#include "../src/LyricsSky.hpp"
#include "../src/LyricsPlacement.hpp"
#include "../src/LyricsScreenLayout.hpp"
#include "../src/LyricsMotionTracking.hpp"
#include "../src/LyricsUniversalScale.hpp"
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
 // Beta17 Line (mode 10): one full row, sequential, common scale,
 // above crosshair, no overlap; long line wraps to two rows.
 assert(lm_lyrics_placement::layout(10)==lm_lyrics_placement::Layout::Line);
 assert(lm_lyrics_placement::layout(99)==lm_lyrics_placement::Layout::Line);
 assert(lm_lyrics_scale::placement(10)==10&&lm_lyrics_motion::supportedLayout(10));
 {
   std::vector<float> widths{.18f,.12f,.22f,.10f,.16f};
   auto line=lm_lyrics_layout::pack(10,widths,.04f,true);
   assert(line.size()==5);
   for(size_t i=0;i<line.size();++i){
     assert(line[i].y>.10f); // crosshair clear
     assert(line[i].scale==line[0].scale); // common scale
     if(i)assert(line[i].x>line[i-1].x); // sequential order
     if(i){float need=.5f*(widths[i-1]+widths[i])*line[i].scale;
       assert(line[i].x-line[i-1].x>=need-.001f);} // no overlap
   }
   assert(std::abs(line.front().x+line.back().x)<.05f); // centred row
   // Latin + romanization widths: same geometry contract.
   auto roma=lm_lyrics_layout::pack(10,{.30f,.08f,.26f},.04f,false);
   assert(roma[0].y==roma[1].y&&roma[1].y==roma[2].y);
   // Very long line wraps to exactly two rows, still ordered.
   std::vector<float> wide(12,.30f);
   auto wrapped=lm_lyrics_layout::pack(10,wide,.04f,true);
   int rows=0;float seenY[2]={-9,-9};
   for(auto&sl:wrapped){bool known=false;
     for(float y:seenY)if(std::abs(sl.y-y)<.001f)known=true;
     if(!known&&rows<2)seenY[rows++]=sl.y;
     assert(sl.y>.05f);}
   assert(rows==2);
   // Single word centred.
   auto one=lm_lyrics_layout::pack(10,{.2f},.04f,true);
   assert(std::abs(one[0].x)<.001f&&one[0].y>.10f);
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
