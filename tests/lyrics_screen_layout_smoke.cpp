#include "../src/LyricsScreenLayout.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lm_lyrics_layout;
 for(int mode=1;mode<=7;++mode)for(int n=1;n<=32;++n){
  std::vector<float> widths,heights;for(int i=0;i<n;++i){widths.push_back(.06f+(i%5)*.17f);heights.push_back(.08f+(i%4)*.11f);}
  const auto slots=pack(mode,widths,.06f,true,heights);
  assert(slots.size()==widths.size());
  for(int i=0;i<n;++i){const auto s=slots[size_t(i)];assert(std::abs(s.x)+widths[size_t(i)]*s.scale*.65f<=.50f);assert(std::abs(s.y)+heights[size_t(i)]*s.scale*.65f<=.331f);assert(s.scale>0&&s.scale<=1);
   for(int j=0;j<i;++j){const auto other=slots[size_t(j)];
    const float dx=std::abs(s.x-other.x),dy=std::abs(s.y-other.y);
    const float requiredX=.65f*(widths[size_t(i)]*s.scale+widths[size_t(j)]*other.scale);
    const float requiredY=.65f*(heights[size_t(i)]*s.scale+heights[size_t(j)]*other.scale);
    assert(dx+.0001f>=requiredX||dy+.0001f>=requiredY);
   }
  }
  if(mode==4&&n>2){const float delta=slots[0].y-slots[1].y;assert(delta>0);for(int i=2;i<n;++i)assert(std::abs(slots[i-1].y-slots[i].y-delta)<.0001f);}
 }
}
