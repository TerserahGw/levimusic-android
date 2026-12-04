#include "../src/HudLyricLayout.hpp"
#include <cassert>
int main(){using namespace lm_hud_layout;assert(fallbackWidth("iiii")<fallbackWidth("WWWW"));assert(truncate("日本語",2)=="日本…");assert(safePrefix("日本語",4)==3);assert(progressPrefix("日本語",0,9,.5f)==3);assert(progressPrefix("abc",1,3,1.f)==3);auto rows=wrap("wide words here",3.f,2,fallbackWidth);assert(rows.size()==2&&rows[1].offset>0);assert(std::abs(alignedLeft(500,360,1,1000,10)-320)<.001f);assert(alignedLeft(10,500,1,1000,10)==10);assert(alignedLeft(990,500,2,1000,10)==490);  {const auto a=lm_hud_layout::activeRange("hello world",0,5,11);assert(a.begin==6&&a.end==11);}
  {const auto a=lm_hud_layout::activeRange("world",6,5,11);assert(a.begin==0&&a.end==5);}
  {const auto a=lm_hud_layout::activeRange("君の名前",0,3,6);assert(a.begin==3&&a.end==6);}
  {const auto a=lm_hud_layout::activeRange("君の名前",0,1,2);assert(a.begin==0&&a.end==0);}
}
