#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace lm_timing {
struct WordCue {
    int startMs=0,endMs=0;
    std::string text;
};

inline size_t revealedCount(const std::vector<WordCue>& words,int positionMs){
    return static_cast<size_t>(std::upper_bound(words.begin(),words.end(),positionMs,
        [](int position,const WordCue& word){return position<word.startMs;})-words.begin());
}

inline size_t utf8Length(std::string_view value){
    size_t count=0;
    for(unsigned char ch:value)if((ch&0xC0)!=0x80)++count;
    return count;
}

// Match provider word cues back to the original lyric without inventing
// character boundaries. Gaps are kept with the following cue, so punctuation
// such as Japanese 、。 remains visible while every returned boundary still
// belongs to an authentic provider timestamp.
inline std::vector<size_t> alignedTokenEnds(
    std::string_view line,const std::vector<WordCue>& words){
    std::vector<size_t> ends;
    if(line.empty()||words.empty())return ends;
    ends.reserve(words.size());
    size_t cursor=0;
    for(const auto& word:words){
        const auto first=word.text.find_first_not_of(" \t\r\n");
        if(first==std::string::npos)return {};
        const auto last=word.text.find_last_not_of(" \t\r\n");
        const std::string_view token(word.text.data()+first,last-first+1);
        const size_t at=line.find(token,cursor);
        if(at==std::string_view::npos)return {};
        cursor=at+token.size();
        ends.push_back(cursor);
    }
    if(cursor<line.size())ends.back()=line.size();
    return ends;
}

// Keep combining marks and variation selectors with the preceding base glyph.
inline bool continuationMark(uint32_t cp){return (cp>=0x0300&&cp<=0x036F)||(cp>=0x1AB0&&cp<=0x1AFF)||(cp>=0x1DC0&&cp<=0x1DFF)||(cp>=0x20D0&&cp<=0x20FF)||(cp>=0xFE00&&cp<=0xFE0F)||(cp>=0xFE20&&cp<=0xFE2F)||(cp>=0x3099&&cp<=0x309A)||(cp>=0x1F3FB&&cp<=0x1F3FF)||(cp>=0xE0100&&cp<=0xE01EF);}
inline uint32_t tokenCodepoint(std::string_view s,size_t& i){const unsigned char a=s[i++];if(a<128)return a;unsigned n=a>=0xF0&&a<=0xF4?3U:a>=0xE0&&a<=0xEF?2U:a>=0xC2&&a<=0xDF?1U:0U;uint32_t cp=a&((1U<<(6U-n))-1U);while(n--&&i<s.size()&&(static_cast<unsigned char>(s[i])&0xC0)==0x80)cp=(cp<<6)|(static_cast<unsigned char>(s[i++])&63);return cp;}
inline size_t completeGlyphPrefix(std::string_view line,size_t end){end=std::min(end,line.size());bool joined=false;while(end<line.size()){size_t next=end;const uint32_t cp=tokenCodepoint(line,next);if(continuationMark(cp)||joined||cp==0x200D){joined=cp==0x200D;end=next;}else break;}return end;}
inline std::string revealedText(std::string_view line,
                                const std::vector<WordCue>& words,int positionMs){
    if(words.empty())return std::string(line); // ordinary line-timed LRC
    const size_t visible=revealedCount(words,positionMs);
    if(!visible)return {};
    if(visible>=words.size())return std::string(line);
    // Prefer exact provider token boundaries for syllables as well as CJK.
    const auto exact=alignedTokenEnds(line,words);
    if(exact.size()==words.size())return std::string(line.substr(0,completeGlyphPrefix(line,exact[visible-1])));

    // Prefer the original text's word boundaries; provider tokens can have
    // punctuation errors, so do not rebuild lyrics from their text field.
    std::vector<size_t> ends;
    for(size_t i=0;i<line.size();){
        while(i<line.size()&&std::isspace(static_cast<unsigned char>(line[i])))++i;
        if(i==line.size())break;
        while(i<line.size()&&!std::isspace(static_cast<unsigned char>(line[i])))++i;
        ends.push_back(i);
    }
    if(ends.size()==words.size())return std::string(line.substr(0,completeGlyphPrefix(line,ends[visible-1])));
    if(ends.size()>1){
        const size_t shown=std::clamp(
            (visible*ends.size()+words.size()-1)/words.size(),size_t(1),ends.size());
        return std::string(line.substr(0,completeGlyphPrefix(line,ends[shown-1])));
    }

    // Exact provider boundaries were already attempted above. Avoid a duplicate scan.
    // For CJK or split syllables, use the relative character lengths of the
    // source tokens, stopping only at a complete UTF-8 code point.
    size_t partial=0,total=0;
    for(size_t i=0;i<words.size();++i){
        const size_t length=utf8Length(words[i].text);
        total+=length;
        if(i<visible)partial+=length;
    }
    if(!total)return {};
    const size_t wanted=std::max<size_t>(1,
        (utf8Length(line)*partial+total-1)/total);
    size_t index=0,characters=0;
    while(index<line.size()&&characters<wanted){
        ++index;
        while(index<line.size()&&
              (static_cast<unsigned char>(line[index])&0xC0)==0x80)++index;
        ++characters;
    }
    return std::string(line.substr(0,completeGlyphPrefix(line,index)));
}

