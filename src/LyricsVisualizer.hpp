#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <string_view>
#include <charconv>
namespace lm_lyrics_visualizer {
constexpr size_t bandCount=12,traceCount=24;
struct Signal{std::array<float,bandCount> bands{};std::array<float,traceCount> trace{};bool valid=false;};
template<size_t N> inline bool parse(std::string_view s,std::array<float,N>& out,int lo,int hi){
 for(size_t i=0;i<N;++i){const auto end=s.find(',');const auto v=s.substr(0,end);if(v.empty())return false;int n=0;auto result=std::from_chars(v.data(),v.data()+v.size(),n);
 if(result.ec!=std::errc{}||result.ptr!=v.data()+v.size()||n<lo||n>hi)return false;
 out[i]=float(n)*.001f;if(i+1<N){if(end==s.npos)return false;s.remove_prefix(end+1);}else if(end!=s.npos)return false;}
 return true;
}
inline Signal decode(std::string_view bands,std::string_view trace){Signal s;s.valid=parse(bands,s.bands,0,1000)&&parse(trace,s.trace,-1000,1000);return s;}
struct Segment{float x0,y0,x1,y1;};
inline constexpr size_t segments(int style){return style==7?36:style==8?traceCount-1:0;}
inline Segment segment(int style,size_t i,const Signal& s){
 if(style==7){
  const float a=float(i)*6.28318530718f/36.f;
  const float inner=.29f,outer=inner+.04f+.28f*std::sqrt(std::clamp(s.bands[i/3],0.f,1.f));
  return {inner*std::cos(a),inner*std::sin(a),outer*std::cos(a),outer*std::sin(a)};
 }
 const auto x=[](size_t j){return -.75f+1.5f*float(j)/float(traceCount-1);};
 return {x(i),-.24f+s.trace[i]*.24f,x(i+1),-.24f+s.trace[i+1]*.24f};
}
 // Extra cinematic geometry uses the measured signal only. Ambient arcs for
 // quiet passages, radial spectrum for energetic passages, ribbons for PCM.
 inline size_t cinematicSegments(int style,int tier){
  return style==7?size_t(tier>=2?48:24):style==8?size_t(tier>=2?46:23):0;
 }
 inline Segment cinematicSegment(int style,size_t i,size_t count,const Signal& s,float time,float energy){
  constexpr float tau=6.28318530718f;
  const float e=std::clamp(std::isfinite(energy)?energy:0.f,0.f,1.f);
  const float t=std::isfinite(time)?time:0.f;
  if(!s.valid||!count||i>=count)return {};
  if(style==7){
   const float p=float(i)/float(count),a=p*tau+t*.16f;
   const float band=std::sqrt(std::clamp(s.bands[std::min<size_t>(11,i*12/count)],0.f,1.f));
   const float inner=.28f+.035f*e,outer=inner+.035f+(.15f+.13f*e)*band;
   return {inner*std::cos(a),inner*std::sin(a),outer*std::cos(a),outer*std::sin(a)};
  }
  if(style==8){
   const bool second=count>23&&i>=23;const size_t j=i%23;
   auto x=[](size_t k){return -.75f+1.5f*float(k)/23.f;};
   auto y=[&](size_t k){const float raw=std::clamp(s.trace[k],-1.f,1.f);return (second?.12f:-.12f)+raw*(second?-.18f:.24f);};
   return {x(j),y(j),x(j+1),y(j+1)};
  }
  return {};
 }

}
