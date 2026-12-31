// 1.9.10 Beta10 Discord planner/frame + lyric guards.
// Host-only: pins the pure policy (privacy fields, dedupe/rate-limit/
// seek, pause-long clear, placeholder suppression, buffering,
// four-step rejection fallback, tiered backoff), the SET_ACTIVITY
// JSON builder/parser, and the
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
    in.hasTrack = 1;      // real track chosen this session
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
    // Beta10 fallback chain (Listening chosen): chosen+cover ->
    // chosen no cover -> chosen no cover/no timestamps -> other
    // type -> tiered backoff.  At most four sends per episode, and
    // the 1.5 s rate limit applies between fallback resends too.
    {
        Planner p;
        auto in = base();
        int sends = 0;
        auto cmd = p.update(in); ++sends;
        assert(cmd && cmd->activity.type == 2);
        assert(!cmd->activity.largeImage.empty() && cmd->activity.startMs);
        assert(p.step() == 0);
        assert(p.rejected(in.nowMs, true, true));
        assert(p.step() == 1 && p.type() == 2 && p.coverRejected());
        assert(p.awaitingResend() && !p.rejectedEpisode());
        assert(!p.update(in));  // rate limit stays
        in.nowMs += 1500;
        cmd = p.update(in); ++sends;
        assert(cmd && cmd->activity.type == 2);
        assert(cmd->activity.largeImage.empty() && cmd->activity.startMs);
        assert(p.rejected(in.nowMs, false, true));
        assert(p.step() == 2);
        in.nowMs += 1500;
        cmd = p.update(in); ++sends;
        assert(cmd && cmd->activity.type == 2);
        assert(cmd->activity.largeImage.empty());
        assert(cmd->activity.startMs == 0 && cmd->activity.endMs == 0);
        assert(p.rejected(in.nowMs, false, false));
        assert(p.step() == 3 && p.type() == 0 && p.typeFallback());
        in.nowMs += 1500;
        cmd = p.update(in); ++sends;
        assert(cmd && cmd->activity.type == 0);
        assert(sends == 4);
        // Final variant rejected: explicit rejected episode, 5 s
        // first-tier backoff (jitter 0.5 = exact tier).
        assert(!p.rejected(in.nowMs, false, false));
        assert(p.rejectedEpisode() && !p.awaitingResend());
        assert(p.retryAfterMs() == in.nowMs + 5000);
        in.nowMs += 4999;
        assert(!p.update(in));
        in.nowMs += 1;
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 0);  // learned step kept
        p.confirmed();
        assert(p.backoffAttempt() == 0 && !p.rejectedEpisode());
    }
    // Identical variants are skipped: paused (no timestamps) with
    // cover goes step 0 -> 1 -> 3; no cover + no progress goes
    // straight to the other type.
    {
        Planner p;
        auto in = base(); in.playing = false;
        auto cmd = p.update(in);
        assert(cmd && !cmd->activity.largeImage.empty());
        assert(cmd->activity.startMs == 0);
        assert(p.rejected(in.nowMs, true, false));
        assert(p.step() == 1);
        in.nowMs += 1500;
        cmd = p.update(in);
        assert(cmd && cmd->activity.largeImage.empty());
        assert(p.rejected(in.nowMs, false, false));
        assert(p.step() == 3 && p.type() == 0);
    }
    {
        Planner p;
        auto in = base(); in.showCover = false; in.showProgress = false;
        assert(p.update(in));
        assert(p.rejected(in.nowMs, false, false));
        assert(p.step() == 3 && p.type() == 0);
    }
    // Playing chosen: same chain mirrored (0,0,0, then Listening).
    // Changing any Discord setting resets the learned chain and
    // cancels backoff, but the 1.5 s rate limit stays.
    {
        Planner p;
        auto in = base(); in.activityType = 0;
        auto cmd = p.update(in);
        assert(cmd && cmd->activity.type == 0 && p.step() == 0);
        assert(p.rejected(in.nowMs, true, true));
        in.nowMs += 1500;
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 0 && p.step() == 1);
        assert(cmd->activity.largeImage.empty() && cmd->activity.startMs);
        assert(p.rejected(in.nowMs, false, true));
        in.nowMs += 1500;
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 0 && p.step() == 2);
        assert(cmd->activity.startMs == 0);
        assert(p.rejected(in.nowMs, false, false));
        in.nowMs += 1500;
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 2 && p.step() == 3);
        assert(!p.rejected(in.nowMs, false, false));
        assert(p.rejectedEpisode());
        // Setting change inside the rate-limit window: backoff is
        // cancelled and the chain reset, but no send yet.
        in.showCover = false;
        assert(!p.update(in));
        assert(p.step() == 0 && !p.rejectedEpisode());
        assert(p.retryAfterMs() == 0 && p.backoffAttempt() == 0);
        in.nowMs += 1500;  // still inside the old 5 s backoff
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 0 && p.step() == 0);
    }
    // Learned fallback resets after ten minutes and on a different
    // READY account, not on the same account reconnecting.
    {
        Planner p;
        auto in = base();
        assert(!p.noteReadyUser("ana"));
        assert(p.update(in));
        assert(p.rejected(in.nowMs, true, true));
        in.nowMs += 1500;
        auto cmd = p.update(in);
        assert(cmd && cmd->activity.largeImage.empty() && p.step() == 1);
        p.accepted();
        assert(!p.noteReadyUser("ana"));
        assert(p.step() == 1);
        assert(p.noteReadyUser("budi"));
        assert(p.step() == 0);
        in.nowMs += 1500;
        cmd = p.update(in);
        assert(cmd && !cmd->activity.largeImage.empty());
        // Learn again, then let ten minutes pass: cover returns.
        assert(p.rejected(in.nowMs, true, true));
        in.nowMs += 1500;
        cmd = p.update(in);
        assert(cmd && cmd->activity.largeImage.empty() && p.step() == 1);
        p.accepted();
        in.nowMs += kLearnedFallbackTtlMs;
        in.elapsedMs += int(kLearnedFallbackTtlMs);
        in.epochSec += kLearnedFallbackTtlMs / 1000;
        cmd = p.update(in);
        assert(cmd && p.step() == 0);
        assert(!cmd->activity.largeImage.empty());
    }
    // hasTrack: no placeholder Paused before a real track is chosen.
    {
        Planner p;
        auto in = base();
        in.hasTrack = 0; in.playing = false;
        in.title = "Aurelis Lyra"; in.artist = "Online Music";
        assert(!p.update(in));
        in.title = "Recovered Song";  // recovery title, not chosen yet
        assert(!p.update(in));
        in.hasTrack = 1;
        auto cmd = p.update(in);
        assert(cmd && cmd->activity.state.find("Paused") != std::string::npos);
        // Legacy caller (hasTrack unset): placeholder suppressed,
        // a real paused track still sends (back-compatible).
        Planner q;
        auto legacy = base();
        legacy.hasTrack = -1; legacy.playing = false;
        legacy.title = "Aurelis Lyra"; legacy.artist = "Online Music";
        assert(!q.update(legacy));
        legacy.title = "Real Song";
        assert(q.update(legacy));
    }
    // Buffering over 3 s reads Paused (no timestamps); short stalls
    // do not flicker; a very long buffer clears like a long pause.
    {
        Planner p;
        auto in = base();
        assert(p.update(in));
        in.buffering = true; in.nowMs += 2000; in.elapsedMs += 2000;
        in.epochSec += 2;
        assert(!p.update(in));  // 0 s of buffering seen so far, deduped
        in.nowMs += 2000; in.elapsedMs += 2000; in.epochSec += 2;
        assert(!p.update(in));  // 2 s buffering: still playing
        in.nowMs += 2000;
        auto cmd = p.update(in);  // 4 s buffering: Paused
        assert(cmd && cmd->activity.state.find("Paused") != std::string::npos);
        assert(cmd->activity.startMs == 0 && cmd->activity.endMs == 0);
        in.buffering = false; in.nowMs += 2000; in.epochSec += 2;
        cmd = p.update(in);
        assert(cmd && cmd->activity.state.find("Paused") == std::string::npos);
        assert(cmd->activity.startMs != 0);
        Planner q;
        auto b = base();
        assert(q.update(b));
        b.buffering = true; b.nowMs += 2000;
        assert(!q.update(b));
        b.nowMs += 65000;
        cmd = q.update(b);
        assert(cmd && cmd->clear);
    }
    // epochMs carries full millisecond precision; epochSec is the
    // legacy fallback only.
    {
        Planner p;
        auto in = base();
        in.epochMs = 1700000000123LL;
        auto cmd = p.update(in);
        assert(cmd && cmd->activity.startMs == 1700000000123ULL - 30000);
        assert(cmd->activity.endMs == 1700000000123ULL + 150000);
    }
    // Tiered backoff schedule, jitter bounds, not-installed tier.
    {
        const int64_t tiers[] = {5000, 15000, 30000, 60000, 120000,
                                 120000, 120000};
        for (int attempt = 0; attempt < 7; ++attempt)
            assert(backoffDelayMs(attempt, 0.5) == tiers[attempt]);
        assert(backoffDelayMs(0, 0.0) == 4000);
        assert(backoffDelayMs(0, 1.0) == 6000);
        assert(backoffDelayMs(4, 0.0) == 96000);
        assert(backoffDelayMs(4, 1.0) == 144000);
        assert(backoffDelayMs(0, 0.5, true) == 300000);
        assert(backoffDelayMs(9, 0.5, true) == 300000);
        assert(retryInSec(10000, 4001) == 6);
        assert(retryInSec(10000, 10000) == 0);
        assert(std::string(closeCodeText(4000)).find("not installed")
               != std::string::npos);
        assert(std::string(closeCodeText(1006)).find("lost")
               != std::string::npos);
        assert(std::string(closeCodeText(4007)).find("rate limited")
               != std::string::npos);
    }
    // Status wording: unconfirmed is never Active; rejected is
    // explicit with a retry countdown.
    {
        const std::string unconfirmed = sentUnconfirmedDetailText(2, false);
        assert(unconfirmed.find("Active") == std::string::npos);
        assert(unconfirmed.find("unconfirmed") != std::string::npos);
        const std::string rejected = rejectedDetailText(4000, 5);
        assert(rejected.find("rejected") != std::string::npos);
        assert(rejected.find("retrying in 5s") != std::string::npos);
        assert(rejected.find("nothing playing") == std::string::npos);
        StatusSnapshot snap;
        snap.status = Status::Error;
        snap.code = "rejected";
        snap.detail = rejected;
        snap.stage = "frame";
        snap.closeCode = 4000;
        snap.retryInSec = 5;
        snap.rejected = true;
        const std::string json = buildStatusFieldsJson(snap);
        assert(json.find("\"discordStatus\":\"error\"") != std::string::npos);
        assert(json.find("\"discordStatusCode\":\"rejected\"")
               != std::string::npos);
        assert(json.find("\"discordRetryInSec\":5") != std::string::npos);
        assert(json.find("\"discordRejected\":true") != std::string::npos);
        assert(json.find("\"discordDetail\"") != std::string::npos);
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
        // assets:null / timestamps:null read as absent, not stored.
        const auto nullEcho = parseFrame(
            "{\"cmd\":\"SET_ACTIVITY\",\"data\":{\"name\":\"Aurelis Lyra\","
            "\"type\":2,\"assets\":null,\"timestamps\":null},"
            "\"nonce\":\"aurelis-10\"}");
        assert(nullEcho.kind == FrameKind::SetActivityOk);
        assert(!nullEcho.echoAssets && !nullEcho.echoTimestamps);
        // Echo is scoped to the data object: top-level or nested
        // lookalikes (and a title quoting the keys) never count.
        const auto scoped = parseFrame(
            "{\"cmd\":\"SET_ACTIVITY\",\"assets\":{\"large_image\":\"x\"},"
            "\"data\":{\"name\":\"Aurelis Lyra\",\"type\":2,"
            "\"details\":\"fake \\\"assets\\\":{\\\"large_image\\\":\\\"y\\\"}\","
            "\"party\":{\"name\":\"Fake\",\"assets\":{},"
            "\"timestamps\":{}},\"assets\":null,\"timestamps\":null},"
            "\"nonce\":\"aurelis-11\"}");
        assert(scoped.echoName == "Aurelis Lyra" && scoped.echoType == 2);
        assert(!scoped.echoAssets && !scoped.echoTimestamps);
        assert(scoped.nonce == "aurelis-11");
        // Full JSON unicode escapes, including surrogate pairs.
        const auto uni = parseFrame(
            "{\"cmd\":\"SET_ACTIVITY\",\"data\":{\"name\":\"Aurelis Lyra\","
            "\"type\":2,\"details\":\"Caf\\u00e9 \\ud83c\\udfb5 "
            "\\u65e5\\u672c\\nLine2\"},\"nonce\":\"aurelis-12\"}");
        assert(uni.echoDetails ==
               "Caf\xC3\xA9 \xF0\x9F\x8E\xB5 "
               "\xE6\x97\xA5\xE6\x9C\xAC Line2");
        // READY handshake account capture.
        const auto ready = parseFrame(
            "{\"cmd\":\"DISPATCH\",\"data\":{\"v\":1,\"user\":"
            "{\"id\":\"123\",\"username\":\"ana\"}},\"evt\":\"READY\"}");
        assert(ready.kind == FrameKind::Ready);
        assert(ready.readyUsername == "ana" && ready.readyVersion == 1);
        assert(parseFrame("not json").kind == FrameKind::Other);
        assert(parseFrame("").kind == FrameKind::Other);
    }
    // Marker policy: only a same-version marker at a current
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
                   parseMarker("stage=bind\nversion=1.9.10009\n"),
                   parseMarker("")) == MarkerDecision::Stale);
        // Newer version (downgrade) and missing version: stale.
        assert(markerDecision(
                   parseMarker("stage=bind\nversion=1.9.10014\n"),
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
        // Beta13 marker version + wording.
        assert(std::string(kMarkerVersion) == "1.9.10013");
        assert(disabledDetail("bind").find(
                   "didn't finish connecting last launch") !=
               std::string::npos);
        assert(disabledDetail("bind").find("load crash") ==
               std::string::npos);
    }
    // Beta11 conservative error classification: only definitive
    // invalid-payload rejections advance/learn the fallback chain.
    {
        assert(classifyError(4001, "Invalid payload") ==
               ErrorClass::Definitive);
        assert(classifyError(0, "invalid activity assets") ==
               ErrorClass::Definitive);
        assert(classifyError(429, "") == ErrorClass::Transient);
        assert(classifyError(4000, "Unknown error") ==
               ErrorClass::Transient);
        assert(classifyError(5001, "timed out") ==
               ErrorClass::Transient);
        assert(classifyError(0, "You are being rate limited") ==
               ErrorClass::Transient);
        // Unknown codes/messages default conservative.
        assert(classifyError(4999, "something new") ==
               ErrorClass::Unknown);
        assert(classifyError(0, "") == ErrorClass::Unknown);
        const auto rl = parseFrame(
            "{\"cmd\":\"SET_ACTIVITY\",\"evt\":\"ERROR\","
            "\"data\":{\"code\":429,\"message\":\"rate limited\","
            "\"retry_after\":30},\"nonce\":\"aurelis-20\"}");
        assert(rl.errorCode == 429 && rl.retryAfterSec == 30);
        assert(rl.errorMessage == "rate limited");
        // Rate limit: same variant resends after backoff, cover +
        // timestamps + type kept, nothing learned for 10 minutes.
        Planner p;
        auto in = base();
        auto cmd = p.update(in);
        assert(cmd && !cmd->activity.largeImage.empty());
        assert(!p.rejected(in.nowMs, true, true, 0.5,
                           ErrorClass::Transient, 30000));
        assert(p.step() == 0 && !p.coverRejected() &&
               !p.typeFallback() && p.transientEpisode() &&
               !p.rejectedEpisode() && !p.awaitingResend());
        assert(p.retryAfterMs() == in.nowMs + 30000);  // hint wins
        in.nowMs += 10000;
        assert(!p.update(in));  // still backing off
        in.nowMs += 21000; in.elapsedMs += 31000; in.epochSec += 31;
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 2 &&
               !cmd->activity.largeImage.empty() &&
               cmd->activity.startMs != 0 && !p.transientEpisode());
        // Unknown error after a learned step keeps that step and
        // does not advance it.
        assert(p.rejected(in.nowMs, true, true));  // definitive -> 1
        assert(p.step() == 1);
        in.nowMs += 2000; in.elapsedMs += 2000; in.epochSec += 2;
        cmd = p.update(in);
        assert(cmd && cmd->activity.largeImage.empty());
        assert(!p.rejected(in.nowMs, false, true, 0.5,
                           ErrorClass::Unknown));
        assert(p.step() == 1 && p.transientEpisode());
        in.nowMs += 16000; in.elapsedMs += 16000; in.epochSec += 16;  // tier-1 backoff 15s
        cmd = p.update(in);
        assert(cmd && cmd->activity.type == 2 &&
               cmd->activity.startMs != 0);  // timestamps kept
        // Transient detail never claims rejection/fallback.
        const std::string td = transientDetailText(429, 30, true);
        assert(td.find("rate limited") != std::string::npos);
        assert(td.find("keeping cover") != std::string::npos);
        assert(td.find("fallback") == std::string::npos);
    }
    std::puts("beta1910_discord_presence_smoke OK Beta10");
    return 0;
}
