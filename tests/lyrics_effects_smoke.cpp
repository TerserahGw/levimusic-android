#include "../src/LyricsEffects.hpp"
#include <cassert>
int main(){
 using namespace lm_lyrics_fx;
 const std::array<Color,3> cover{{{1,0,0},{0,1,0},{0,0,1}}};
 assert(color(0,white,.5f,0,cover[0],cover[2],cover)==white);
 assert(color(2,white,0,0,cover[0],cover[2],cover)==cover[0]);
 assert(color(4,white,1,0,cover[0],cover[2],cover)==cover[2]);
 assert(qualityTier(4,3)==3&&qualityTier(0,3)==3&&budget(3,16)>budget(2,16));
 assert(budget(1,45)<budget(1,16));
 assert(optionalRoom(12000,16,1,3)>optionalRoom(12000,16,1,2));
 assert(optionalRoom(12000,55,1,3)==optionalRoom(12000,55,1,2));
 const auto halo=outerGlow(softGlow(1,1,0));assert(halo.size>3.3f&&halo.opacity<.2f);
 assert(plan(Glow|Halo,80,0,159).mask==Glow&&plan(Glow|Halo,80,0,160).quads==160);
 assert(plan(Halo,80,0,160).mask==0);
 assert(optionalRoom(12760,45,.6f)==0);
 assert(optionalRoom(1500,16,1)>optionalRoom(1500,45,.6f));
 assert(optionalRoom(1500,65,.4f)<optionalRoom(1500,45,.6f));
 for(size_t room=0;room<500;++room){
  auto p=plan(Glow|Split|Trail,80,7,room);
  assert(p.quads<=room);
  assert(p.quads==((p.mask&Glow)?80:0)+((p.mask&Split)?160:0)+((p.mask&Trail)?80:0)+p.particles);
 }
 assert(color(6,white,0,0,cover[0],cover[2],cover)==cover[0]);
 assert(color(6,white,1,0,cover[0],cover[2],cover)==cover[2]);
 assert(color(6,white,.5f,0,cover[0],cover[2],cover)[1]>.5f);
 assert(vocalSparkle(-1,300)==0&&vocalSparkle(80,300)>0&&std::abs(vocalSparkle(500,300))<.0001f);
 for(int tier=0;tier<3;++tier){auto glow=softGlow(2.f,1.f,tier);assert(glow.size>=2.5f&&glow.size<=3.3f&&glow.opacity<=.65f);}
 assert(softGlow(1.f,1.f,2).size<softGlow(1.f,1.f,0).size);
 for(int tier=0;tier<3;++tier){
  const auto inner=pixelGlow(2.f,1.f,tier),outer=pixelHalo(inner);
  assert(inner.size>=1.f&&inner.size<=1.55f&&inner.opacity<=.28f);
  assert(outer.size>inner.size&&outer.size<=1.88f&&outer.opacity<inner.opacity);
  const float cell=.018f,offset=centeredExpansion(inner.size,cell);
  assert(std::abs(-offset+cell*inner.size*.5f-cell*.5f)<.00001f);
 }
 for(size_t room=0;room<300;++room){
  const auto p=plan(Glow|Halo|Split,40,12,3,room);
  assert(p.quads<=room);
  assert(p.quads==((p.mask&Glow)?12:0)+((p.mask&Halo)?12:0)+((p.mask&Split)?80:0)+p.particles);
 }
 assert(plan(Glow|Halo,40,0,0,100).mask==0);
 assert(shadowOpacity(0.f)==0.f&&shadowOpacity(1.f)<1.f);
 assert(frequencyWave(.25f,.3f,0,0,0,1)==0.f);
 assert(frequencyWave(.25f,.3f,1,0,0,1)!=frequencyWave(.25f,.3f,0,1,0,1));
 assert(frequencyWave(.25f,.3f,0,0,1,1)!=frequencyWave(.25f,.3f,0,1,0,1));
 for(int i=0;i<100;++i)assert(std::abs(frequencyWave(i*.1f,.6f,1,1,1,1))<=.083f);
 assert(qualityTier(0,2)==2&&qualityTier(1,2)==0&&qualityTier(2,0)==1&&qualityTier(3,0)==2);
 for(int profile=0;profile<4;++profile){
  assert(qualityGain(profile,true,60)<qualityGain(profile,true,16));
  assert(qualityGain(profile,false,60)==1.f);
 }
}