// Beta10 HUD per-letter sweep: within the active word, letters are
// revealed by cumulative sing weight (vowels/CJK linger, consonants and
// spaces pass quickly) instead of a linear character fraction, so the
// highlight flows like singing rather than typing. Monotonic in time,
// endpoints exact, combining marks stay with their base glyph.
inline float letterSingWeight(uint32_t cp){
    if(cp==' '||cp=='\t')return .35f;
    if(cp>=0x2E80)return 1.6f; // CJK/kana/hangul syllable
    switch(cp){case 'a':case 'e':case 'i':case 'o':case 'u':
    case 'A':case 'E':case 'I':case 'O':case 'U':return 1.45f;default:break;}
    if(cp<128&&std::ispunct(int(cp)))return .5f;
    return 1.f;
}
inline size_t sweepPrefixBytes(std::string_view line,
                               const std::vector<WordCue>& words,int positionMs){
    if(words.empty())return line.size();
    const size_t visible=revealedCount(words,positionMs);
    if(!visible)return 0;
    if(visible>=words.size()&&positionMs>=words.back().endMs)return line.size();
    // Token end boundaries, same alignment rules as revealedText.
    std::vector<size_t> ends=alignedTokenEnds(line,words);
    if(ends.size()!=words.size()){
        ends.clear();
        for(size_t i=0;i<line.size();){while(i<line.size()&&std::isspace((unsigned char)line[i]))++i;if(i==line.size())break;while(i<line.size()&&!std::isspace((unsigned char)line[i]))++i;ends.push_back(i);}
        if(ends.size()!=words.size())return revealedText(line,words,positionMs).size();
    }
    const size_t wi=visible-1;
    const size_t wordEnd=ends[wi];
    const size_t wordStart=wi?ends[wi-1]:0;
    const auto& word=words[wi];
    const float fraction=std::clamp(float(positionMs-word.startMs)/
        float(std::max(1,word.endMs-word.startMs)),0.f,1.f);
    if(fraction>=1.f)return completeGlyphPrefix(line,wordEnd);
    // Weighted letter boundaries inside [wordStart,wordEnd).
    float total=0.f;size_t i=wordStart;
    std::vector<std::pair<size_t,float>> bounds; // byte end, cumulative weight
    while(i<wordEnd){size_t next=i;const uint32_t cp=tokenCodepoint(line,next);
        if(continuationMark(cp)){if(!bounds.empty())bounds.back().first=next;i=next;continue;}
        total+=letterSingWeight(cp);bounds.emplace_back(next,total);i=next;}
    if(bounds.empty()||total<=0.f)return completeGlyphPrefix(line,wordStart);
    const float target=fraction*total;
    size_t cut=wordStart;
    for(const auto& b:bounds){if(b.second<=target+.001f)cut=b.first;else break;}
    // Always show at least the first glyph once the word has started.
    if(cut==wordStart&&fraction>0.f)cut=bounds.front().first;
    return completeGlyphPrefix(line,cut);
}

inline int sourceWordIndex(int displayIndex,int displayCount,int sourceCount){
    if(sourceCount<=0||displayCount<=0)return -1;
    return std::clamp(displayIndex*sourceCount/displayCount,0,sourceCount-1);
}

inline std::string enhancedLrcLine(int lineMs,std::string_view line,
                                   const std::vector<WordCue>& words){
    auto stamp=[](int ms,char open,char close){
        ms=std::max(0,ms);const int hundredths=ms/10;
        std::ostringstream out;
        out<<open<<std::setfill('0')<<std::setw(2)<<hundredths/6000<<':'
           <<std::setw(2)<<(hundredths/100)%60<<'.'<<std::setw(2)<<hundredths%100<<close;
        return out.str();
    };
    std::string output=stamp(lineMs,'[',']');
    if(words.empty()){output+=line;return output;}
    const bool spaced=line.find_first_of(" \t")!=std::string_view::npos;
    for(size_t i=0;i<words.size();++i){
        std::string token=words[i].text;
        const auto first=token.find_first_not_of(" \t\r\n");
        if(first==std::string::npos)continue;
        const auto last=token.find_last_not_of(" \t\r\n");
        token=token.substr(first,last-first+1);
        output+=stamp(words[i].startMs,'<','>');
        output+=token;
        if(spaced&&i+1<words.size()){
            std::string next=words[i+1].text;
            const auto at=next.find_first_not_of(" \t\r\n");
            if(at!=std::string::npos&&std::string(",.!?;:)]}").find(next[at])==std::string::npos&&
               token.back()!='\''&&token.back()!='-')output+=' ';
        }
    }
    if(words.back().endMs>words.back().startMs)
        output+=stamp(words.back().endMs,'<','>');
    return output;
}
}
