#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>
namespace lm_lyrics_glyphs {
// Only independent, left-to-right scripts are eligible for column mapping.
// Preserve joined/combining/emoji/ligature runs as a single shaped group.
inline bool independentRun(std::string_view text){
    if(text.empty()||text.find("fi")!=text.npos||text.find("fl")!=text.npos||
       text.find("ff")!=text.npos)return false;
    for(size_t i=0;i<text.size();){
        const unsigned char c=text[i++];
        uint32_t cp=c;
        if(c>=128){
            if(c<0xE0||c>=0xF0||i+1>=text.size())return false;
            const unsigned char b=text[i++],d=text[i++];
            if((b&0xC0)!=0x80||(d&0xC0)!=0x80)return false;
            cp=(uint32_t(c&15)<<12)|(uint32_t(b&63)<<6)|(d&63);
        }
        if(!((cp>=0x20&&cp<=0x7e)||(cp>=0x3041&&cp<=0x3096)||
            (cp>=0x30A1&&cp<=0x30FA)||(cp>=0x3400&&cp<=0x9FFF)||
            (cp>=0xAC00&&cp<=0xD7A3)))return false;
    }
    return true;
}
inline std::vector<float> boundaries(std::span<const float> widths,float origin){
    if(widths.size()<2||widths.size()>64||!std::isfinite(origin))return {};
    std::vector<float> result;result.reserve(widths.size()-1);
    for(size_t i=0;i<widths.size();++i){
        if(!std::isfinite(widths[i])||widths[i]<=0.05f)return {};
        origin+=widths[i];
        if(i+1<widths.size())result.push_back(origin);
    }
    return result;
}
inline uint8_t groupAt(float x,std::span<const float> ends){
    return uint8_t(std::min<size_t>(63,size_t(std::upper_bound(ends.begin(),ends.end(),x)-ends.begin())));
}
}
