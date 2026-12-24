// Beta13 dynamic letterbox: solid bars, song-driven target with slow
// easing, FIXED lyric size/position across bar heights, duration bar.
#include "../src/LetterboxLayout.hpp"
#include "../src/LetterboxLyrics.hpp"
#include <cassert>
#include <cmath>
#include <limits>
static bool near(float a,float b,float eps=.01f){return std::abs(a-b)<=eps;}
int main(){
 using namespace lyra_letterbox;
 const float W=2400,H=1080;

 // ---- No gradient: exactly two solid opaque black rects at any height.
 for(float px:{0.f,24.f,52.f,97.f,140.f,185.f}){
  const auto r=solidBars(W,H,px);
  assert(r.size()==2);
  for(const auto& b:r){
   assert(b.color==SolidBarColor&&b.color==0xff000000u);
   assert(b.x==0&&b.w==W&&b.h==px);
  }
  assert(r[0].y==0&&near(r[1].y+r[1].h,H));
 }

 // ---- Lyric font/baseline CONSTANT across bar heights. The layout API
 // takes no bar height, so simulate the worker at narrow/base/wide bars:
 // the same cue must produce bit-identical geometry every time, and the
 // stack must fit inside the minimum (need) bar.
 LyricInput li;li.width=W;li.height=H;li.reading=true;
 li.lineWidth=18;li.readingWidth=20;
 const auto lay=lyricLayout(li);
 for(float barsPx:{40.f,70.f,97.f,130.f,185.f}){
  (void)barsPx; // bars move; layout must not
  const auto again=lyricLayout(li);
  assert(again.font==lay.font&&again.romanFont==lay.romanFont);
  assert(again.lineY==lay.lineY&&again.romanY==lay.romanY);
  assert(again.stackTop==lay.stackTop);
 }
 assert(near(lay.font,H*.034f));                    // height + size only
 assert(near(lyricFont(H,150),H*.034f*1.5f));
 assert(lay.stackTop>=H-lay.needPx);                // fits minimum bar
 assert(lay.romanY<H-lay.bottomPad+lay.romanFont);  // above duration bar
 // Split + romanization: same font, taller need; short single: smallest.
 LyricInput split=li;split.split=true;split.lineWidth=14;split.line2Width=13;
 assert(lyricLayout(split).font==lay.font);
 assert(lyricLayout(split).needPx>lay.needPx);
 LyricInput shorty;shorty.width=W;shorty.height=H;shorty.lineWidth=5;
 assert(lyricLayout(shorty).needPx<lay.needPx);

 // ---- Bar target: bounded, song-driven ordering.
 auto base=[&]{BarInput in;in.basePct=9;return in;};
 BarInput quiet=base();                              // instrumental quiet
 const float tQuiet=barTargetPct(quiet);
 BarInput loudInst=base();loudInst.energy=1;
 const float tLoudInst=barTargetPct(loudInst);
 BarInput anticipate=base();anticipate.anticipation=1;
 const float tAnticipate=barTargetPct(anticipate);
 BarInput vocalQuiet=base();vocalQuiet.vocal=true;vocalQuiet.hasLyric=true;
 vocalQuiet.reading=true;vocalQuiet.needPct=lay.needPx/H*100.f;
 const float tVocalQuiet=barTargetPct(vocalQuiet);
 BarInput chorus=vocalQuiet;chorus.energy=.85f;chorus.density=.7f;chorus.textLoad=.6f;
 const float tChorus=barTargetPct(chorus);
 BarInput chorusSplit=chorus;chorusSplit.split=true;
 chorusSplit.needPct=lyricLayout(split).needPx/H*100.f;
 const float tChorusSplit=barTargetPct(chorusSplit);
 BarInput shortLine=base();shortLine.vocal=true;shortLine.hasLyric=true;
 shortLine.lineWidthEm=5;shortLine.needPct=lyricLayout(shorty).needPx/H*100.f;
 const float tShort=barTargetPct(shortLine);
 assert(tQuiet<tLoudInst&&tLoudInst<tVocalQuiet);    // narrow -> wide
 assert(tQuiet<tAnticipate&&tAnticipate<tVocalQuiet);// pre-widen, no jump
 assert(tVocalQuiet<tChorus&&tChorus<tChorusSplit); // chorus widest
 assert(tShort<tVocalQuiet);                         // short line slimmer
 assert(tVocalQuiet>=vocalQuiet.needPct);            // lyric always fits
 assert(tChorusSplit>=chorusSplit.needPct);
 for(float t:{tQuiet,tLoudInst,tAnticipate,tVocalQuiet,tChorus,tChorusSplit,tShort})
  assert(t>=BarMinPct&&t<=BarMaxPct);
 // Extreme inputs stay bounded; dynamic off = base (raised only to fit).
 BarInput extreme=base();extreme.basePct=15;extreme.vocal=true;
 extreme.hasLyric=true;extreme.energy=9;extreme.density=9;extreme.textLoad=9;
 extreme.split=true;extreme.reading=true;extreme.needPct=99;
 assert(barTargetPct(extreme)==BarMaxPct);
 BarInput nan=base();nan.energy=std::numeric_limits<float>::quiet_NaN();
 nan.basePct=std::numeric_limits<float>::quiet_NaN();
 assert(std::isfinite(barTargetPct(nan)));
 BarInput off=chorus;off.dynamic=false;
 assert(near(barTargetPct(off),std::max(9.f,off.needPct)));
 BarInput offInst=base();offInst.dynamic=false;
 assert(near(barTargetPct(offInst),9.f));

 // ---- Easing: smooth, rate-capped, no jumps/beat flicker, settles.
 BarEaser easer;easer.reset(9.f);                    // AFK entry: full base
 float prev=easer.pct;
 for(int i=0;i<400;++i){                             // 10s at 25ms steps
  const float pct=easer.update(tQuiet,25.f);        // narrow to instrumental
  assert(pct<=prev+1e-6f);                          // monotonic narrowing
  assert(prev-pct<=1.6f*.025f+1e-6f);              // hard rate cap
  prev=pct;
 }
 assert(near(prev,tQuiet,.05f));                     // settles on target
 BarEaser widen;widen.reset(tQuiet);prev=widen.pct;
 for(int i=0;i<400;++i){
  const float pct=widen.update(tChorus,25.f);
  assert(pct>=prev-1e-6f&&pct-prev<=2.5f*.025f+1e-6f);
  prev=pct;
 }
 assert(near(prev,tChorus,.05f));
 // Target flip-flopping every step (beat flicker attempt) barely moves it.
 BarEaser flicker;flicker.reset(9.f);
 for(int i=0;i<80;++i)flicker.update(i%2?tChorus:tQuiet,25.f);
 assert(std::abs(flicker.pct-9.f)<1.2f);
 // One huge dt is clamped, NaN target is safe.
 BarEaser big;big.reset(9.f);
 assert(std::abs(big.update(tChorus,100000.f)-9.f)<=2.5f*.1f+1e-6f);
 assert(std::isfinite(big.update(std::numeric_limits<float>::quiet_NaN(),25.f)));

 // ---- Beat breath: off = exactly 0, on = tiny and bounded.
 assert(breathOffsetPct(1.f,false)==0.f);
 assert(breathOffsetPct(1.f,true)==BreathMaxPct&&BreathMaxPct<=.15f);
 float breath=0;
 for(int i=0;i<40;++i)breath=breathStep(breath,1.f,25.f);
 assert(breath>.9f&&breath<=1.f);
 for(int i=0;i<80;++i)breath=breathStep(breath,0.f,25.f);
 assert(breath<.05f);

 // ---- Duration bar geometry across progress incl. near-end.
 for(float elapsed:{0.f,1000.f,60000.f,120000.f,229000.f,235000.f,239900.f,240000.f}){
  const auto d=durationBar(W,H,elapsed,240000.f);
  assert(d.visible);
  assert(d.trackX>0&&d.trackX+d.trackW<W);
  assert(d.trackY>0&&d.trackY+d.trackH<=H);         // at the bottom edge
  assert(d.fillW>=0&&d.fillW<=d.trackW);
  assert(d.dotX-d.dotR>=0&&d.dotX+d.dotR<=W);       // dot on screen
  assert(d.dotY+d.dotR<=H&&d.dotY-d.dotR>0);
  assert(near(d.progress,elapsed/240000.f,.001f));
 }
 const auto start=durationBar(W,H,0,240000.f);
 const auto mid=durationBar(W,H,120000.f,240000.f);
 const auto end=durationBar(W,H,240000.f,240000.f);
 assert(start.fillW==0&&near(mid.fillW,mid.trackW*.5f,1.f));
 assert(near(end.fillW,end.trackW,1.f)&&end.dotX>mid.dotX);
 assert(start.nearEnd==0&&mid.nearEnd==0);           // no cue until last 10s
 assert(durationBar(W,H,230000.f,240000.f).nearEnd==0); // cue starts inside last 10s
 assert(durationBar(W,H,231000.f,240000.f).nearEnd>0);
 assert(near(end.nearEnd,1.f));
 assert(durationBar(W,H,5000.f,8000.f).nearEnd==0);  // short track: no cue
 assert(!durationBar(W,H,0,0).visible);
 assert(!durationBar(W,H,std::numeric_limits<float>::quiet_NaN(),1000.f).visible);
 assert(durationBar(W,H,999999.f,240000.f).progress==1.f); // clamped
 // Dot clears the lyric stack pad.
 assert(mid.dotY-mid.dotR>=H-lay.bottomPad-2.f);
 // Progress smoothing glides, snaps on seek.
 float prog=smoothProgress(-1.f,.5f,25.f);assert(prog==.5f);
 prog=smoothProgress(prog,.501f,25.f);assert(prog>.5f&&prog<.501f);
 assert(smoothProgress(prog,.9f,25.f)==.9f);         // seek snap
 return 0;
}
