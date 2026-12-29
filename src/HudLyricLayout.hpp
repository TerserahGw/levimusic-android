#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <cstddef>
#include "WordTiming.hpp"
namespace lm_hud_layout {
inline size_t next(const std::string& s,size_t i){if(i>=s.size())return s.size();++i;while(i<s.size()&&(static_cast<unsigned char>(s[i])&0xc0)==0x80)++i;return lm_timing::completeGlyphPrefix(s,i);}
inline std::string truncate(const std::string& s,size_t max){size_t i=0,n=0;while(i<s.size()&&n<max){i=next(s,i);++n;}return i==s.size()?s:s.substr(0,i)+"…";}
inline float fallbackWidth(const std::string& s){float w=0;for(size_t i=0;i<s.size();i=next(s,i)){const unsigned char c=s[i];w+=c>=128?1.f:c==' '? .28f:std::string("ilI.,'!|:;").find(char(c))!=std::string::npos?.25f:std::string("MW@").find(char(c))!=std::string::npos?.85f:.49f;}return w;}
struct Row{std::string text;size_t offset=0;};
template<class Measure> inline std::vector<Row> wrap(const std::string& text,float width,int lines,Measure measure){
    if(lines<2||measure(text)<=width||text.empty())return {{text,0}};
    std::vector<size_t> ends{0};ends.reserve(text.size()+1);for(size_t i=0;i<text.size();) {i=next(text,i);ends.push_back(i);}
    size_t lo=0,hi=ends.size()-1;
    while(lo<hi){size_t mid=(lo+hi+1)/2;if(measure(text.substr(0,ends[mid]))<=width)lo=mid;else hi=mid-1;}
    size_t cut=ends[lo];const auto space=text.rfind(' ',cut);
    if(space!=std::string::npos&&space>0)cut=space;
    if(!cut)cut=next(text,0);
    size_t start=cut;while(start<text.size()&&text[start]==' ')++start;
    if(start>=text.size())return {{text,0}};
    return {{text.substr(0,cut),0},{text.substr(start),start}};
}
inline size_t safePrefix(const std::string& s,size_t n){n=std::min(n,s.size());size_t i=0;while(i<n){const size_t after=next(s,i);if(after>n)break;i=after;}return i;}
inline size_t progressPrefix(const std::string& text,size_t begin,size_t end,float progress){
    begin=safePrefix(text,begin);end=safePrefix(text,std::max(begin,end));size_t count=0;for(size_t i=begin;i<end;i=next(text,i))++count;
    size_t n=size_t(std::floor(float(count)*(std::isfinite(progress)?std::clamp(progress,0.f,1.f):0.f)));while(n--&&begin<end)begin=next(text,begin);return begin;
}
// Return a codepoint-safe range in a wrapped line, excluding separators.
struct WordRange{size_t begin=0,end=0;};
inline WordRange activeRange(const std::string& row,size_t offset,size_t previous,size_t current){
    const size_t first=safePrefix(row,previous>offset?previous-offset:0);
    const size_t last=safePrefix(row,current>offset?current-offset:0);
    size_t begin=std::min(first,last),end=last;
    while(begin<end&&row[begin]==' ')++begin;
    while(end>begin&&row[end-1]==' ')--end;
    return {begin,end};
}
// Draw only complete visible glyphs when the launcher has no scissor
// command. Measure in the same coordinate system as the caller.
struct Window{Row row;float x=0.f;};
template<class Measure> inline Window scrollWindow(const std::string& full,float viewport,float scroll,Measure measure){
    viewport=std::max(1.f,viewport);
    scroll=std::clamp(scroll,0.f,std::max(0.f,measure(full)-viewport));
    size_t begin=0,end=0;
    float left=0.f;
    for(size_t i=0;i<full.size();i=next(full,i)){
        const float at=measure(full.substr(0,i));
        if(at+.001f>=scroll){begin=i;left=at-scroll;break;}
        begin=next(full,i);left=measure(full.substr(0,begin))-scroll;
    }
    end=begin;
    while(end<full.size()){
        const size_t n=next(full,end);
        if(left+measure(full.substr(begin,n-begin))>viewport+.001f)break;
        end=n;
    }
    return {{full.substr(begin,end-begin),begin},std::max(0.f,left)};
}
// Cache the measured prefix advances once per active lyric. A scrolling
// frame only searches these advances and measures the visible slice.
struct ScrollMetrics {std::vector<size_t> offsets;std::vector<float> widths;};
template<class Measure> inline ScrollMetrics scrollMetrics(const std::string& full,Measure measure){
    ScrollMetrics m;m.offsets.reserve(full.size()+1);m.widths.reserve(full.size()+1);m.offsets.push_back(0);m.widths.push_back(0.f);
    for(size_t i=0;i<full.size();){
        i=next(full,i);m.offsets.push_back(i);
        m.widths.push_back(std::max(m.widths.back(),measure(full.substr(0,i))));
    }
    return m;
}
inline float prefixWidth(const ScrollMetrics& m,size_t byte){
    if(m.offsets.empty())return 0.f;
    auto it=std::upper_bound(m.offsets.begin(),m.offsets.end(),byte);
    return m.widths[size_t(it-m.offsets.begin()-1)];
}
template<class Measure> inline Window cachedScrollWindow(const std::string& full,float viewport,float scroll,const ScrollMetrics& m,Measure measure){
    if(m.widths.empty())return scrollWindow(full,viewport,scroll,measure);
    viewport=std::max(1.f,viewport);
    scroll=std::clamp(scroll,0.f,std::max(0.f,m.widths.back()-viewport));
    const size_t b=size_t(std::lower_bound(m.widths.begin(),m.widths.end(),scroll-.001f)-m.widths.begin());
    if(b>=m.offsets.size())return {{},0.f};
    const size_t begin=m.offsets[b];const float left=std::max(0.f,m.widths[b]-scroll);
    auto it=std::upper_bound(m.widths.begin()+b,m.widths.end(),scroll+viewport+.001f);
    size_t e=size_t(it-m.widths.begin()-1);
    while(e>b&&left+measure(full.substr(begin,m.offsets[e]-begin))>viewport+.001f)--e;
    while(e+1<m.offsets.size()&&left+measure(full.substr(begin,m.offsets[e+1]-begin))<=viewport+.001f)++e;
    return {{full.substr(begin,m.offsets[e]-begin),begin},left};
}
// Clamp scroll origins so the final page stays full even after a seek or a list shrink.
inline int listPage(int requested,size_t count,size_t visible){
    const size_t last=count>visible?count-visible:0;
    return int(std::min(size_t(std::max(0,requested)),last));
}
inline int followPage(int active,size_t count,size_t visible){
    return listPage(std::max(0,active-int(std::min<size_t>(2,visible?visible-1:0))),count,visible);
}
inline float scrollTarget(float wordCenter,float totalWidth,float viewport){
    return std::clamp(wordCenter-viewport*.5f,0.f,std::max(0.f,totalWidth-viewport));
}
// A fixed viewport uses one line, two sequential whole-word parts, or a
// moving window. Preserve byte offsets for the original karaoke timestamps.
struct CapsulePlan {std::vector<Row> parts;bool scroll=false;};
inline bool eastAsianAt(const std::string& s,size_t i){
    if(i>=s.size())return false;
    const auto a=static_cast<unsigned char>(s[i]);
    unsigned cp=a;
    if(a>=0xe0&&a<0xf0&&i+2<s.size())
        cp=((a&15U)<<12)|((static_cast<unsigned char>(s[i+1])&63U)<<6)|(static_cast<unsigned char>(s[i+2])&63U);
    else if(a>=0xf0&&a<0xf8&&i+3<s.size())
        cp=((a&7U)<<18)|((static_cast<unsigned char>(s[i+1])&63U)<<12)|((static_cast<unsigned char>(s[i+2])&63U)<<6)|(static_cast<unsigned char>(s[i+3])&63U);
    return (cp>=0x3040&&cp<=0x30ff)||(cp>=0x3400&&cp<=0x9fff)||(cp>=0xac00&&cp<=0xd7af)||(cp>=0x20000&&cp<=0x323af);
}
template<class Measure> inline CapsulePlan capsulePlan(const std::string& text,float width,Measure measure,const std::vector<size_t>& cueEnds={}){

    width=std::max(1.f,width);
    if(measure(text)<=width||text.empty())return {{{text,0}},false};
    size_t best=0,bestStart=0;float score=1e30f;
    size_t previous=0;
    for(size_t i=next(text,0);i<text.size();previous=i,i=next(text,i)){
        const bool wordBreak=text[i]==' '&&text[previous]!=' ';
        const bool cjkBreak=eastAsianAt(text,previous)&&eastAsianAt(text,i);
        if(!wordBreak&&!cjkBreak)continue;
        size_t start=i;while(start<text.size()&&text[start]==' ')++start;
        if(start==text.size())continue;
        if(!cueEnds.empty()){
            const auto cue=std::lower_bound(cueEnds.begin(),cueEnds.end(),i);
            if(cue==cueEnds.end()||*cue>start)continue;
        }
        const float a=measure(text.substr(0,i)),b=measure(text.substr(start));
        if(a<=width&&b<=width&&std::abs(a-b)<score){best=i;bestStart=start;score=std::abs(a-b);}
    }
    if(best)return {{{text.substr(0,best),0},{text.substr(bestStart),bestStart}},false};
    return {{{text,0}},true};
}
inline float capsuleSplitProgress(const CapsulePlan& plan){
    if(plan.parts.size()<2)return 1.f;
    size_t first=0,second=0;for(size_t i=0;i<plan.parts[0].text.size();i=next(plan.parts[0].text,i))++first;
    for(size_t i=0;i<plan.parts[1].text.size();i=next(plan.parts[1].text,i))++second;
    return float(first)/float(std::max<size_t>(1,first+second));
}
inline size_t capsulePart(const CapsulePlan& plan,size_t revealed,float progress,bool timed){
    if(plan.parts.size()<2)return 0;
    const size_t cut=plan.parts[1].offset;
    if(timed)return revealed>cut?1:0;
    return progress>=capsuleSplitProgress(plan)?1:0;
}
// Prefer authentic timestamps; estimate only unusually long line-only gaps.
inline int capsuleEnd(int start,int next,int explicitEnd,int lastWordEnd,size_t glyphs){
    if(next<=start)return start;
    if(explicitEnd>start||lastWordEnd>start){
        const int end=lastWordEnd>start?lastWordEnd:explicitEnd;
        return int(std::min<long long>(next,static_cast<long long>(end)+180));
    }
    if(static_cast<long long>(next)-start<14000)return next;
    const int estimate=std::clamp(3200+int(std::min<size_t>(glyphs,120))*270,6500,18000);
    if(static_cast<long long>(next)-start-estimate<=6000)return next;
    return start+estimate;
}
inline float crossfade(float ms,float duration){
    const float p=std::clamp(ms/std::max(1.f,duration),0.f,1.f);
    return p*p*(3.f-2.f*p);
}
inline float capsuleWidth(float screen,int length=50,int font=100){return std::max(1.f,screen*std::clamp(.58f*float(std::clamp(length,30,150))*.01f*float(std::clamp(font,60,200))*.01f,.08f,.90f));}
struct Pill{float x=0.f,width=0.f;};
inline Pill interpolatePill(float previousX,float previousW,float x,float width,float progress,float left,float right){
    progress=std::clamp(progress,0.f,1.f);
    const float a=std::clamp(previousX+(x-previousX)*progress,left,right);
    const float b=std::clamp(previousX+previousW+(x+width-previousX-previousW)*progress,a,right);
    return {a,b-a};
}
inline float alignedLeft(float anchor,float width,int alignment,float screen,float margin){
    return std::clamp(anchor-width*.5f*float(std::clamp(alignment,0,2)),margin,std::max(margin,screen-margin-width));
}
inline bool pillCovers(float left,float right,float wordX,float wordWidth){
    if(wordWidth<=.001f||right<=left)return false;
    return std::max(0.f,std::min(right,wordX+wordWidth)-std::max(left,wordX))>=wordWidth*.65f;
}
struct HighlightBox {float y,height;};
inline HighlightBox highlightBox(float baseline,float font,float top,float bottom,int heightPercent,float bounce){
    const float desired=font*1.50f*float(std::clamp(heightPercent,80,150))*.01f*(1.f+.06f*std::clamp(bounce,0.f,1.f));
    const float height=std::min(std::max(0.f,bottom-top),desired);
    return {std::clamp(baseline+font*.12f-height*.5f,top,std::max(top,bottom-height)),height};
}

struct CapsuleTextLayout {float mainY,readingY,mainTop,mainBottom;};
// Launcher text positions are treated as baseline-like draw origins, with
// the visible glyph centre approximately .32 em above that origin.
inline CapsuleTextLayout capsuleTextLayout(float top,float height,float main,float reading,bool twoLines){
    const float mainH=main*1.05f,readH=twoLines?reading*.90f:0.f,gap=twoLines?main*.16f:0.f;
    const float block=mainH+readH+gap;
    const float first=top+std::max(0.f,(height-block)*.5f);
    const float mainCenter=first+mainH*.5f;
    return {mainCenter+main*.32f,first+mainH+gap+readH*.5f+reading*.32f,first,first+mainH};
}
inline HighlightBox glyphPill(float glyphTop,float glyphBottom,float font,float top,float bottom,int percent,float bounce){
    const float pad=font*(.17f+.06f*std::clamp(bounce,0.f,1.f));
    const float desired=(glyphBottom-glyphTop+2.f*pad)*float(std::clamp(percent,80,150))*.01f;
    const float height=std::min(std::max(0.f,bottom-top),desired);
    return {std::clamp((glyphTop+glyphBottom-height)*.5f,top,std::max(top,bottom-height)),height};
}

}
