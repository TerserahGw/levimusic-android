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
}
