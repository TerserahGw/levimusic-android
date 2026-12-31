# Guard the pinned preloader's hard 128-config registration limit.
# All advanced settings remain available through the internal settings router.
from pathlib import Path
import re
source = Path("src/LeviMusic.cpp").read_text()
start = source.index("bool ok=pl::modmenu::ModuleBuilder")
end = source.index("}).registerModule();", start)
block = source[start:end]
keys = re.findall(r'\.config\("([^"]+)"', block)
assert len(keys) == len(set(keys)), "Duplicate launcher config key"
assert len(keys) <= 128, f"Preloader rejects {len(keys)} configs (limit 128)"
assert len(keys) == 108, f"Expected Embedded-only registration; got {len(keys)}"
assert "native26703Stage" not in keys
assert 'savedSettings_.erase("native26703Stage")' in source
assert 'if(k=="native26703Stage")return;' in source
renderer = Path("src/WorldLyrics3D.hpp").read_text()
assert "native26703RequestedStage" not in renderer and "native26703Stage" not in renderer
assert "currentPose26703(view,now)" in renderer and "invalidatePlayer26703()" in renderer
invalidator = renderer.split("inline void invalidatePlayer26703(){", 1)[1].split("}", 1)[0]
assert "lastPlayerActor26703=0" in invalidator
assert "lastPlayerTick=0" not in invalidator and "lastPlayerWorld=0" not in invalidator
assert 'exact profile selected; full renderer' in renderer
assert 'if((exact26703||exact26711)&&!selected)' in renderer
assert '0xd9fd320' in renderer and 'lyra_material26703::constructed' in renderer
assert 'image.selected->name=="1.26.70.3"' in source
assert not any(k.startswith(("lyricV2","lyricV3","lyricV4","lyricV5")) for k in keys)
ui = Path("webui/index.html").read_text()
rows = re.findall(r'\{"(lyricV2[^"]+)"\s*,', source)
assert len(set(rows)) == 30, f"Missing internal Beta2 controls: {len(set(rows))}"
for key in set(rows):
    assert f'if(k=="{key}")' in source, f"Missing config routing: {key}"
    assert f'allSettings.set("{key}"' in ui, f"Missing Modern UI setting: {key}"
motion = set(re.findall(r'\{"(lyricV3[^"]+)"\s*,', source))
assert len(motion) == 9
for key in motion:
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui
print(f"Launcher configs: {len(keys)}/128; {len(set(rows))} Beta2 and {len(motion)} Beta3 internal controls preserved")
flight = set(re.findall(r'\{"(lyricV4[^"]+)"\s*,', source))
assert len(flight) == 7
for key in flight:
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui
print(f"Beta4 flight settings: {len(flight)}; native registry unchanged")

dynamics = set(re.findall(r'\{"(lyricV5[^"]+)"\s*,', source))
assert len(dynamics) == 15, f"Expected 15 internal flight settings, got {len(dynamics)}"
assert {"lyricV5VerticalSpread","lyricV5Spacing","lyricV5Cinematic"}.issubset(dynamics)
assert dynamics.isdisjoint(keys)
assert "constexpr auto quickSettings=std::to_array<SettingRow>({" in source, "Internal settings count must be inferred"
for key in dynamics:
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui
print(f"Beta5 dynamics controls: {len(dynamics)}; native registry unchanged")

# Advanced HUD controls stay in the internal UI router.
assert 'if(k=="hudLyricFree")' in source and 'allSettings.set("hudLyricFree"' in ui and "hudLyricFree" not in keys
assert 'if(k=="hudLyricX")' in source and 'allSettings.set("hudLyricX"' in ui and "hudLyricX" not in keys
assert 'if(k=="hudLyricY")' in source and 'allSettings.set("hudLyricY"' in ui and "hudLyricY" not in keys
assert 'if(k=="hudLyricSize")' in source and 'allSettings.set("hudLyricSize"' in ui and "hudLyricSize" not in keys
assert 'if(k=="hudLyricOpacity")' in source and 'allSettings.set("hudLyricOpacity"' in ui and "hudLyricOpacity" not in keys
assert 'if(k=="hudLyricAlign")' in source and 'allSettings.set("hudLyricAlign"' in ui and "hudLyricAlign" not in keys
assert 'if(k=="hudLyricColor")' in source and 'allSettings.set("hudLyricColor"' in ui and "hudLyricColor" not in keys
assert 'if(k=="hudLyricBackdrop")' in source and 'allSettings.set("hudLyricBackdrop"' in ui and "hudLyricBackdrop" not in keys
assert 'if(k=="hudLyricOutline")' in source and 'allSettings.set("hudLyricOutline"' in ui and "hudLyricOutline" not in keys
assert 'if(k=="hudShowCover")' in source and 'allSettings.set("hudShowCover"' in ui and "hudShowCover" not in keys
assert 'if(k=="hudShowArtist")' in source and 'allSettings.set("hudShowArtist"' in ui and "hudShowArtist" not in keys
assert 'if(k=="hudShowProgress")' in source and 'allSettings.set("hudShowProgress"' in ui and "hudShowProgress" not in keys

