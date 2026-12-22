# Aurelis Lyra — Feature Guide (1.9.7)

Lyra is Embedded-only. No separate Bridge app or pairing. NewPipeExtractor, Media3 and optional hosted Aurelis Symphony fallback remain. Declarative Lyra catalog extensions are supported; arbitrary Orpheon ZIP/JS extensions and device-wide storage scanning are not claimed.


## Environment Visual Studio

Modern UI now exposes environment visuals from the **Cosmetic** navigation entry instead of scattering their controls through the main Settings pages. The browser and preview/settings panes scroll independently, category/search/status filters remain available, and every supported environment entry has a lightweight 2D preview. The Studio covers Aurora, Celestial Nebula, Meteor Shower, Constellations, Astral Halo, Celestial Stream, Living Atmosphere, Musical Trails, Ground Visualizer and Holographic Now Playing.

Aurora has a dedicated global on/off control. Turning it off suppresses both Realistic and Classic Aurora rendering without erasing mode, intensity, color, height, layer or music-reactivity settings. The existing Custom-atmosphere Aurora flag remains separate. Fresh installs keep Aurora enabled; existing configuration files are not overwritten.

Environment Studio follows the active Modern UI style. Ambient uses lightweight surfaces, Frosted Glass uses blurred translucent surfaces, and Light Glass interactive lighting is limited to actionable cards, category tabs, filters, search and controls. Preview artwork receives only a restrained glow/refraction treatment. Reduced quality and off-screen paths avoid unnecessary interactive-glass work.

## Library & discovery

The reorganized Library separates personal collections, smart mixes, offline/device music and user-created playlists. Modern UI uses horizontal category filters and a dedicated collection detail view; Classic UI uses category folders. Search and playlist imports use internal incremental requests rather than numbered user-facing pages. Current protective ceilings include 500 saved playlists and 5,000 tracks per supported collection/search/import; provider restrictions, timeouts and file-size limits can reduce actual results. Local device scanning is not the same as a saved playlist import.

- Favorites, Recently Played, Recently Added and Most Played.
- Daily Mix (history/favorites), Discover Mix (unheard related candidates), On Repeat (most-played tracks), Forgotten Favorites (favorites outside recent listening).
- Discover Mix depends on collected related-track candidates and may be empty at first. It is not a cloud recommendation service.
- Listening time uses actual elapsed playback time rather than seek distance; day buckets use UTC. Daily, last 7 days, last 30 days and all-time summaries are available.
- Artist and album exploration uses search and available metadata, with public album links supported. A complete provider-native artist discography is not guaranteed.
- Queue edits, multi-select, downloads and sorting are exposed through different controls in Modern and Classic UI; not every control has identical UI parity.

## Offline downloads

Save supported online audio with available synchronized lyrics and romanization; manage downloaded songs from Offline. Embedded also supports manually placed audio and same-stem LRC files in its configuration `music/` directory. Downloads are serialized with retry handling. Pause generally takes effect between tracks; active transfers may take time to cancel. Android codec support and provider availability determine playable formats. Local Storage is read-only and does not copy or delete original device music.

## Audio

Equalizer bands: 31, 62, 125, 250, 500, 1000, 2000, 4000, 8000 and 16000 Hz. Each supports -12 to +12 dB. Presets: Flat, Bass Boost, Vocal, Rock and Pop. PCM DSP requires Embedded Media3; the legacy MediaPlayer fallback does not provide the same DSP.

Quality profiles (Auto, Low, Normal, High) select supported stream bitrates; Auto is a selection heuristic, not continuous network-adaptive streaming. Crossfade is available in the Embedded engine (fresh settings may enable it), with 1–10 second duration (default 5 seconds). Playback preparation, prefetch and recovery reduce interruptions but do not guarantee true gapless transitions.

Immersive Sound includes Auto/Cave/Underwater modes. Automatic detection requires compatible native game bindings. Loudness normalization and reactive ambient also depend on the active audio processor.

## Lyrics & UI

