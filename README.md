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

## 1.9.10 Stable candidate

- **Stable candidate (plain 1.9.10):** label/version flip from the
  Beta17 source for device testing; no feature or behaviour
  change. Not merged or released yet. See docs/1.9.10-STABLE.md.

## 1.9.10 Beta

- **Beta17 "Baris Nyata" (1.9.10017 Beta):** hotfix baris
  lagu/library tidak muncul ("m is not defined"). Sejak Beta11,
  `row()` dan `addName()` meng-assign `m` / `meta` / `kind` lewat
  koma setelah `dataset.fid` tanpa deklarasi; WebUI berjalan di
  strict mode sehingga baris pertama melempar ReferenceError dan
  hasil search serta daftar library tidak pernah render. Sekarang
  ketiganya dideklarasikan (`var m`, `var meta, kind`). Guard
  baru strict-eval `row()`/`addName()` dan terbukti FAIL di html
  Beta16. Native dan embedded engine tidak berubah.
  See docs/1.9.10-BETA17.md.

- **Beta16 "Cari Aman" (1.9.10016 Beta):** hotfix crash saat
  mengetik/mencari. Beta15 `pollSuggestions` deleted the JNI
  local ref for the suggestions array, then reused the freed
  ref to rebuild `hintJson` (use-after-free on the search
  suggest debounce). The array now stays alive until the
  rebuild finishes and is released exactly once after
  `hintJson_=safe`. WebUI malformed-row guards hardened and a
  failed render now retries on the next poll. Embedded engine
  unchanged from Beta15. See docs/1.9.10-BETA16.md.

- **Beta15 "Pulih Nyata" (1.9.10015 Beta):** hotfix/polish,
  Stable postponed. Search empty / songs not playing hardened:
  full-row list fingerprint (middle-only changes re-render),
  partial snapshot salvage instead of a frozen menu, stuck-search
  watchdog, visible command rejections and the real provider
  resolve error surfaced. Snapshot JSON hardened (cosmetics
  numbers, suggestions, size caps). Music Player duration bloom
  anti-boxy: feathered 27-stop profile and radial end caps, no
  hard edges. See docs/1.9.10-BETA15.md.

- **Beta14 "Bloom Tenang" (1.9.10014 Beta):** final polish
  before Stable. The Music Player duration bar comet tail is
  removed for a uniform glow bloom along the filled portion
  (anti-clip, no capsule or ball), and snapshot handling is
  hardened so a malformed poll can never blank the menu.
  See docs/1.9.10-BETA14.md.

- **Beta13 "Snapshot Pulih" (1.9.10013 Beta):** hotfix for a
  Beta12 malformed snapshot JSON (double closing brace after
  the cosmetics segment) that made the WebUI fail to parse
  every poll, so search, history and queue rendered empty.
  User data was never lost; display only. A regression guard
  now assembles and parses the snapshot tail. See
  docs/1.9.10-BETA13.md.
- **Beta12 "Comet Sejati" (1.9.10012 Beta):** the Music Player
  duration bar comet is rebuilt as a measured tail sprite (no
  capsule, neutral white, scrub thumb and bubble, honest buffering
  pulse), with a lyric hierarchy ladder, stronger cover caption
  contrast, toggle indicator dots, FLIP animation on Home and
  Cosmetic Studio, and `revs.*` segment signatures so unchanged
  lists are not re-stringified every poll. The native snapshot
  segment cache is completed: savedCollections, extensions,
  cosmetics, profiles and settings resolve through an input-keyed
  cache with byte-identical output and revisions that bump only
  on real change. Classic menu i18n stage 1 translates Classic
  labels for Latin-script languages (Indonesian, Spanish,
  Portuguese, German, French, Turkish) from the existing WebUI
  dictionary — 458 of 675 setting labels are in the dictionary,
  the other 217 stay English for now, and Japanese/Korean/
  Russian/Chinese/Hindi stay English in Classic until the Classic
  renderer's glyph coverage is proven; usernames are never
  translated and language changes apply immediately without
  reopening. Copy diagnostics now includes Discord
  status/fallback and Last key lines. Incursion unchanged. See
  [docs/1.9.10-BETA12.md](docs/1.9.10-BETA12.md).