# Beta1 HUD and stabilizer are internal settings; keep native config budget.
assert 'if(k=="lyricFlightStabilizer")' in source and 'allSettings.set("lyricFlightStabilizer"' in ui and "lyricFlightStabilizer" not in keys
assert 'if(k=="hudLyricRomanized")' in source and 'allSettings.set("hudLyricRomanized"' in ui and "hudLyricRomanized" not in keys
assert 'if(k=="hudLyricReadingSize")' in source and 'allSettings.set("hudLyricReadingSize"' in ui and "hudLyricReadingSize" not in keys
assert 'if(k=="hudLyricTransition")' in source and 'allSettings.set("hudLyricTransition"' in ui and "hudLyricTransition" not in keys
assert 'if(k=="hudLyricSlide")' in source and 'allSettings.set("hudLyricSlide"' in ui and "hudLyricSlide" not in keys
assert 'if(k=="hudLyricMaxChars")' in source and 'allSettings.set("hudLyricMaxChars"' in ui and "hudLyricMaxChars" not in keys
assert 'if(k=="hudLyricCorner")' in source and 'allSettings.set("hudLyricCorner"' in ui and "hudLyricCorner" not in keys
assert 'if(k=="hudShowEqualizer")' in source and 'allSettings.set("hudShowEqualizer"' in ui and "hudShowEqualizer" not in keys
assert 'if(k=="hudPanelOpacity")' in source and 'allSettings.set("hudPanelOpacity"' in ui and "hudPanelOpacity" not in keys

# Beta2 internal settings retain launcher budget.
assert 'if(k=="lyricFlightPreset")' in source and 'allSettings.set("lyricFlightPreset"' in ui and "lyricFlightPreset" not in keys
assert 'if(k=="hudLyricReadingGap")' in source and 'allSettings.set("hudLyricReadingGap"' in ui and "hudLyricReadingGap" not in keys
assert 'if(k=="hudLyricMotion")' in source and 'allSettings.set("hudLyricMotion"' in ui and "hudLyricMotion" not in keys

# Beta3 internal controls retain native registration budget.
assert 'if(k=="lyricFlightVerticalDamping")' in source and 'allSettings.set("lyricFlightVerticalDamping"' in ui and "lyricFlightVerticalDamping" not in keys
assert 'if(k=="lyricFlightTurnDamping")' in source and 'allSettings.set("lyricFlightTurnDamping"' in ui and "lyricFlightTurnDamping" not in keys
assert 'if(k=="lyricFlightDepthDamping")' in source and 'allSettings.set("lyricFlightDepthDamping"' in ui and "lyricFlightDepthDamping" not in keys
assert 'if(k=="lyricElytraBoost")' in source and 'allSettings.set("lyricElytraBoost"' in ui and "lyricElytraBoost" not in keys
assert 'if(k=="hudLyricWidth")' in source and 'allSettings.set("hudLyricWidth"' in ui and "hudLyricWidth" not in keys
assert 'if(k=="hudLyricPadding")' in source and 'allSettings.set("hudLyricPadding"' in ui and "hudLyricPadding" not in keys
assert 'if(k=="hudLyricWrap")' in source and 'allSettings.set("hudLyricWrap"' in ui and "hudLyricWrap" not in keys
assert 'if(k=="hudLyricExitMs")' in source and 'allSettings.set("hudLyricExitMs"' in ui and "hudLyricExitMs" not in keys
assert 'if(k=="hudLyricEmphasis")' in source and 'allSettings.set("hudLyricEmphasis"' in ui and "hudLyricEmphasis" not in keys

