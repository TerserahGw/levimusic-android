// Beta12 native Ultra: gating, envelope, guard order and budgets.
// Pure helpers only; rendering lives in LeviMusic.cpp / WorldLyrics3D.hpp.
#include "../src/UltraVisuals.hpp"
#include "../src/HudThemeGlow.hpp"
#include "../src/LyraVisualQuality.hpp"
#include "../src/LyricsEffects.hpp"
#include "../src/NewEnvironments.hpp"
#include <cassert>
#include <cmath>
using namespace lyra_ultra;
static bool near(float a,float b,float eps=1e-4f){return std::abs(a-b)<=eps;}
int main(){
    // --- Gating: only globalVisualQuality==4 (Ultra) enables anything.
    // Custom (3) with maxed sub-settings must NOT become Ultra.
    for(int q=-1;q<=5;++q)assert(enabled(q)==(q==4));
    lyra_quality::Settings s;
    assert(lyra_quality::select(s,4)&&enabled(lyra_quality::mode(s)));
    assert(lyra_quality::edit(s,1,4)&&lyra_quality::edit(s,2,3));
    assert(lyra_quality::mode(s)==3&&!enabled(lyra_quality::mode(s)));
    assert(lyra_quality::select(s,2)&&!enabled(lyra_quality::mode(s)));

    // --- Beta13 per-theme HUD glow: Minimal exactly 0 at every quality
    // (strength is quality-independent), Glass/Neon/Sunset carry the
    // glow, Classic/Vinyl/Lyrics/Bar subdued.
    assert(lm_hud::glowStrength(1)==0.f);
    for(int q=-1;q<=5;++q)assert(lm_hud::glowStrength(1)*(enabled(q)?1.f:0.f)==0.f);
    assert(near(lm_hud::glowStrength(0),.30f)&&near(lm_hud::glowStrength(2),.85f));
    assert(near(lm_hud::glowStrength(3),.25f)&&near(lm_hud::glowStrength(4),.25f));
    assert(near(lm_hud::glowStrength(5),.30f)&&near(lm_hud::glowStrength(6),1.f));
    assert(near(lm_hud::glowStrength(7),.90f));
    for(int t:{0,3,4,5})assert(lm_hud::glowStrength(t)>0.f&&lm_hud::glowStrength(t)<=.30f);
    for(int t:{2,6,7})assert(lm_hud::glowStrength(t)>=.85f);
    assert(lm_hud::glowStrength(-3)==lm_hud::glowStrength(0));
    assert(lm_hud::glowStrength(99)==lm_hud::glowStrength(7));

    // --- Spring enter/exit: exact end states, one bounded overshoot.
    assert(near(spring(0.f),0.f)&&near(spring(1.f),1.f)&&near(spring(2.f),1.f));
    float peak=0.f;for(float t=0;t<=1.f;t+=.01f)peak=std::max(peak,spring(t));
    assert(peak>1.f&&peak<=1.12f);
    assert(spring(.5f)>.8f); // fast attack, gentle settle

    // --- Envelope: fast attack, slow release, slew-limited (no flicker).
    Envelope env;
    float prev=0.f;
    for(int i=0;i<60;++i){const float v=env.step(1.f,1.f/60.f);assert(v>=prev&&v-prev<=5.f/60.f+1e-5f);prev=v;}
    assert(env.value>.95f);
    Envelope spike;spike.step(1.f,1.f/60.f);
    assert(spike.value<=5.f/60.f+1e-5f); // one frame cannot flash
    const float before=env.value;
    env.step(0.f,1.f/60.f);assert(env.value<before&&env.value>before-.05f);
    for(int i=0;i<240;++i)env.step(0.f,1.f/60.f);
    assert(env.value<.02f);
    Envelope nan;assert(nan.step(std::nanf(""),std::nanf(""))==0.f);

    // --- Shimmer / flip / slide / word glow curves.
    assert(near(shimmerCenter(0.f),0.f)&&shimmerCenter(10.f)>=0.f&&shimmerCenter(10.f)<1.f);
    assert(shimmerAlpha(.5f,.5f)>shimmerAlpha(.5f,.9f));
    assert(near(flipScale(0.f),1.f)&&near(flipScale(1.f),1.f));
    assert(flipScale(.5f)<=.13f&&flipScale(.25f)>.6f);
    assert(near(slideOffset(1.f,18.f),0.f)&&near(slideOffset(0.f,18.f),18.f));
    assert(wordGlow(0.f)==0.f&&wordGlow(1.f)==1.f&&wordGlow(.5f)>.4f&&wordGlow(.5f)<.6f);

    // --- Karaoke / morph / breathing bounds.
    assert(karaokeRise(0.f)==0.f&&karaokeScale(0.f)==1.f&&karaokeGlow(0.f)==1.f);
    assert(karaokeRise(1.f)>2.f&&karaokeScale(1.f)>1.09f&&karaokeGlow(1.f)>1.8f);
    assert(morphScale(false,0.f)<1.f&&near(morphScale(false,1.f),1.f));
    assert(near(morphScale(true,0.f),1.f)&&morphScale(true,1.f)<.95f);
    assert(blurStretch(false,1.f)==1.f&&blurStretch(true,1.f)>2.f);
    for(float t=0;t<10.f;t+=.37f){
        const float b=bassBreath(1.f,t);assert(b>=1.f&&b<=1.04f);
        assert(near(bassBreath(0.f,t),1.f));
    }
    // Bass breathing uses the Beta11-style envelope: step response is
    // smooth, never a one-frame jump.
    lyra_newenv::Envelope bass;
    assert(bass.step(1.f,1.f/60.f)<.25f);

    // --- Guard order: particles/blur first, lyric raster last.
    const Guard off=guard(false,0,16.7f);
    assert(off.particleScale==1.f&&off.blurLayers==0&&off.fogLayers==0&&!off.companion);
    const Guard full=guard(true,0,16.7f);
    assert(full.particleScale==1.5f&&full.blurLayers==3&&full.fogLayers==1&&full.companion&&full.raster==3);
    const Guard mid=guard(true,1,16.7f);
    assert(mid.particleScale<full.particleScale&&mid.blurLayers<full.blurLayers&&mid.raster==2);
    const Guard hard=guard(true,2,16.7f);
    assert(hard.particleScale==1.f&&hard.blurLayers==1&&hard.fogLayers==0&&!hard.companion);
    assert(hard.raster==1); // lyric quality steps down last, never to 0
    assert(guard(true,0,50.f).particleScale==1.f);   // frame time alone trips it
    assert(guard(true,0,35.f).blurLayers==2);
    assert(rasterTier(0)==3&&rasterTier(1)==2&&rasterTier(2)==1);

    // --- Budgets: Ultra raises counts, caps and below-Ultra unchanged.
    assert(envParticleWant(96,false,full,160)==96);
    assert(envParticleWant(96,true,full,160)==144);
    assert(envParticleWant(150,true,full,160)==160);
    assert(envParticleWant(96,true,hard,160)==96);
    assert(envParticleWant(0,true,full,160)==0);
    assert(ambientParticleWant(560,false,full,760)==560);
    assert(ambientParticleWant(560,true,full,760)==756);
    assert(ambientParticleWant(560,true,hard,760)==560);
    assert(ambientParticleWant(560,true,mid,760)>560);
    assert(ambientParticleWant(560,true,mid,760)<756);
    // Real environment counts stay inside the 160-slot array at Ultra.
    for(int e=0;e<lyra_newenv::kCount;++e)
        assert(envParticleWant(lyra_newenv::particleCount(e,3),true,full,160)<=160);

    // --- Depth layers / ring / colour gains.
    assert(depthLayer(0)==0&&depthLayer(1)==1&&depthLayer(2)==2&&depthLayer(3)==0);
    assert(layerScale(0)>layerScale(1)&&layerScale(1)>layerScale(2));
    assert(layerAlpha(0)>layerAlpha(1)&&layerAlpha(1)>layerAlpha(2));
    assert(layerDepth(0)<0.f&&layerDepth(2)>0.f);
    assert(ringGain(false)==1.f&&ringGain(true)>1.f);
    assert(colorGain(false)==1.f&&colorGain(true)>1.f);

    // --- FX plan: Ultra layers reserve after base passes and are the
    // first dropped when room is tight; below-Ultra masks are unchanged.
    using namespace lm_lyrics_fx;
    const unsigned ultraMask=Glow|Halo|UltraGlow|Shadow|Trail|TrailEcho;
    const Plan roomy=plan(ultraMask,100,100,30,100000);
    assert(roomy.mask==ultraMask&&roomy.particles==30);
    const Plan tight=plan(ultraMask,100,100,30,250);
    assert(tight.mask&Glow);            // base glow survives
    assert(!(tight.mask&TrailEcho));    // companion layer dropped first
    const Plan base=plan(Glow|Trail,100,100,10,100000);
    assert(base.mask==(Glow|Trail)&&base.quads==210);
    assert(passCost(ultraMask)==6&&passCost(Glow|Halo)==2);
    return 0;
}
