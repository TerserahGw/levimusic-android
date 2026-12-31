// 1.9.10 Beta11 native scope smoke (host-only, behavioural):
// Special Environment preview scrub + transition state (ordinary
// only), HUD continuous per-letter sweep alpha, long-word cap and
// accented-vowel weights. Incursion golden stays in
// special_environment_smoke.cpp; Discord classification in
// beta1910_discord_presence_smoke.cpp.
#include "../src/SpecialScenes.hpp"
#include "../src/WordTiming.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

namespace {
using namespace lyra_special;

AnchorState::Input baseInput() {
    AnchorState::Input in;
    in.index = 10;  // ordinary scene
    in.player = {0.f, 64.f, 0.f};
    in.camera = in.player;
    in.hasCamera = true;
    in.forward = {0.f, 0.f, 1.f};
    in.dt = 1.f / 60.f;
    in.playing = true;
    in.progress = 0.f;
    in.energy = 0.2f;
    return in;
}
void run(AnchorState& a, AnchorState::Input& in, float seconds) {
    const int frames = int(seconds * 60.f);
    for (int i = 0; i < frames; ++i) a.update(in);
}
bool near(float a, float b, float eps) { return std::abs(a - b) <= eps; }
}  // namespace

int main() {
    // --- Controller preview scrub / toggle / backward compat ---
    {
        Controller c;
        c.setPreview(5);
        assert(c.preview == 5 && near(c.previewProgress, 0.5f, 1e-6f));
        assert(!c.previewVerse);
        c.setPreviewVerse(true);
        assert(c.previewVerse && near(c.previewProgress, 0.25f, 1e-6f));
        c.setPreviewVerse(false);
        assert(!c.previewVerse && near(c.previewProgress, 0.75f, 1e-6f));
        // Scrubbing starts the preview itself, at the scrub point.
        Controller d;
        d.setPreviewProgress(7, 0.9f);
        assert(d.preview == 7 && near(d.previewProgress, 0.9f, 1e-6f));
        assert(!d.previewVerse);
        // The WebUI release setting (same index) keeps the scrub.
        d.setPreview(7);
        assert(near(d.previewProgress, 0.9f, 1e-6f));
        d.setPreviewProgress(7, 0.1f);
        assert(d.previewVerse);
        d.setPreviewProgress(99, 0.5f);  // invalid: ignored
        assert(d.preview == 7);
        d.setPreview(-1);
        assert(d.preview == -1);
        // Verse flag survives into the next preview representative.
        d.setPreview(3);
        assert(near(d.previewProgress, 0.25f, 1e-6f));
    }
    // --- Preview energy/phase from scrub progress ---
    {
        auto phaseAt = [](float p) {
            return phase2ForHysteresis(p, previewEnergyForProgress(p),
                                       true, false);
        };
        assert(phaseAt(0.05f) == Phase2::Intro);
        assert(phaseAt(0.25f) == Phase2::Verse);
        assert(phaseAt(0.50f) == Phase2::Chorus);
        assert(phaseAt(0.75f) == Phase2::Chorus);
        assert(phaseAt(0.95f) == Phase2::Outro);
        assert(previewEnergyForProgress(0.25f) <
               previewEnergyForProgress(0.65f));
    }
    // --- Verse/Chorus toggle lag: preview phase tau is short ---
    {
        AnchorState a;
        auto in = baseInput();
        in.preview = true;
        in.previewVerse = true;
        in.previewProgress = 0.25f;
        run(a, in, 1.f);
        assert(near(a.phaseSmooth, phase2Scale(Phase2::Verse), 0.03f));
        in.previewVerse = false;
        in.previewProgress = 0.75f;
        run(a, in, 0.25f);
        // Song tau (0.9 s) would only reach ~0.95 here.
        assert(a.phaseSmooth > 1.04f);
        run(a, in, 1.f);
        assert(near(a.phaseSmooth, phase2Scale(Phase2::Chorus), 0.03f));
    }
    // --- Preview -> real song, same scene: re-lock on player ---
    {
        AnchorState a;
        auto in = baseInput();
        in.preview = true;
        in.previewProgress = 0.75f;
        run(a, in, 2.f);
        assert(near(a.origin.x, 0.f, 0.01f));
        // Player moved while the studio preview was open.
        in.player.x = 15.f;
        in.camera.x = 15.f;
        in.preview = false;
        in.previewProgress = -1.f;
        in.progress = 0.f;
        in.energy = 0.2f;
        const auto out = a.update(in);
        assert(near(a.origin.x, 15.f, 0.01f));  // glide target = player
        assert(a.reanchor > 0.9f);              // under the dip
        assert(a.introAge < 0.1f);              // fresh song intro
        assert(near(a.phaseSmooth, phase2Scale(Phase2::Intro), 0.03f));
        assert(near(a.progressSmooth, 0.f, 0.01f));
        (void)out;
        run(a, in, 3.f);
        assert(near(a.center.x, 15.f, 0.5f));   // domain arrived
    }
    // --- Preview -> real song, different scene: origin re-locks ---
    {
        AnchorState a;
        auto in = baseInput();
        in.preview = true;
        in.previewProgress = 0.5f;
        run(a, in, 1.f);
        in.player.x = 12.f;
        in.camera.x = 12.f;
        in.index = 11;
        in.preview = false;
        in.previewProgress = -1.f;
        a.update(in);
        assert(near(a.origin.x, 12.f, 0.01f));
    }
    // --- chorusMoment off mid-pulse: decay, never instant zero ---
    {
        AnchorState a;
        auto in = baseInput();
        in.global.chorusMoment = 1;
        in.progress = 0.25f;
        in.energy = 0.3f;  // verse first (intro gate)
        run(a, in, 2.f);
        in.progress = 0.5f;
        in.energy = 0.9f;  // chorus entry arms the pulse
        run(a, in, 0.8f);
        const float before = a.chorusPulse;
        assert(before > 0.05f);
        in.global.chorusMoment = 0;
        a.update(in);
        assert(a.chorusPulse > before * 0.9f);
        assert(a.chorusPulse < before);
        run(a, in, 3.f);
        assert(a.chorusPulse < 0.02f);
    }
    // --- Variant flip-back: dressing weights continuous ---
    {
        AnchorState a;
        auto in = baseInput();
        in.progress = 0.5f;
        in.energy = 0.8f;
        in.variant = Variant::Cave;
        run(a, in, 1.5f);
        assert(a.variantKind == Variant::Cave);
        in.variant = Variant::Underwater;
        run(a, in, 0.45f);  // mid-crossfade
        assert(a.variantKind == Variant::Underwater);
        assert(a.variantPrevKind == Variant::Cave);
        const float caveBefore = 1.f - a.variantKindBlend;
        const float waterBefore = a.variantKindBlend;
        in.variant = Variant::Cave;  // flip back
        a.update(in);
        assert(a.variantKind == Variant::Cave);
        assert(a.variantPrevKind == Variant::Underwater);
        // Weights move by at most one frame of blend advance.
        assert(near(a.variantKindBlend, caveBefore, 0.05f));
        assert(near(1.f - a.variantKindBlend, waterBefore, 0.05f));
    }
    // --- HUD sweep: continuous alpha, monotonic, exact ends ---
    {
        using namespace lm_timing;
        const std::vector<WordCue> words{{0, 1000, "hello"},
                                         {1000, 2000, "world"}};
        float lastAlpha = -1.f;
        size_t lastFull = 0;
        bool sawPartial = false;
        for (int t = 0; t <= 1000; t += 25) {
            const auto span = sweepSpan("hello world", words, t);
            assert(span.fullBytes >= lastFull);
            lastFull = span.fullBytes;
            for (const auto& part : span.partials) {
                assert(part.alpha > 0.f && part.alpha < 1.f);
                sawPartial = true;
            }
            if (!span.partials.empty()) {
                // First frontier letter alpha never goes backwards
                // while it is the same letter.
                if (span.partials.front().begin == 0)
                    assert(span.partials.front().alpha >= lastAlpha);
                if (span.partials.front().begin == 0)
                    lastAlpha = span.partials.front().alpha;
            }
        }
        assert(sawPartial);
        assert(sweepSpan("hello world", words, 1000).fullBytes >= 5);
        assert(sweepSpan("hello world", words, 2000).fullBytes == 11);
        assert(sweepSpan("hello world", words, -100).fullBytes == 0);
        // Accented vowels linger like base vowels.
        assert(near(letterSingWeight(0xE9), letterSingWeight('e'),
                    1e-6f));  // é
        assert(near(letterSingWeight(0xFC), letterSingWeight('u'),
                    1e-6f));  // ü
        assert(near(letterSingWeight(0x101), letterSingWeight('a'),
                    1e-6f));  // ā
        assert(letterSingWeight(0xF1) == 1.f);  // ñ consonant
        // Long-word cap: 4 s held word is sung through in ~1.19 s.
        const std::vector<WordCue> held{{0, 4000, "hold"},
                                        {4000, 4500, "on"}};
        assert(wordSweepFraction(held, 0, 0, 4) == 0.f);
        assert(wordSweepFraction(held, 0, 4000, 4) == 1.f);
        assert(wordSweepFraction(held, 0, 1250, 4) >= 0.97f);
        const float mid = wordSweepFraction(held, 0, 595, 4);
        assert(mid > 0.4f && mid < 0.6f);
        // A real gap after the word disables the cap (held note).
        const std::vector<WordCue> gap{{0, 4000, "hold"},
                                       {6000, 6500, "on"}};
        assert(wordSweepFraction(gap, 0, 1250, 4) < 0.4f);
    }
    std::puts("beta1910_beta11_native_smoke OK");
    return 0;
}