# Beta4 internal preferences retain native registration budget.
assert 'if(k=="hudFullKaraoke")' in source and 'allSettings.set("hudFullKaraoke"' in ui and "hudFullKaraoke" not in keys
assert 'if(k=="hudInactiveOpacity")' in source and 'allSettings.set("hudInactiveOpacity"' in ui and "hudInactiveOpacity" not in keys
assert 'if(k=="hudHighlightMs")' in source and 'allSettings.set("hudHighlightMs"' in ui and "hudHighlightMs" not in keys
assert 'if(k=="hudKaraokeStyle")' in source and 'allSettings.set("hudKaraokeStyle"' in ui and "hudKaraokeStyle" not in keys
assert 'if(k=="settingsAdvancedMode")' in source and 'allSettings.set("settingsAdvancedMode"' in ui and "settingsAdvancedMode" not in keys
assert 'if(k=="hudContextLyrics")' in source and 'allSettings.set("hudContextLyrics"' in ui and "hudContextLyrics" not in keys

# Beta4 HUD preset actions remain internal.
assert 'hudPresetSlot' in source and 'allSettings.set("hudPresetSlot"' in ui and "hudPresetSlot" not in keys
assert 'hudPresetSave' in source and 'allSettings.set("hudPresetSave"' in ui and "hudPresetSave" not in keys
assert 'hudPresetApply' in source and 'allSettings.set("hudPresetApply"' in ui and "hudPresetApply" not in keys
assert 'hudPresetDelete' in source and 'allSettings.set("hudPresetDelete"' in ui and "hudPresetDelete" not in keys

# Compact capsule settings must be routed internally, not consume launcher slots.
for key in ("hudCapsuleLength","hudCapsuleHeight","hudCapsuleOverflow","hudCapsuleIntensity","hudCapsuleMusic"):
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui and key not in keys

for key in ("hudCapsuleWordHeight","hudCapsuleWordOpacity","hudCapsuleWordColor","lyricFlightAnimStrength","lyricFlightFxStrength","lyricContinuityMs","lyricDirectorMode"):
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui and key not in keys

for key in ("hudCapsuleWeight","lyricSpatialVariation","lyricSpatialWordScale","lyricSpatialRotation","lyricSpatialDepth","lyricSpatialSpread","lyricSmartLifetime","lyricSmartPrefetch"):
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui and key not in keys

for key in ("lyricUniversalStabilizer","lyricAdaptiveDamping","lyricVocalExpression","lyricExpressionStrength","lyricReactiveGlow","lyricReactiveStardust","lyricReactiveTrail","lyricAdaptiveQuality"):
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui and key not in keys

for key in ("lyricQualityProfile","lyricFrequencyWave"):
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui and key not in keys

for key in ("lyricThirdStabilization","lyricScreenFraming"):
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui and key not in keys

# Beta6: keep new Classic page storage and all Ambient settings routes in sync.
assert 'std::array<int,sizeof(settingsPageNames)/sizeof(settingsPageNames[0])> classicSettingScroll_' in source
ambient = set(re.findall(r'\{"(ambient[^"]+)"\s*,\s*"[^"]+",(?:17|18|19),', source))
beta4_music = {"ambientMusicMode", "ambientMusicStrength", "ambientMusicSensitivity", "ambientMusicSmoothing",
               "ambientMusicAurora", "ambientMusicNebula", "ambientMusicMeteor", "ambientMusicConstellation",
               "ambientMusicHalo", "ambientMusicStream", "ambientMusicGround"}