Word timing is retained from supported provider data, including AMLL and native NetEase YRC; improved recording matching, source resolution and lyric prefetching are available for Embedded. When word timing is unavailable, line timing is used. Lyrics Studio can choose an alternative source for the current recording and retain a timing offset. 3D Floating Lyrics are local to the player and use exact native profiles; see [3D renderer documentation](https://github.com/TerserahGw/levimusic-android/blob/release/1.8.3-stable/docs/WORLD_LYRICS_3D.md).

### 3D Lyrics Studio (v1.8.3 Stable)

- Animation: Classic, Edit, Karaoke, Cinematic, Typewriter, Wave, Impact, Elastic and Drift. Independent entrance, idle and exit controls. Bitmap glyphs support character animation; shaped Unicode remains grouped to preserve text shaping.
- Placement: Scatter, Orbit, Arc, Vertical Stack, Ground, Cinematic, Front View and Spatial Flow; Scatter, Orbit, Arc and Cinematic have adjustable third-person world coverage up to 360°. Stack, Ground and Front prioritize readable arrangements. Ground lyric placement is feet-relative, not terrain-aware.
- Size & Scale: live 25–400% Universal or separate First Person, Third Person Back and Third Person Front controls, independent of Cinematic AFK View. Legacy placement migrates to Scatter for ordinary views; existing preset IDs remain stable.
- Tracking: Player, Camera, World Anchored, Elastic and Legacy; configurable spacing, depth, anti-overlap and smoothing.
- Visual effects: simulated glow, RGB split, sparkle particles and motion trails; solid, gradient, rainbow, album, custom and three-stop Aurora gradient colors; timestamp-triggered lyric sparkles, refined soft glow and depth shadow; four typography treatments and selectable adaptive visual quality profiles.
- Experience: optional intro, ending, instrumental styles, live preview, dynamic lyric focus and environmental response. Presets include six built-in intensity profiles and three reusable custom slots.
- Audio reactive: FFT bands, onset and confidence-gated tempo; pulse, bounce, reactive glow/split/particles/trail, Spectrum Ring and PCM Waveform. Auto Director smoothly adjusts intensity using measured audio energy. Requires supported PCM; fallback does not invent spectrum data.

- Timing and effects: improved CJK segmentation, configurable grouping, active-word emphasis, next-line preview, previous-cue controls, Echo, Glitch and Dissolve.
- Motion: adaptive high-speed placement, predicted player motion, adjustable forward distance and flight cone, inferred low posture, camera inertia, recovery and optional Flight Debug Log. Ground and World Anchored keep distinct behavior.

### HUD (v1.8.3 Stable)

The music HUD has six themes, size and position controls, and optional cover, artist and progress display. The lyric overlay can be positioned independently using horizontal/vertical sliders, with size, opacity, alignment, four text colors, background and outline controls. Legacy attached positions remain available.

### Flight & Motion

- Flight Stabilizer presets: Custom, Responsive, Balanced and Cinematic. Custom strength is adjustable from 0–100% (default 80%).
- Universal motion stabilization, speed-adaptive angular, vertical, turn and depth damping, render-frame prediction and smooth recovery help reduce movement-induced jitter. Packed-page reservation, third-person framing and bounded final projection correction reduce abrupt layout changes in supported tracking modes.
- Independent depth, spacing and vertical spread controls refine the flight composition across first person and both third-person perspectives. Camera Follow uses camera-relative packing; Player and Elastic Follow retain world-relative motion with bounded trajectory lead. World Anchored retains its fixed positions.
- Guarded read-only native camera and Elytra detection uses the verified Minecraft 1.26.66.1, 1.26.70.3 and 1.26.71.1 binaries. Other builds use existing estimates and fallback behavior. The synchronized render pose, continuous high-speed position estimate, glide-aware depth and recovery reduce tick-induced jitter without moving World Anchored lyrics. Diagnostic logging is available. These flight stabilization settings are separate from the optional Cinematic AFK View.

### HUD Karaoke & Capsule Highlight

- Full-line karaoke shows upcoming words dimmed and highlights sung words using the selected color. Styles: Instant, Smooth Fade, Progressive and Capsule Highlight. Aurora Karaoke has been removed; older capsule settings are mapped to Capsule Highlight.
- Capsule Highlight uses a configurable fixed viewport width and a fixed height for the selected font size, padding and romanization settings; lyric changes do not resize it. It stays visible in the normal HUD context during pause, instrumental gaps and missing lyrics when enabled.
- Only the current lyric is displayed; short lines are centered, longer lines may be split into two sequential parts at suitable word/cue boundaries, and lines that do not fit scroll horizontally. Part changes use a short slide/crossfade. Word highlights follow source timestamps; line-only timing uses proportional progress.
- Optional elapsed time and spectrum bars, smooth cover-color transitions, and romanized readings. Instrumental symbols use authentic end timing where available and a conservative estimate for unusually long line-only gaps; this is not real-time vocal detection.
- Other karaoke styles retain optional previous/next lyrics, width, wrapping and alignment controls. Capsule Highlight hides incompatible controls instead of deleting saved settings.
- HUD appearance options include Fade, Slide, Scale, Smooth and Lyric Float; romanized visibility and size (40–100%), reading gap, transition (0–1000 ms), slide, width, padding, character limit, exit timing, background rounding, music-panel opacity and equalizer visibility where applicable.
- Three reusable HUD preset slots, built-in preview presets and approximate Modern UI previews. Text widths are measured using cached Android Paint approximations; exact launcher rendering may vary.

### Settings & performance

- Reorganized Modern and Classic settings, contextual visibility, Basic/Advanced preference, Modern settings search and section reset.
- Retains Classic per-category scroll and Modern navigation/scroll during the game session, with settings saved locally across restarts. UI navigation is session-scoped, not a permanent navigation bookmark.
- Cached lyric layouts and scrolling metrics, adaptive effect/geometry budgets, distance/frame-pressure LOD, cue snapshot reuse, fewer per-frame allocations and optimized timestamp lookup. These changes reduce avoidable work but do not guarantee a particular FPS or RAM usage.

Native camera orientation is approximate; player and blocks may occlude world text. Shader bloom, terrain-aware occlusion and asynchronous FFT are not included. Test visual quality and frame rate on the exact device and game build.

On supported Modern UI profiles, fresh defaults depend on the device tier: Classic for Low, Modern Lite for Medium and Modern Full for High. Other builds default to Classic. Existing renderer settings are retained. Settings organize playback, HUD lyrics, 3D lyrics, flight/motion, visual effects, interface and engine/connection/keybind controls. Modern UI provides settings search and section reset. Horizontal scrolling and transparent edge masks preserve the ambient background. Sliders require deliberate horizontal movement or plus/minus controls instead of changing on a vertical swipe.

Settings, playlists and histories are stored locally. Keep backups before updating. For build and release history, see [GitHub Releases](https://github.com/TerserahGw/levimusic-android/releases).

## Global Visual Quality and Ambient Environment (1.9.1)

- Low, Medium, High, Ultra and persistent Custom presets. Ultra is manually selected; device detection never automatically selects Ultra. Quality selection does not change the chosen layout, colors, font size, tracking mode or placement.
- Adaptive Performance uses measured frame time plus available Android thermal and memory signals, where supported. Optional geometry is reduced before core lyrics; recovery is hysteretic. No specific FPS or hardware benchmark is promised.
- Ambient Environment is on by default in current fresh settings (existing preferences are retained). Aurora, stars, fireflies, petals, dust, mixed styles, audio-reactive ground effects and album-palette transitions are available.
- Up to three world-anchored Aurora curtains, independent radius and curtain size (25–400%), altitude, speed, brightness and palette controls. Horizontal travel is smoothed and sky Y remains anchored by default; optional player-relative altitude is available.
- Ultra increases ambient particle capacity from 400 to 560, ground segments from 64 to 96, curtain segments from 48 to 64 and gradient bands from three to five. It enables budgeted secondary particle and 3D lyric halos where permitted by settings and frame pressure. These are ceilings, not guarantees of visible counts.
- Ground visualizer fades for confirmed water/gliding and sustained airborne movement according to the hide settings. Native state availability depends on the game profile. Ground position defaults to player-relative; optional adaptive ground height uses a cached center-column terrain sample when available. The default offset is -16 (0.1-block units); existing saved offsets are preserved.
- Independently adjustable Nebula, Meteors, Constellations, Astral Halo and Celestial Stream: altitude (-20–160 blocks), radius (8–220 blocks), size (25–400%), speed, density, intensity and palette. Nebula uses layered soft geometry, not native raymarching. Composition presets restore Custom without changing global quality or the master enable.
- Incremental terrain/water cache and atmosphere director fade for enclosure and underwater evidence; unknown or stale evidence falls back to neutral. Optional Manual / Adaptive / Hybrid PCM reaction with per-effect response, energy-based scene selection and lyric visibility protection. Energy/lyric timing are estimates, not source-separated vocal/chorus detection. Twin Spectrum, Energy Field and Pulse Wavefront ground styles; optional Capsule Music Glow.
- The aurora is simulated geometry, not a true volumetric shader. Actual in-game rendering, depth behavior, frame pacing and native sky/time-of-day integration require separate verification; no time-of-day adaptation is claimed.
- Capsule line splitting preserves UTF-8 offsets for karaoke and estimates untimed part transitions by codepoint count, rather than UTF-8 byte count.

## Resonance (1.9.6)

- Modern UI Glass Evolution offers Ambient, Frosted and Light Glass; Frosted has fixed 75% backdrop opacity, and Light has an adjustable backdrop (0% opacity by default). Availability adapts to quality and compositing capability.
- Shared Resonance audio signals drive celestial, living environment and ground styles. Holographic Now Playing artwork uses adaptive 48/72/96/144-pixel grids according to visual quality.
- Expressive 3D Lyrics and Cinematic Director 2.0 refine music-aware presentation; cinematic mode remains experimental and off by default on the exact supported profiles.
- Universal Keybind 2.0 exposes 48 actions in Classic and Modern settings. Defaults: O (open/close), U (search), J/K/L (previous/play-pause/next), H (HUD); the remaining 42 are unbound. Physical key support depends on the launcher and Android input delivery.
- Adaptive Device remains on by default; resource usage and runtime appearance depend on the device and settings.

## 1.9.5

- Audited native profile for Minecraft 1.26.71.1, with compatible Cinematic AFK View and adaptive Modern UI defaults.
- Minecraft-style 3D lyric glow preserves pixel glyph geometry; mixed-script lyric rasterization and visual budget fallback are improved.

## Cosmos (1.9.4)

- Realistic and Classic Aurora modes have separate contextual controls. Realistic mode exposes intensity, thickness, length, width, speed, waves, rays, layers, glow, opacity, colors, music response, volume, seed, distance, altitude, height and density.
- Realistic Aurora uses layered geometry with two-sided visibility; it is not a raymarched volumetric shader.
- World and Classic deep-space, meteor and constellation modes; astronomical mode uses catalog star directions and observer latitude/longitude and sky-time controls. Milky Way, constellation names, line opacity and thickness, and star brightness are configurable.
- Astronomical line clipping, angular visibility prioritization and geometry reservations help keep visible lines and stars stable under camera turns and budget pressure.
- Cinematic AFK View remains an optional, experimental, music-aware camera experience on the audited Minecraft 1.26.70.3 and 1.26.71.1 profiles only; disabled by default. Camera coverage and terrain loading remain limited by the game.

## Compatibility and upgrade

Exact audited ARM64 Minecraft 1.26.70.3 and 1.26.71.1 support joins the existing 1.26.52, 1.26.60, 1.26.62.1 and 1.26.66.1 native profiles. Native bindings fail closed on incompatible binaries. No game library is bundled.

Keep a backup of settings, playlists and downloads before upgrading. LMPL3 reads older library formats, but older builds cannot read LMPL3. Bridge-private files and unsupported IDs are not automatically migrated. Live provider availability, Minecraft profile support and real-device performance are not guaranteed by host tests.

## Camera Settings (1.9.3)

On the exact audited Minecraft 1.26.70.3 and 1.26.71.1 profiles, Camera Settings is a top-level category in Classic and Modern UI, with Cinematic AFK, Camera Movement, Music Reactivity, Smart Shot Director, Cinematic Lyrics, Transitions & Bars and Stabilization pages. Cinematic AFK View remains experimental and off by default. The navigation changes preserve existing setting keys and ranges. 3D effects are grouped with 3D lyrics and atmosphere settings with Environment Visual.
