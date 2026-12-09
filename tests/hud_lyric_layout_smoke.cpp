#include "../src/WordTiming.hpp"
#include "../src/HudLyricLayout.hpp"
#include <cassert>
int main(){using namespace lm_hud_layout;assert(fallbackWidth("iiii")<fallbackWidth("WWWW"));assert(truncate("日本語",2)=="日本…");assert(safePrefix("日本語",4)==3);assert(progressPrefix("日本語",0,9,.5f)==3);assert(progressPrefix("abc",1,3,1.f)==3);auto rows=wrap("wide words here",3.f,2,fallbackWidth);assert(rows.size()==2&&rows[1].offset>0);assert(std::abs(alignedLeft(500,360,1,1000,10)-320)<.001f);assert(alignedLeft(10,500,1,1000,10)==10);assert(alignedLeft(990,500,2,1000,10)==490);  {const auto a=lm_hud_layout::activeRange("hello world",0,5,11);assert(a.begin==6&&a.end==11);}
  {const auto a=lm_hud_layout::activeRange("world",6,5,11);assert(a.begin==0&&a.end==5);}
  {const auto a=lm_hud_layout::activeRange("君の名前",0,3,6);assert(a.begin==3&&a.end==6);}
  {const auto a=lm_hud_layout::activeRange("君の名前",0,1,2);assert(a.begin==0&&a.end==0);}
  {auto m=[](const std::string& s){return float(s.size());};auto a=scrollWindow("abcdefghij",4.f,2.4f,m);assert(a.row.offset==3&&a.row.text=="def"&&a.x>.59f&&a.x<.61f);assert(scrollTarget(7,10,4)==5);}
  {auto m=[](const std::string& s){return fallbackWidth(s);};auto a=scrollWindow("日本語の歌",2.f,1.4f,m);assert(a.row.offset==6&&a.row.text=="語"&&a.x>.59f&&a.x<.61f);}
 {const auto p=interpolatePill(10,20,50,10,.5f,0,100);assert(p.x==30.f&&p.width==15.f);const auto q=interpolatePill(0,20,90,40,1.f,0,100);assert(q.x==90.f&&q.width==10.f);}
  {auto m=[](const std::string& s){return float(s.size());};
   auto a=capsulePlan("abc def",4.f,m);assert(a.parts.size()==2&&!a.scroll&&a.parts[1].offset==4);
   assert(capsulePart(a,3,.9f,true)==0);assert(capsulePart(a,5,0.f,true)==1);
   assert(capsulePart(a,0,.8f,false)==1);
   CapsulePlan mixed{{{"日本",0},{"abcd",7}},false};assert(std::abs(capsuleSplitProgress(mixed)-1.f/3.f)<.001f&&capsulePart(mixed,0,.4f,false)==1);assert(capsulePlan("abcdefghij",4.f,m).scroll);
   assert(capsulePlan("abcdef",4.f,m).scroll);assert(capsulePlan("abc def",4.f,m,{7}).scroll);
   assert(capsulePlan("abc",4.f,m).parts.size()==1);}
  {auto a=capsulePlan("日本語の歌",3.f,fallbackWidth);assert(a.parts.size()==2&&!a.scroll);
   assert(a.parts[0].text+a.parts[1].text=="日本語の歌");assert(safePrefix("日本語の歌",a.parts[1].offset)==a.parts[1].offset);
   assert(capsulePlan("日本語の歌",3.f,fallbackWidth,{9,15}).parts[1].offset==9);}
  assert(std::abs(capsuleWidth(1000.f)-290.f)<.01f);
  assert(std::abs(capsuleWidth(1000.f,50,150)-435.f)<.01f);
  assert(std::abs(capsuleWidth(1000.f,100,100)-580.f)<.01f);
  assert(capsuleWidth(1000.f,150,200)<=900.01f);
  assert(capsuleEnd(1000,5000,0,0,4)==5000);
  assert(capsuleEnd(1000,25000,0,0,4)==7500);
  assert(capsuleEnd(1000,25000,0,0,100)==25000);
  assert(capsuleEnd(1000,5000,0,2300,4)==2480);
  assert(capsuleEnd(1000,5000,4900,0,4)==5000);
  assert(crossfade(0,160)==0&&crossfade(80,160)==.5f&&crossfade(200,160)==1.f);
  {auto m=[](const std::string& s){return fallbackWidth(s);};const std::string line="日本語 with words";
   auto metrics=scrollMetrics(line,m);
   assert(prefixWidth(metrics,4)==1.f);
   for(float x=0;x<8;x+=.25f){
      auto a=scrollWindow(line,3.f,x,m),b=cachedScrollWindow(line,3.f,x,metrics,m);
      assert(a.row.text==b.row.text&&a.row.offset==b.row.offset&&std::abs(a.x-b.x)<.001f);
   }}
  {auto b=highlightBox(30.f,12.f,5.f,45.f,115,0.f);assert(b.height>20.f&&b.y+b.height<=45.f&&b.y>30.f-12.f*1.05f);auto small=highlightBox(8.f,20.f,3.f,18.f,150,1.f);assert(small.y>=3.f&&small.y+small.height<=18.f);}
  {auto t=capsuleTextLayout(0,42,13,9,true);auto pill=glyphPill(t.mainTop,t.mainBottom,13,1,t.mainBottom+2,115,0);assert(t.mainY<t.readingY&&pill.y<=t.mainTop&&pill.y+pill.height>=t.mainBottom);auto one=capsuleTextLayout(0,42,13,9,false);assert(one.mainY>t.mainY);}
  assert(listPage(999,10,4)==6&&listPage(-1,10,4)==0&&listPage(3,2,4)==0);
  assert(followPage(9,10,4)==6&&followPage(0,10,4)==0&&followPage(5,10,1)==5);
  assert(pillCovers(10,30,12,14)&&!pillCovers(10,30,29,20));
  {const std::string composed="か\u3099き";assert(lm_timing::completeGlyphPrefix(composed,3)==6);assert(next(composed,0)==6);assert(safePrefix(composed,3)==0);assert(progressPrefix(composed,0,composed.size(),.5f)==6);assert(truncate(composed,1)=="か\u3099…");}
}
