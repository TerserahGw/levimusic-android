# Aurelis Lyra

**Music beyond the game.**

Aurelis Lyra brings an integrated music player, synchronized 3D lyrics and music-reactive visuals into Minecraft Bedrock on Android. Listen to your favorite songs while exploring, flying or simply enjoying the atmosphere of your world — without a separate companion app.

[**Download the latest Stable release**](https://github.com/TerserahGw/Aurelis-Lyra/releases/latest) · [Feature guide](FEATURES.md) · [Release history](https://github.com/TerserahGw/Aurelis-Lyra/releases)

## What makes Lyra different?

| Experience | Features |
| --- | --- |
| Music | Embedded player, online discovery, saved albums and playlists, smart mixes, offline music, equalizer, crossfade and immersive sound |
| Lyrics | Synchronized 3D Floating Lyrics, word-timed karaoke when available, romanization, configurable animations and Capsule HUD |
| Atmosphere | Music-reactive aurora, stars, constellations, nebulae, meteors, particles and ground visualizers |
| Cinematic | Experimental music-aware Cinematic AFK View with adaptive shots, letterbox lyrics and track transitions |
| Personalization | Classic and Modern interfaces, adjustable effects, visual presets and adaptive performance |

## 1.9.6 Stable — Resonance Update

- **Glass Evolution:** Ambient, Frosted Glass and Light Glass Modern UI styles.
- **Resonance Engine:** shared music-reactive signals, reworked celestial and living environments, and 20 ground visualizer styles.
- **World Music Experience:** HD Holographic Now Playing and Expressive 3D Lyrics.
- **Cinematic Director 2.0:** refined music-aware shots and AFK detection (Experimental; off by default).
- **Universal Keybinds:** 48 configurable actions and six default shortcuts; improved adaptive performance and stability.

[1.9.6 changelog](release-notes/v1.9.6.md)

## 1.9.5 Stable

- Android ARM64 native profile for Minecraft Bedrock 1.26.71.1, including Cinematic AFK View.
- Pixel-preserving Minecraft-style lyric glow, correct effect layering and centered glow geometry.
- Mixed-script timed lyric raster fixes, outline-budget fallback and reduced unnecessary font and renderer work.
- Adaptive Modern UI default on supported Minecraft profiles for suitable devices.

[1.9.5 changelog](release-notes/v1.9.5.md)

## Cosmos — 1.9.4

- **Realistic Aurora:** layered, world-space curtains with adjustable intensity, shape, depth, color and movement; Classic Aurora remains available.
- **Astronomical sky:** catalog-based stars and constellations, adjustable observer coordinates and sky time, optional Milky Way and constellation labels.
- **World-space atmosphere:** redesigned deep-space and meteor modes, with classic alternatives.
- **Rendering refinements:** double-sided aurora visibility, improved curtain continuity, thinner constellation lines and more stable geometry selection during camera movement.

- **Universal 3D Lyrics:** eight placement styles, live 25–400% Universal or independent First Person, Third Person Back and Third Person Front scaling. Legacy Placement is retired; existing configurations are migrated. Cinematic AFK scaling remains separate.

These are simulated in-game visual effects, not a native volumetric shader or photographic sky survey. Appearance and performance depend on settings and device capability.

[1.9.4 changelog](release-notes/v1.9.4.md)

## Installation

1. Open the [official Stable downloads](https://github.com/TerserahGw/Aurelis-Lyra/releases/latest).
2. Choose **one** Android ARM64 package: `.levipack` or `.mcmod`, according to your launcher's supported import format.
3. Import and enable the mod, then launch a compatible Minecraft build.

Do not install both packages at once. No Bridge APK or pairing is required. Back up settings, playlists and downloads before upgrading, downgrading or switching package formats.

## Compatibility

| Requirement | Supported |
| --- | --- |
| Platform | Android ARM64 (arm64-v8a) |
| Native Minecraft profiles | 1.26.52, 1.26.60, 1.26.62.1, 1.26.66.1, audited 1.26.70.3, 1.26.71.1 (1.9.6 Stable) |
| Cinematic AFK View | Exact 1.26.70.3 and 1.26.71.1 profiles; experimental |

Native visual features depend on the matching Minecraft binary. Modified or unsupported builds may fall back to reduced functionality. Modern UI availability depends on the native profile and device tier. On supported builds, its default is selected adaptively; Classic remains available as a setting and as a fallback if WebView cannot open. Online playback and lyric availability depend on the source.

See [installation and migration](docs/LEVIMC.md) and the [complete feature guide](FEATURES.md). Lyra retains existing Embedded paths and the mod ID; older builds cannot read the LMPL3 library format. For legacy Bridge migration, retain the original playlist export; Bridge-private media and unsupported IDs may not migrate.

## Development

This repository contains source code, build workflows and beta artifacts. Official Stable packages are distributed separately through [Aurelis-Lyra](https://github.com/TerserahGw/Aurelis-Lyra).

- [GitHub Actions](https://github.com/TerserahGw/levimusic-android/actions)
- [Report an issue](https://github.com/TerserahGw/levimusic-android/issues)
- [Original build releases](https://github.com/TerserahGw/levimusic-android/releases)
- [Third-party licenses](THIRD_PARTY_LICENSES.md)

Formerly LeviMusic – Aurelis Online. Licensed under [GPLv3](LICENSE). Not affiliated with Mojang or Microsoft. Respect media rights and provider terms.