- **Beta11 "Kendali Comet" (1.9.10011 Beta):** keybinds work in
  every state — native dispatch with the menu open or closed in
  Modern and Classic, Classic typing no longer swallows binds,
  stuck modifiers expire, Esc is bindable, media keys act as
  secondary defaults, and a Last key card in Advanced > Keybinds
  shows the last real physical key, its action and source, with
  optional toast feedback and a test mode. The Music Player
  duration bar is redesigned as a thin white track with a comet
  glow head, scrub bubble and honest buffering shimmer. Plus
  Beta10 cluster fixes, animated Queue/Library/Search lists,
  continuous HUD letter sweep, a Special Environment preview
  scrub slider, Discord fallback error classification, settings
  flush on disable and snapshot revision optimisation. Incursion
  unchanged.
- **Beta10 "Terasa Nyata" (1.9.10010 Beta):** sliders preview live
  while dragging, Settings and Music Player rows update in place,
  and the Discord status updates in the open tab. HUD Progressive
  and Smooth karaoke sweep per letter like singing; Music Player
  romanization follows its setting; 3D romanization gets measured
  rows on Front View, Vertical Stack and Arc. Special Environment
  chorus, seek and cave transitions are seamless with a quiet verse
  and gradual chorus reveal, HUD-zone protection and a
  representative preview before the master toggle is on; Incursion
  is unchanged. Discord presence is honest: no placeholder Paused,
  fallbacks honour the chosen activity type, tiered backoff with a
  Retry connection row and translated status text. Exact-output
  optimisation throughout. See
  [docs/1.9.10-BETA10.md](docs/1.9.10-BETA10.md).
- **Beta9 "Discord Marker Fix" (1.9.10009 Beta):** Beta8 showed no
  Discord presence on a device that had crashed in Beta7, because
  the crash-marker check ignored the marker version and Beta7's
  leftover native-stage marker kept Discord disabled. The marker is
  now honoured only when written by this exact version at a current
  stage; stale markers are deleted and Discord proceeds normally.
  Toggle OFF always reads Off. Activity timestamps are now
  milliseconds (Beta8 sent seconds), the reply echo is shown in
  the status detail, and Discord activity type (Listening default,
  Playing optional) is selectable in Advanced. See
  [docs/1.9.10-BETA9.md](docs/1.9.10-BETA9.md).
- **Beta8 "Discord RPC Bridge" (1.9.10008 Beta):** Discord Rich
  Presence no longer carries the proprietary Discord Social SDK
  whose second native copy crashed the game when toggled on inside
  LeviLauncher (Beta7). An Aurelis-written Java bridge now talks to
  the Discord app's RPC service directly over Binder: no SDK
  payload, extracted library or shim classes, package about 8.8 MB
  smaller, and public/CI builds identical to local builds.
  Settings stay in Settings > Advanced with the same keys and
  default off, launch deferral and the dedicated Discord thread are
  kept, and every failure is a catchable stage-named status instead
  of a crash. Listening falls back to Playing, then drops the
  cover, if Discord rejects a frame; only title/artist/cover/timing
  are sent, no account login. See
  [docs/1.9.10-BETA8.md](docs/1.9.10-BETA8.md).
- **Beta7 "Discord Launch Safety" (1.9.10007 Beta):** fixes Beta6
  sticking Minecraft launch on a black screen when Discord Rich
  Presence was carried over ON. Discord never auto-loads during
  launch: a carried-over ON waits for a stable launch (world
  entered or mod menu opened) plus 45 seconds, an explicit
  in-session toggle may start sooner, and every risky load stage
  runs on a dedicated Discord thread so a hang cannot stall the
  game. A persistent marker records the load stage; if a load
  ever crashes the process, the next launch keeps Discord off
  with the stage named in the status until toggled off/on.
  Settings stay in Settings > Advanced, default off, no account
  login. See [docs/1.9.10-BETA7.md](docs/1.9.10-BETA7.md).
- **Beta6 "Discord Bridge Fix" (1.9.10006 Beta):** Discord Rich
  Presence settings moved to Settings > Advanced (same keys,
  Classic ADVANCED > DISCORD page). The bridge load failure Ana
  hit in Beta5 is fixed at the root: the Discord dex now loads
  from memory and the SDK library extracts only into validated
  app-private cache, never shared storage, which Android refuses
  for dynamic code. Failures name the exact step in the status
  line and retry on toggle off/on. Discord stays default off
  with no account login; public/CI builds still ship without
  the component and report unavailable. See
  [docs/1.9.10-BETA6.md](docs/1.9.10-BETA6.md).
