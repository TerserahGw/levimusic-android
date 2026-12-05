# LeviMusic - Aurelis Online

**A client-side music player with synchronized lyrics for Minecraft Bedrock on LeviLauncher Android (ARM64).**

[![Latest release](https://img.shields.io/github/v/release/TerserahGw/levimusic-android?label=Latest%20stable)](https://github.com/TerserahGw/levimusic-android/releases/latest)
[![License: GPLv3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

**Current stable:** [v1.8.2](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.8.2)  
**Author:** Liliyana Rea de Aurelis  
**Platform:** Android ARM64 · **Loader:** LeviLauncher

LeviMusic brings music playback, synchronized lyrics and customizable 3D floating lyrics into Minecraft. One unified LeviPack includes an Embedded Engine that works without the companion APK, automatic Bridge selection when paired, and an optional Aurelis Symphony API fallback.

## Downloads

| Version | LeviPack (ARM64) | Optional Bridge APK |
| --- | --- | --- |
| **1.8.2 Stable** — recommended | [Download](https://github.com/TerserahGw/levimusic-android/releases/download/v1.8.2/LeviMusic-1.8.2-arm64-v8a.levipack) | [Download](https://github.com/TerserahGw/levimusic-android/releases/download/v1.8.2/LeviMusic-Bridge-1.8.2.apk) |

[Latest stable](https://github.com/TerserahGw/levimusic-android/releases/latest) · [Stable source](https://github.com/TerserahGw/levimusic-android/tree/release/1.8.2-stable) · [All releases](https://github.com/TerserahGw/levimusic-android/releases) · [Detailed feature guide](FEATURES.md)

The LeviPack is required; the Bridge APK is optional when using Embedded. Use matching package versions and back up settings and local libraries before switching releases.

## Features

The following features describe **1.8.2 Stable**.

### Playback & music discovery

- Search songs, artists and albums, or paste supported public YouTube, YouTube Music and Spotify links. Spotify tracks can be matched to available recordings; Bridge also supports compatible optional source extensions.
- Infinite scrolling, incremental loading, cover art and artist metadata.
- Editable Up Next with Play Next, Add to Queue, reordering, Clear Queue and saving queues as playlists where supported.
- Repeat, shuffle, playback recovery, engine warm-up, smart prefetch and asynchronous preparation.
- Improved recommendations using related tracks, artist, title, script/language and genre-related metadata, with recent-track avoidance.

### Library & offline music

- Organized collections: **Your Music**, **Smart Mixes**, **Offline & Device**, and **Your Playlists**.
- Favorites, Recently Played, Recently Added, Most Played, Daily Mix, Discover Mix, On Repeat and Forgotten Favorites.
- Library search, title/artist sorting where supported, playlist import and Multi-Select.
- Offline downloads with available synchronized lyrics, romanization and artwork metadata; queued downloads, retries, pause/resume and cancellation controls.
- Device music organized into real folders through Android MediaStore (**Bridge only**, permission required). Original device files are read-only to LeviMusic.
- Listening time statistics and most-played collections.

### Lyrics & visuals

- Synchronized line lyrics and word-by-word highlights when authentic word timestamps are available.
- Lyrics Studio with per-song source selection and timing offset; optional romanized readings.
- Multiple sources, including lrc.red, BetterLyrics, LRCLIB, NetEase, QQ Music, LiriQo, local LRC and supported captions.
- Client-only 3D Floating Lyrics with Minecraft Style / Smooth fonts, Unicode fallback and camera-specific settings.
- **3D Lyrics Studio:** Classic, Edit, Karaoke, Cinematic, Typewriter, Wave, Impact, Elastic and Drift animations; independent entrance, idle and exit controls; Original, Soft Shadow, Neon Outline and Clean typography; speed, strength, idle motion and transition controls.
- **Placement:** Legacy, Scatter, Orbit, Arc, Vertical Stack, Ground, Cinematic, Front View and Spatial Flow; Player Follow, Camera Follow, World Anchored and Elastic Follow. Scatter, Orbit, Arc and Cinematic support up to 360° around the player in third person.
- **Motion and flight:** adaptive high-speed placement, velocity prediction, trajectory cone, adjustable forward distance, camera inertia, smooth motion recovery, Flight Stabilizer (Custom, Responsive, Balanced, Cinematic), speed-adaptive angular/depth damping, spatial flight controls and flight diagnostics. Guarded read-only native camera and Elytra detection is available for the exact 1.26.66.1 build, with fallback to existing estimates. Ground and World Anchored retain their distinct tracking behavior.
- **Lyric timing and composition:** improved CJK segmentation, character/phrase reveal, active-word emphasis, next-line preview and previous-cue controls.
- **Visual effects:** text-only Echo, RGB Glitch, Dissolve, simulated Glow, RGB Split, Sparkle Particles, Motion Trail, Solid / Gradient / Rainbow / Album Ambient / Aurora gradient colors, timestamp-triggered lyric sparkles, refined glow and shadows, custom palettes and adaptive geometry budgets.
- **Music experience:** configurable song intro, ending, eight instrumental styles, in-world idle preview, Dynamic Lyrics Focus and optional environmental response.
- **Presets:** Chill, Normal, Hype, Dreamy, Minimal, Custom and three reusable user slots.
- **Audio reactivity (Bridge / Embedded Media3):** FFT frequency analysis, onset detection, confidence-gated tempo estimation, reactive pulse, bounce, glow, RGB split, particles, trail, Spectrum Ring, PCM Waveform and Auto Director. Measured visualizers fall back when PCM data is unavailable.
- **Customizable HUD:** independent 2D lyric position, size (60–200%), opacity, alignment, four colors, background and outline; six music HUD themes, movable music HUD, optional cover, artist and progress display, and twelve configurable keyboard actions. Full-line karaoke offers dimmed upcoming words, Instant, Smooth Fade, Progressive and Capsule Highlight styles. Capsule Highlight uses configurable fixed dimensions, with one active lyric, timed two-part splitting or horizontal scrolling, animated highlights, optional timestamp and spectrum bars. Other styles can show previous/next lyrics. Includes Lyric Float, romanization and transition controls, and three reusable HUD preset slots.

### Audio & interface

- 10-band equalizer with five presets and custom gains from -12 to +12 dB (**Bridge / Embedded Media3**).
- Auto, Low, Normal and High quality profiles for supported streams.
- Experimental crossfade, environmental audio effects, loudness normalization and reactive ambient, subject to the active playback engine.
- **Modern UI:** ambient cover-driven colors, mini/full player, Home, Search, Library and Settings, horizontal category scrolling, transparent edge fades and deliberate-drag sliders.
- **Classic UI:** lightweight native interface, categorized Library and Settings, with manual renderer selection and fallback. Both interfaces retain Basic/Advanced preferences and settings navigation within the game session; Modern includes settings search, section reset and approximate HUD previews.
- Efficiency, Balanced and Performance engine profiles.

## Playback engines

| Engine | Companion APK | Description |
| --- | --- | --- |
| Bridge | Required | Automatically selected when connected. Media3 playback, source extensions, device music and audio processing. |
| Embedded | Not required | Local JNI integration with NewPipeExtractor and Media3; Android MediaPlayer fallback. |
| Aurelis fallback | Not required | Optional hosted API fallback when the local path is unavailable. |

Bridge and Embedded maintain separate local libraries and listening histories. Online source availability depends on providers and network access; the Embedded Engine is not an offline-only mode.

See the [feature guide](FEATURES.md) for engine differences and current limitations.

## Compatibility

| Component | Requirements / limitations |
| --- | --- |
| Device | Android ARM64 (arm64-v8a); Bridge and Embedded Java modules target Android 9 / API 28 or newer as their minimum |
| Game / launcher | Minecraft Bedrock through LeviLauncher with a compatible native mod loader |
| 3D world lyrics | Exact ARM64 profiles for **1.26.52**, **1.26.60**, **1.26.62.1** and **1.26.66.1** |
| Modern UI default | Verified 1.26.66.1 binary profile on fresh/default settings; other builds default to Classic |
| Native camera / Elytra detection | Guarded read-only bindings for the exact 1.26.66.1 binary; fallback on other builds |
| Audio effects | Depends on engine, decoder, device and verified native environment detection |

Native renderer support is determined by the exact game Build ID and signatures, not the version number alone. A successful CI build does not prove device compatibility. Shader packs, Vibrant Visuals and ray tracing do not have a guaranteed compatible 3D rendering path. If 3D is unavailable, use 2D HUD lyrics.

## Installation

1. Download the latest stable LeviPack and install it through LeviLauncher.
2. Enable **LeviMusic - Aurelis Online** in the mod menu and enter a world.
3. Open the in-game music player. The Embedded Engine can work without installing or pairing an APK.
4. Optional: install the matching **LeviMusic - Aurelis Symphony** Bridge APK, open it and allow the requested permissions as needed. The mod detects the companion automatically.
5. If automatic pairing fails, copy the recovery key from Bridge Settings / Pair Minecraft and use the in-game pairing option or Bridge Key setting. Notification Access is optional.

Keep the APK and LeviPack on the same release version. To access local device music, grant music/storage access in the Bridge app. For offline audio placed manually in Embedded mode, use the mod configuration directory's `music/` folder with matching same-name `.lrc` files.

## What's new

### v1.8.2 Stable

- Added Flight Stabilizer presets and improved motion, Elytra tracking and spatial placement across all three camera views.
- Added Spatial Flow, Aurora gradient and lyric sparkles; refined word animations, glow and shadows.
- Added native camera and Elytra detection for Minecraft 1.26.66.1, with fallback and diagnostics.
- Added full-line HUD Karaoke and compact capsule lyrics with fixed sizing, timed splitting, scrolling and animated highlights.
- Expanded HUD customization with Lyric Float, reusable presets, romanization, transitions and layout controls.
- Reorganized Modern and Classic settings, with Basic/Advanced modes and improved session persistence.
- Optimized rendering, lyric timing and Unicode grouping; fixed standalone HUD updates and other bugs.

The signed ARM64 release passed automated build and validation checks. Visual quality, FPS and device behavior still depend on the game build, graphics mode and hardware. Music-reactive camera manipulation is not part of this release.

[Full release notes](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.8.2) · [Previous releases](https://github.com/TerserahGw/levimusic-android/releases)

## Troubleshooting

- **Bridge not connected:** open the matching APK and retry pairing. Use the recovery key if needed. Never share your pairing token publicly.
- **Music does not play:** check the current engine, internet connection and source availability. Try a different recording or the optional fallback.
- **Modern UI does not open:** switch Menu Renderer to Classic in LeviLauncher Mod Menu.
- **No 3D lyrics:** check the exact ARM64 game build and the 3D lyrics setting. Try Classic/Fancy graphics and use 2D HUD lyrics if necessary. [3D technical notes](https://github.com/TerserahGw/levimusic-android/blob/release/1.8.2-stable/docs/WORLD_LYRICS_3D.md).
- **Missing lyrics:** try another source in Lyrics Studio. Word timing and romanization depend on available metadata.
- **Capsule Highlight:** choose HUD Lyrics → Full Karaoke → Capsule Highlight. Width, wrapping and previous/next controls are intentionally unavailable in this style; position, font size and opacity remain configurable.
- **Missing device songs:** enable the Bridge, grant audio permission and refresh Local Storage.
- **Elytra jitter or camera stutter:** try a Flight Stabilizer preset or adjust the Custom strength under movement/flight settings, try a simpler placement and reduce optional visual effects. Enable Flight Debug Log for reproducible motion issues.
- **Slow playback or FPS drops:** try the Efficiency engine profile, reduce 3D effect quality/intensity, select a simpler placement or disable 3D lyrics while troubleshooting.

Report reproducible issues at [GitHub Issues](https://github.com/TerserahGw/levimusic-android/issues) with the mod version, Minecraft version/build, device, active engine, UI renderer and relevant logs (without credentials).

## Source & development

Release source is maintained on version-specific branches; the default branch contains older source history and current documentation.

| Channel | Development branch | Reproducible release |
| --- | --- | --- |
| Stable | [release/1.8.2-stable](https://github.com/TerserahGw/levimusic-android/tree/release/1.8.2-stable) | [v1.8.2](https://github.com/TerserahGw/levimusic-android/tree/v1.8.2) |

Build using the workflow at the corresponding release tag: [Stable workflow](https://github.com/TerserahGw/levimusic-android/blob/v1.8.2/.github/workflows/beta1-validation.yml).

The Android companion and Embedded Engine use Java, NewPipeExtractor and AndroidX Media3. The native mod is built with C++ / Android NDK, and Modern UI uses a local Android WebView / JNI bridge. Distribution is through GitHub Releases; LeviModHub catalog availability depends on its maintainers.

## License & acknowledgments

Licensed under [GNU GPL v3](LICENSE). See [third-party licenses and acknowledgments](https://github.com/TerserahGw/levimusic-android/blob/release/1.8.2-stable/THIRD_PARTY_LICENSES.md). Respect media rights and applicable source-provider terms.

LeviMusic is an unofficial community mod, not affiliated with Mojang, Microsoft or the LeviLauncher maintainers.


### v1.8.3 Stable development (unreleased)
- Unified Capsule Highlight with compatibility for historical HUD configurations.
- Perspective debounce, pre-reserved packed lyric pages and bounded final screen correction for supported following modes.
- Improved seek handling, idle animation onset and reduced per-frame cue copies and temporary allocations.
- World Anchored and fixed Legacy retain their original world positions. Device verification is still required.
