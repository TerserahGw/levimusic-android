#pragma once
#include "WordTiming.hpp"
#include "LyricsGlyphGroups.hpp"
#include <algorithm>
#include <span>
#include <string>
#include <string_view>
#include <vector>
namespace lm_world3d {
struct TimedGroup{int first=0;std::vector<std::string> tokens;std::string text;bool spaced=false;};
inline std::vector<TimedGroup> timedGroups(std::string_view text,std::span<const lm_timing::WordCue> words,int groupWords,bool phrase){
    if(words.size()<2)return {};
    // Beta5: no 32-token cliff. Long rap/syllable lines group more
    // tokens per panel (still <=4) instead of losing the explicit
    // word map for every token past 32.
    const bool onlyContinuations=groupWords<=1&&!phrase&&words.size()<=32;
    const std::vector<lm_timing::WordCue> cues(words.begin(),words.end());
    const auto ends=lm_timing::alignedTokenEnds(text,cues);
    if(ends.size()!=words.size())return {};
    const int needed=int((words.size()+31)/32);
    const int limit=std::clamp(std::max(phrase?std::max(groupWords,3):groupWords,needed),1,4);
    std::vector<TimedGroup> groups;size_t cursor=0;
    for(size_t i=0;i<ends.size();++i){
        if(ends[i]<=cursor||ends[i]>text.size())return {};
        const size_t begin=cursor;
        const auto raw=text.substr(cursor,ends[i]-cursor);cursor=ends[i];
        const size_t a=raw.find_first_not_of(" \t"),b=raw.find_last_not_of(" \t");
        if(a==raw.npos)return {};
        const std::string token(raw.substr(a,b-a+1));
        const bool spaced=a>0||(begin>0&&(text[begin-1]==' '||text[begin-1]=='\t'));
        const bool cjk=lm_lyrics_glyphs::containsEastAsian(token);
        const auto nonAscii=[](std::string_view s){return std::any_of(s.begin(),s.end(),[](unsigned char ch){return ch>=128;});};
        const bool sameScript=!groups.empty()&&lm_lyrics_glyphs::containsEastAsian(groups.back().tokens.front())==cjk&&nonAscii(groups.back().tokens.front())==nonAscii(token);
        // Mixed raster scales and contextual shaping stay in separate meshes.
        const auto latinLetter=[](unsigned char ch){return (ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z');};
        // Aligned timing may split a Latin word into syllables. Preserve its visual
        // spelling without dropping the independent per-token timestamps.
        const bool continuation=!groups.empty()&&!spaced&&begin>0&&a==0&&latinLetter(text[begin-1])&&latinLetter(token.front())&&
            !groups.back().spaced&&!cjk&&!nonAscii(token)&&!nonAscii(groups.back().text);
        const bool followedByContinuation=i+1<ends.size()&&cursor<text.size()&&cursor>0&&latinLetter(text[cursor-1])&&latinLetter(text[cursor]);
        const bool canJoin=(!followedByContinuation||continuation)&&!groups.empty()&&sameScript&&groups.back().tokens.size()<size_t(continuation?4:limit)&&(!onlyContinuations||continuation)&&
            lm_lyrics_glyphs::independentRun(token)&&lm_lyrics_glyphs::independentRun(groups.back().text)&&
            (continuation||!phrase||(words[i].startMs-words[i-1].endMs<260&&
                words[i].endMs-words[size_t(groups.back().first)].startMs<=2400&&
                lm_lyrics_glyphs::codePointCount(groups.back().text)+lm_lyrics_glyphs::codePointCount(token)+(spaced?1:0)<=size_t(cjk?12:30)))&&
            (continuation||!lm_lyrics_glyphs::phraseBoundary(groups.back().text))&&
            (groups.back().tokens.size()==1||groups.back().spaced==spaced);
        if(!canJoin)groups.push_back({int(i),{token},token,false});
        else{auto& g=groups.back();g.spaced=spaced;if(spaced)g.text+=' ';g.text+=token;g.tokens.push_back(token);}
    }
    if(onlyContinuations&&std::none_of(groups.begin(),groups.end(),[](const TimedGroup& g){return g.tokens.size()>1;}))return {};
    return groups;
}
}
