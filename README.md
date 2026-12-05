# Aurelis Lyra — 1.9.0 Beta2 development

Formerly LeviMusic – Aurelis Online. A client-side music player with synchronized lyrics for Minecraft Bedrock on LeviLauncher Android (ARM64).

**Beta2 release candidate.** The existing stable release remains [v1.8.3](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.8.3).

Lyra uses an Embedded-only architecture: NewPipeExtractor and Media3 (Android MediaPlayer fallback), optional Aurelis API fallback, no companion APK or pairing. Existing Embedded data paths and mod ID are retained for upgrade compatibility. Classic and Modern UI, 3D lyrics, offline library and DSP are carried forward from 1.8.3; device testing is required.

See [Beta1 development and acceptance checklist](docs/1.9.0-BETA1-DEVELOPMENT.md). Beta2 combines YouTube Music discovery with NewPipe fallback, category search, suggestions, collection browsing, radio and local recommendations. Extensions and adaptive UI remain later milestones.

GPLv3. Respect media rights and provider terms. Not affiliated with Mojang or Microsoft.

## Upgrading from LeviMusic

Existing Embedded data stays in its existing configuration directory. To import supported online tracks from the old Bridge, use its **Export backup** control and copy `LeviMusic-playlists-backup.json` into the existing mod configuration folder before launching Lyra. Import merges by playlist name and YouTube ID, then archives the original backup to avoid repeat imports; unsupported source IDs and Bridge-private files remain in the original export/app. Keep a backup and do not uninstall the old app before exporting. See the [migration guide](docs/1.9.0-BETA1-DEVELOPMENT.md).


Beta2: [hybrid discovery implementation and validation](docs/1.9.0-BETA2-DEVELOPMENT.md). Live provider behavior and in-game compatibility require device testing. The published Beta1 remains available.
