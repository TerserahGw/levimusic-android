# Aurelis Lyra 1.9.8 Roadmap — Polish & Reliability

Status: proposal, based on the 1.9.7 Stable state (`main` at `d4aab94`).
Theme: no new large visual system. Make what shipped in 1.9.4–1.9.7 feel finished,
consistent, and easy to support.

## Why this scope

1.9.7 shipped Environment Visual Studio, independent Aurora on/off, and Modern UI
glass integration. The next patch should reduce friction and support cost rather
than add another headline effect. Large rendering work (terrain-aware Ground
Lyrics, world-text occlusion, shader bloom) stays reserved for 1.10.

## P0 — Must ship

### 1. Release metadata sync + guard
- [ ] Align `levimod.json` with the current release: it still declares `1.9.4`,
      omits Minecraft `1.26.71.1`, and labels the `1.9.4` asset, while `VERSION`
      and `manifest.json` declare `1.9.7`.
- [ ] Add a release check (script or CI step) that fails when `VERSION`,
      `manifest.json`, `levimod.json`, README compatibility, and the release
      notes disagree on version or supported Minecraft profiles.
- Acceptance: bumping the version in one place either updates or flags every
  other declaration; a stale metadata file cannot pass the release check.

### 2. Download control that responds immediately
- [ ] Download status uses the same toast popup as the update toast: generalize
      the existing `update-toast` in `webui/index.html` into one shared toast
      host so update and download notices never overlap or replace each other
      silently. While downloading, the toast stays visible (no 5-second
      auto-dismiss), shows the track title, `Downloading… n of m · p%`, and a
      thin progress bar, updating in place. On completion it becomes
      "Download complete" and auto-dismisses after ~4 seconds; on failure it
      stays with a Retry action. Tapping it opens the existing Download
      manager. Classic UI shows the same status text without the toast
      animation. Per-track state in lists follows in Beta2.
- [ ] Pause/cancel takes effect on the active transfer, not only between tracks.
- [ ] Resume or cleanly restart a failed/interrupted download without losing
      already-downloaded lyrics/romanization.
- Acceptance: cancelling a large download stops network activity promptly and
  leaves no partial file presented as a completed offline track.

### 3. Smoother track transitions
- [ ] Prefetch the next track (stream resolution + lyrics) earlier during
      playback, covering online→online, online→offline, and offline→online.
- [ ] Keep crossfade timing honest when the next track is not ready: fall back
      cleanly instead of stalling or cutting audio.
- Acceptance: with crossfade on, consecutive playable tracks transition without
  an audible gap or UI freeze on a mid-tier device; failures skip with a clear
  reason instead of hanging the queue.

### 4. One-tap diagnostics for bug reports
- [ ] Export a diagnostics bundle/text: Lyra version, Minecraft profile,
      device tier, UI mode (Classic/Modern), quality preset, and recent errors.
- [ ] No playlist contents, tokens, or personal file paths in the export.
- Acceptance: a user can attach diagnostics to an issue in under a minute, and
  the export is safe to post publicly.

## P1 — Should ship

### 5. Modern/Classic UI parity
- [ ] Audit queue edits, multi-select, downloads, and sorting; close the gaps
      where a control exists in only one UI.
- [ ] Document any intentional difference in `FEATURES.md` instead of leaving
      it implicit.
- Acceptance: the parity audit table is empty or every remaining row is a
  documented, intentional difference.

### 6. Discover Mix cold start
- [ ] When related-track candidates are empty, fall back to favorites/history
      based picks and label the mix accordingly.
- [ ] Keep the existing behavior once enough candidates exist.
- Acceptance: a fresh library with some listening history never sees an empty
  Discover Mix without an explanation.

### 7. Environment Studio presets
- [ ] Three reusable custom preset slots for the whole environment setup
      (Aurora, Nebula, Meteors, Constellations, Halo, Stream, particles,
      trails, Ground Visualizer, Holographic Now Playing), matching the
      existing HUD/3D Lyrics preset pattern.
- [ ] Applying a preset must not overwrite the user's saved per-effect settings
      until they choose to save over a slot.
- Acceptance: save, apply, and reset work in Modern UI; existing settings from
      1.9.7 migrate untouched.

## P2 — Nice to have

- [ ] Listening stats: local-time day buckets as an option next to UTC.
- [ ] Lyrics Studio: remember per-track source choice across restarts (verify
      current persistence first).
- [ ] Reduce Modern UI bundle further; report size in the release check.

## Beta sequence

- **Beta1 — Foundation & Supportability:** metadata sync + guard test,
  diagnostics export v1, download status toast (shared with the update toast).
  See `docs/1.9.8-BETA1.md`.
- **Beta2:** immediate download pause/cancel/resume, smoother track
  transitions/prefetch, per-track download state in lists.
- **Beta3:** Modern/Classic UI parity, Discover Mix cold start, Environment
  Studio presets.

## Explicitly out of scope for 1.9.8

- Terrain-aware Ground Lyrics placement.
- Occlusion of 3D lyrics by player/blocks, shader bloom.
- New environment visual systems or a new UI theme.
- New Minecraft native profiles unless a new audited build requires one
  (then it becomes P0 and P2 items drop first).

## Release checklist

- [ ] Version bumped consistently (`VERSION`, `manifest.json`, `levimod.json`,
      README, `FEATURES.md`, release notes) and the metadata guard passes.
- [ ] Upgrade test from 1.9.7: settings, playlists, downloads, and environment
      configuration preserved.
- [ ] Fresh-install test on Low/Medium/High device tiers.
- [ ] `.levipack` and `.mcmod` packages both produced; install-one-only warning
      still accurate.
- [ ] Release notes written from this roadmap: shipped items only, with known
      limitations stated plainly.