- **Beta5 "Discord Presence" (1.9.10005 Beta):** optional Discord
  Rich Presence in Settings > Audio (default off; cover and
  progress/end-time toggles, clear status, Classic rows synced).
  It uses the Discord app already on the device with no account
  login and sends only song title, artist, cover and timing,
  targeting Listening with a Playing fallback; loading is lazy
  and failure never touches music. The local beta package
  injects the Discord component, while public/CI builds ship
  without it and report unavailable. 3D Lyrics romanization is
  now separate from HUD romanization with its own default-off
  option (Settings, Music Player and Classic synced). Cosmetic
  Studio preview scroll is kept per category, the 32-token
  word-timing cap is removed, spatial Line stays one straight
  line, and optimisation is exact-output only. Special
  Environment still defaults off; Incursion and Cinematic are
  unchanged and the gameplay camera beat stays removed. See
  [docs/1.9.10-BETA5.md](docs/1.9.10-BETA5.md).
- **Beta4 "Seamless Worlds" (1.9.10004 Beta):** gameplay camera
  beat removed entirely from first/third-person gameplay, including
  its Settings > Audio rows (retired keys purged on load and
  skipped by backup export/import; Cinematic AFK beat unchanged
  exactly). The 30 ordinary Special Environments are polished
  seamless: bright zone now faces the mega structure, chorus
  swells smoothly instead of stepping, particles fade at wrap,
  compact cave/water particles fade near the player, exact
  optimisation with no quality loss; Incursion golden unchanged
  and Special Environment still defaults off. Library
  Recently-added/Most-played/Offline data, stale render
  signatures, Search back, Queue scroll restore, Music Player
  karaoke grapheme clusters and joining scripts, and popup
  resize/orientation reposition fixed. See
  [docs/1.9.10-BETA4.md](docs/1.9.10-BETA4.md).
- **Beta3 "Felt Beat" (1.9.10003 Beta):** gameplay camera beat fixed
  so it is clearly felt soft in first person and both third-person
  perspectives (Beta2 caps were imperceptible on device and the
  envelope-audio fallback starved the beat), settings now also in
  Settings > Audio > Camera beat (toggle, strength, reduced motion,
  synced Modern/Classic); Cinematic AFK and Incursion unchanged;
  optimisation with no quality loss. **Superseded by Beta4: the
  gameplay camera beat is removed entirely.** See
  [docs/1.9.10-BETA3.md](docs/1.9.10-BETA3.md).
- **Beta2 "Living Detail" (1.9.10002 Beta):** the 30 ordinary Special
  Environments gain a per-song model-detail layer inside the same
  world budget (authored trim in each world's material, animated
  moving parts, a far detail ring and shaped atmosphere; Incursion
  unchanged), plus a new gameplay camera beat: a soft rotation-only
  sway to the music during normal gameplay in every perspective,
  on by default at low strength with strength and reduced-motion
  settings, no letterbox, HUD hiding or forced third person, and
  damped while sprinting, flying, turning fast or tapping
  (**removed in Beta4**).
  Popup/player lyric transitions retained; optimisation with no
  quality loss. See [docs/1.9.10-BETA2.md](docs/1.9.10-BETA2.md).
- **Beta1 "Vast Worlds" (1.9.10001 Beta):** the 30 ordinary Special
  Environments rebuilt as vast, majestic surrounding worlds in the
  Incursion class (sky, horizon, giant structure and atmosphere
  around the player, no hero-and-floor stage template; Incursion
  itself unchanged), polished and non-intrusive, with Special
  Environment now defaulting off. Toast visibility over the Music
  Player, stale lyric paint after seek and stuck search load-more
  fixed; popup/animation polish and optimisation with no quality
  loss. See [docs/1.9.10-BETA1.md](docs/1.9.10-BETA1.md).

## 1.9.9 Stable

- **Stable:** Special Environment, Sky Lyrics and Line, 3D Lyrics Studio, redesigned Settings, 12 interface languages, improved lyrics sources, morphing popups and animated Music Player lyric progress, optimised without reducing features, animation, visuals or quality. See [docs/1.9.9-STABLE.md](docs/1.9.9-STABLE.md).

