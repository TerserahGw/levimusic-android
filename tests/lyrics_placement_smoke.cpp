#include "../src/LyricsPlacement.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lm_lyrics_placement;
 for(int mode=0;mode<=7;++mode)for(int count=1;count<=32;++count)for(int i=0;i<count;++i){
  const auto o=offset(layout(mode),i,count,.8f,60,123,true);
  assert(std::isfinite(o.right)&&std::isfinite(o.up)&&std::isfinite(o.depth));
  assert(offset(layout(mode),i,count,.8f,60,123,false).depth==0.f);
 }
 assert(offset(Layout::Stack,0,5,1,60,1,true).up>offset(Layout::Stack,4,5,1,60,1,true).up);
 assert(followWeight(100,75,true)<followWeight(100,75,false));
 assert(followWeight(0,75,false)==0.f);
 assert(exitFade(0)==1.f&&exitFade(620)==0.f&&exitFade(310)==.5f);
}
