# Aurelis Lyra — 1.9.0 Stable development

Formerly LeviMusic – Aurelis Online. A client-side music player with synchronized lyrics for Minecraft Bedrock on LeviLauncher Android (ARM64).

**Development build — not yet a Stable release.** The published stable remains [LeviMusic v1.8.3](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.8.3); the latest published 1.9.0 prerelease is [Beta8](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.9.0-Beta8).

## Highlights

- Fully Embedded music engine: NewPipeExtractor, Media3, optional hosted fallback, no companion APK or pairing.
- Hybrid discovery, playlists and album saving, Library filters, offline music, playback recovery, prefetch and declarative catalog extensions.
- Modern and Classic UI, adaptive device defaults, Low / Medium / High / Ultra / Custom visual presets.
- Synchronized 3D lyrics, Capsule HUD, romanization, motion tracking and audio-reactive effects.
- Experimental Ambient Environment (off by default): three distant aurora curtains, independent radius, particles and ground visualizer.

See the [feature guide](FEATURES.md) and [Stable development and acceptance checklist](docs/1.9.0-STABLE-DEVELOPMENT.md).

## Installation and migration

Use a compatible ARM64 LeviLauncher and a matching Minecraft native profile. Install the unified .levipack; no Bridge APK is needed. Modern UI and native world effects depend on the exact game profile. Refer to the release notes for supported builds.

Back up settings, playlists and downloads before upgrading or downgrading. Existing Embedded paths and mod ID are retained. LMPL3 can read older libraries, but older builds cannot read LMPL3. To migrate supported online tracks from Bridge, export its playlist backup and place `LeviMusic-playlists-backup.json` in the existing mod configuration folder. Bridge-private media and unsupported IDs may not migrate; keep the original export.

GPLv3. Respect media rights and provider terms. Not affiliated with Mojang or Microsoft.
