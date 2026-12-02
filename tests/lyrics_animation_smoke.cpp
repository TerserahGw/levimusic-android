#include "../src/LyricsAnimation.hpp"
#include <cassert>
#include <cmath>
int main(){
    using namespace lm_lyrics_animation;
    assert(styleFromInt(-1)==Style::Classic);
    assert(styleFromInt(99)==Style::Cinematic);
    const auto classic=sample(Style::Classic,250,0,100,60,true);
    assert(classic.scale==1.f&&classic.lift==0.f&&classic.tilt==0.f&&classic.alpha==1.f);
    for(int s=0;s<=maxStyle;++s)for(int age=-100;age<=2000;age+=10){
        auto m=sample(styleFromInt(s),float(age),3,100,60,true);
        assert(std::isfinite(m.scale)&&std::isfinite(m.lift)&&std::isfinite(m.tilt));
        assert(m.scale>0.f&&m.alpha>=0.f&&m.alpha<=1.f);
    }
    auto editStart=sample(Style::Edit,0,0,100,60,true);
    auto editEnd=sample(Style::Edit,1000,0,100,60,true);
    assert(editStart.scale<1.f&&std::abs(editEnd.scale-1.f)<.001f);
    assert(sample(Style::Edit,100,0,200,60,true).alpha>sample(Style::Edit,100,0,50,60,true).alpha);
    assert(sample(Style::Cinematic,500,0,100,0,false).scale==1.f);
    assert(sample(Style::Cinematic,1000,0,100,60,false).tilt==0.f);
    assert(karaokeWeight(99,100,200)==0.f);
    assert(karaokeWeight(100,100,200)==1.f);
    assert(karaokeWeight(200,100,200)<1.f);
}
