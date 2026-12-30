#pragma once
#include <cstddef>
#include <map>
#include <string>
#include <string_view>
namespace lm_defaults {
// One authoritative profile for explicitly reset cinematic settings.
// Beta13: cineEnabled is the one deliberate exception at load time --
// Cinematic AFK defaults ON for untouched users (Beta8 intent, webui
// default true), so seedCamera() below seeds it "true" when absent,
// while this reset profile keeps "false" so an explicit camera-page
// reset still disarms the experimental camera instead of arming it.
inline constexpr const char* cameraProfile[][2]={
    {"cineEnabled","false"},
    {"cineDelay","60"},
    {"cineStyle","0"},
    {"cineSpeed","100"},
    {"cineSmoothing","85"},
    {"cineTransitionMs","1800"},
    {"cineDuration","60"},
    {"cineMusicOnly","true"},
    {"cineResume","true"},
    {"cineFade","true"},
    {"cineBars","true"},
    {"cineBarSize","9"},
    {"cineFadeMs","800"},
    {"cineRadius","40"},
    {"cineHeight","10"},
    {"cineRoll","true"},
    {"cineComposition","0"},
    {"cineLyrics","true"},
    {"cineLyricSize","298"},
    {"cineLyricAdaptive","true"},
    {"cineLyricTarget","5"},
    {"cineLyricLens","70"},
    {"cinePlacement","2"},
    {"cineWorldChance","75"},
    {"cineSpatialSpread","100"},
    {"cineComposeSmooth","85"},
    {"cineAware","true"},
    {"cineAudioAware","true"},
    {"cineSmartTiming","true"},
    {"cineDynamics","50"},
    {"cineDirector","true"},
    {"cineMoodStyle","0"},
    {"cinePredictBeat","true"},
    {"cineOrchestrate","true"},
    {"cineSmartType","true"},
    {"cineAdaptiveComposition","true"},
    {"cineTypography","true"},
    {"cineTypeFlyby","true"},
    {"cineTypeSpatial","true"},
    {"cineTypeMotion","65"},
    {"cineTypeProtect","true"},
    {"cineDynamicBars","true"},
    {"cineInstrumentDirector","true"},
    {"cineVisualSync","true"},
    {"cineFx","true"},
    {"cineFxScale","true"},
    {"cineFxIntensity","100"},
    {"cineInstrumentIntensity","100"},
    {"cineBeatMotion","35"},
    {"cineBeatDelay","0"},
    {"cineProcedural","true"},
    {"cineVariation","75"},
    {"cineRhythmRoll","20"},
    {"cineBassImpact","25"},
    {"cineBeatSway","20"},
    {"cineContinuity","true"},
    {"cinePredictAim","true"},
    {"cineManual","false"},
    {"cineEnvironmentAware","true"},
    {"cineRollStrength","25"},
    {"cineLetterLyrics","true"},
    {"cineLetterSize","100"},
    {"cineLetterRoman","75"},
    {"cineLetterKaraoke","true"},
    {"cineLetterOpacity","100"},
    {"cineLetterDuration","true"},
    {"cineBarBreath","false"},
    {"cineHideHud","false"},
    {"cineTrackTransition","true"},
    {"cineTrackDuration","3000"},
    {"cineTrackCover","100"},
    {"cineTrackAmbient","65"},
    {"cineTrackStyle","0"}
};
// 1.9.9 Beta2/Beta3 Special Environment global settings (internal contract).
// Numeric values (toggles are 1/0) so the settings router, backup and
// reset all share one representation. seedSpecialGlobals() is load-time
// try_emplace: existing installs gain the defaults, stored values win.
inline constexpr const char* specialGlobalProfile[][2]={
    {"specialAnchorMode","0"},
    {"specialFollowDistance","18"},
    {"specialFestivity","100"},
    {"specialGlowLuxury","100"},
    {"specialIntro","1"},
    {"specialChorusMoment","1"},
    {"specialFloorReflection","1"},
    {"specialCoverColor","1"},
    {"specialAnimSpeed","100"},
    {"specialDomain","1"},
    {"specialDomainRadius","100"},
    {"specialHeroDistance","100"},
    {"specialDomainRadiusUserSet","0"},
    {"specialHeroDistanceUserSet","0"},
    {"specialPerimeterWave","1"},
    {"specialFootsteps","1"}
};
// Beta6 migration for the per-quality domain/hero defaults. Runs
// before the profile seed so a pre-Beta6 stored value can be told
// apart from the seed: marker absent + stored value present and
// != "100" => explicit user choice (marker 1, value wins at every
// quality). Marker absent + value "100"/absent/invalid => untouched
// (marker 0, quality default applies). Caveat: a pre-Beta6 explicit
// 100 is indistinguishable from the old seeded 100 and becomes
// untouched; setting 100 again after Beta6 stores marker 1 and is
// then preserved exactly. Idempotent: a present marker never changes.
inline void migrateSpecialDomainDefaults(
    std::map<std::string,std::string>& settings){
    const char* pairs[][2]={{"specialDomainRadius",
                             "specialDomainRadiusUserSet"},
                            {"specialHeroDistance",
                             "specialHeroDistanceUserSet"}};
    for(const auto& pair:pairs){
        if(settings.count(pair[1]))continue;
        const auto it=settings.find(pair[0]);
        const bool userSet=it!=settings.end()&&it->second!="100"&&
            !it->second.empty()&&
            it->second.find_first_not_of("0123456789")==std::string::npos;
        settings.emplace(pair[1],userSet?"1":"0");
    }
}
inline void seedSpecialGlobals(std::map<std::string,std::string>& settings){
    migrateSpecialDomainDefaults(settings);
    for(const auto& row:specialGlobalProfile)settings.try_emplace(row[0],row[1]);
}
inline void seedCamera(std::map<std::string,std::string>& settings){
    // Load-time defaults only: try_emplace never overwrites a persisted
    // value, so an explicit saved cineEnabled=false stays off, while a
    // fresh/untouched install (key absent) gets Cinematic AFK on. This
    // must not seed the reset profile's cineEnabled=false first -- that
    // was the Beta8-Beta12 bug shadowing the later "true" seed.
    settings.try_emplace("cineEnabled","true");
    seedSpecialGlobals(settings);
    for(const auto& row:cameraProfile)
        if(std::string(row[0])!="cineEnabled")
            settings.try_emplace(row[0],row[1]);
}

// 1.9.10 Beta4: the gameplay camera beat (Beta2/Beta3) is removed
// entirely -- no gameplay camera motion in first/third person; the
// Cinematic AFK beat is unchanged. These three retired keys are
// purged on load and skipped by backup export/import so a Beta2/3
// install or backup can never resurrect them. This list is the only
// place the key strings remain in src/ + webui/.
inline bool isGameplayBeatKey(std::string_view key){
    return key=="cineGameplayBeat"||
           key=="cineGameplayBeatStrength"||
           key=="cineGameplayBeatReduced";
}
inline std::size_t purgeGameplayBeat(
    std::map<std::string,std::string>& settings){
    std::size_t removed=0;
    for(const char* key:{"cineGameplayBeat","cineGameplayBeatStrength",
                         "cineGameplayBeatReduced"})
        removed+=settings.erase(key);
    return removed;
}

// Historical Aurora (3) and original Capsule Highlight (4) share ID 3 now.
inline int capsuleStyle(int value){return value<0?0:value>3?3:value;}
inline void migrateHud(std::map<std::string,std::string>& settings){
    auto it=settings.find("hudKaraokeStyle");
    if(it!=settings.end()&&it->second=="4")it->second="3";
}
// Explicit allowlist: no endpoint, credentials, diagnostics or forced UI renderer.
// Existing configurations are never overwritten, including recovered backups.
inline void seedFresh(std::map<std::string,std::string>& settings){
    if(!settings.empty())return;
    static constexpr const char* profile[][2]={
        {"ambientAuroraEnabled","true"},
        {"ambientAuroraMode","0"},
    {"ambientDeepSpaceMode","0"},
    {"ambientMeteorMode","0"},
    {"ambientAstronomyMode","0"},
    {"ambientAstronomyTime","0"},
    {"ambientAstronomyLatitude","0"},
    {"ambientAstronomyLongitude","0"},
    {"ambientAstronomyLines","true"},
    {"ambientAstronomyLineThickness","100"},
    {"ambientAstronomyLineOpacity","62"},
    {"ambientAstronomyMilkyWay","true"},
    {"ambientAstronomyNames","false"},
    {"ambientAstronomyBrightness","100"},
    {"ambientRealAuroraIntensity","100"},
    {"ambientRealAuroraThickness","100"},
    {"ambientRealAuroraLength","100"},
    {"ambientRealAuroraWidth","100"},
    {"ambientRealAuroraSpeed","65"},
    {"ambientRealAuroraWave","100"},
    {"ambientRealAuroraRays","100"},
    {"ambientRealAuroraLayers","3"},
    {"ambientRealAuroraGlow","100"},
    {"ambientRealAuroraOpacity","75"},
    {"ambientRealAuroraColor","1"},
    {"ambientRealAuroraMusic","100"},
    {"ambientRealAuroraVolume","true"},
    {"ambientEnvironmentStable","true"},
    {"ambientMusicalTrails","false"},
    {"ambientTrailCount","3"},
    {"ambientTrailRadius","8"},
    {"ambientTrailLength","100"},
    {"ambientTrailSize","100"},
    {"ambientTrailSpeed","100"},
    {"ambientTrailIntensity","80"},
        {"ambientRealAuroraSeed","0"},
        {"ambientRealAuroraDistance","384"},
        {"ambientRealAuroraAltitude","150"},
        {"ambientRealAuroraHeight","70"},
        {"ambientRealAuroraDensity","75"},
        {"ambientAuroraAltitude","30"},
        {"ambientAuroraHeight","50"},
        {"ambientAuroraRadius","175"},
        {"ambientCelestialIntensity","100"},
        {"ambientColorMode","1"},
        {"ambientConstellation","true"},
        {"ambientConstellationHeight","30"},
        {"ambientEnvironment","true"},
        {"ambientFlightAura","false"},
        {"ambientGround","false"},
        {"ambientGroundOffset","-16"},
        {"holoEnabled","false"},
    {"holoStyle","1"},
    {"lyricExpressiveStyle","0"},
    {"lyricExpressiveStrength","65"},
    {"lyricExpressiveReactive","true"},
    {"lyricExpressiveWords","true"},
    {"holoResolution","0"},
    {"holoCinematicMode","0"},

    {"holoAlways","false"},
    {"holoIntro","true"},
    {"holoStay","false"},
    {"holoFacing","true"},
    {"holoSize","100"},
    {"holoDistance","40"},
    {"holoHeight","10"},
    {"holoOpacity","85"},
    {"holoGlow","65"},
    {"holoDuration","5"},
    {"holoReactive","true"},
    {"ambientGroundStyle","3"},
    {"ambientGroundLayers","3"},
    {"ambientGroundGlow","65"},
    {"ambientGroundFadeDistance","150"},
    {"ambientGroundPlacement","0"},
        {"ambientLivingWind","55"},
    {"ambientLivingAdaptive","true"},
    {"ambientFireflyIntensity","100"},
    {"ambientPetalIntensity","100"},
    {"ambientStardustIntensity","100"},
    {"ambientSpiritIntensity","100"},
    {"ambientSpiritLights","false"},
    {"ambientHaloMode","1"},
        {"ambientHaloLayers","3"},
        {"ambientHaloWidth","100"},
        {"ambientStreamMode","1"},
        {"ambientStreamLayers","3"},
        {"ambientStreamWidth","100"},
        {"ambientHalo","false"},
        {"ambientHaloHeight","25"},
        {"ambientHaloRadius","19"},
        {"ambientHaloSize","108"},
        {"ambientIntensity","100"},
        {"ambientMeteor","true"},
        {"ambientMeteorHeight","15"},
        {"ambientNebula","true"},
        {"ambientNebulaDepth","150"},
        {"ambientNebulaHeight","5"},
        {"ambientNebulaRadius","125"},
        {"ambientNebulaSize","299"},
        {"ambientReactive","true"},
        {"ambientReactivity","false"},
        {"ambientStream","false"},
        {"ambientStreamHeight","4"},
        {"ambientStyle","7"},
        {"animation","1"},
        {"audioSplit","true"},
        {"audioTrail","true"},
        {"compactUi","1"},
        {"crossfade","true"},
        {"embeddedMedia3","true"},
        {"eqBand0","4"},
        {"eqBand1","3"},
        {"eqBand2","1"},
        {"eqBand3","0"},
        {"eqBand4","-1"},
        {"eqBand5","0"},
        {"eqBand6","1"},
        {"eqBand7","2"},
        {"eqBand8","3"},
        {"eqBand9","3"},
        {"eqPreset","4"},
        {"firstPlacement","1"},
        {"hud","true"},
        {"hudCapsuleIntensity","100"},
        {"hudContextLyrics","true"},
        {"hudHighlightMs","49"},
        {"hudKaraokeStyle","3"},
        {"hudLyricAlign","1"},
        {"hudLyricBackdrop","0"},
        {"hudLyricColor","0"},
        {"hudLyricFree","true"},
        {"hudLyricMaxChars","100"},
        {"hudLyricMotion","0"},
        {"hudLyricOpacity","85"},
        {"hudLyricPadding","85"},
        {"hudLyricPosition","2"},
        {"hudLyricReadingGap","85"},
        {"hudLyrics","1"},
        {"hudLyricSize","68"},
        {"hudLyricX","50"},
        {"hudLyricY","10"},
        {"hudSize","75"},
        {"hudTheme","1"},
        {"hudX","0"},
        {"hudY","100"},
        {"immersiveMode","0"},
        {"immersiveSound","true"},
        {"keyOpen","139"},
        {"lyricAnimationStyle","1"},
        {"lyricBeats","true"},
        {"lyricDistance","28"},
        {"lyricEnding","true"},
        {"lyricEndingStyle","3"},
        {"lyricEnvironment","true"},
        {"lyricFlightPreset","0"},
        {"lyricFlightStabilizer","100"},
        {"lyricFocusMode","2"},
        {"lyricFontSize","125"},
        {"lyricFxColorMode","2"},
        {"lyricFxDirection","0"},
        {"lyricFxGlow","true"},
        {"lyricFxParticles","true"},
        {"lyricFxSplit","false"},
        {"lyricFxTrail","false"},
        {"lyricGlobalScale","135"},
        {"lyricInstrumentStyle","8"},
        {"lyricIntensityPreset","5"},{"lyricSkyDarkness","0"},{"lyricHoppingNote","true"},
        {"lyricIntro","true"},
        {"lyricIntroSeconds","3"},
        {"lyricIntroStyle","0"},
        {"lyricLayoutMode","6"},
        {"lyricMotionStrength","60"},
        {"lyricSpacing","25"},
        {"lyricsPreset","1"},
        {"lyricTrackingMode","4"},
        {"lyricTrackingSmoothness","100"},
        {"lyricTrailFollow","true"},
        {"lyricTypography","0"},
        {"lyricV2Echo","true"},
        {"lyricV2Exit","3"},
        {"lyricV2Glitch","true"},
        {"lyricV2Glow","true"},
        {"lyricV2Idle","2"},
        {"lyricV2Motion","true"},
        {"lyricV2Next","false"},
        {"lyricV2Persistent","true"},
        {"lyricV2Phrase","true"},
        {"lyricV2Radius","25"},
        {"lyricV4Style","3"},
        {"lyricVerticalRange","8"},
        {"normalization","true"},
        {"otherArcSpread","330"},
        {"otherDistance","28"},
        {"otherFontSize","145"},
        {"otherPlacement","2"},
        {"otherVerticalRange","8"},
        {"settingsAdvancedMode","true"},
        {"uiLanguage","0"},
        {"worldFont","1"},
        {"specialAnchorMode","0"},
        {"specialFollowDistance","18"},
        {"specialFestivity","100"},
        {"specialGlowLuxury","100"},
        {"specialIntro","1"},
        {"specialChorusMoment","1"},
        {"specialFloorReflection","1"},
        {"specialCoverColor","1"},
        {"specialAnimSpeed","100"},
        {"specialDomain","1"},
        {"specialDomainRadius","100"},
        {"specialHeroDistance","100"},
        {"specialDomainRadiusUserSet","0"},
        {"specialHeroDistanceUserSet","0"},
        {"specialPerimeterWave","1"},
        {"specialFootsteps","1"},
    };
    for(const auto& row:profile)settings.emplace(row[0],row[1]);
}
}
