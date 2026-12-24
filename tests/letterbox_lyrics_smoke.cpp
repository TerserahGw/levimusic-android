#include "../src/LetterboxLyrics.hpp"
#include <cassert>
#include <cmath>
#include <limits>
static bool near(float a,float b,float eps=.01f){return std::abs(a-b)<=eps;}
int main(){
 using namespace lyra_letterbox;
 // Tint: never pure black, never bright, keeps hue ordering.
 assert(tintedBarRgb(0,false)==0x060606u);
 const uint32_t red=tintedBarRgb(0xff0000u,false);
 assert(((red>>16)&255)>((red>>8)&255)&&((red>>16)&255)<64);
 assert(tintedBarRgb(0xffffffu,true)<0x404040u);
 assert(tintedBarRgb(0xffffffu,true)>tintedBarRgb(0xffffffu,false));
 // Accent lifts toward white and brightens with the beat pulse.
 assert(accentRgb(0x204060u,0.f,false)>0x204060u);
 assert(accentRgb(0x204060u,1.f,true)>accentRgb(0x204060u,0.f,true));
 assert(accentRgb(0x204060u,std::numeric_limits<float>::quiet_NaN(),false)==accentRgb(0x204060u,0.f,false));

 // Gradient profile: solid core + stepped feather past the nominal bar.
 for(bool ultra:{false,true}){
  const auto p=barProfile(90.f,ultra);
  assert(p.steps==(ultra?10:6));
  assert(p.solid<90.f&&p.feather>0.f);
  assert(near(p.solid+p.gradient,90.f+p.feather,.6f));
  float prev=p.coreAlpha+1.f;
  for(int i=0;i<p.steps;++i){
   const auto s=barSlice(p,i);
   assert(s.height>0.f&&s.alpha>0.f&&s.alpha<prev); // strictly softening
   assert(s.fromEdge>=p.solid);
   prev=s.alpha;
  }
  assert(barSlice(p,p.steps-1).alpha<p.coreAlpha*.1f); // tip ~invisible
  assert(barSlice(p,-1).alpha==0&&barSlice(p,p.steps).alpha==0);
 }
 assert(barProfile(90.f,true).feather>barProfile(90.f,false).feather);
 assert(barProfile(0.f,false).steps==0&&barProfile(-5.f,true).gradient==0);

 // Bottom subtitle layout: main above romanization, stack bottom-anchored
 // inside the bar+feather, font no longer locked to bar height.
 LayoutInput in;in.width=1920;in.height=1080;in.bars=97; // 9% bars
 in.reading=true;in.lineWidth=18;in.readingWidth=20;
 const auto single=layout(in);
 assert(single.font>97*.70f);              // bigger than the old .70*bars lock
 assert(single.romanFont>0&&single.romanFont<single.font);
 assert(single.lineY<single.romanY);       // main above romanization
 assert(single.romanY<1080&&single.stackTop>1080-97-barProfile(97,false).feather-97*.2f);
 // Small bars: font grows past the old bar-locked size into the feather.
 in.bars=32;in.reading=false;in.lineWidth=10;
 const auto small=layout(in);
 assert(small.font>32*.70f*1.4f);
 assert(small.stackTop>=1080-32-barProfile(32,false).feather-1.f);
 // Split lines + romanization still fit the stack budget.
 in.bars=97;in.split=true;in.reading=true;in.lineWidth=14;in.line2Width=13;
 const auto split=layout(in);
 assert(split.lineY<split.line2Y&&split.line2Y<split.romanY);
 assert(split.stackHeight<=97+barProfile(97,false).feather*1.15f+1.f);
 // Settings respected: size scales font, roman ratio scales romanization,
 // wide lines shrink to fit width, degenerate input is safe.
 in.split=false;in.lineWidth=10;in.letterSize=50;
 const float half=layout(in).font;in.letterSize=150;
 assert(layout(in).font>half);
 in.letterSize=100;in.romanSize=40;const float r40=layout(in).romanFont;
 in.romanSize=100;assert(layout(in).romanFont>r40);
 in.lineWidth=200;assert(layout(in).font*200<=1920*.92f+1.f);
 in.width=0;assert(layout(in).font==0);
 in.width=std::numeric_limits<float>::quiet_NaN();assert(layout(in).font==0);

 // Enter rises+fades in, exit fades+sinks, both settle.
 assert(enterAnim(0).alpha==0&&enterAnim(0).rise==1);
 assert(enterAnim(EnterMs).alpha==1&&enterAnim(EnterMs).rise==0);
 assert(enterAnim(EnterMs/2).alpha>.5f); // ease-out: most of the way early
 assert(exitAnim(0).alpha==1&&exitAnim(ExitMs).alpha==0);
 assert(exitAnim(ExitMs).rise>0);
 assert(animating(100,EnterMs)&&!animating(EnterMs,EnterMs)&&!animating(-1,EnterMs));

 // Top-bar title envelope and sizing.
 assert(titleAlpha(-1)==0&&titleAlpha(TitleMs)==0);
 assert(titleAlpha(150)>0&&titleAlpha(150)<1);
 assert(near(titleAlpha(2000),1.f));
 assert(titleAlpha(TitleMs-100)<titleAlpha(2000));
 assert(titleFont(97,1080,12)>0&&titleFont(97,1080,12)<=97*.34f+1);
 assert(titleFont(0,1080,12)==0);
 return 0;
}
