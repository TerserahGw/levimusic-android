# Aurelis Lyra

**A fully Embedded music player with synchronized lyrics and immersive visuals for Minecraft Bedrock on LeviLauncher Android (ARM64).**

Formerly **LeviMusic – Aurelis Online**.

[![Latest release](https://img.shields.io/github/v/release/TerserahGw/levimusic-android?label=Latest%20stable)](https://github.com/TerserahGw/levimusic-android/releases/latest)
[![License: GPLv3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

**Current stable:** [v1.9.0](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.9.0)  
**Author:** Liliyana Rea de Aurelis  
**Platform:** Android ARM64 · **Loader:** LeviLauncher

## Downloads

| Version | Package |
| --- | --- |
| **1.9.0 Stable** — recommended | [Download LeviPack (ARM64)](https://github.com/TerserahGw/levimusic-android/releases/download/v1.9.0/Aurelis-Lyra-1.9.0-arm64-v8a.levipack) |
| Older releases | [Release archive](https://github.com/TerserahGw/levimusic-android/releases) |

**No Bridge APK, pairing or separate companion app is required or supported in 1.9.0.**

[Latest release](https://github.com/TerserahGw/levimusic-android/releases/latest) · [Stable source](https://github.com/TerserahGw/levimusic-android/tree/v1.9.0) · [Detailed feature guide](FEATURES.md)

> **Upgrade warning:** Back up settings, playlists, offline downloads and listening history. Some older data may not migrate. Older releases cannot read the new LMPL3 library format.

## Features

### Music & Embedded Engine

- Fully independent Embedded Engine using NewPipeExtractor and Media3, with Android MediaPlayer fallback and optional hosted Aurelis Symphony fallback.
- Hybrid YouTube Music discovery with NewPipe fallback, categorized search, suggestions, artist/album/playlist browsing, and incremental results.
- Supported public YouTube, YouTube Music and Spotify links, recording matching, collection import and direct playlist/album saving.
- Queue management, repeat, shuffle, radio, personalized recommendations, engine warm-up, smart prefetch, asynchronous preparation and playback recovery.
- Declarative Lyra source extensions with priority, health checks and fallback. Arbitrary Orpheon ZIP/JavaScript plugins are not supported.

### Library & offline music

- Favorites, Recently Played, Recently Added, Most Played, Daily Mix, Discover Mix, On Repeat and Forgotten Favorites.
- Library filters, search, sorting, multi-select, listening statistics and persistent local playlists.
- Offline downloads with available synchronized lyrics, romanization and artwork metadata.
- Local audio in the mod configuration directory's `music/` folder, with same-name LRC files. Device-wide storage scanning is not supported.

### 3D Floating Lyrics & Capsule HUD

- Synchronized line and authentic word-by-word lyrics, source selection, timing offsets and optional romanization.
- Minecraft Style / Smooth fonts, Unicode fallback, mixed-script segmentation, global lyric size and camera-specific controls.
- Nine animation styles, independent entrance/idle/exit effects, nine placement styles and five tracking modes.
- Third-person coverage up to 360° for supported placements, motion stabilization, flight presets, velocity prediction and native camera/Elytra detection on supported profiles.
- Simulated glow, Ultra halo, RGB split, sparkle particles, trails, Echo, Glitch, Dissolve, color gradients and album-cover colors.
- Audio-reactive effects, instrumental visuals, song intro and ending effects, and optional dynamic lyric focus.
- Customizable music HUD and fixed-size Capsule Highlight with timed word highlights, centered lyrics, split/scroll overflow, romanization and reusable HUD presets.
- Playback-linked visual fade transitions for HUD lyrics, 3D lyrics and ambient effects.

### Ambient Environment (Experimental)

Disabled by default. Enable it in Settings to add client-side atmospheric effects.

- Three flowing aurora curtains with a nominal radius 3× the Beta8 radius, vertical color/opacity gradients, independent radius adjustment and smoothed world-anchor transitions.
- Stars, fireflies, petals, dust, mixed styles, motion trails and album-cover color transitions.
- Beat-reactive ground visualizers with selectable styles and adjustable height; default vertical offset **-16** (0.1-block units).
- Smooth ground visualizer fade-out while swimming, gliding or sustained flight, and fade-in on return, according to settings and available native states.
- Lyrics readability protection and adaptive geometry budgets.

Effects are simulated geometry, not actual world lighting or volumetric shaders. Ground effects are player-relative, not terrain-conforming; native day/night adaptation is not implemented.

### Global Visual Quality

| Preset | Purpose |
| --- | --- |
| Low | Prioritize performance |
| Medium | Balanced visuals |
| High | High-detail rendering |
| Ultra | Enhanced aurora gradients, particles, ground geometry and optional lyric halos |
| Custom | Restore the user's saved manual quality configuration |

Ultra is manually selected. Adaptive Device selects an initial profile based on device capabilities, while Adaptive Performance reduces optional effects under frame-time, thermal or memory pressure where supported.

### Audio & interface

- 10-band equalizer, five EQ presets, stream quality selection, experimental crossfade, loudness normalization and immersive cave/underwater sound where supported.
- PCM-driven spectrum, frequency bands, onset and tempo-dependent effects with Media3; fallback playback does not provide identical DSP.
- **Modern UI:** cover-reactive ambient colors, mini/full player, Home, Search, Library, Settings, category scrolling and settings search.
- **Classic UI:** lightweight native interface with organized categories and manual renderer selection.
- Basic/Advanced settings, session navigation persistence, reusable presets and scroll-safe sliders.

## Compatibility

| Component | Requirements / limitations |
| --- | --- |
| Platform | Android ARM64, Android 9 / API 28 or newer |
| Launcher | LeviLauncher with compatible native mod loader |
| 3D world lyrics | Native profiles for 1.26.52, 1.26.60, 1.26.62.1 and 1.26.66.1; exact Build ID/signatures matter |
| Modern UI | Supported 1.26.66.1 profile; fresh device defaults: Classic / Modern Lite / Modern Full |
| Native camera & Elytra | Verified 1.26.66.1 bindings, fallback estimates on other builds |
| Ambient & audio effects | Depend on native profile, decoder, graphics mode and device |

Vibrant Visuals, shader packs and all devices are not guaranteed compatible. Use Classic UI or 2D HUD lyrics if the native rendering path is unavailable. Ultra has higher rendering costs; no fixed FPS is guaranteed.

## Installation

1. Download the latest Stable LeviPack above.
2. Install it through LeviLauncher and enable **Aurelis Lyra** in the mod menu.
3. Enter a world and open the in-game music player.
4. Configure Global Visual Quality under Advanced settings. Enable Ambient Environment separately if desired.

No Bridge APK is needed. Existing Embedded configuration paths and mod ID are retained. For supported Bridge playlist migration, export the backup and place `LeviMusic-playlists-backup.json` in the existing mod configuration folder. Keep the original export; private media and unsupported IDs may not migrate.

## What's new — v1.9.0 Stable

- Rebranded LeviMusic to Aurelis Lyra with a fully independent Embedded Engine (no Bridge required).
- Added hybrid YouTube Music discovery, categorized search, artist/album browsing, Smart Mixes, direct collection saving, and Lyra source extensions.
- Added Experimental Ambient Environment: distant flowing Aurora, cover-reactive particles, and ground visualizers with smooth swimming/flight transitions.
- Added Global Visual Quality (Low, Medium, High, Ultra, Custom), adaptive device profiles, and performance protection.
- Refined 3D lyrics, motion stabilization, global lyric size, Capsule HUD, and playback-linked visual transitions.
- Improved Modern and Classic UI, library persistence, streaming recovery, prefetch, and overall stability.

**Warning:** Back up your settings, playlists, offline downloads, and history before updating. Some older data may not carry over. Older versions cannot read the new LMPL3 library format.

**Note:** Ambient Environment is Experimental and off by default. Native effects and Modern UI depend on the supported Minecraft profile; actual performance may vary.

[Full release notes](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.9.0)

## Troubleshooting

- **Music unavailable:** check connectivity and source availability; try another recording or the optional hosted fallback.
- **Modern UI unavailable:** select Classic in the mod menu.
- **No 3D lyrics / ambient effects:** verify the exact game build, feature settings and graphics mode; try 2D HUD lyrics.
- **Missing lyrics:** try another source in Lyrics Studio.
- **Jitter or FPS drops:** use a lower visual preset, enable Adaptive Performance, reduce optional effects or adjust Flight Stabilizer.
- **Missing local files:** use the supported mod `music/` directory or offline Library; system-wide scanning is not included.

Report issues at [GitHub Issues](https://github.com/TerserahGw/levimusic-android/issues) with mod/game version, device, renderer and relevant logs (without credentials).

## Source & development

The default branch hosts current documentation and older source history. The exact 1.9.0 release source is [tag v1.9.0](https://github.com/TerserahGw/levimusic-android/tree/v1.9.0); build and publication are recorded in [GitHub Actions](https://github.com/TerserahGw/levimusic-android/actions/runs/47753533587).

Native C++ / Android NDK, Java Embedded Engine, and local Android WebView / JNI for Modern UI. See [third-party licenses](https://github.com/TerserahGw/levimusic-android/blob/v1.9.0/THIRD_PARTY_LICENSES.md).

## License

[GNU GPL v3](LICENSE). Respect media rights and provider terms. Aurelis Lyra is an unofficial community mod, not affiliated with Mojang, Microsoft or the LeviLauncher maintainers.