[1.9.9 changelog](release-notes/v1.9.9.md)
- **Beta30 "True Side" (1.9.9030 Beta):** Settings choice popup opens on the
  same side as the tapped value (right value opens right), full
  error/bug audit with found bugs fixed, UI optimized light with
  no quality loss. See [docs/1.9.9-BETA30.md](docs/1.9.9-BETA30.md).
- **Beta29 "Clean Morph" (1.9.9029 Beta):** popup close X removed everywhere (it
  floated far below or over items in Settings), popup title stable
  in one left position in every corner, full popup audit fixes,
  open/close animation improved especially close, UI optimized light
  with no quality loss. See
  [docs/1.9.9-BETA29.md](docs/1.9.9-BETA29.md).
- **Beta28 "Seamless Choice" (1.9.9028 Beta):** popup progressive blur extends to
  the very top edge so no item strip shows above the title while
  scrolling, selected popup item indicator much clearer (accent
  gradient, ring, check in a glowing accent circle), popup
  open/close and Music Player lyric wave animation quality
  improved and optimized light with no quality loss (3D Lyrics
  unchanged). See [docs/1.9.9-BETA28.md](docs/1.9.9-BETA28.md).
- **Beta27 "Progressive Flow" (1.9.9027 Beta):** popup title back to a neat plain
  title with progressive blur (items scrolling up under the header
  blur increasingly the higher they go), springier optimized popup
  open/close morph, and Music Player lyric progress flowing like
  singing with overlapping letter fill and soft word glow instead
  of stiff letter-by-letter typing (3D Lyrics unchanged). See
  [docs/1.9.9-BETA27.md](docs/1.9.9-BETA27.md).
- **Beta26 "True Tempo" (1.9.9026 Beta):** popup header blur contained and neat,
  close animation reverses open with spring stagger back to the
  trigger, and Music Player letter progress follows the song
  tempo instead of moving flat. See
  [docs/1.9.9-BETA26.md](docs/1.9.9-BETA26.md).
- **Beta25 "Letter Progress" (1.9.9025 Beta):** popover morph opens without the
  upward jerk, scrolls vertically only, items neat and aligned;
  Music Player lyrics fill letter by letter with the active letter
  growing, rising and glowing then settling (3D Lyrics unchanged).
  See [docs/1.9.9-BETA25.md](docs/1.9.9-BETA25.md).
- **Beta24 "Anchored Morph" (1.9.9024 Beta):** lyrics no longer clipped at the
  right edge, and every choice popup is a morphing anchored
  popover expanding from its trigger corner with spring motion,
  dots-to-close icon morph, staggered items and adaptive
  positioning. See [docs/1.9.9-BETA24.md](docs/1.9.9-BETA24.md).
- **Beta23 "Morph Capsule" (1.9.9023 Beta):** long lyrics-source capsule at the far
  left of the Lyrics header, every choice popup morphing from its
  button, popup/dialog/sheet/toast following the selected Modern UI
  style, and cover/title/subtitle/active-lyric cleanup.
  See [docs/1.9.9-BETA23.md](docs/1.9.9-BETA23.md).
- **Beta22 "Luxury Worlds" (1.9.9022 Beta):** total rework of the 30 ordinary Special
  Environments into a Luxury World Transform as luxurious as
  Incursion (unchanged exactly), new Unison lyrics source with
  LRCLIB word-sync and plain tier plus failover and diagnostics,
  and 3D Lyrics Spacing in Scale & Size spreading every placement.
  See [docs/1.9.9-BETA22.md](docs/1.9.9-BETA22.md).
- **Beta21 "True Distance" (1.9.9021 Beta):** non-English UI applies on first open,
  player-spatial ring capped against overlap and following distance
  to 12 blocks, Line romanization at primary depth, presets keep
  600% / 12 blocks, romanization contour, no Ultra double shadow,
  Settings optimization with no quality loss.
  See [docs/1.9.9-BETA21.md](docs/1.9.9-BETA21.md).
- **Beta20 "Steady Scale" (1.9.9020 Beta):** selected sub-category labels readable,
  Light Glass capsule highlight visible, Line steady at screen edge
  and after fast movement, large 3D size without overlap in every
  placement, size to 600% and distance to 12 blocks, Settings menu
  optimization with no quality loss.
  See [docs/1.9.9-BETA20.md](docs/1.9.9-BETA20.md).
