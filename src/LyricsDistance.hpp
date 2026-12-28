#pragma once
// Beta15 3D lyric distance from the player: Universal (global) or
// Per Camera (first person / third person back / third person front),
// mirroring the Universal Scale contract. Values are tenths of a
// block. Migration adopts the legacy lyricDistance/otherDistance
// values losslessly: equal values become Universal, different values
// become Per Camera with back=front=legacy third-person distance.
#include <algorithm>
#include <array>
#include <string>
namespace lm_lyrics_distance {
inline constexpr std::array<const char*,5> keys{"lyricDistanceMode","lyricDistanceAll","lyricDistanceFirst","lyricDistanceBack","lyricDistanceFront"};
inline constexpr std::array<int,5> defaults{0,28,28,28,28};
inline constexpr int maximum=120;
inline int bounded(int value){return std::clamp(value,12,maximum);}
inline int parse(const std::string& text,int fallback){
    try{size_t n=0;int value=std::stoi(text,&n);return n==text.size()?value:fallback;}catch(...){return fallback;}
}
// view: 0 first, 1 third back, 2 third front.
inline int selected(int mode,int all,int first,int back,int front,int view){
    return bounded(mode==1?(view==1?back:view==2?front:first):all);
}
template<class Settings> inline void migrate(Settings& settings,bool fresh){
    auto read=[&](const char* key,int fallback){auto it=settings.find(key);return it==settings.end()?fallback:parse(it->second,fallback);};
    const int first=bounded(read("lyricDistance",28));
    const int third=bounded(read("otherDistance",28));
    const std::array<int,5> values=fresh?defaults:
        std::array<int,5>{first==third?0:1,first,first,third,third};
    for(size_t i=0;i<keys.size();++i){
        auto [it,inserted]=settings.try_emplace(keys[i],std::to_string(values[i]));(void)inserted;
        const int v=parse(it->second,values[i]);
        it->second=std::to_string(i==0?std::clamp(v,0,1):bounded(v));
    }
}
}
