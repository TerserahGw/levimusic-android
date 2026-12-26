// Aurelis Lyra 1.9.9 Beta10 transition-freeze smoke (standalone).
// Beta9 bug: skipping (manual or auto-next) close to the next song
// while Incursion was fading out for 0.6s snapped the ending
// planets back to the tiny intro pair over the new song, because
// the leaving scene was rendered with the NEW song's
// progress/duration/phase. The Controller now freezes the leaving
// scene's last shown inputs at transition start (leaving* fields);
// WorldLyrics3D renders the leaving scene from that snapshot.
// This smoke covers the pure-logic half: capture, freeze across
// next-song updates, preview/master paths, and fade expiry.
// Build: g++ -std=c++20 -Wall -Wextra -Werror -O2
//   tests/beta199_beta10_transition_smoke.cpp -o /tmp/beta10_transition
#include "../src/SpecialEnvironment.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace lyra_special;

static bool near(float a, float b) { return std::abs(a - b) < 1e-6f; }

// Drive a shown scene to full fade at the given song inputs.
static void showFor(Controller& ctl, float progress, float energy,
                    bool playing, float durationSec, int frames = 20) {
  for (int i = 0; i < frames; ++i)
    ctl.update(0.1f, progress, energy, playing, durationSec);
}

int main() {
  // ---- Skip near the end of Incursion to a non-catalog song ------
  {
    Controller ctl;
    ctl.onSong(kIncursionIndex, true);
    ctl.takeToasts();
    showFor(ctl, 0.97f, 0.9f, true, 262.f);  // ending / flash zone
    assert(ctl.shown == kIncursionIndex && ctl.shownFade == 1.f);
    assert(ctl.phase == Phase::Outro);
    const float frozenScale = ctl.phaseScaleSmooth;

    ctl.onSong(-1, true);  // skip: next song is not a catalog song
    assert(ctl.shown == -1 && ctl.leaving == kIncursionIndex);
    assert(near(ctl.leavingProgress, 0.97f));
    assert(near(ctl.leavingDurationSec, 262.f));
    assert(near(ctl.leavingEnergy, 0.9f));
    assert(ctl.leavingPhase == Phase::Outro);
    assert(near(ctl.leavingPhaseScale, frozenScale));
    assert(ctl.leavingPlaying && !ctl.leavingPreview);

    // Next song starts at progress ~0 with a different duration;
    // leaving-only updates must never overwrite the freeze (this
    // was the snap-back: intro progress over the new song).
    for (int i = 0; i < 3; ++i) {
      ctl.update(0.1f, 0.01f, 0.2f, true, 180.f);
      assert(ctl.leaving == kIncursionIndex);
      assert(near(ctl.leavingProgress, 0.97f));
      assert(near(ctl.leavingDurationSec, 262.f));
      assert(ctl.leavingPhase == Phase::Outro);
    }
    // Fade-out still expires on schedule (~0.6s total).
    for (int i = 0; i < 10 && ctl.leaving >= 0; ++i)
      ctl.update(0.1f, 0.02f, 0.2f, true, 180.f);
    assert(ctl.leaving == -1 && ctl.leavingFade == 0.f);
    assert(!ctl.leavingPlaying && !ctl.leavingPreview);
  }

  // ---- Auto-next straight into another special song --------------
  {
    Controller ctl;
    ctl.onSong(kIncursionIndex, true);
    ctl.takeToasts();
    showFor(ctl, 0.55f, 0.95f, true, 262.f);  // chorus impact
    assert(ctl.phase == Phase::Chorus);
    ctl.onSong(8, true);  // Bohemian Rhapsody starts immediately
    assert(ctl.shown == 8 && ctl.leaving == kIncursionIndex);
    assert(near(ctl.leavingProgress, 0.55f));
    assert(near(ctl.leavingDurationSec, 262.f));
    assert(ctl.leavingPhase == Phase::Chorus);
    // Shown-scene updates capture the NEW song for its own later
    // freeze, without touching the leaving snapshot.
    showFor(ctl, 0.03f, 0.3f, true, 354.f, 3);
    assert(near(ctl.leavingProgress, 0.55f));
    assert(near(ctl.lastProgress, 0.03f) && ctl.lastShownIndex == 8);
    ctl.onSong(-1, true);
    assert(ctl.leaving == 8);
    assert(near(ctl.leavingProgress, 0.03f));
    assert(near(ctl.leavingDurationSec, 354.f));
  }

  // ---- Preview start/end: neither side inherits the other's inputs
  {
    Controller ctl;
    ctl.onSong(8, true);
    ctl.takeToasts();
    showFor(ctl, 0.80f, 0.7f, true, 354.f);
    ctl.setPreview(kIncursionIndex);  // preview Incursion over the song
    assert(ctl.shown == kIncursionIndex && ctl.leaving == 8);
    // Leaving song scene keeps song progress, NOT the preview .5.
    assert(near(ctl.leavingProgress, 0.80f));
    assert(near(ctl.leavingDurationSec, 354.f));
    assert(!ctl.leavingPreview);
    // Preview frames capture the preview stand-ins (.5 / 0s).
    showFor(ctl, 0.5f, 0.55f, true, 0.f, 3);
    ctl.setPreview(-1);  // back to the song
    assert(ctl.shown == 8 && ctl.leaving == kIncursionIndex);
    assert(near(ctl.leavingProgress, 0.5f));
    assert(near(ctl.leavingDurationSec, 0.f));
    assert(ctl.leavingPreview && ctl.leavingPlaying);
  }

  // ---- Master off during preview freezes the preview inputs ------
  {
    Controller ctl;
    ctl.setPreview(kIncursionIndex);
    ctl.takeToasts();
    showFor(ctl, 0.5f, 0.55f, true, 0.f);
    ctl.setMaster(false);
    assert(ctl.shown == -1 && ctl.leaving == kIncursionIndex);
    assert(near(ctl.leavingProgress, 0.5f) && ctl.leavingPreview);
  }

  // ---- Held (paused) song skipped: leaving stays held ------------
  {
    Controller ctl;
    ctl.onSong(kIncursionIndex, false);  // paused catalog song, held
    ctl.takeToasts();
    showFor(ctl, 0.93f, 0.0f, false, 262.f);
    ctl.onSong(-1, true);  // user skips to a playing non-catalog song
    assert(ctl.leaving == kIncursionIndex);
    assert(near(ctl.leavingProgress, 0.93f));
    assert(!ctl.leavingPlaying && !ctl.leavingPreview);
  }

  // ---- Quick restart of the same scene keeps the frozen ending ---
  {
    Controller ctl;
    ctl.onSong(kIncursionIndex, true);
    ctl.takeToasts();
    showFor(ctl, 0.99f, 0.9f, true, 262.f);
    ctl.onSong(-1, true);
    assert(ctl.leaving == kIncursionIndex);
    ctl.onSong(kIncursionIndex, true);  // replay within the fade
    assert(ctl.shown == kIncursionIndex && ctl.leaving == kIncursionIndex);
    assert(near(ctl.leavingProgress, 0.99f));  // ending fades out...
    showFor(ctl, 0.01f, 0.3f, true, 262.f, 3);  // ...intro fades in
    assert(near(ctl.leavingProgress, 0.99f));
    assert(near(ctl.lastProgress, 0.01f));
  }

  // ---- Default update() call (no duration) stays compatible ------
  {
    Controller ctl;
    ctl.onSong(3, true);
    ctl.takeToasts();
    for (int i = 0; i < 20; ++i) ctl.update(0.1f, 0.4f, 0.5f, true);
    ctl.onPlaybackStopped();
    assert(ctl.leaving == 3 && near(ctl.leavingProgress, 0.4f));
    assert(near(ctl.leavingDurationSec, 0.f));  // unknown duration
  }

  std::printf("beta199 Beta10 transition freeze smoke passed\n");
  return 0;
}
