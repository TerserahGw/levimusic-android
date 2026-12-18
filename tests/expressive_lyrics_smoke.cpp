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
    assert(resolutionGrid(0)==48&&resolutionGrid(1)==72&&resolutionGrid(2)==96&&resolutionGrid(3)==144);
    assert(size_t(resolutionGrid(3)*resolutionGrid(3)+9600+spectrumBars(3,3)+32)<quadBudget);
    // One solid row becomes one run, without altering the 144x144 grid.
    std::vector<unsigned char> solid(192*192*4,255);
    const auto hi=coverLevel(solid,192,3);
    assert(hi.grid==144&&hi.pixels.size()==20736&&hi.runs.size()==1);
    for(const auto& r:hi.runs)assert(r.length==144&&r.height==144&&r.argb==0xffffffff);
    std::vector<unsigned char> transparent(192*192*4,0);
    assert(coverLevel(transparent,192,3).runs.empty());
    assert(coverLevel(transparent,0,0).grid==0);
    // A transparent black sample does not darken neighboring red ink.
    for(size_t i=0;i<192*192;i+=2){transparent[4*i]=255;transparent[4*i+3]=255;}
    const auto low=coverLevel(transparent,192,0);
    assert((low.pixels[0]&0xffffff)==0xff0000&&(low.pixels[0]>>24)==128);
    assert(blendArgb(0,0xffff0000,.5f)==0x80ff0000);
    // Reconstruct merged rectangles exactly, including transparency and LOD.
    for(size_t i=0;i<solid.size();i+=4){solid[i]=uint8_t(i/4%251);solid[i+3]=uint8_t(i/4%256);}
    const auto patterned=coverLevel(solid,192,3);
    auto verify=[](const CoverLevel& l){
        std::vector<uint32_t> reconstructed(l.pixels.size());
        for(const auto& r:l.runs)for(int y=r.y;y<r.y+r.height;++y)for(int x=r.x;x<r.x+r.length;++x){
            const size_t i=size_t(y)*l.grid+x;assert(i<reconstructed.size()&&reconstructed[i]==0);reconstructed[i]=r.argb;
        }
        for(size_t i=0;i<l.pixels.size();++i)assert(reconstructed[i]==((l.pixels[i]>>24)?l.pixels[i]:0));
    };
    verify(patterned);
    BlendedCover bcache;const auto& middle=bcache.get(low,patterned,0,3,.5f);verify(middle);
    assert(&bcache.get(low,patterned,0,3,.51f)==&middle);
    assert(&bcache.get(low,patterned,0,3,1.f)==&patterned);
    assert(lyra_expressive::timingWindow(400,0,100)==35.f&&lyra_expressive::timingWindow(100,0,500)==100.f);
    assert(blendArgb(0xffff0000,0xff0000ff,1.f)==0xff0000ff);
    CoverBlend blend;blend.update(0,.016f);assert(blend.mix==1.f);
    blend.update(3,.016f);assert(blend.previous==0&&blend.level==3&&blend.mix<1.f);
    blend.update(3,.2f);assert(blend.mix==1.f);
    blend.update(0,.016f);assert(blend.level==0&&blend.previous==3);
    const auto motion=lyra_expressive::approach({},sample(5,0,0,1,1,1,1,1,1),16,95);
    assert(motion.scale>1.f&&motion.scale<1.15f);
    assert(lyra_expressive::approach(motion,{},16,220).scale<motion.scale);
    Detail d;assert(d.update(3,.1f)==3);assert(d.update(0,.1f)==0);
    for(int i=0;i<5;++i)assert(d.update(3,.2f)==0);
    assert(d.update(3,.2f)==1);
}
