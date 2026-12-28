#include "../src/LyricsUniversalScale.hpp"
#include "../src/LyricsDistance.hpp"
#include <cassert>
#include <map>
int main(){
    using namespace lm_lyrics_scale;
    for(int p=1;p<=8;++p){assert(placement(p)==p);for(int v=0;v<3;++v){assert(selected(0,135,25,200,400,v)==135);assert((selected(1,135,25,200,400,v)==std::array<int,3>{25,200,400}[v]));}}
    assert(placement(0)==1&&placement(10)==10&&placement(99)==10);
    assert(bounded(-1)==25&&bounded(999)==400);
    assert(legacy(135,125)==168&&legacy(135,145)==195);
    std::map<std::string,std::string> fresh; migrate(fresh,true);assert(fresh.at("lyricScaleMode")=="0"&&fresh.at("lyricScaleAll")=="135");
    std::map<std::string,std::string> old{{"lyricGlobalScale","135"},{"lyricFontSize","125"},{"otherFontSize","145"},{"cineLyricSize","298"},{"lyricLayoutMode","0"}};
    migrate(old,false);assert(old.at("lyricScaleMode")=="1"&&old.at("lyricScaleFirst")=="168"&&old.at("lyricScaleBack")=="195"&&old.at("lyricScaleFront")=="195");assert(old.at("cineLyricSize")=="298"&&old.at("lyricLayoutMode")=="0");
    old["lyricScaleFront"]="400";migrate(old,false);assert(old.at("lyricScaleFront")=="400");
    LiveScale s;assert(s.update(0,100,16,true)==1.f);assert(s.update(0,200,16,false)==2.f);
    float v=s.update(1,400,16,false);assert(v>2.f&&v<4.f);for(int i=0;i<100;++i)v=s.update(1,400,16,false);assert(v==4.f);
    assert(s.update(1,25,16,false)==.25f);
    assert(ordinaryFactor(true,4.f)==1.f&&ordinaryFactor(false,4.f)==4.f);
    // Beta15 distance: Universal/Per Camera + lossless legacy migration.
    namespace dist=lm_lyrics_distance;
    for(int v=0;v<3;++v)assert(dist::selected(0,30,12,40,80,v)==30);
    assert(dist::selected(1,30,12,40,80,0)==12&&dist::selected(1,30,12,40,80,1)==40&&dist::selected(1,30,12,40,80,2)==80);
    assert(dist::bounded(0)==12&&dist::bounded(999)==80);
    std::map<std::string,std::string> dfresh;dist::migrate(dfresh,true);
    assert(dfresh.at("lyricDistanceMode")=="0"&&dfresh.at("lyricDistanceAll")=="28");
    std::map<std::string,std::string> dequal{{"lyricDistance","30"},{"otherDistance","30"}};
    dist::migrate(dequal,false);
    assert(dequal.at("lyricDistanceMode")=="0"&&dequal.at("lyricDistanceAll")=="30"&&dequal.at("lyricDistanceFront")=="30");
    std::map<std::string,std::string> ddiff{{"lyricDistance","22"},{"otherDistance","45"}};
    dist::migrate(ddiff,false);
    assert(ddiff.at("lyricDistanceMode")=="1"&&ddiff.at("lyricDistanceFirst")=="22"&&ddiff.at("lyricDistanceBack")=="45"&&ddiff.at("lyricDistanceFront")=="45");
    ddiff["lyricDistanceFront"]="60";dist::migrate(ddiff,false);
    assert(ddiff.at("lyricDistanceFront")=="60"); // idempotent, user value kept
    assert(spacingGain(.25f)==1.f&&spacingGain(1.f)==1.f&&spacingGain(2.f)>1.f&&spacingGain(4.f)==1.8f);
}