- **Beta19 "Motion Line" (1.9.9019 Beta):** Settings capsule highlight slides
  between categories, Line placement is truly one lyric line
  with no overlap, repeated language switching applies
  immediately every time, plus UI animation polish and
  optimization with no quality loss.
  See [docs/1.9.9-BETA19.md](docs/1.9.9-BETA19.md).
- **Beta18 "Language" (1.9.9018 Beta):** full interface in 12 languages with
  automatic system-language detection, English fallback, and
  Advanced > Language switching (Auto + 12, immediate).
  See [docs/1.9.9-BETA18.md](docs/1.9.9-BETA18.md).
- **Beta17 "Line Lyrics" (1.9.9017 Beta):** left 3D category capsule overlap fixed,
  Pengaturan capsule visible, Settings header/search glass,
  Settings self-reload fixed with a stable render signature, and
  new Line placement (one full lyric row) in player, Settings and
  Classic. See [docs/1.9.9-BETA17.md](docs/1.9.9-BETA17.md).
- **Beta16 "Settings Capsule" (1.9.9016 Beta):** complete 3D Lyrics categories in the
  Music Player with a separate Pengaturan capsule, animated
  Lyrics/Up next/3D Lyrics transitions, and Settings redesigned
  with left capsule main categories, right scrolling column and
  inline search. See [docs/1.9.9-BETA16.md](docs/1.9.9-BETA16.md).
- **Beta15 "3D Lyrics Studio" (1.9.9015 Beta):**** Music Player 3D Lyrics navigation
  with left category capsule, Universal/Per-Camera lyric distance
  in Scale & Size, Karaoke Continuity settle/anticipation, and
  identical-output reserve/FX optimization.
  See [docs/1.9.9-BETA15.md](docs/1.9.9-BETA15.md).
- **Beta14 "Lyric Motion" (1.9.9014 Beta):** finished karaoke words stay mid-bright,
  Minecraft-font contour only in Soft Shadow/Neon (Original clean),
  smoother idle/exit/hopping animation and contour optimization.
  See [docs/1.9.9-BETA14.md](docs/1.9.9-BETA14.md).
- **Beta13 "Karaoke Sweep" (1.9.9013 Beta):**

- **Beta13 "Karaoke Sweep":** Latin per-letter karaoke sweep fix,
  single hopping note with romanization, motion-gated spring/speed
  fade, sharper 3D lyric hierarchy and cache optimization with
  identical quad inventory. See
  [docs/1.9.9-BETA13.md](docs/1.9.9-BETA13.md).
- **Beta12 "Sky Lyrics" (1.9.9012 Beta):** new Sky Horizon 3D lyric placement,
  per-letter karaoke fill, staggered spring entrances, hopping
  note, intensity profiles and optional lyric background darkness.
  See [docs/1.9.9-BETA12.md](docs/1.9.9-BETA12.md).
- **Beta11 "Liquid Glass":** see below.

- **Beta11 "Liquid Glass":** the Modern UI gains a Liquid Glass
  material for panels, cards and controls — refraction and
  specular edge light where the WebView supports it, frosted
  fallback where it does not, and press deformation that never
  shifts layout. Beta versions now append the zero-padded
  iteration to the patch number (1.9.9 Beta11 = 1.9.9011 Beta).
  See [docs/1.9.9-BETA11.md](docs/1.9.9-BETA11.md).
- **Special Environment:** 30 fixed songs each activate a dedicated low-poly
  environment (for example Moonlight Sonata → Moonlight Piano, Let It Go →
  Ice Palace, Golden → Golden Stage). Other environments are suppressed while
  it plays and restored afterwards; per-environment settings and preview live
  in Cosmetic Studio. See [docs/1.9.9-BETA1.md](docs/1.9.9-BETA1.md).
- **Beta2 refinement:** scene anchor fix, lyric protection so scenes never
  cover the floating lyrics, a luxury materials/lighting pass across the
  catalog scenes, clearer intro/chorus staging, and expanded
  per-environment settings. See [docs/1.9.9-BETA2.md](docs/1.9.9-BETA2.md).
- **Beta3 "Domain":** each scene becomes a domain centred on the player —
  themed floor, perimeter ring with gate and beat wave, sky dome, volume
  dressing and reactive footsteps — plus a model pass (bevel, lathe,
  extrude, terminator shading, piano keys to 52) and an 88% scene budget
  split hero/domain/particle. See [docs/1.9.9-BETA3.md](docs/1.9.9-BETA3.md).
