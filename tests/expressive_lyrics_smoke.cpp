#include "../src/ExpressiveLyrics.hpp"
#include "../src/WorldMusicExperience.hpp"
#include <cassert>
#include <limits>
int main(){
    using namespace lyra_expressive;
    const auto legacy=sample(0,100,0,1,1,1,1,1,1);
    assert(legacy.scale==1&&legacy.lift==0&&legacy.tilt==0);
    for(int style=1;style<=5;++style){
        for(int i=0;i<1000;++i){
            const auto p=sample(style,float(i*12),i%20,.8f,.7f,.2f,1.f,1.f,1.f);
            assert(p.scale>=.9f&&p.scale<=1.16f&&std::abs(p.lift)<=.13f&&std::abs(p.tilt)<=.02f);
            const auto frozen=sample(style,float(i),i,1,1,1,1,1,0);
            assert(frozen.scale==1&&frozen.lift==0&&frozen.tilt==0);
        }
    }
    assert(wordWeight(0,100,200)==0&&wordWeight(150,100,200)>.49f&&wordWeight(250,100,200)==1);
    assert(wordScale(1,1,1)>1&&wordScale(1,1,0)==1);
    using namespace lyra_world_music;
    assert(resolutionTier(0,3,4,0)==0&&resolutionTier(1,0,4,0)==1);
    assert(resolutionTier(2,0,1,0)==2&&resolutionTier(4,0,1,0)==3);
    assert(resolutionTier(3,1,0,0)==1&&resolutionTier(3,0,4,0)==3);
    assert(resolutionTier(4,0,0,2)==1);
    assert(resolutionGrid(0)==24&&resolutionGrid(1)==36&&resolutionGrid(2)==48&&resolutionGrid(3)==72);
    assert(resolutionGrid(3)*resolutionGrid(3)+2400+spectrumBars(3,3)+32<8192);
    Detail d;assert(d.update(3,.1f)==3);assert(d.update(0,.1f)==0);
    for(int i=0;i<5;++i)assert(d.update(3,.2f)==0);
    assert(d.update(3,.2f)==1);
}
