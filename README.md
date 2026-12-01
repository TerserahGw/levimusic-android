# LeviMusic - Aurelis Online

**A client-side music player with synchronized lyrics for Minecraft Bedrock on LeviLauncher Android (ARM64).**

[![Latest release](https://img.shields.io/github/v/release/TerserahGw/levimusic-android?label=Latest%20stable)](https://github.com/TerserahGw/levimusic-android/releases/latest)
[![License: GPLv3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

**Current stable:** [v1.7.5](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.7.5) · 1 December 2026  
**Author:** Liliyana Rea de Aurelis  
**Platform:** Android ARM64 · **Loader:** LeviLauncher

LeviMusic brings music playback, synchronized lyrics and customizable 3D floating lyrics into Minecraft. One unified LeviPack includes an Embedded Engine that works without the companion APK, automatic Bridge selection when paired, and an optional Aurelis Symphony API fallback.

## Downloads

| Package | Description |
| --- | --- |
| [LeviMusic 1.7.5 — LeviPack](https://github.com/TerserahGw/levimusic-android/releases/download/v1.7.5/LeviMusic-1.7.5-arm64-v8a.levipack) | Required in-game mod |
| [LeviMusic Bridge 1.7.5 — APK](https://github.com/TerserahGw/levimusic-android/releases/download/v1.7.5/LeviMusic-Bridge-1.7.5.apk) | Optional companion, additional sources and device music |

[Latest stable release](https://github.com/TerserahGw/levimusic-android/releases/latest) · [All releases](https://github.com/TerserahGw/levimusic-android/releases) · [Latest stable source code](https://github.com/TerserahGw/levimusic-android/tree/release/1.7.5-stable) · [Detailed feature guide](FEATURES.md)

## Features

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
- Client-only 3D Floating Lyrics with Minecraft Style / Smooth fonts, Unicode fallback, nine curated palettes plus Auto, segmented transitions and adjustable camera-specific placement.
- Independently configurable 2D HUD lyrics, six HUD themes, movable controls and twelve configurable keyboard actions.

### Audio & interface

- 10-band equalizer with five presets and custom gains from -12 to +12 dB (**Bridge / Embedded Media3**).
- Auto, Low, Normal and High quality profiles for supported streams.
- Experimental crossfade, environmental audio effects, loudness normalization and reactive ambient, subject to the active playback engine.
- **Modern UI:** ambient cover-driven colors, mini/full player, Home, Search, Library and Settings, horizontal category scrolling, transparent edge fades and deliberate-drag sliders.
- **Classic UI:** lightweight native interface, categorized Library and Settings, with manual renderer selection and fallback.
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
| Audio effects | Depends on engine, decoder, device and verified native environment detection |

Native renderer support is determined by the exact game Build ID and signatures, not the version number alone. A successful CI build does not prove device compatibility. Shader packs, Vibrant Visuals and ray tracing do not have a guaranteed compatible 3D rendering path. If 3D is unavailable, use 2D HUD lyrics.

## Installation

1. Download the latest stable LeviPack and install it through LeviLauncher.
2. Enable **LeviMusic - Aurelis Online** in the mod menu and enter a world.
3. Open the in-game music player. The Embedded Engine can work without installing or pairing an APK.
4. Optional: install the matching **LeviMusic - Aurelis Symphony** Bridge APK, open it and allow the requested permissions as needed. The mod detects the companion automatically.
5. If automatic pairing fails, copy the recovery key from Bridge Settings / Pair Minecraft and use the in-game pairing option or Bridge Key setting. Notification Access is optional.

Keep the APK and LeviPack on the same release version. To access local device music, grant music/storage access in the Bridge app. For offline audio placed manually in Embedded mode, use the mod configuration directory's `music/` folder with matching same-name `.lrc` files.

## What's new in v1.7.5 Stable

- Expanded search, music libraries, public album/playlist imports and continuous scrolling.
- Advanced queue editing, Multi-Select, Download Manager and smart collections.
- 10-band equalizer, audio quality profiles and refined audio effects.
- Lyrics Studio, improved romanization and synchronized lyrics.
- Improved recommendations, discovery and listening statistics.
- Redesigned Library and Settings, scroll-safe controls, horizontal categories and ambient-transparent fades.
- Reduced redundant loading and fixed library and playback management issues.

[Full v1.7.5 release notes](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.7.5) · [Previous releases and changelogs](https://github.com/TerserahGw/levimusic-android/releases)

## Troubleshooting

- **Bridge not connected:** open the matching APK and retry pairing. Use the recovery key if needed. Never share your pairing token publicly.
- **Music does not play:** check the current engine, internet connection and source availability. Try a different recording or the optional fallback.
- **Modern UI does not open:** switch Menu Renderer to Classic in LeviLauncher Mod Menu.
- **No 3D lyrics:** check the exact ARM64 game build and the 3D lyrics setting. Try Classic/Fancy graphics and use 2D HUD lyrics if necessary. [3D technical notes](https://github.com/TerserahGw/levimusic-android/blob/release/1.7.5-stable/docs/WORLD_LYRICS_3D.md).
- **Missing lyrics:** try another source in Lyrics Studio. Word timing and romanization depend on available metadata.
- **Missing device songs:** enable the Bridge, grant audio permission and refresh Local Storage.
- **Slow playback or FPS drops:** try the Efficiency engine profile, reduce visual effects, or disable 3D lyrics while troubleshooting.

Report reproducible issues at [GitHub Issues](https://github.com/TerserahGw/levimusic-android/issues) with the mod version, Minecraft version/build, device, active engine, UI renderer and relevant logs (without credentials).

## Source & development

The latest release implementation is maintained on [`release/1.7.5-stable`](https://github.com/TerserahGw/levimusic-android/tree/release/1.7.5-stable); the default branch may contain older source history. For reproducible builds, use the [v1.7.5 tag](https://github.com/TerserahGw/levimusic-android/tree/v1.7.5) and its [GitHub Actions workflow](https://github.com/TerserahGw/levimusic-android/blob/v1.7.5/.github/workflows/build.yml).

The Android companion and Embedded Engine use Java, NewPipeExtractor and AndroidX Media3. The native mod is built with C++ / Android NDK, and Modern UI uses a local Android WebView / JNI bridge. Distribution is through GitHub Releases; LeviModHub catalog availability depends on its maintainers.

## License & acknowledgments

Licensed under [GNU GPL v3](LICENSE). See [third-party licenses and acknowledgments](https://github.com/TerserahGw/levimusic-android/blob/release/1.7.5-stable/THIRD_PARTY_LICENSES.md). Respect media rights and applicable source-provider terms.

LeviMusic is an unofficial community mod, not affiliated with Mojang, Microsoft or the LeviLauncher maintainers.
