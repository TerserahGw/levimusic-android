#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>
namespace lm_lyrics_glyphs {
// Strict UTF-8 decoding for visual segmentation; invalid or shaped runs
// remain intact rather than producing malformed substrings.
inline uint32_t nextCodePoint(std::string_view s,size_t& i){
    const auto a=static_cast<unsigned char>(s[i++]);
    if(a<0x80)return a;
    unsigned n=a>=0xF0&&a<=0xF4?3U:a>=0xE0&&a<=0xEF?2U:a>=0xC2&&a<=0xDF?1U:0U;
    if(!n||i+n>s.size())return 0xFFFFFFFFU;
    uint32_t cp=a&((1U<<(6U-n))-1U);
    for(unsigned j=0;j<n;++j){const auto b=static_cast<unsigned char>(s[i++]);if((b&0xC0)!=0x80)return 0xFFFFFFFFU;cp=(cp<<6)|(b&63);}
    if(cp>0x10FFFF||(cp>=0xD800&&cp<=0xDFFF)||cp<(n==1?0x80U:n==2?0x800U:0x10000U))return 0xFFFFFFFFU;
    return cp;
}
inline bool eastAsian(uint32_t cp){
    return (cp>=0x3041&&cp<=0x3096)||(cp>=0x30A1&&cp<=0x30FA)||
           (cp>=0x3400&&cp<=0x9FFF)||(cp>=0xF900&&cp<=0xFAFF)||
           (cp>=0xAC00&&cp<=0xD7A3)||(cp>=0x20000&&cp<=0x323AF)||
           cp==0x3005||cp==0x30FC||cp==0x3006;
}
inline bool punctuation(uint32_t cp){
    return (cp>=0x3000&&cp<=0x303F)||(cp>=0xFF01&&cp<=0xFF0F)||
           (cp>=0xFF1A&&cp<=0xFF20)||(cp>=0xFF3B&&cp<=0xFF40)||
           (cp>=0xFF5B&&cp<=0xFF65)||cp==0x30FB||cp==0x2026||cp==0x2014||
           (cp>=0x21&&cp<=0x2F)||(cp>=0x3A&&cp<=0x40)||(cp>=0x5B&&cp<=0x60)||(cp>=0x7B&&cp<=0x7E);
}
// Sentence boundaries, not every punctuation mark (apostrophes and
// hyphens remain inside words). Decode the last complete code point.
inline bool phraseBoundary(std::string_view s){
    uint32_t last=0;
    for(size_t i=0;i<s.size();)last=nextCodePoint(s,i);
    return last==','||last=='.'||last=='!'||last=='?'||last==';'||last==':'||
        last==0x3001||last==0x3002||last==0xFF0C||last==0xFF01||
        last==0xFF1F||last==0xFF1B||last==0xFF1A||last==0x2026;
}
inline size_t codePointCount(std::string_view s){
    size_t count=0;for(size_t i=0;i<s.size();){nextCodePoint(s,i);++count;}return count;
}
inline bool containsEastAsian(std::string_view s){
    for(size_t i=0;i<s.size();)if(eastAsian(nextCodePoint(s,i)))return true;
    return false;
}
// Kana combining marks and variation selectors must remain attached to the preceding glyph.
inline bool eastAsianMark(uint32_t cp){
    return cp==0x3099||cp==0x309A||(cp>=0xFE00&&cp<=0xFE0F)||(cp>=0xE0100&&cp<=0xE01EF);
}
inline bool simpleMixedEastAsianRun(std::string_view s){
    bool found=false,previous=false;
    for(size_t i=0;i<s.size();){
        const auto cp=nextCodePoint(s,i);
        if(eastAsian(cp)){found=true;previous=true;}
        else if(eastAsianMark(cp)){if(!previous)return false;}
        else if((cp>=0x21&&cp<=0x7E)||punctuation(cp)){previous=false;}
        else return false;
    }
    return found;
}
inline bool safeEastAsianRun(std::string_view s){
    bool found=false;
    for(size_t i=0;i<s.size();){
        const auto cp=nextCodePoint(s,i);
        if(eastAsian(cp))found=true;
        else if(!punctuation(cp))return false;
    }
    return found;
}
// Only independent, left-to-right scripts are eligible for column mapping.
// Preserve joined/combining/emoji/ligature runs as a single shaped group.
inline bool independentRun(std::string_view text){
    if(text.empty()||text.find("fi")!=text.npos||text.find("fl")!=text.npos||
       text.find("ff")!=text.npos)return false;
    for(size_t i=0;i<text.size();){
        const auto cp=nextCodePoint(text,i);
        // Paint.getTextWidths is indexed by UTF-16 code units. Supplementary
        // characters are segmented as intact panels, not as surrogate glyphs.
        if(!((cp>=0x20&&cp<=0x7e)||(cp<=0xFFFF&&(eastAsian(cp)||punctuation(cp)))))return false;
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
