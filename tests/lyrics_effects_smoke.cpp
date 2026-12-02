#include "../src/LyricsEffects.hpp"
#include <cassert>
int main(){
 using namespace lm_lyrics_fx;
 const std::array<Color,3> cover{{{1,0,0},{0,1,0},{0,0,1}}};
 assert(color(0,white,.5f,0,cover[0],cover[2],cover)==white);
 assert(color(2,white,0,0,cover[0],cover[2],cover)==cover[0]);
 assert(color(4,white,1,0,cover[0],cover[2],cover)==cover[2]);
 assert(budget(1,45)<budget(1,16));
 for(size_t room=0;room<500;++room){
  auto p=plan(Glow|Split|Trail,80,7,room);
  assert(p.quads<=room);
  assert(p.quads==((p.mask&Glow)?80:0)+((p.mask&Split)?160:0)+((p.mask&Trail)?80:0)+p.particles);
 }
}