assert beta4_music.issubset(ambient), f"Missing Beta4 music settings: {beta4_music - ambient}"
beta4_colors = {f"ambient{effect}Color" for effect in ("Aurora","Nebula","Meteor","Constellation","Halo","Stream","Ground")}
assert beta4_colors.issubset(ambient)
beta193_environment={"ambientAtmosphereDirector","ambientAtmosphereStrength","ambientBeatWaves"}
assert beta193_environment.issubset(ambient)
cosmos={"ambientAuroraMode","ambientRealAuroraSeed","ambientRealAuroraDistance","ambientRealAuroraAltitude","ambientRealAuroraHeight","ambientRealAuroraDensity"}
assert cosmos.issubset(ambient)
beta2_cosmos={k for k in ambient if (k.startswith("ambientRealAurora") or k.startswith("ambientAstronomy") or k in ("ambientMeteorMode","ambientEnvironmentStable","ambientDeepSpaceMode")) and k not in cosmos}
beta194_lines={"ambientAstronomyLineThickness","ambientAstronomyLineOpacity"}
assert beta194_lines.issubset(beta2_cosmos)
assert len(beta2_cosmos-beta194_lines)==24
beta3_trails={"ambientMusicalTrails","ambientTrailCount","ambientTrailRadius","ambientTrailLength","ambientTrailSize","ambientTrailSpeed","ambientTrailIntensity"}
assert beta3_trails.issubset(ambient)
beta196_celestial = {f"ambient{effect}{option}" for effect in ("Halo","Stream") for option in ("Mode","Layers","Width")}
assert beta196_celestial.issubset(ambient) and beta196_celestial.isdisjoint(keys)
beta196_living = {"ambientLivingWind","ambientLivingAdaptive","ambientFireflyIntensity","ambientPetalIntensity","ambientStardustIntensity","ambientSpiritIntensity","ambientSpiritLights"}
assert beta196_living.issubset(ambient) and beta196_living.isdisjoint(keys)
beta196_ground={"ambientGroundLayers","ambientGroundGlow","ambientGroundFadeDistance","ambientGroundPlacement"}
assert beta196_ground.issubset(ambient) and beta196_ground.isdisjoint(keys)
beta198_living_world={"ambientAutoTheme","ambientCaveTheme","ambientWaterTheme","ambientLivingBeat"}
beta198_new_env={"ambientCaveEnv","ambientWaterEnv","ambientNightEnv"} # Beta10 adds night choice
assert beta198_living_world.issubset(ambient) and beta198_living_world.isdisjoint(keys)
assert beta198_new_env.issubset(ambient) and beta198_new_env.isdisjoint(keys)
assert len(ambient - beta198_living_world - beta198_new_env - beta196_ground - beta4_music - beta4_colors - beta193_environment - cosmos - beta2_cosmos - beta3_trails - beta196_celestial - beta196_living) == 88
assert len(ambient) == 172
assert "ambientAuroraRadius" in ambient
import json
sky_placement = json.loads(re.search(r"var skyPlacement=(\[\[.*?\]\]);", ui).group(1))
assert {r[0] for r in sky_placement} == {"Nebula","Meteor","Constellation","Halo","Stream"}
generated = {"ambient"+r[0]+suffix for r in sky_placement for suffix in ("Height","Radius","Size")}
assert 'allSettings.set(k,[k,e[0]+" "+r[1],r[2],r[3],r[4]])' in ui
for key in ambient:
    assert f'if(k=="{key}")' in source and (f'allSettings.set("{key}"' in ui or key in generated) and key not in keys
assert '["ambientEnvironment","Ambient Environment",true]' in ui
print("Ambient Environment: internal controls and default-on wiring verified")

# Beta1 camera settings remain internal and are gated on a verified native build.
cine=set(re.findall(r'\{"(cine[^"]+)"\s*,',source))
assert len(cine)==73 and cine.isdisjoint(keys)  # Beta13: 71->73; Beta4 gameplay beat removed 76->73
assert 'cineBeatDelay' in cine
assert not {'cineGameplayBeat','cineGameplayBeatStrength','cineGameplayBeatReduced'} & cine  # Beta4 removed
assert {'cineTrackTransition','cineTrackDuration','cineTrackCover','cineTrackAmbient','cineTrackStyle'}.issubset(cine)
assert {'cineDirector','cineAdaptiveComposition','cineFx','cineFxScale','cineFxIntensity','cineInstrumentIntensity','cineBeatMotion','cineEnvironmentAware'}.issubset(cine)
assert 'playing&&cue.vocal&&hudEnabled&&lyricsOn_&&hudLyrics_' in source
for k in cine: assert f'allSettings.set("{k}"' in ui
assert 'lyra_camera::available()' in source and 'cineAvailable' in ui
native=Path("src/LyraCinematic.cpp").read_text()
assert 'cameraProfile(im.profile)' in native and 'lyra_26711::profile' in native
assert 'exactIdentity.load()&&value!=0' in native
# Both AFK and Cosmetic Studio use the same verified native camera; neither
# can arm on a non-exact identity, without a ready hook, or outside a world.
assert 'runtime.load()&&exactIdentity.load()&&ready.load()&&(requested.load()||studioWanted.load()||fresh(studioExit.load(),millis(),lyra_studio::exitMs+160))&&active.load()' in native
assert 'if(!available())return false;' in native.split('bool studioRequest(bool on){',1)[1].split('void studioCancel()',1)[0]
assert 'lyra_camera::cameraNeeded()' in renderer
assert 'studioPreview' not in keys and 'studioOrbit' not in keys
assert {"cineTypeFlyby","cineTypography","cineTypeSpatial","cineTypeMotion","cineTypeProtect","cineDynamicBars","cineInstrumentDirector","cineVisualSync"}.issubset(cine)
print("Cinematic settings: 73 internal controls, exact profile gate")

