# LeviMusic - Aurelis Online — Feature Guide

Current stable: [v1.7.5](https://github.com/TerserahGw/levimusic-android/releases/tag/v1.7.5). See the [README](README.md) for installation and compatibility.

## Playback engine support

| Feature | Bridge | Embedded |
| --- | --- | --- |
| Online search and public playlist imports | Yes | Yes |
| Public Spotify track, playlist and album links | Yes | Yes (matching supported recordings) |
| Optional Spotify-related source extensions | Yes | No |
| Playback without companion | No | Yes |
| Media3 playback | Yes | Enabled by default; MediaPlayer fallback |
| Offline music and available synced lyrics | Yes | Yes |
| Local Storage device folder scanning | Yes (permission required) | No |
| Queue management, playlists and smart collections | Yes | Yes |
| Listening statistics | Local to Bridge | Local to Embedded |
| 10-band PCM EQ / loudness / immersive processing | Media3 | Media3 only |
| Experimental crossfade | Yes | Async playback path |
| 3D Lyrics Beats | Bridge audio | Not guaranteed |
| Cross-source duplicate recording checks | Yes | ID-based checks; not full parity |

Aurelis Symphony is an optional hosted fallback, not a third full-featured library engine. Availability depends on the active source, network and Android playback backend.

## Library & discovery

The reorganized Library separates personal collections, smart mixes, offline/device music and user-created playlists. Modern UI uses horizontal category filters and a dedicated collection detail view; Classic UI uses category folders. Search and playlist imports use internal incremental requests rather than numbered user-facing pages. Current protective ceilings include 500 saved playlists and 5,000 tracks per supported collection/search/import; provider restrictions, timeouts and file-size limits can reduce actual results. Local device scanning is not the same as a saved playlist import.

- Favorites, Recently Played, Recently Added and Most Played.
- Daily Mix (history/favorites), Discover Mix (unheard related candidates), On Repeat (most-played tracks), Forgotten Favorites (favorites outside recent listening).
- Discover Mix depends on collected related-track candidates and may be empty at first. It is not a cloud recommendation service.
- Listening time uses actual elapsed playback time rather than seek distance; day buckets use UTC. Daily, last 7 days, last 30 days and all-time summaries are available.
- Artist and album exploration uses search and available metadata, with public album links supported. A complete provider-native artist discography is not guaranteed.
- Queue edits, multi-select, downloads and sorting are exposed through different controls in Bridge App, Modern and Classic UI; not every control has identical UI parity.

## Offline downloads

Save supported online audio with available synchronized lyrics and romanization; manage downloaded songs from Offline. Embedded also supports manually placed audio and same-stem LRC files in its configuration `music/` directory. Downloads are serialized with retry handling. Pause generally takes effect between tracks; canceling pending tracks does not guarantee that an active Bridge transfer stops immediately. Android codec support and provider availability determine playable formats. Local Storage is read-only and does not copy or delete original device music.

## Audio

Equalizer bands: 31, 62, 125, 250, 500, 1000, 2000, 4000, 8000 and 16000 Hz. Each supports -12 to +12 dB. Presets: Flat, Bass Boost, Vocal, Rock and Pop. PCM DSP requires Bridge or Embedded Media3; the legacy MediaPlayer fallback does not provide the same DSP.

Quality profiles (Auto, Low, Normal, High) select supported stream bitrates; Auto is a selection heuristic, not continuous network-adaptive streaming. Crossfade is experimental and off by default, with 1–10 second duration (default 5 seconds). Playback preparation, prefetch and recovery reduce interruptions but do not guarantee true gapless transitions.

Immersive Sound includes Auto/Cave/Underwater modes. Automatic detection requires compatible native game bindings. Loudness normalization and reactive ambient also depend on the active audio processor.

## Lyrics & UI

Word timing is retained from supported provider data; when unavailable, line timing is used. Lyrics Studio can choose an alternative source for the current recording and retain a timing offset. 3D Floating Lyrics are local to the player and use exact native profiles; see [3D renderer documentation](https://github.com/TerserahGw/levimusic-android/blob/release/1.7.5-stable/docs/WORLD_LYRICS_3D.md).

Modern UI defaults on the verified 1.26.66.1 profile unless a user setting already exists. Other builds default to Classic. Modern Settings categories cover playback, equalizer, audio effects, lyrics, 3D lyrics, first person, other cameras, interface/HUD, engine/connection and keybinds. Horizontal scrolling and transparent edge masks preserve the ambient background. Sliders require deliberate horizontal movement or plus/minus controls instead of changing on a vertical swipe.

Settings, playlists and histories are stored locally. Keep backups before updating. For build and release history, see [GitHub Releases](https://github.com/TerserahGw/levimusic-android/releases).
