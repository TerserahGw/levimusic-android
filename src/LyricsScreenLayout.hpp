#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace lm_lyrics_layout {
struct Slot{float x=0,y=0,z=0,scale=1;};
// Fit a complete cue, never independently clamp its words onto one boundary.
// Units are angular tangent coordinates, not raw world-space blocks.
inline std::vector<Slot> pack(int mode,const std::vector<float>& widths,float gap,bool smartDepth){
 const int n=int(widths.size());std::vector<Slot> out(widths.size());if(!n)return out;
 gap=std::clamp(gap,.025f,.10f);
 const float maxW=.94f,maxH=.57f;
 const bool vertical=mode==4;
 const int cols=vertical?1:mode==5?std::min(3,n):mode==3?std::min(4,n):mode==7?std::min(3,n):std::min(4,n);
 const int rows=(n+cols-1)/cols;
 const float pitch=std::min(.22f,(maxH-gap)/float(rows));
 const float scaleY=std::min(1.f,pitch/.16f);
 for(int row=0;row<rows;++row){
  const int start=row*cols,end=std::min(n,start+cols),count=end-start;
  float widthSum=0;for(int i=start;i<end;++i)widthSum+=std::max(.06f,widths[size_t(i)]);
  const float scale=std::min(scaleY,std::max(.01f,(maxW-gap*float(count-1))/std::max(.01f,widthSum)));
  float x=-(widthSum*scale+gap*float(count-1))*.5f;
  for(int i=start;i<end;++i){
   const float width=std::max(.06f,widths[size_t(i)])*scale;
   const float u=x+width*.5f;
   float y=(float(rows-1)*.5f-float(row))*pitch;
   float z=0;
   if(mode==3)y-=.075f*std::abs(u)/(.5f);
   if(mode==5)y-=.19f;
   if(mode==1||mode==6)y+=.025f*std::sin(float(i)*2.39996f);
   if(mode==2)y+=.038f*std::cos(float(i)*1.7f);
   if(smartDepth&&(mode==1||mode==2||mode==3||mode==6))z=.10f*std::sin(float(i)*1.9f);
   out[size_t(i)]={vertical?0.f:u,y,z,scale};
   x+=width+gap;
  }
 }
 // Ground offset and arc curvature must preserve spacing while staying in view.
 float minY=1.f,maxY=-1.f;
 for(auto s:out){minY=std::min(minY,s.y);maxY=std::max(maxY,s.y);}
 float shift=0;if(maxY>.31f)shift=.31f-maxY;if(minY+shift<-.31f)shift=-.31f-minY;
 for(auto& s:out)s.y+=shift;
 return out;
}
}
