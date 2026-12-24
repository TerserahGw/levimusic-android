#include "../src/LetterboxLyrics.hpp"
#include <cassert>
#include <cmath>
#include <limits>
static bool near(float a,float b,float eps=.01f){return std::abs(a-b)<=eps;}
int main(){
 using namespace lyra_letterbox;
 // Beta13: bars are solid black -- exactly two opaque rects, hard edge,
 // no gradient/feather/tint layers (Beta12 profile is gone).
 const auto bars=solidBars(2400,1080,97);
 assert(bars[0].color==0xff000000u&&bars[1].color==0xff000000u);
 assert(bars[0].x==0&&bars[0].y==0&&bars[0].w==2400&&bars[0].h==97);
 assert(bars[1].y==1080-97&&bars[1].h==97&&bars[1].w==2400);
 assert(solidBars(2400,1080,0)[0].h==0);
 assert(solidBars(2400,1080,9999)[0].h==540); // clamped to half screen
 assert(solidBars(0,1080,97)[0].h==0);
 assert(solidBars(2400,1080,std::numeric_limits<float>::quiet_NaN())[1].h==0);

 // Accent lifts toward white and brightens with the beat pulse.
 assert(accentRgb(0x204060u,0.f,false)>0x204060u);
 assert(accentRgb(0x204060u,1.f,true)>accentRgb(0x204060u,0.f,true));
 assert(accentRgb(0x204060u,std::numeric_limits<float>::quiet_NaN(),false)==accentRgb(0x204060u,0.f,false));

 // Fixed lyric layout: font from height + letterSize only; romanization
 // below main; stack bottom-anchored at the fixed pad.
 LyricInput in;in.width=2400;in.height=1080;in.reading=true;
 in.lineWidth=18;in.readingWidth=20;
 const auto single=lyricLayout(in);
 assert(near(single.font,lyricFont(1080,100)));
 assert(single.romanFont>0&&single.romanFont<single.font);
 assert(single.lineY<single.romanY&&single.romanY<1080);
 assert(near(single.stackTop+single.stackHeight,1080-single.bottomPad));
 assert(single.needPx>single.stackHeight&&single.needPx<1080*.12f);
 // Split lines stack in order and need a taller minimum bar.
 in.split=true;in.lineWidth=14;in.line2Width=13;
 const auto split=lyricLayout(in);
 assert(split.lineY<split.line2Y&&split.line2Y<split.romanY);
 assert(split.needPx>single.needPx);
 assert(near(split.font,single.font)); // size fixed across line counts
 // Settings respected; degenerate input safe; overflow guard caps width.
 in.split=false;in.lineWidth=10;in.letterSize=50;
 const float half=lyricLayout(in).font;in.letterSize=150;
 assert(lyricLayout(in).font>half);
 in.letterSize=100;in.romanSize=40;const float r40=lyricLayout(in).romanFont;
 in.romanSize=100;assert(lyricLayout(in).romanFont>r40);
 in.lineWidth=200;assert(lyricLayout(in).font*200<=2400*.92f+1.f);
 in.width=0;assert(lyricLayout(in).font==0);
 in.width=std::numeric_limits<float>::quiet_NaN();assert(lyricLayout(in).font==0);

 // Coverage: lyric hidden until the growing bar mostly reaches it,
 // fully visible at/above the need (steady state), reverse on exit.
 assert(lyricCoverage(0,100)==0);
 assert(lyricCoverage(55,100)>.5f&&lyricCoverage(55,100)<.65f);
 assert(lyricCoverage(80,100)>.85f&&lyricCoverage(80,100)<1);
 assert(lyricCoverage(100,100)==1&&lyricCoverage(150,100)==1);
 assert(lyricCoverage(10,0)==1);

 // Enter rises+fades in, exit fades+sinks, both settle.
 assert(enterAnim(0).alpha==0&&enterAnim(0).rise==1);
 assert(enterAnim(EnterMs).alpha==1&&enterAnim(EnterMs).rise==0);
 assert(enterAnim(EnterMs/2).alpha>.5f); // ease-out: most of the way early
 assert(exitAnim(0).alpha==1&&exitAnim(ExitMs).alpha==0);
 assert(exitAnim(ExitMs).rise>0);
 assert(animating(100,EnterMs)&&!animating(EnterMs,EnterMs)&&!animating(-1,EnterMs));

 // Top-bar title: fixed size/position from height, envelope fades.
 assert(titleAlpha(-1)==0&&titleAlpha(TitleMs)==0);
 assert(titleAlpha(150)>0&&titleAlpha(150)<1);
 assert(near(titleAlpha(2000),1.f));
 assert(titleAlpha(TitleMs-100)<titleAlpha(2000));
 assert(near(titleFont(1080,12),1080*.022f));
 assert(titleFont(1080,200)<titleFont(1080,12)); // width guard only
 assert(titleFont(0,12)==0);
 assert(titleBaseline(1080)<titleNeedPx(1080));
 return 0;
}