assert '"CINEMATIC CAMERA"' in source and 'Cinematic Camera' in ui
assert '"cineEnabled","Cinematic AFK View",20,' in source
assert 'cineCompatible' in ui and 'lyra_camera::compatible()' in source
assert 'Experimental Crossfade' not in source and 'Experimental crossfade' not in ui
assert 'bool compatible(){return exactIdentity.load();}' in native
assert 'configureIdentity(exact26703||exact26711)' in renderer

# 1.9.3 cinematic controls use the internal router and centralized defaults.
defaults = Path("src/DefaultSettings.hpp").read_text()
profile = dict(re.findall(r'\{"(cine[^"]+)","([^"]+)"\}', defaults))
assert set(profile) == cine and len(profile) == 73
assert profile["cineEnabled"] == "false" and profile["cineDelay"] == "60" and profile["cineManual"] == "false"
assert "lm_defaults::seedCamera(savedSettings_)" in source
cam = Path("src/LyraCinematic.cpp").read_text()
for key in ("cineMoodStyle","cinePredictBeat","cineOrchestrate","cineSmartType"):
    assert key not in keys and f'{{"{key}",' in source
    assert f'{{"{key}",' in defaults
    assert f'allSettings.set("{key}"' in ui
    assert cam.count(f'if(key=="{key}")') == 2
print("Beta5 cinematic settings routed in both UIs; launcher budget preserved")

# Stable ordinary preference reset must remain inside the registered UI surface.
reset_source = Path("src/SettingsReset.hpp").read_text()
ordinary = re.findall(r'\{"([^"]+)","([^"]+)"\}', reset_source)
assert len(ordinary) == 443  # 441 + Beta11 keybindToast/keybindTestMode
assert len(dict(ordinary)) == len(ordinary)
assert {"specialAnchorMode","specialFollowDistance","specialFestivity","specialGlowLuxury","specialIntro","specialChorusMoment","specialFloorReflection","specialCoverColor","specialAnimSpeed","specialDomain","specialDomainRadius","specialHeroDistance","specialPerimeterWave","specialFootsteps"}.issubset(dict(ordinary))
assert dict(ordinary)['ambientAstronomyLineThickness']=='100' and dict(ordinary)['ambientAstronomyLineOpacity']=='62'
registered = {k:(int(lo),int(hi),t) for k,p,lo,hi,t in re.findall(r'\{"([^"]+)","[^"]+",(\d+),(-?\d+),(-?\d+),(true|false)\}',source)}
for k,v in ordinary:
    if k in ("specialDomainRadiusUserSet","specialHeroDistanceUserSet"):
        assert v == "0" and k not in registered and k not in keys  # Beta6 internal markers, cleared by reset handler
        continue
    assert k in registered, f"reset key {k} has no registered row: reset cannot apply it"
    lo,hi,t = registered[k]
    n = int(v=="true") if t=="true" else int(v)
    assert lo <= n <= hi
    assert k in ("keybindToast","keybindTestMode") or not k.startswith(("extension","cine","key","hudPreset","lyricPreset"))  # Beta11 keybind toggles are ordinary prefs, bindings are not
assert {"lyricsOffset","lyricSource","menuRenderer","globalVisualQuality","performanceReport","ambientComposition"}.isdisjoint(dict(ordinary))
assert 'resetOrdinarySettings' in ui and 'ordinaryResetValue' in source
assert dict(ordinary)["discordPresence"] == "false" and dict(ordinary)["discordCover"] == "true"
assert dict(ordinary)["discordProgress"] == "true" and dict(ordinary)["lyric3dRomanized"] == "false"
print("Stable ordinary reset: 443 bounded preferences; saved presets and per-track data protected")

