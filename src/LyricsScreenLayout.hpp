#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace lm_lyrics_layout {
struct Slot{float x=0,y=0,z=0,scale=1;};
// The complete page is packed in normalized angular coordinates. Use the
// actual measured glyph dimensions, with headroom for entry/beat motion.
inline std::vector<Slot> pack(int mode,const std::vector<float>& widths,float gap,bool smartDepth,const std::vector<float>& heights={}){
 const int n=int(widths.size());std::vector<Slot> out(widths.size());if(!n)return out;
 gap=std::clamp(gap,.025f,.10f);
 const float maxW=.94f,maxH=.60f;
 const bool vertical=mode==4;
 const int cols=vertical?1:mode==5?std::min(3,n):mode==3?std::min(4,n):mode==7?std::min(3,n):std::min(4,n);
 const int rows=(n+cols-1)/cols;
 const float pitch=std::min(.24f,maxH/float(rows));
 const float curvature=mode==3?.024f:mode==1||mode==2||mode==6?.017f:0.f;
 const float curve=std::min(curvature,pitch*.12f);
 const float motion=1.30f;
 auto h=[&](int i){return heights.size()==widths.size()?std::max(.035f,heights[size_t(i)]):.12f;};
 auto w=[&](int i){return std::max(.045f,widths[size_t(i)]);};
 float maxHeight=0.f;for(int i=0;i<n;++i)maxHeight=std::max(maxHeight,h(i));
 const float availableY=std::max(.002f,pitch-2.f*curve-std::min(.025f,pitch*.18f));
 const float scaleY=std::min(1.f,availableY/(maxHeight*motion));
 for(int row=0;row<rows;++row){
  const int start=row*cols,end=std::min(n,start+cols),count=end-start;
  float widthSum=0;for(int i=start;i<end;++i)widthSum+=w(i);
  const float scale=std::min(scaleY,std::max(.002f,(maxW-gap*float(count-1))/(motion*widthSum)));
  float x=-(widthSum*scale*motion+gap*float(count-1))*.5f;
  for(int i=start;i<end;++i){
   const float width=w(i)*scale*motion,u=x+width*.5f;
   float y=(float(rows-1)*.5f-float(row))*pitch,z=0.f;
   if(mode==3)y-=curve*std::abs(u)/.5f;
   if(mode==5)y-=.19f;
   if(mode==1||mode==6)y+=curve*std::sin(float(i)*2.39996f);
   if(mode==2)y+=curve*std::cos(float(i)*1.7f);
   if(smartDepth&&(mode==1||mode==2||mode==3||mode==6))z=.10f*std::sin(float(i)*1.9f);
   out[size_t(i)]={vertical?0.f:u,y,z,scale};x+=width+gap;
  }
 }
 float minY=1.f,maxY=-1.f;
 for(int i=0;i<n;++i){const auto s=out[size_t(i)];const float extent=h(i)*s.scale*motion*.5f;minY=std::min(minY,s.y-extent);maxY=std::max(maxY,s.y+extent);}
 float shift=0;if(maxY>.33f)shift=.33f-maxY;if(minY+shift<-.33f)shift=-.33f-minY;
 for(auto& s:out)s.y+=shift;
 return out;
}
}
