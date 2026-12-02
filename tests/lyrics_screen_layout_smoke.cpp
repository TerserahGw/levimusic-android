#include "../src/LyricsScreenLayout.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lm_lyrics_layout;
 for(int mode=1;mode<=7;++mode)for(int n=1;n<=32;++n){
  std::vector<float> widths;for(int i=0;i<n;++i)widths.push_back(.06f+(i%5)*.17f);
  const auto slots=pack(mode,widths,.06f,true);
  assert(slots.size()==widths.size());
  for(int i=0;i<n;++i){const auto s=slots[size_t(i)];assert(std::abs(s.x)+widths[size_t(i)]*s.scale*.5f<=.50f);assert(std::abs(s.y)<=.311f);assert(s.scale>0&&s.scale<=1);}
  if(mode==4&&n>2){const float delta=slots[0].y-slots[1].y;assert(delta>0);for(int i=2;i<n;++i)assert(std::abs(slots[i-1].y-slots[i].y-delta)<.0001f);}
 }
}