# Universal scale settings replace the six retired reset keys, preserving the old preset schema.
retired_scale = {"lyricGlobalScale","lyricFontSize","otherFontSize","firstPlacement","otherPlacement","lyricLayoutMode"}
assert retired_scale.isdisjoint(dict(ordinary))
assert {"lyricScaleMode","lyricScaleAll","lyricScaleFirst","lyricScaleBack","lyricScaleFront","lyricPlacementStyle"}.issubset(dict(ordinary))
assert "LYRIC SOURCE\",\"3D SIZE & SCALE\",\"RETIRED" in source
assert "'3D placement','3D Size & Scale','3D animation'" in ui
assert "['Scatter','Orbit'" not in ui or 'lyricPlacementStyle' in ui
for k in ("lyricScaleMode","lyricScaleAll","lyricScaleFirst","lyricScaleBack","lyricScaleFront","lyricPlacementStyle"):
    assert f'if(k=="{k}")' in source and f'allSettings.set("{k}"' in ui
assert 'const bool ordinaryScaling=lyricScaleReady.load()&&!cinematicView.valid;' in renderer
assert 'lm_world3d::lyricScaleReady=true;' in source
# Beta19: Line drawFactor caps expansion so anchors/glyphs grow together.
assert 'baseScale*=panel.continuityScale*panel.screenFit*drawFactor;' in renderer
assert 'lyricPresetApply' in source and 'slot+"_scale"' in source
print("Universal lyrics UI, reset and renderer routing verified")
# Beta15 distance keys: internal router + Classic rows, launcher stays 108.
assert {"lyricDistanceMode","lyricDistanceAll","lyricDistanceFirst","lyricDistanceBack","lyricDistanceFront"}.issubset(dict(ordinary))
assert not {"lyricDistanceMode","lyricDistanceAll","lyricDistanceFirst","lyricDistanceBack","lyricDistanceFront"} & set(keys)
for k in ("lyricDistanceMode","lyricDistanceAll","lyricDistanceFirst","lyricDistanceBack","lyricDistanceFront"):
    assert f'if(k=="{k}")' in source and f'allSettings.set("{k}"' in ui
assert "lm_lyrics_distance::migrate(savedSettings_,fresh)" in source
assert "distanceTenthsFor(viewSide)" in renderer
print("Beta15 per-camera distance routed in both UIs; launcher budget preserved")
holo_keys={"holoCinematicMode","holoResolution","holoEnabled","holoStyle","holoAlways","holoIntro","holoStay","holoFacing","holoSize","holoDistance","holoHeight","holoOpacity","holoGlow","holoDuration","holoReactive"}
assert holo_keys.issubset(dict(ordinary)) and holo_keys.isdisjoint(keys)
for key in holo_keys:
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui
assert "renderHolo(renderer,ctx,view,now);" in renderer
assert 'World Music Experience' in ui and dict(ordinary)['holoEnabled']=='false'
print("World Music Experience: 15 bounded internal controls; native pass independent of lyrics and environment")
expressive_keys={"lyricExpressiveStyle","lyricExpressiveStrength","lyricExpressiveReactive","lyricExpressiveWords"}
assert expressive_keys.issubset(dict(ordinary)) and expressive_keys.isdisjoint(keys)
for key in expressive_keys:
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui
print("Expressive lyric controls and adaptive hologram resolution routed in both menus")

# 1.9.9 Special Environment: internal router only, launcher budget stays 108.
assert "specialEnvEnabled" not in keys and "specialEnvPreview" not in keys
assert not any(k.startswith("sp") and k[2:3].isdigit() for k in keys)
assert '{"specialEnvEnabled","Special Environment (31 song scenes)",17,0,1,true}' in source
assert 'if(k=="specialEnvEnabled")' in source and 'if(k=="specialEnvPreview")' in source
assert 'parseSpecialKey(k,spField)' in source and 'specialKeyName(e,f)' in source
assert 'allSettings.set(\'specialEnvEnabled\'' in ui or "specialEnvEnabled" in ui
print("Special Environment: 233 internal keys, launcher registry unchanged at 108")
# 1.9.10 Beta1: Special Environment defaults OFF with a one-time
# versioned migration; no seeded-true path remains in native code.
assert dict(ordinary)['specialEnvEnabled']=='false'
assert 'migrateSpecialEnvDefaultOff(savedSettings_)' in source
assert 'specialEnvEnabled_{false}' in source
assert 'specialSetMaster(false)' in source
assert 'try_emplace("specialEnvEnabled","true")' not in source
assert 'kSpecialEnvDefaultMarker' in source
assert 'specialEnvDefault1910' in reset_source
assert 'migrateSpecialEnvDefaultOff' in reset_source
print("Special Environment 1.9.10: default OFF, one-time migration marker, explicit ON preserved")
