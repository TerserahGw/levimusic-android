#include "../src/LyricsPlacement.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lm_lyrics_placement;
 for(int mode=0;mode<=8;++mode)for(int count=1;count<=32;++count)for(int i=0;i<count;++i){
  const auto o=offset(layout(mode),i,count,.8f,60,123,true);
  assert(std::isfinite(o.right)&&std::isfinite(o.up)&&std::isfinite(o.depth));
  assert(offset(layout(mode),i,count,.8f,60,123,false).depth==0.f);
 }
 assert(offset(Layout::Stack,0,5,1,60,1,true).up>offset(Layout::Stack,4,5,1,60,1,true).up);
 assert(followWeight(100,75,true)<followWeight(100,75,false));
 assert(followWeight(0,75,false)==0.f);
 for(int mode:{1,2,3,6,8})for(size_t n=1;n<=16;++n){
  for(size_t i=0;i<n;++i){
   const auto s=spatialSlot(layout(mode),i,n,123,360);
   assert(std::isfinite(s.angle)&&s.radial>=.79f&&s.radial<=1.19f&&std::abs(s.vertical)<=.5f);
   for(size_t j=0;j<i;++j){
    const auto b=spatialSlot(layout(mode),j,n,123,360);
    assert(std::abs(std::remainder(s.angle-b.angle,6.28318530718f))>.01f);
   }
  }
 }
 assert(spatialSlot(Layout::Orbit,0,8,123,360).radial==1.f);
 assert(spatialSlot(Layout::Cinematic,0,8,123,360).radial>spatialSlot(Layout::Cinematic,1,8,123,360).radial);
 assert(spatialSlot(Layout::Arc,3,8,123,360).vertical>spatialSlot(Layout::Arc,0,8,123,360).vertical);
 for(float cap:{.8f,1.5f,4.f})for(int m:{1,2,3,6,8})for(size_t i=0;i<8;++i){
    auto s=spatialSlot(layout(m),i,8,123,360);
    assert(boundedRadius(cap,s.radial)<=cap&&boundedRadius(cap,s.radial)>=.5f);
 }
 assert(exitFade(0)==1.f&&exitFade(620)==0.f&&exitFade(310)==.5f);
}
