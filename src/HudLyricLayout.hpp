#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <cstddef>
namespace lm_hud_layout {
inline size_t next(const std::string& s,size_t i){if(i>=s.size())return s.size();++i;while(i<s.size()&&(static_cast<unsigned char>(s[i])&0xc0)==0x80)++i;return i;}
inline std::string truncate(const std::string& s,size_t max){size_t i=0,n=0;while(i<s.size()&&n<max){i=next(s,i);++n;}return i==s.size()?s:s.substr(0,i)+"…";}
inline float fallbackWidth(const std::string& s){float w=0;for(size_t i=0;i<s.size();i=next(s,i)){const unsigned char c=s[i];w+=c>=128?1.f:c==' '? .28f:std::string("ilI.,'!|:;").find(char(c))!=std::string::npos?.25f:std::string("MW@").find(char(c))!=std::string::npos?.85f:.49f;}return w;}
struct Row{std::string text;size_t offset=0;};
template<class Measure> inline std::vector<Row> wrap(const std::string& text,float width,int lines,Measure measure){
    if(lines<2||measure(text)<=width||text.empty())return {{text,0}};
    size_t cut=0,space=0;for(size_t i=0;i<text.size();i=next(text,i)){size_t end=next(text,i);if(measure(text.substr(0,end))>width)break;cut=end;if(text[i]==' ')space=i;}
    if(space>0)cut=space;if(!cut)cut=next(text,0);
    size_t start=cut;while(start<text.size()&&text[start]==' ')++start;
    if(start>=text.size())return {{text,0}};
    return {{text.substr(0,cut),0},{text.substr(start),start}};
}
inline float alignedLeft(float anchor,float width,int alignment,float screen,float margin){
    return std::clamp(anchor-width*.5f*float(std::clamp(alignment,0,2)),margin,std::max(margin,screen-margin-width));
}
}
