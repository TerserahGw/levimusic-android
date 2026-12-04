#include "../src/LyricsScreenLayout.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace lm_lyrics_layout;
 for(int mode=1;mode<=8;++mode)for(int n=1;n<=32;++n){
  std::vector<float> widths,heights;for(int i=0;i<n;++i){widths.push_back(.06f+(i%5)*.17f);heights.push_back(.08f+(i%4)*.11f);}
  const auto slots=pack(mode,widths,.06f,true,heights);
  assert(slots.size()==widths.size());
  for(int i=0;i<n;++i){const auto s=slots[size_t(i)];assert(std::abs(s.x)+widths[size_t(i)]*s.scale*(motionHeadroom*.5f)<=.50f);assert(std::abs(s.y)+heights[size_t(i)]*s.scale*(motionHeadroom*.5f)<=.331f);assert(s.scale>0&&s.scale<=1);
   for(int j=0;j<i;++j){const auto other=slots[size_t(j)];
    const float dx=std::abs(s.x-other.x),dy=std::abs(s.y-other.y);
    const float requiredX=(motionHeadroom*.5f)*(widths[size_t(i)]*s.scale+widths[size_t(j)]*other.scale);
    const float requiredY=(motionHeadroom*.5f)*(heights[size_t(i)]*s.scale+heights[size_t(j)]*other.scale);
    assert(dx+.0001f>=requiredX||dy+.0001f>=requiredY);
   }
  }
  if(mode==4&&n>2){const float delta=slots[0].y-slots[1].y;assert(delta>0);for(int i=2;i<n;++i)assert(std::abs(slots[i-1].y-slots[i].y-delta)<.0001f);}
 }
 // Distinctness is a release gate: each pattern must differ visibly in 2D,
 // even with Smart Depth turned off and identical words.
 const std::vector<float> equal(8,.25f),height(8,.09f);
 for(int a=1;a<=7;++a)for(int b=a+1;b<=7;++b){
  const auto x=pack(a,equal,.06f,false,height),y=pack(b,equal,.06f,false,height);
  float sum=0;for(size_t i=0;i<x.size();++i)sum+=std::hypot(x[i].x-y[i].x,x[i].y-y[i].y);
  assert(sum>.40f);
 }
 for(int mode=1;mode<=8;++mode)for(uint64_t seed:{1,2,73,99}){const auto a=pack(mode,equal,.06f,true,height,seed);for(auto s:a)assert(std::isfinite(s.x)&&std::abs(s.x)+.25f*s.scale*motionHeadroom*.5f<=safeX+.001f&&std::abs(s.y)+.09f*s.scale*motionHeadroom*.5f<=safeY+.001f);}
 const auto arc=pack(3,std::vector<float>(5,.25f),.06f,true);assert(arc[2].y-arc[0].y>.12f);
 const auto ring=pack(2,equal,.06f,true);assert(ring[0].y-ring[4].y>.40f);
 const auto ground=pack(5,std::vector<float>(4,.25f),.06f,true);for(auto s:ground)assert(s.y<-.15f);
  {auto a=lm_lyrics_layout::pack(6,{.15f,.25f,.10f},.04f,true,{},17,0,0);auto b=lm_lyrics_layout::pack(6,{.15f,.25f,.10f},.04f,true,{},17,.6f,.4f);assert(a.size()==b.size()&&std::abs(a[0].x-b[0].x)>.001f);for(auto p:b)assert(std::isfinite(p.scale)&&p.scale>0);}
}

