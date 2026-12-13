# Aurelis Lyra — 1.9.3 Stable

Formerly LeviMusic – Aurelis Online. A client-side music player with synchronized lyrics for Minecraft Bedrock on LeviLauncher Android and the LeviMC Android package ecosystem (ARM64).

Download [1.9.3 Stable](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.9.3) for Android ARM64. Choose one package: [LeviPack](https://github.com/TerserahGw/levimusic-android/releases/download/v1.9.3/Aurelis-Lyra-1.9.3-arm64-v8a.levipack) or [MCMod](https://github.com/TerserahGw/levimusic-android/releases/download/v1.9.3/Aurelis-Lyra-1.9.3-arm64-v8a.mcmod).

## Highlights

- Fully Embedded music engine: NewPipeExtractor, Media3, optional hosted fallback, no companion APK or pairing.
- Hybrid discovery, playlist and album saving, Library filters, offline music, smart mixes, playback recovery, prefetch and declarative catalog extensions.
- Modern and Classic UI, automatic device tiers, Low / Medium / High / Ultra / Custom visual presets and adaptive performance.
- Synchronized 3D lyrics, Capsule HUD, romanization, Unicode karaoke, all-camera motion tracking and enhanced Elytra stabilization.
- Ambient Environment (on by default): world-anchored Aurora, Nebula (layered volume approximation), Meteors, Constellations, Astral Halo, Celestial Stream, particles and ground visualizers. Independent sky placement, color, intensity, composition presets and optional terrain-aware ground height.
- Incremental terrain and water detection for compatible native profiles; PCM-driven Manual / Adaptive / Hybrid music reaction and optional Capsule Music Glow.

- Experimental Cinematic AFK View (off by default; exact Minecraft 1.26.70.3 only): music-aware shots, adaptive 3D lyrics and instrumental effects, letterbox lyrics and track transitions.
- Music-aware cinematic director, procedural shot variations, predictive beat tracking, lyric composition and coordinated atmosphere.
- Dedicated Camera Settings with seven subcategories in Classic and Modern UI; separate Environment Visual and 3D effects, with confirmed per-section preference resets that preserve saved presets and library data.
- Sharper non-Minecraft 3D font, crossfade, adaptive rendering budgets and lower retained glyph/cover memory.

## Compatibility

Minecraft 1.26.52, 1.26.60, 1.26.62.1, 1.26.66.1 and the audited ARM64 1.26.70.3 build are supported native profiles. Modern UI and world effects depend on the matching binary; unsupported or modified builds may use a safe fallback. Modern UI auto-selection follows the device tier on eligible profiles. Actual frame rate and provider availability vary.

See the [feature guide](FEATURES.md) and [1.9.3 release notes](release-notes/v1.9.3.md).

## Installation and migration

Install the .levipack in a compatible ARM64 LeviLauncher, or import the .mcmod where supported. See [LeviMC distribution and migration](docs/LEVIMC.md). Do not install both formats at once. On-device import and catalog availability must be verified separately. No Bridge APK is needed. Back up settings, playlists and downloads before upgrading or downgrading. Existing Embedded paths and mod ID are retained. LMPL3 can read older libraries, but older builds cannot read LMPL3. To migrate supported online tracks from Bridge, export its playlist backup and place `LeviMusic-playlists-backup.json` in the existing mod configuration folder. Bridge-private media and unsupported IDs may not migrate; keep the original export.

GPLv3. Respect media rights and provider terms. Not affiliated with Mojang or Microsoft.