- **Beta10 "Rework Unik":** every Special Environment gets its own
  signature world structure, layout and motion (not the shared domain
  template recoloured) and its own Cinematic AFK shot; Incursion has
  no lines between the planets any more (atmosphere plume instead),
  a smoother dramatic camera, and fixed skip-transition/banner bugs.
  See [docs/1.9.9-BETA10.md](docs/1.9.9-BETA10.md).
- **Beta9 "Incursion Impact":** the two Incursion planets now start
  tiny and very far away, arriving from opposite directions (left-top
  descending, right-bottom rising) and growing exponentially to huge
  detailed fractured worlds (peak radius 28/24) colliding at chorus;
  the wreck then approaches the player and ends in a short flashbang.
  Cinematic AFK follows the whole journey dramatically. See
  [docs/1.9.9-BETA9.md](docs/1.9.9-BETA9.md).
- **Beta8 "Incursion Sky Event":** Incursion is no longer a ground
  domain — two planets (radius ~18-26) hang in the sky and close in as
  the song progresses, impact peaking at chorus; domain floor/stepping/
  composition are bypassed for this song, budget stays <=3600 quads,
  and Cinematic AFK looks up at the collision point. Cave/underwater
  keeps a compact scaled version. See [docs/1.9.9-BETA8.md](docs/1.9.9-BETA8.md).
- **Beta7 "Incursion Ultra":** global Special Environment on/off in the category header; 31st pairing The End Of The World (Sienna Spiro) locked to massive Ultra Incursion; special Cinematic AFK framing. See [docs/1.9.9-BETA7.md](docs/1.9.9-BETA7.md).
- **Beta6 "Komposisi":** Special Environment objects spread evenly around the domain with a hero focus; domain-radius/hero-distance defaults per quality tier ( Low 100 / Medium 150 / High 200 / Ultra 250, step 50, maximum 300; a user-set value always wins over tier defaults). See [docs/1.9.9-BETA6.md](docs/1.9.9-BETA6.md).
- **Beta5 "Pijakan":** domain floor calibrated to the player's feet on any profile, readable inner floor and stepping stones, uniform motif base, Cosmetic Studio no longer reloads on diagnostics polls and remembers its place within a game session. See [docs/1.9.9-BETA5.md](docs/1.9.9-BETA5.md).
- **Beta4 grounding & lyric clarity:** the flat lyric backplate is gone
  (readability comes from scene dimming/clearance plus the normal user
  outline), the domain floor follows the player vertically instead of
  floating or sinking on slopes and jumps, and domain radius and
  perimeter crowd scale up with quality tier (radius 11/16/21/27),
  grounded heroes stand on the floor, and the domain bearing stays
  locked, all within the same 88% scene budget. See [docs/1.9.9-BETA4.md](docs/1.9.9-BETA4.md).

## 1.9.8 Stable

- **Local Profiles:** up to three separate libraries, histories, and recommendations, switchable from Library and Settings.
- **Context Mix & Moments:** mixes learned from caves, underwater, gliding, open sky, and night, plus capture cards and listening recaps.
- **Nine new Environments:** Sakura Grove, Ocean Depths, Ember Volcano, Crystal Cave, Snowfall, Rainstorm, Deep Dark Sculk, End Void, and Mangrove Fireflies.
- **Cinematic AFK View:** solid letterbox bars that breathe with the song while lyric size stays fixed, with a duration bar.
- **Performance & playback:** faster loading across all quality levels; search, playback, and playlist import run through the embedded engine with automatic retry.

[1.9.8 changelog](release-notes/v1.9.8.md)

## Installation

1. Open the [official Stable downloads](https://github.com/TerserahGw/Aurelis-Lyra/releases/latest).
2. Choose **one** Android ARM64 package: `.levipack` or `.mcmod`, according to your launcher's supported import format.
3. Import and enable the mod, then launch a compatible Minecraft build.

Do not install both packages at once. No Bridge APK or pairing is required. Back up settings, playlists and downloads before upgrading, downgrading or switching package formats.

## Compatibility

| Requirement | Supported |
| --- | --- |
| Platform | Android ARM64 (arm64-v8a) |
| Native Minecraft profiles | 1.26.52, 1.26.60, 1.26.62.1, 1.26.66.1, audited 1.26.70.3, 1.26.71.1 (1.9.9 Stable) |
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