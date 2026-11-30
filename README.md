# LeviMusic - Aurelis Online

**A client-side music player with synchronized lyrics for Minecraft Bedrock on LeviLauncher Android (ARM64).**

[![Latest release](https://img.shields.io/github/v/release/TerserahGw/levimusic-android?label=Latest%20release)](https://github.com/TerserahGw/levimusic-android/releases/latest)
[![License: GPLv3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

**Current stable build:** v1.7.1 (28 November 2026)
**Author:** Liliyana Rea de Aurelis · **Platform:** Android arm64-v8a · **Loader:** LeviLauncher

LeviMusic 1.7 uses one unified LeviPack. Without pairing it uses the hosted Aurelis Symphony fallback; when the companion app is available it detects the Bridge and switches engines automatically.

**[Download the latest release](https://github.com/TerserahGw/levimusic-android/releases/latest)** · [All releases](https://github.com/TerserahGw/levimusic-android/releases) · [Feature details](FEATURES.md)

## Features

- **Unified playback engine:** Aurelis fallback works without pairing, while the Bridge is selected automatically when the companion is available.
- **Search / Queue / Playlist tabs:** a touch-friendly in-game interface for landscape Android. Create playlists and add or remove their tracks directly in game.
- **Editable Up Next:** starting a song creates a temporary related-track radio with up to three future suggestions when available. Remove, play, or add songs to the queue. Saved playlists retain their own order.
- **Synchronized lyrics:** active-line highlights and word-by-word timing when a source provides authentic word timestamps. Smaller romanized readings appear beneath the original text.
- **Multiple lyric sources:** QQ Music/QRC, LRCLIB, NetEase, KuGou, lrc.red, BetterLyrics, LiriQo, local lyrics, and supported caption fallbacks. Results vary by song and provider availability.
- **3D floating lyrics:** client-only world-space lyric panels with Unicode font fallback, Minecraft Style and Smooth fonts, nine curated color palettes plus per-song Auto selection, segmented transitions, and configurable placement. No per-world addon is required; other players do not see your lyrics.
- **2D HUD lyrics:** synchronized words can be placed above or below the compact HUD and aligned left or right while 3D lyrics remain active.
- **Settings:** a compact category sidebar keeps General, camera, style, experimental, and keybind options organized while the selected category scrolls independently.
- **Expanded keybinds:** bind open-and-search, search focus, next, previous, play/pause, stop, repeat, shuffle, volume, lyrics, and HUD actions.

This project is an unofficial community mod. It is not affiliated with Mojang, Microsoft, or the LeviLauncher maintainers.

## Compatibility

| Component | Requirements / limitations |
| --- | --- |
| Device | Android **ARM64 (arm64-v8a)** |
| Game / launcher | Minecraft Bedrock running through LeviLauncher Android with a compatible native mod loader |
| Core music features | One unified LeviPack; Aurelis fallback is automatic when the Bridge is unavailable |
| 3D world lyrics | Native profiles for Minecraft **1.26.52**, **1.26.60**, **1.26.62.1**, and **1.26.66.1** (exact ARM64 Build ID only), and only when the ARM64 binary's Build ID/signatures match |
| Minecraft 1.26.66.1 | Exact binary profile added in v1.5.1; v1.6.5 adds corrected and signature-locked environment queries plus native matrix validation |

**Important:** A successful CI build does not prove on-device compatibility. The renderer checks native game signatures and may refuse to activate on an unmatched game binary. Do not assume all Minecraft patch versions support 3D lyrics.

## Installation

Install `LeviMusic-1.7.1-arm64-v8a.levipack`. The optional companion is named **LeviMusic - Aurelis Symphony**. Open it once to enable automatic Bridge pairing; if it is absent or unreachable, the same LeviPack keeps using Aurelis fallback.

## New in v1.7.1 Stable

- Restores authentic per-word timing across QRC, nested TTML, enhanced LRC, Bridge, Aurelis, and imported offline lyrics.
- Splits Japanese, Chinese, and Korean lyric lines into timed 3D pieces instead of revealing a short line all at once.
- Adds Minecraft Style and Smooth 3D fonts; Minecraft Style is the default, slightly more pixelated, and has no black outline.
- Adds a centered five-line Now Playing lyric timeline with word progress and improved romanized readings.
- Separates Search, Queue, and Playlist, improves decorated-title matching, and preserves word markers in offline lyrics.
- Smooths 3D lyric exits and lets the compact HUD be dragged through LeviLauncher's Customize Controls editor.

## New in v1.7.0 Stable

- Unified the previous Standard and Standalone packages.
- Strengthened recordable PCM cave reflections and added Auto/Cave/Underwater diagnostic selection; Immersive Sound remains WIP.
- Added twelve configurable keyboard actions. Opening the player by keybind focuses Search and opens text input immediately.
- Added Compact UI [WIP], denser player controls and right-side tabs, scrollable result/playlist lists, and a category-sidebar Settings layout.
- Renamed and compacted the companion app and added an automatic-pairing tutorial.

## Fixed and improved in v1.6.11

- Standard no longer retains Minecraft `BlockSource` receivers after their callback ends.
- Room and cave probing now completes synchronously while the live world receiver is valid.
- Fixes the world-entry crash introduced by the v1.6.10 environment probe.

## Fixed and improved in v1.6.10

- Standard filters live block-query receivers against the current player position so distant world queries cannot replace the active room/cave source.
- Environment diagnostics now report whether a recent near-player BlockSource is available.
- Immersive Sound and 3D Lyrics Beats remain Standard-only.

## Fixed and improved in v1.6.9

- Standard now obtains the active `BlockSource` from Minecraft's own verified block-query calls instead of relying on guessed object offsets.
- Room and cave probes now use the live world receiver, so enclosed spaces can switch Bridge playback to the cave environment reliably.
- Immersive Sound and 3D Lyrics Beats remain Standard-only.

## Fixed and improved in v1.6.8

- Immersive Sound and 3D Lyrics Beats are now Standard-only; Standalone no longer exposes or runs either experiment.
- Standard preserves environment updates sent before playback begins and periodically resynchronizes the active environment with Bridge.
- Room/cave detection covers higher ceilings and irregular walls, while a stronger PCM reflection chain makes indoor echo easier to hear.

## Fixed and improved in v1.6.7

- Standard immersive sound now runs through PCM processing so cave reflections and underwater filtering are retained by internal screen recording.
- Standalone fixes an Android 16 JNI constructor crash and adds a recordable early cave reflection.
- Cave/interior detection is stable across short block-query gaps, with stronger reflections and a longer decay.
- Playback pauses on world exit, resumes on re-entry only when auto-paused, and Bridge playback stops when Minecraft exits.

## Improved in v1.6.6

- Standard and Standalone now use a tunable environmental reverb path instead of relying on equalizer changes alone.
- Cave and interior detection scans a wider volume, including larger rooms and broad caves.
- Underwater audio keeps more bass presence while applying a much stronger high-frequency roll-off.
- Environment transitions refresh both the equalizer and reverb for the current playback session.

## Fixed in v1.6.5

- Corrected an invalid native matrix-stack receiver and added fail-closed matrix validation for Minecraft 1.26.66.1.
- Replaced the non-working Block-name layout guess with exact-build water and enclosure queries.
- Standard Bridge now refreshes its audio effects when the detected environment changes in the same playback session.
- Cave/interior reverb is stronger and underwater playback uses a clearly audible low-pass profile.

## New and fixed in v1.6.4

- Added Repeat and playlist-only Shuffle controls to Now Playing in both variants.
- Song and public YouTube playlist URLs can be pasted directly into the mod. Tracks imported from a public playlist can be added to saved playlists.
- Search, Up Next, and playlist rows now show cover art and artist names.
- Disabling LeviMusic through LeviLauncher Mod Menu now immediately hides the HUD and removes its touch targets.
- Saved playlists reliably loop from the last track back to the first.
- Added configurable keyboard bindings for opening the player, Previous, Next, and Play/Pause.

## Fixed in v1.6.3

- Standard/Bridge mode now always exposes the automatic **Offline** playlist in Minecraft.
- Before returning playlist data to the mod, Bridge reconciles the Offline playlist with downloaded and imported audio files stored by the app.
- Duplicate Offline entries are suppressed. This hotfix does not change Standalone playback.

## Fixed and improved in v1.6.2

- Offline non-Latin lyrics no longer display a **Font unavailable** placeholder in the 3D world. A line that cannot be rasterized and has no usable romanization is omitted from 3D while its HUD lyric remains available.
- Playlist playback now follows the saved order in Full and Standalone, keeps Up Next in the same sequence, and loops to the first track after the last.
- Standard settings include a dedicated **Experimental** tab for 3D Lyrics Beats; this experiment is not included in Standalone.
- HUD lyrics can be switched independently and positioned at Up Left, Up Right, Down Left, or Down Right around the compact player.
- Opening the music menu while moving no longer leaves the Minecraft player walking after the movement touch is released.

- The in-game **DL** action accepts Aurelis track IDs of supported lengths and recognizes actual MP3, M4A, WebM, Ogg, AAC, FLAC, and WAV data even when an audio gateway sends a generic content type. Standalone downloads do not rely on the separate playback probe.
- Bridge retries its offline download through Aurelis if the primary YouTube audio URL fails. An unavailable audio service can still prevent a download.
- Latin words separated by enhanced LRC timestamps, and readable CamelCase phrases in local LRC, retain their spaces. CJK lyrics are preserved.

## New in v1.6.0

- Import a public YouTube or YouTube Music playlist URL from **Playlists** in the Bridge app, or paste it into the in-game playlist name field. Bridge uses NewPipeExtractor first and Aurelis as a fallback; Standalone uses Aurelis first and a public page fallback. The playlist title and track list are stored locally. Private playlists and unavailable entries cannot be imported.
- In Full mode, use **Save to Offline** in the Bridge app or tap **DL** on an in-game search result. Bridge saves audio and any available synchronized LRC into an automatically created **Offline** playlist. You can also import local audio files and matching `.lrc` files together through the Bridge app's Android file picker, or add a matching LRC later.
- In Standalone, tap **DL** on an in-game online search result to download its audio and available synchronized lyrics. You can also place audio files and same-name `.lrc` files manually in the mod configuration directory's `music/` folder (beside `settings.conf`). Open **Playlists → Offline**, or search for `offline`. Supported extensions: MP3, M4A, AAC, OGG, Opus, FLAC, WAV, MP4, and WebM, subject to Android's codec support.
- Rename or delete playlists from the in-game list using **R** and **X**; tap **X** twice to confirm deletion. Bridge playlists can also be renamed or deleted in the app. Removing a playlist does not delete its downloaded audio.

## Changes in v1.5.1 stable

- Added an exact ARM64 3D renderer profile for Minecraft 1.26.66.1 based on its Build ID and seven verified instruction signatures. The maintainer reported 3D lyrics working on 1.5.1; changes in 1.6.0 still need device testing.

## Previous v1.5.0 changes

- Adopted the provided 3D lyric layout as the default for new installs, while retaining existing user settings. An empty `chruServer` uses the hosted Aurelis endpoint.
- Renamed the mod to **LeviMusic - Aurelis Online** and added a four-page settings panel inside the game.
- Create playlists, add search results using **P+**, open playlists, and remove songs with **X** in both modes.
- Improved settings and playlist persistence with temporary files and backups; Bridge playlists migrate without deleting the previous copy.
- Previous 3D lyric transitions, Unicode rendering, font choices, and color palettes are included.

## Troubleshooting

- **Music controls do not respond:** confirm the Bridge APK and full LeviPack use the same release version and that pairing is complete.
- **No 3D lyrics:** check the exact Minecraft ARM64 build; turn on the 3D feature only on compatible builds. Try Legacy 2D lyrics separately. See [3D technical notes](docs/WORLD_LYRICS_3D.md).
- **No lyric lines or recommendations:** third-party sources may be unavailable, rate-limited, or missing timestamp information for that recording.
- **Standalone cannot play:** check access to the hosted Aurelis Symphony API. An individual YouTube stream can be blocked despite successful search; test an original demo track to separate server connectivity from upstream audio restrictions.

Please report reproducible issues through [GitHub Issues](https://github.com/TerserahGw/levimusic-android/issues), including Minecraft version, device architecture, mod version, and relevant logs without private tokens.

## Distribution and updates

- GitHub Releases: [download and changelog](https://github.com/TerserahGw/levimusic-android/releases).
- LeviLauncher **External Mods / LeviModHub**: catalog metadata lives in [levimod.json](levimod.json), once the catalog entry is accepted by its maintainers.
- For a future release, keep the **version** and **minecraft_versions** in levimod.json aligned with its Git tag and verified support. Catalog entries must not claim unsupported renderer versions.

## License and acknowledgments

Licensed under **[GNU GPL v3](LICENSE)**. See [third-party licenses and acknowledgments](THIRD_PARTY_LICENSES.md) for external components and credited references. Respect applicable platform terms for any online media sources.

## Beta3 renderer and audio notes

- Modern UI uses Android WebView and a local JNI bridge. The Activity locator no longer embeds the MultiplayerServerListing reference byte signature; it uses the existing Java lookup and an independently written resolver based on standard JNI operations and the pinned preloader. The reference project inspired the architecture, not the music UI. Compatibility and third-party licensing have not been independently audited.
- Classic is the default menu. Experimental crossfade is Bridge-only, disabled by default, with a 1–10 second duration (5 seconds initially). It prepares a second player only near the end of a track or on a manual transition. If a stream is not ready, a normal transition may occur.
- Cinematic AFK View is removed from the Beta3 runtime; old configuration entries are ignored.

## Beta6 experimental embedded engine
Without a paired Bridge, LeviMusic first tries the local NewPipeExtractor v0.26.5 catalog/resolver packaged inside the native library. The existing Android MediaPlayer handles playback; Media3 and Bridge DSP are not embedded yet. No extra APK or localhost service is needed for this path. Public playlist imports are bounded to 120 tracks / five pages per local operation. Connection settings allow enabling/disabling the embedded resolver and Aurelis search/playback fallback separately. Lyrics and offline download features retain existing source handling; the fallback switch is not an offline or network-privacy mode. Local calls are bounded by a network deadline and cancelled on mod disable. Upstream changes or source restrictions can still prevent playback. Test in the unpaired mode, with Aurelis fallback off, then play a permitted public source and inspect the LeviMusicEmbedded log tag and displayed engine label. A compiled package does not establish on-device playback compatibility.

Build: run `gradle -p embedded_engine stageEmbedded`, dex all staged runtime JARs with Android SDK D8 (API 28), run `embedded_engine/pack.py`, then use the existing NDK/CMake build. The exact commands are in `.github/workflows/build.yml`. See THIRD_PARTY_LICENSES.md and LICENSE.
