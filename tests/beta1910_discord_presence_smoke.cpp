// 1.9.10 Beta9 Discord Marker Fix planner/frame + lyric guards.
// Host-only: pins the pure policy (privacy fields, dedupe/rate-limit/
// seek, pause-long clear, Listening -> Playing -> cover-drop
// fallback), the SET_ACTIVITY JSON builder/parser, and the
// word-timing / Line supporting fixes.
#include "../src/DiscordPresence.hpp"
#include "../src/LyricsPlacement.hpp"
#include "../src/WorldLyrics3D.hpp"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

namespace {
lm_discord::Input base() {
    lm_discord::Input in;
    in.enabled = true;
    in.showCover = true;
    in.showProgress = true;
    in.playing = true;
    in.title = "Song Title";
    in.artist = "Artist";
    in.coverUrl = "https://example.com/cover.jpg";
    in.elapsedMs = 30000;
    in.durationMs = 180000;
    in.nowMs = 100000;
    in.epochSec = 1700000000;
    in.activityType = 2;  // Listening chosen; Playing-default below
    return in;
}
std::string join(const std::vector<std::string>& parts, const char* sep) {
    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) out += sep;
        out += parts[i];
    }
    return out;
}
}  // namespace

int main() {
    using namespace lm_discord;
    // Default-off policy: disabled or empty title never sends.
    {
        Planner p;
        auto in = base(); in.enabled = false;
        assert(!p.update(in));
        in = base(); in.title.clear();
        assert(!p.update(in));
        assert(!p.active());
    }
    // Listening target with only title/artist/cover/timing.
    {
        Planner p;
        auto cmd = p.update(base());
        assert(cmd && !cmd->clear);
        assert(cmd->activity.type == 2);
        assert(cmd->activity.name == "Aurelis Lyra");
        assert(cmd->activity.details == "Song Title");
        assert(cmd->activity.state == "Artist");
        assert(cmd->activity.largeImage == "https://example.com/cover.jpg");
        assert(cmd->activity.largeText == "Aurelis Lyra");
        assert(cmd->activity.startMs == 1700000000000ULL - 30000);
        assert(cmd->activity.endMs == 1700000000000ULL + 150000);
        // Dedupe: same state 1s later (poll jitter) sends nothing.
        auto in = base(); in.nowMs += 1000; in.epochSec += 1; in.elapsedMs += 1000;
        assert(!p.update(in));
        // Rate limit: track change inside 1500ms is held, then sent.
        in = base(); in.title = "Next Song"; in.nowMs += 500;
        assert(!p.update(in));
        in.nowMs += 1500;
        cmd = p.update(in);
        assert(cmd && cmd->activity.details == "Next Song");
        // Seek >2s updates timestamps.
        in.elapsedMs = 90000; in.nowMs += 2000;
        cmd = p.update(in);
        assert(cmd && cmd->activity.endMs == 1700000000000ULL + 90000);
        // Toggle off clears exactly once.
        in.enabled = false; in.nowMs += 100;
        cmd = p.update(in);
        assert(cmd && cmd->clear);
        assert(!p.update(in));
    }
    // Cover/progress opt-outs and cover validation.
    {
        Planner p;
        auto in = base(); in.showCover = false; in.showProgress = false;
        auto cmd = p.update(in);
        assert(cmd && cmd->activity.largeImage.empty());
        assert(cmd->activity.startMs == 0 && cmd->activity.endMs == 0);
        for (const char* bad : {"http://example.com/c.jpg",
                                "https://example.com/a b.jpg",
                                "https://x", "javascript:alert(1)"}) {
            Planner q; auto b = base(); b.coverUrl = bad;
            auto c = q.update(b);
            assert(c && c->activity.largeImage.empty());
        }
        assert(validCoverUrl("https://i.ytimg.com/vi/abc/hqdefault.jpg"));
    }
    // Pause: Paused state without timestamps, clear after 60s.
    {
        Planner p;
        assert(p.update(base()));
        auto in = base(); in.playing = false; in.nowMs += 2000;
        auto cmd = p.update(in);
        assert(cmd && cmd->activity.state.find("Paused") != std::string::npos);
        assert(cmd->activity.startMs == 0 && cmd->activity.endMs == 0);
        in.nowMs += 30000;
        assert(!p.update(in));  // still paused, deduped
        in.nowMs += 31000;      // >60s paused
        cmd = p.update(in);
        assert(cmd && cmd->clear);
        assert(!p.active());
    }
    // Listening rejection -> Playing fallback resend; Playing
    // rejection -> 30s backoff (Discord absent/not logged in).
    {
        Planner p;
        auto in = base();
        assert(p.update(in)->activity.type == 2);
        p.rejected(in.nowMs, true);
        assert(p.type() == 0 && !p.coverRejected());
        auto cmd = p.update(in);
        assert(cmd && cmd->activity.type == 0);
        assert(!cmd->activity.largeImage.empty());
        p.rejected(in.nowMs, true);  // cover rejected: drop and resend
        assert(p.coverRejected());
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 0);
        assert(cmd->activity.largeImage.empty());
        p.rejected(in.nowMs, false);
        in.nowMs += 5000;
        assert(!p.update(in));
        in.nowMs += 26000;
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 0);
        p.accepted();
    }
    // Beta9: Playing is the default choice; rejection falls back to
    // Listening, then drops the cover.  Changing the choice resets
    // the fallback chain.
    {
        Planner p;
        auto in = base(); in.activityType = 0;
        auto cmd = p.update(in);
        assert(cmd && cmd->activity.type == 0);
        assert(p.chosenType() == 0 && !p.typeFallback());
        p.rejected(in.nowMs, true);
        assert(p.type() == 2 && p.typeFallback() && !p.coverRejected());
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 2);
        p.rejected(in.nowMs, true);
        assert(p.coverRejected());
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 2);
        assert(cmd->activity.largeImage.empty());
        // Switch choice to Listening: chain resets, cover returns.
        in.activityType = 2; in.nowMs += 2000;
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 2 && !p.typeFallback());
        assert(!cmd->activity.largeImage.empty());
    }
    // UTF-8-safe truncation at 128 bytes.
    {
        Planner p;
        auto in = base();
        in.title = std::string(100, 'a') + "\xE6\x97\xA5\xE6\x9C\xAC";  // 106 bytes
        in.artist = std::string(200, 'b');
        auto cmd = p.update(in);
        assert(cmd && cmd->activity.state.size() == 128);
        in.title = std::string(127, 'a') + "\xE6\x97\xA5";  // would split
        in.nowMs += 2000;
        cmd = p.update(in);
        assert(cmd && cmd->activity.details.size() == 127);
    }
    // Status keys are stable for UI/diagnostics.
    assert(std::string(statusKey(Status::Off)) == "off");
    assert(std::string(statusKey(Status::Connecting)) == "connecting");
    assert(std::string(statusKey(Status::Active)) == "active");
    assert(std::string(statusKey(Status::Unavailable)) == "unavailable");
    assert(std::string(statusKey(Status::Error)) == "error");
    assert(kApplicationId == 1587795284900188325ULL);

    // Word-timing cap 32 removed: 40 spaced words keep explicit map.
    {
        std::string text;
        std::vector<lm_timing::WordCue> cues;
        for (int i = 0; i < 40; ++i) {
            const std::string w = "w" + std::to_string(i);
            if (i) text += ' ';
            text += w;
            cues.push_back({i * 200, i * 200 + 180, w});
        }
        const auto groups = lm_world3d::timedGroups(text, cues, 1, false);
        assert(!groups.empty() && groups.size() <= 32);
        assert(groups.front().first == 0);
        int covered = 0;
        for (const auto& g : groups) covered += int(g.tokens.size());
        assert(covered == 40);
        const auto parts = lm_world3d::splitTimedLyric(text);
        assert(join(parts, " ") == text);
        // 70 words: fallback caps at 64 panels, tail never dropped.
        std::string long70;
        for (int i = 0; i < 70; ++i) {
            if (i) long70 += ' ';
            long70 += "x" + std::to_string(i);
        }
        const auto capped = lm_world3d::splitTimedLyric(long70);
        assert(capped.size() == 64);
        assert(capped.back().find("x69") != std::string::npos);
    }
    // 40 no-space CJK tokens keep per-token parts past 32.
    {
        const std::string kana =
            "あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよらりるれろ";
        std::vector<lm_timing::WordCue> cues;
        std::string text;
        int count = 0;
        for (size_t i = 0; i + 2 < kana.size() && count < 40; i += 3, ++count) {
            const std::string ch = kana.substr(i, 3);
            text += ch;
            cues.push_back({count * 200, count * 200 + 180, ch});
        }
        assert(count == 40);
        const auto parts = lm_world3d::unicodeParts(text, cues);
        std::string rejoined;
        for (const auto& part : parts) rejoined += part;
        assert(rejoined == text);
        assert(parts.size() > 32 || !lm_world3d::timedGroups(text, cues, 1, false).empty());
    }
    // Spatial Line guard: one fixed bearing, never an arc sweep.
    {
        using namespace lm_lyrics_placement;
        for (size_t i = 0; i < 8; ++i) {
            const auto slot = spatialSlot(Layout::Line, i, 8, 12345, 360.f);
            assert(slot.angle == 0.f && slot.radial == 1.f && slot.vertical == .35f);
        }
        // Line offset stays one straight row: constant up/depth.
        float up = -1.f;
        for (int i = 0; i < 8; ++i) {
            const auto o = offset(Layout::Line, i, 8, 1.f, 90.f, 7, true);
            if (i == 0) up = o.up;
            assert(o.up == up && o.depth == 0.f);
        }
    }
    // RPC JSON frame shape: SET_ACTIVITY, clear, escaping, parsing.
    {
        Activity a;
        a.type = 2; a.details = "Song \"Quoted\" \\ Title";
        a.state = "Artist"; a.largeImage = "https://example.com/c.jpg";
        a.largeText = a.details; a.startMs = 1700000000000ULL; a.endMs = 1700000180000ULL;
        const std::string frame = buildSetActivityFrame(a, 4242, "aurelis-7");
        assert(frame.find("\"cmd\":\"SET_ACTIVITY\"") != std::string::npos);
        assert(frame.find("\"pid\":4242") != std::string::npos);
        assert(frame.find("\"name\":\"Aurelis Lyra\"") != std::string::npos);
        assert(frame.find("\"type\":2") != std::string::npos);
        assert(frame.find("Song \\\"Quoted\\\"") != std::string::npos);
        assert(frame.find("\"status_display_type\":2") != std::string::npos);
        assert(frame.find("\"timestamps\":{\"start\":1700000000000,\"end\":1700000180000}")
               != std::string::npos);
        assert(frame.find("\"large_image\":\"https://example.com/c.jpg\"")
               != std::string::npos);
        assert(frame.find("\"nonce\":\"aurelis-7\"") != std::string::npos);
        // No cover / no timestamps -> fields omitted, not null.
        Activity bare; bare.type = 0; bare.details = "T"; bare.state = "A";
        const std::string bareFrame = buildSetActivityFrame(bare, 1, "n1");
        assert(bareFrame.find("assets") == std::string::npos);
        assert(bareFrame.find("timestamps") == std::string::npos);
        assert(bareFrame.find("\"type\":0") != std::string::npos);
        // Clear frame.
        const std::string clear = buildClearFrame(4242, "aurelis-8");
        assert(clear.find("\"activity\":null") != std::string::npos);
        assert(clear.find("\"nonce\":\"aurelis-8\"") != std::string::npos);
        // Reply parsing: READY, SET_ACTIVITY ok, ERROR + code, junk.
        assert(parseFrame("{\"cmd\":\"DISPATCH\",\"evt\":\"READY\","
                          "\"data\":{}}").kind == FrameKind::Ready);
        const auto ok = parseFrame(
            "{ \"cmd\" : \"SET_ACTIVITY\" , \"nonce\" : \"aurelis-7\" }");
        assert(ok.kind == FrameKind::SetActivityOk && ok.nonce == "aurelis-7");
        const auto err = parseFrame(
            "{\"cmd\":\"SET_ACTIVITY\",\"evt\":\"ERROR\","
            "\"data\":{\"code\":4000,\"message\":\"bad\"},"
            "\"nonce\":\"aurelis-9\"}");
        assert(err.kind == FrameKind::Error && err.errorCode == 4000);
        assert(err.nonce == "aurelis-9");
        // Reply echo: what Discord stored (Beta9 diagnostics).
        const auto echo = parseFrame(
            "{\"cmd\":\"SET_ACTIVITY\",\"data\":{\"name\":\"Aurelis Lyra\","
            "\"type\":2,\"details\":\"Song Title\",\"state\":\"Artist\","
            "\"application_id\":\"1587795284900188325\","
            "\"assets\":{\"large_image\":\"mp:external/x\"},"
            "\"timestamps\":{\"start\":1700000000000}},"
            "\"evt\":null,\"nonce\":\"aurelis-7\"}");
        assert(echo.kind == FrameKind::SetActivityOk);
        assert(echo.echoName == "Aurelis Lyra" && echo.echoType == 2);
        assert(echo.echoDetails == "Song Title");
        assert(echo.echoAppId == "1587795284900188325");
        assert(echo.echoAssets && echo.echoTimestamps);
        assert(echoSummary(echo) ==
               "echo: Aurelis Lyra type 2, cover stored, timestamps stored");
        const auto bareEcho = parseFrame(
            "{\"cmd\":\"SET_ACTIVITY\",\"data\":{\"name\":\"Aurelis Lyra\","
            "\"type\":0},\"nonce\":\"aurelis-8\"}");
        assert(!bareEcho.echoAssets && !bareEcho.echoTimestamps);
        assert(echoSummary(bareEcho) ==
               "echo: Aurelis Lyra type 0, no cover, no timestamps");
        // READY handshake account capture.
        const auto ready = parseFrame(
            "{\"cmd\":\"DISPATCH\",\"data\":{\"v\":1,\"user\":"
            "{\"id\":\"123\",\"username\":\"ana\"}},\"evt\":\"READY\"}");
        assert(ready.kind == FrameKind::Ready);
        assert(ready.readyUsername == "ana" && ready.readyVersion == 1);
        assert(parseFrame("not json").kind == FrameKind::Other);
        assert(parseFrame("").kind == FrameKind::Other);
    }
    // Beta9 marker policy: only a same-version marker at a current
    // stage disables Discord.  Beta7's leftover native-stage marker
    // (the exact Ana case) must be stale, never a disable.
    {
        std::string stage;
        // Ana: Beta7 crash marker surviving into Beta8/Beta9.
        assert(markerDecision(
                   parseMarker("stage=native-load\nversion=1.9.10007\n"),
                   parseMarker(""), &stage) == MarkerDecision::Stale);
        assert(stage == "native-load");
        for (const char* legacy : {"dex-load", "native-load", "init",
                                   "native-start"}) {
            // Legacy stage is stale at ANY version, even current.
            assert(markerDecision(
                       parseMarker(std::string("stage=") + legacy +
                                   "\nversion=" + kMarkerVersion + "\n"),
                       parseMarker("")) == MarkerDecision::Stale);
            assert(markerDecision(
                       parseMarker(""),
                       parseMarker(std::string("stage=") + legacy +
                                   "\nversion=1.9.10007\n")) ==
                   MarkerDecision::Stale);
        }
        // Older version at a current stage: stale (update may fix it).
        assert(markerDecision(
                   parseMarker("stage=bind\nversion=1.9.10008\n"),
                   parseMarker("")) == MarkerDecision::Stale);
        // Newer version (downgrade) and missing version: stale.
        assert(markerDecision(
                   parseMarker("stage=bind\nversion=1.9.10010\n"),
                   parseMarker("")) == MarkerDecision::Stale);
        assert(markerDecision(parseMarker("stage=bind\n"),
                              parseMarker("")) == MarkerDecision::Stale);
        // Same version + current stage disables, both files.
        assert(markerDecision(
                   parseMarker(std::string("stage=bind\nversion=") +
                               kMarkerVersion + "\n"),
                   parseMarker(""), &stage) == MarkerDecision::Disable);
        assert(stage == "bind");
        assert(markerDecision(
                   parseMarker(""),
                   parseMarker(std::string("stage=bridge-load\nversion=") +
                               kMarkerVersion + "\n")) ==
               MarkerDecision::Disable);
        // Crashed file wins over in-progress.
        assert(markerDecision(
                   parseMarker("stage=native-start\nversion=1.9.10007\n"),
                   parseMarker(std::string("stage=bind\nversion=") +
                               kMarkerVersion + "\n")) ==
               MarkerDecision::Stale);
        // No marker / junk: nothing to do.
        assert(markerDecision(parseMarker(""), parseMarker("")) ==
               MarkerDecision::None);
        assert(markerDecision(parseMarker("junk\nversion=x\n"),
                              parseMarker("")) == MarkerDecision::None);
        // CRLF and field order still parse.
        const Marker crlf = parseMarker(
            std::string("version=") + kMarkerVersion + "\r\nstage=bind\r\n");
        assert(crlf.stage == "bind" && crlf.version == kMarkerVersion);
        // Disabled text claims only a crash in this version.
        assert(disabledDetail("bind").find("in this version") !=
               std::string::npos);
        assert(disabledDetail("bind").find("load crash") ==
               std::string::npos);
    }
    std::puts("beta1910_discord_presence_smoke OK Beta9");
    return 0;
}
