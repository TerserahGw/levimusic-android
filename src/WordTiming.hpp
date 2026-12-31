#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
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
// Beta11: continuous per-letter alpha (sweepSpan) instead of the
// Beta10 full-alpha prefix pop, the Music Player long-word sung cap,
// and accented-vowel weights (a precomposed á/é/ü lingers like its
// base vowel; decomposed forms already do via the base glyph).
inline bool accentedVowel(uint32_t cp){
    // Latin-1 supplement vowels: À-Å Æ È-Ë Ì-Ï Ò-Ö Ø Ù-Ü Ý and
    // lowercase à-å æ è-ë ì-ï ò-ö ø ù-ü ý ÿ (× ÷ excluded).
    if(cp>=0xC0&&cp<=0xFF&&cp!=0xD7&&cp!=0xF7){
        const uint32_t c=cp|0x20;
        return (c>=0xE0&&c<=0xE6)||(c>=0xE8&&c<=0xEB)||
               (c>=0xEC&&c<=0xEF)||(c>=0xF2&&c<=0xF6)||c==0xF8||
               (c>=0xF9&&c<=0xFC)||c==0xFD||c==0xFF;
    }
    // Latin Extended-A vowel families (macron/breve/ogonek/double
    // acute/ring/tilde forms of a e i o u y, plus Œ/œ).
    switch(cp){
    case 0x100:case 0x101:case 0x102:case 0x103:case 0x104:case 0x105:
    case 0x112:case 0x113:case 0x114:case 0x115:case 0x116:case 0x117:
    case 0x118:case 0x119:case 0x11A:case 0x11B:
    case 0x128:case 0x129:case 0x12A:case 0x12B:case 0x12C:case 0x12D:
    case 0x12E:case 0x12F:case 0x130:case 0x131:
    case 0x14C:case 0x14D:case 0x14E:case 0x14F:case 0x150:case 0x151:
    case 0x152:case 0x153:
    case 0x168:case 0x169:case 0x16A:case 0x16B:case 0x16C:case 0x16D:
    case 0x16E:case 0x16F:case 0x170:case 0x171:case 0x172:case 0x173:
    case 0x176:case 0x177:case 0x178:
        return true;
    default:return false;
    }
}
inline float letterSingWeight(uint32_t cp){
    if(cp==' '||cp=='\t')return .35f;
    if(cp>=0x2E80)return 1.6f; // CJK/kana/hangul syllable
    switch(cp){case 'a':case 'e':case 'i':case 'o':case 'u':
    case 'A':case 'E':case 'I':case 'O':case 'U':return 1.45f;default:break;}
    if(accentedVowel(cp))return 1.45f;
    if(cp<128&&std::ispunct(int(cp)))return .5f;
    return 1.f;
}
// Music Player long-word cap (lyricWordP): a word held >1.4s with no
// real gap after it is sung through in at most max(900, n*210+350)ms
// (n = letters), reaching .97, then eases the last .03 over the held
// remainder instead of crawling letter by letter for seconds. The
// +/-.03 sine flow of the player is included. Monotonic, endpoints
// exact (0 at start, 1 at end).
inline float wordSweepFraction(const std::vector<WordCue>& words,
                               size_t wi,int positionMs,size_t letters){
    const auto& word=words[wi];
    const int dur=word.endMs-word.startMs;
    if(positionMs<=word.startMs)return 0.f;
    if(dur<=0||positionMs>=word.endMs)return 1.f;
    const int next=wi+1<words.size()?words[wi+1].startMs:0;
    int sung=dur;
    if(dur>1400&&next<=word.endMs+40)
        sung=std::min(dur,std::max(900,int(letters)*210+350));
    const float raw=std::min(1.f,float(positionMs-word.startMs)/float(sung));
    if(raw>=1.f)
        return .97f+.03f*std::min(1.f,float(positionMs-word.startMs-sung)/
                                      float(std::max(1,dur-sung)));
    return std::clamp(raw+std::sin(raw*6.2832f)*.03f,0.f,1.f);
}
// Beta11 continuous sweep: letters before fullBytes are complete
// (alpha 1); each partial letter carries its own fill alpha in
// (0,1), smootherstepped over a Music-Player-style window
// w=clamp(280/durMs,.24,.6) of the word fraction around the letter's
// weighted centre, so the frontier letter fades in instead of
// popping at full alpha (Beta10). Alpha is monotonic in time for
// every letter; at fraction 1 the whole word is in fullBytes.
struct SweepPartial{size_t begin=0,end=0;float alpha=0.f;};
struct SweepSpan{
    size_t fullBytes=0;
    std::vector<SweepPartial> partials;
};
inline SweepSpan sweepSpan(std::string_view line,
                           const std::vector<WordCue>& words,int positionMs){
    SweepSpan out;
    if(words.empty()){out.fullBytes=line.size();return out;}
    const size_t visible=revealedCount(words,positionMs);
    if(!visible)return out;
    if(visible>=words.size()&&positionMs>=words.back().endMs){
        out.fullBytes=line.size();return out;}
    // Token end boundaries, same alignment rules as revealedText.
    std::vector<size_t> ends=alignedTokenEnds(line,words);
    if(ends.size()!=words.size()){
        ends.clear();
        for(size_t i=0;i<line.size();){while(i<line.size()&&std::isspace((unsigned char)line[i]))++i;if(i==line.size())break;while(i<line.size()&&!std::isspace((unsigned char)line[i]))++i;ends.push_back(i);}
        if(ends.size()!=words.size()){
            out.fullBytes=revealedText(line,words,positionMs).size();
            return out;}
    }
    const size_t wi=visible-1;
    const size_t wordEnd=ends[wi];
    const size_t wordStart=wi?ends[wi-1]:0;
    // Weighted letter boundaries inside [wordStart,wordEnd).
    struct Letter{size_t begin,end;float weight;};
    std::vector<Letter> letters;float total=0.f;
    for(size_t i=wordStart;i<wordEnd;){
        size_t next=i;const uint32_t cp=tokenCodepoint(line,next);
        if(continuationMark(cp)){
            if(!letters.empty())letters.back().end=next;
            i=next;continue;}
        const float w=letterSingWeight(cp);
        letters.push_back({i,next,w});total+=w;i=next;
    }
    if(letters.empty()||total<=0.f){
        out.fullBytes=completeGlyphPrefix(line,wordStart);return out;}
    const float fraction=wordSweepFraction(words,wi,positionMs,
                                           letters.size());
    if(fraction>=1.f){
        out.fullBytes=completeGlyphPrefix(line,wordEnd);return out;}
    const int durMs=std::max(1,words[wi].endMs-words[wi].startMs);
    const float window=std::clamp(280.f/float(durMs),.24f,.6f);
    out.fullBytes=completeGlyphPrefix(line,wordStart);
    float acc=0.f;
    for(const auto& letter:letters){
        const float centre=(acc+letter.weight*.5f)/total;
        acc+=letter.weight;
        float x=std::clamp((fraction*(1.f+window)-centre)/window,0.f,1.f);
        x=x*x*x*(x*(x*6.f-15.f)+10.f); // smootherstep, as lyricLetter
        if(x>=.999f){
            out.fullBytes=completeGlyphPrefix(line,letter.end);
        }else if(x>.001f){
            out.partials.push_back({letter.begin,
                completeGlyphPrefix(line,letter.end),x});
        }
    }
    return out;
}
inline size_t sweepPrefixBytes(std::string_view line,
                               const std::vector<WordCue>& words,int positionMs){
    const SweepSpan span=sweepSpan(line,words,positionMs);
    return span.partials.empty()?span.fullBytes:span.partials.back().end;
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
