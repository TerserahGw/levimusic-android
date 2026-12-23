package com.reaaurelis.levimusic.embedded;

import com.reaaurelis.levimusic.embedded.InnerTubeAccount.AccountException;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.DeviceCode;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.ErrorKind;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.HttpResponse;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.Page;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.Playlist;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.PollResult;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.PollStatus;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.RateLimiter;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.Tokens;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.Track;
import com.reaaurelis.levimusic.embedded.InnerTubeAccount.Transport;
import java.io.IOException;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Queue;
import org.json.JSONObject;

/**
 * Fixture-only smoke for InnerTubeAccount: parsers, OAuth error
 * classification and the device-code/poll/refresh/browse wiring through a
 * fake Transport. No network, no real tokens.
 *
 * Compile/run (needs an org.json jar, e.g. from the Gradle test deps or an
 * android.jar which bundles org.json):
 *   javac -cp <org.json-or-android.jar> -d /tmp/ita \
 *     embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/InnerTubeAccount.java \
 *     tests/InnerTubeAccountSmoke.java
 *   java -cp /tmp/ita:<org.json.jar> \
 *     com.reaaurelis.levimusic.embedded.InnerTubeAccountSmoke
 * Note: android.jar's org.json is stubbed at runtime, so run against a real
 * org.json jar (testImplementation 'org.json:json' in embedded_engine).
 */
public final class InnerTubeAccountSmoke {
    private static void ok(boolean condition, String label) {
        if (!condition) throw new AssertionError(label);
    }
    private static void eq(Object expected, Object actual, String label) {
        if (expected == null ? actual != null : !expected.equals(actual)) {
            throw new AssertionError(label + ": expected <" + expected + "> got <" + actual + ">");
        }
    }

    // ---- Fixtures shaped like real WEB_REMIX browse responses --------------

    private static final String HISTORY_JSON =
            "{\"contents\":{\"singleColumnBrowseResultsRenderer\":{\"tabs\":[{\"tabRenderer\":"
            + "{\"content\":{\"sectionListRenderer\":{\"contents\":["
            + "{\"musicShelfRenderer\":{\"title\":{\"runs\":[{\"text\":\"Today\"}]},"
            + "\"continuations\":[{\"nextContinuationData\":{\"continuation\":\"HISTORY_CONT\"}}],"
            + "\"contents\":["
            // Full track row: two channel-linked artists, thumbnails.
            + "{\"musicResponsiveListItemRenderer\":{"
            + "\"playlistItemData\":{\"videoId\":\"dQw4w9WgXcQ\"},"
            + "\"flexColumns\":["
            + "{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":[{\"text\":\"Never Gonna Give You Up\"}]}}},"
            + "{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":["
            + "{\"text\":\"Rick Astley\",\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"UCuAXFkgsw1L7xaCfnd5JJOw\"}}},"
            + "{\"text\":\" & \"},"
            + "{\"text\":\"Guest\",\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"UCguestchannel0000000\"}}},"
            + "{\"text\":\" \\u2022 \"},{\"text\":\"3:33\"}]}}}],"
            + "\"thumbnail\":{\"musicThumbnailRenderer\":{\"thumbnail\":{\"thumbnails\":["
            + "{\"url\":\"https://example.test/small.jpg\",\"width\":60},"
            + "{\"url\":\"https://example.test/big.jpg\",\"width\":544}]}}}}},"
            // Sparse track row: no byline artists, no thumbnail, id via title run.
            + "{\"musicResponsiveListItemRenderer\":{"
            + "\"flexColumns\":[{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":["
            + "{\"text\":\"Sparse Song\",\"navigationEndpoint\":{\"watchEndpoint\":{\"videoId\":\"abcDEF123_-\"}}}"
            + "]}}}]}}"
            + ","
            // Duplicate of the first track: must be deduped.
            + "{\"musicResponsiveListItemRenderer\":{"
            + "\"playlistItemData\":{\"videoId\":\"dQw4w9WgXcQ\"},"
            + "\"flexColumns\":[{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":[{\"text\":\"Dupe\"}]}}}]}},"
            // Album row (MPRE browse id): not a track, not a playlist.
            + "{\"musicResponsiveListItemRenderer\":{"
            + "\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"MPREb_album123\"}},"
            + "\"flexColumns\":[{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":[{\"text\":\"Some Album\"}]}}}]}},"
            // Broken row: no id at all.
            + "{\"musicResponsiveListItemRenderer\":{\"flexColumns\":["
            + "{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":[{\"text\":\"Ghost\"}]}}}"
            + "]}}"
            + "]}}]}}}}]}}}";

    private static final String LIBRARY_JSON =
            "{\"contents\":{\"singleColumnBrowseResultsRenderer\":{\"tabs\":[{\"tabRenderer\":"
            + "{\"content\":{\"sectionListRenderer\":{\"contents\":["
            + "{\"gridRenderer\":{\"items\":["
            + "{\"musicTwoRowItemRenderer\":{"
            + "\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"VLPL1234567890abcdef\"}},"
            + "\"title\":{\"runs\":[{\"text\":\"Chill Mix\"}]},"
            + "\"subtitle\":{\"runs\":[{\"text\":\"Playlist\"},{\"text\":\" \\u2022 \"},{\"text\":\"42 songs\"}]},"
            + "\"thumbnailRenderer\":{\"musicThumbnailRenderer\":{\"thumbnail\":{\"thumbnails\":["
            + "{\"url\":\"https://example.test/pl.jpg\"}]}}}}},"
            + "{\"musicTwoRowItemRenderer\":{"
            + "\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"VLLM\"}},"
            + "\"title\":{\"runs\":[{\"text\":\"Liked Music\"}]},"
            + "\"subtitle\":{\"runs\":[{\"text\":\"Playlist\"}]}}},"
            // Artist tile: must not become a playlist.
            + "{\"musicTwoRowItemRenderer\":{"
            + "\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"UCuAXFkgsw1L7xaCfnd5JJOw\"}},"
            + "\"title\":{\"runs\":[{\"text\":\"Rick Astley\"}]}}},"
            // Playlist without a title: skipped.
            + "{\"musicTwoRowItemRenderer\":{"
            + "\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"VLPLnotitle000000\"}}}}"
            + "],\"continuations\":[{\"nextContinuationData\":{\"continuation\":\"LIB_CONT\"}}]}}"
            + "]}}}}]}}}";

    private static final String LIKED_SONGS_JSON =
            "{\"continuationContents\":{\"musicPlaylistShelfContinuation\":{\"contents\":["
            + "{\"playlistPanelVideoRenderer\":{"
            + "\"videoId\":\"ZZZyyyXXX11\","
            + "\"title\":{\"runs\":[{\"text\":\"Liked One\"}]},"
            + "\"longBylineText\":{\"runs\":[{\"text\":\"Song\"},{\"text\":\" \\u2022 \"},"
            + "{\"text\":\"Plain Artist\"},{\"text\":\" \\u2022 \"},{\"text\":\"2:00\"}]},"
            + "\"thumbnail\":{\"thumbnails\":[{\"url\":\"https://example.test/liked.jpg\"}]}}},"
            + "{\"continuationItemRenderer\":{\"continuationEndpoint\":"
            + "{\"continuationCommand\":{\"token\":\"LIKED_CONT\"}}}}"
            + "]}}}";

    private static final String DEVICE_CODE_JSON =
            "{\"device_code\":\"DEVICE_SECRET\",\"user_code\":\"ABCD-EFGH\","
            + "\"verification_url\":\"https://www.google.com/device\","
            + "\"expires_in\":1800,\"interval\":5}";
    private static final String TOKEN_JSON =
            "{\"access_token\":\"ACCESS_1\",\"refresh_token\":\"REFRESH_1\","
            + "\"token_type\":\"Bearer\",\"expires_in\":3600,"
            + "\"scope\":\"https://www.googleapis.com/auth/youtube\"}";
    private static final String REFRESH_JSON =
            "{\"access_token\":\"ACCESS_2\",\"token_type\":\"Bearer\",\"expires_in\":3600}";

    /** Queued fake transport; records requests for wiring assertions. */
    private static final class FakeTransport implements Transport {
        final Queue<HttpResponse> responses = new ArrayDeque<>();
        final List<String> urls = new ArrayList<>();
        final List<String> bodies = new ArrayList<>();
        final List<Map<String, String>> headers = new ArrayList<>();
        @Override public HttpResponse post(String url, Map<String, String> h,
                                           String contentType, String body) {
            urls.add(url);
            headers.add(h);
            bodies.add(body);
            HttpResponse next = responses.poll();
            if (next == null) throw new AssertionError("unexpected request to " + url);
            return next;
        }
    }

    public static void main(String[] args) throws Exception {
        testHistoryParsing();
        testLibraryParsing();
        testLikedSongsParsing();
        testEmptyAndGarbage();
        testDeviceCodeAndTokenParsing();
        testErrorClassification();
        testRateLimiter();
        testOAuthAndBrowseWiring();
        testBrowseErrorAndRevoke();
        System.out.println("InnerTubeAccountSmoke OK");
    }

    private static void testHistoryParsing() throws Exception {
        Page<Track> page = InnerTubeAccount.parseTracks(new JSONObject(HISTORY_JSON));
        eq(2, page.items.size(), "history track count (dupe/album/ghost dropped)");
        Track first = page.items.get(0);
        eq("dQw4w9WgXcQ", first.videoId, "history videoId");
        eq("Never Gonna Give You Up", first.title, "history title");
        eq(2, first.artists.size(), "history artist count");
        eq("Rick Astley", first.artists.get(0), "history artist 1");
        eq("Guest", first.artists.get(1), "history artist 2");
        eq("Rick Astley, Guest", first.artistsJoined(), "history artistsJoined");
        eq("https://example.test/big.jpg", first.thumbnailUrl, "history largest thumbnail");
        Track sparse = page.items.get(1);
        eq("abcDEF123_-", sparse.videoId, "sparse videoId via watch endpoint");
        eq("Sparse Song", sparse.title, "sparse title");
        ok(sparse.artists.isEmpty(), "sparse artists empty");
        eq("https://i.ytimg.com/vi/abcDEF123_-/hqdefault.jpg", sparse.thumbnailUrl,
                "sparse thumbnail fallback");
        eq("HISTORY_CONT", page.continuation, "history continuation");
        ok(page.hasContinuation(), "history hasContinuation");
        // History rows must not leak into the playlist parser.
        eq(0, InnerTubeAccount.parsePlaylists(new JSONObject(HISTORY_JSON)).items.size(),
                "history yields no playlists");
    }

    private static void testLibraryParsing() throws Exception {
        Page<Playlist> page = InnerTubeAccount.parsePlaylists(new JSONObject(LIBRARY_JSON));
        eq(2, page.items.size(), "library playlist count (artist/untitled dropped)");
        eq("PL1234567890abcdef", page.items.get(0).playlistId, "VL prefix stripped");
        eq("Chill Mix", page.items.get(0).title, "playlist title");
        ok(page.items.get(0).subtitle.contains("42 songs"), "playlist subtitle kept");
        eq("https://example.test/pl.jpg", page.items.get(0).thumbnailUrl, "playlist thumbnail");
        eq("LM", page.items.get(1).playlistId, "liked music playlist id");
        eq("", page.items.get(1).thumbnailUrl, "missing playlist thumbnail is empty");
        eq("LIB_CONT", page.continuation, "library continuation");
        eq(0, InnerTubeAccount.parseTracks(new JSONObject(LIBRARY_JSON)).items.size(),
                "library yields no tracks");
    }

    private static void testLikedSongsParsing() throws Exception {
        Page<Track> page = InnerTubeAccount.parseTracks(new JSONObject(LIKED_SONGS_JSON));
        eq(1, page.items.size(), "liked songs count");
        eq("ZZZyyyXXX11", page.items.get(0).videoId, "liked videoId");
        eq("Liked One", page.items.get(0).title, "liked title");
        // No channel-linked run: fallback picks the artist segment, not "Song".
        eq(1, page.items.get(0).artists.size(), "liked artist count");
        eq("Plain Artist", page.items.get(0).artists.get(0), "liked artist fallback");
        eq("https://example.test/liked.jpg", page.items.get(0).thumbnailUrl, "liked thumbnail");
        eq("LIKED_CONT", page.continuation, "continuationItemRenderer token");
    }

    private static void testEmptyAndGarbage() throws Exception {
        eq(0, InnerTubeAccount.parseTracks(null).items.size(), "null root tracks");
        eq("", InnerTubeAccount.parseTracks(null).continuation, "null root continuation");
        eq(0, InnerTubeAccount.parsePlaylists(new JSONObject("{}")).items.size(), "empty root");
        eq("", InnerTubeAccount.extractContinuation(new JSONObject(
                "{\"contents\":[{\"musicShelfRenderer\":{\"contents\":[]}}]}")),
                "no continuation present");
        eq("LM", InnerTubeAccount.normalizePlaylistId("VLLM"), "normalize VLLM");
        eq("PLabc", InnerTubeAccount.normalizePlaylistId("PLabc"), "normalize PL");
        eq("", InnerTubeAccount.normalizePlaylistId("bad id!"), "normalize rejects junk");
        eq("", InnerTubeAccount.normalizePlaylistId(null), "normalize null");
    }

    private static void testDeviceCodeAndTokenParsing() throws Exception {
        long now = 1_700_000_000_000L;
        DeviceCode device = InnerTubeAccount.parseDeviceCode(new JSONObject(DEVICE_CODE_JSON), now);
        ok(device != null, "device code parsed");
        eq("ABCD-EFGH", device.userCode, "user code");
        eq("https://www.google.com/device", device.verificationUrl, "verification url");
        eq(5L, device.intervalSec, "poll interval");
        eq(now + 1800_000L, device.expiresAtMs, "device expiry");
        ok(!device.isExpired(now), "device not expired yet");
        ok(device.isExpired(now + 1800_000L), "device expired at deadline");
        ok(!device.toString().contains("DEVICE_SECRET"), "device toString redacted");
        // verification_uri spelling + missing fields.
        DeviceCode alt = InnerTubeAccount.parseDeviceCode(new JSONObject(
                "{\"device_code\":\"d\",\"user_code\":\"u\","
                        + "\"verification_uri\":\"https://example.test/device\"}"), now);
        ok(alt != null && alt.intervalSec == 5L, "verification_uri + default interval");
        ok(InnerTubeAccount.parseDeviceCode(new JSONObject("{\"user_code\":\"u\"}"), now) == null,
                "incomplete device code rejected");
        ok(InnerTubeAccount.parseDeviceCode(null, now) == null, "null device code rejected");

        Tokens tokens = InnerTubeAccount.parseTokens(new JSONObject(TOKEN_JSON), now, "");
        ok(tokens != null, "tokens parsed");
        eq(now + 3600_000L, tokens.expiresAtMs, "token expiry");
        ok(!tokens.accessExpired(now, 60_000L), "access token fresh");
        ok(tokens.accessExpired(now + 3600_000L, 0L), "access token expired");
        ok(!tokens.toString().contains("ACCESS_1"), "tokens toString redacts access");
        ok(!tokens.toString().contains("REFRESH_1"), "tokens toString redacts refresh");
        // Refresh responses omit refresh_token: fallback must survive.
        Tokens refreshed = InnerTubeAccount.parseTokens(new JSONObject(REFRESH_JSON), now, "REFRESH_1");
        ok(refreshed != null, "refresh tokens parsed");
        eq("REFRESH_1", refreshed.refreshToken, "refresh token preserved");
        ok(InnerTubeAccount.parseTokens(new JSONObject("{}"), now, "x") == null,
                "empty token response rejected");
        // Storage round-trip (caller-side encrypted persistence shape).
        Tokens restored = Tokens.fromJson(tokens.toJson());
        ok(restored != null, "tokens round-trip");
        eq("ACCESS_1", restored.accessToken, "round-trip access");
        eq("REFRESH_1", restored.refreshToken, "round-trip refresh");
        eq(tokens.expiresAtMs, restored.expiresAtMs, "round-trip expiry");
        ok(Tokens.fromJson(new JSONObject("{}")) == null, "empty stored tokens rejected");
    }

    private static void testErrorClassification() throws Exception {
        eq(ErrorKind.AUTHORIZATION_PENDING, InnerTubeAccount.classifyOAuthError(
                new JSONObject("{\"error\":\"authorization_pending\"}"), 428), "pending");
        eq(ErrorKind.SLOW_DOWN, InnerTubeAccount.classifyOAuthError(
                new JSONObject("{\"error\":\"slow_down\"}"), 428), "slow_down");
        eq(ErrorKind.EXPIRED_TOKEN, InnerTubeAccount.classifyOAuthError(
                new JSONObject("{\"error\":\"expired_token\"}"), 400), "expired_token");
        eq(ErrorKind.ACCESS_DENIED, InnerTubeAccount.classifyOAuthError(
                new JSONObject("{\"error\":\"access_denied\"}"), 403), "access_denied");
        eq(ErrorKind.INVALID_GRANT, InnerTubeAccount.classifyOAuthError(
                new JSONObject("{\"error\":\"invalid_grant\"}"), 400), "invalid_grant");
        eq(ErrorKind.INVALID_CLIENT, InnerTubeAccount.classifyOAuthError(
                new JSONObject("{\"error\":\"invalid_client\"}"), 401), "invalid_client");
        eq(ErrorKind.RATE_LIMITED, InnerTubeAccount.classifyOAuthError(
                new JSONObject("{}"), 429), "http 429");
        eq(ErrorKind.SERVER_ERROR, InnerTubeAccount.classifyOAuthError(
                new JSONObject("{}"), 503), "http 503");
        eq(ErrorKind.UNKNOWN, InnerTubeAccount.classifyOAuthError(
                new JSONObject("{\"error\":\"mystery\"}"), 400), "unknown oauth error");
        eq(ErrorKind.UNAUTHORIZED, InnerTubeAccount.classifyBrowseError(
                new JSONObject("{\"error\":{\"code\":401,\"status\":\"UNAUTHENTICATED\"}}"), 401),
                "browse unauthenticated");
        eq(ErrorKind.RATE_LIMITED, InnerTubeAccount.classifyBrowseError(
                new JSONObject("{\"error\":{\"code\":429,\"status\":\"RESOURCE_EXHAUSTED\"}}"), 429),
                "browse quota");
        eq(ErrorKind.INVALID_REQUEST, InnerTubeAccount.classifyBrowseError(
                new JSONObject("{}"), 400), "browse bad request");
    }

    private static void testRateLimiter() {
        RateLimiter limiter = new RateLimiter(1000L);
        eq(0L, limiter.reserve(10_000L), "first slot immediate");
        eq(1000L, limiter.reserve(10_000L), "second slot queued one interval");
        eq(2000L, limiter.reserve(10_000L), "third slot queued two intervals");
        eq(0L, limiter.reserve(13_000L), "slot free after queue drains");
        eq(0L, new RateLimiter(0L).reserve(10_000L), "zero interval never waits");
        eq(0L, new RateLimiter(-5L).reserve(10_000L), "negative interval clamped");
    }

    private static void testOAuthAndBrowseWiring() throws Exception {
        FakeTransport fake = new FakeTransport();
        InnerTubeAccount account = new InnerTubeAccount("client-id", "client-secret",
                InnerTubeAccount.ClientProfile.WEB_REMIX, null, fake, 0L);
        ok(!account.isSignedIn(), "starts signed out");

        fake.responses.add(new HttpResponse(200, DEVICE_CODE_JSON));
        DeviceCode device = account.requestDeviceCode();
        eq(InnerTubeAccount.DEVICE_CODE_URL, fake.urls.get(0), "device code endpoint");
        ok(fake.bodies.get(0).contains("client_id=client-id"), "device form client_id");
        ok(fake.bodies.get(0).contains("scope=https%3A%2F%2Fwww.googleapis.com%2Fauth%2Fyoutube"),
                "device form scope");
        eq("ABCD-EFGH", device.userCode, "wiring user code");

        fake.responses.add(new HttpResponse(428, "{\"error\":\"authorization_pending\"}"));
        PollResult pending = account.pollOnce(device);
        eq(PollStatus.PENDING, pending.status, "poll pending");
        eq(5000L, pending.retryAfterMs, "pending retry = server interval");
        ok(fake.bodies.get(1).contains(
                "grant_type=urn%3Aietf%3Aparams%3Aoauth%3Agrant-type%3Adevice_code"),
                "poll grant type");

        fake.responses.add(new HttpResponse(428, "{\"error\":\"slow_down\"}"));
        PollResult slow = account.pollOnce(device);
        eq(PollStatus.SLOW_DOWN, slow.status, "poll slow_down");
        eq(10000L, slow.retryAfterMs, "slow_down adds 5s");

        fake.responses.add(new HttpResponse(200, TOKEN_JSON));
        PollResult done = account.pollOnce(device);
        eq(PollStatus.SUCCESS, done.status, "poll success");
        ok(account.isSignedIn(), "signed in after poll");
        eq("ACCESS_1", account.tokens().accessToken, "stored access token");

        // Browse history: bearer header + browseId in payload, parsed page out.
        fake.responses.add(new HttpResponse(200, HISTORY_JSON));
        Page<Track> history = account.fetchHistory(null);
        eq(2, history.items.size(), "wiring history tracks");
        String browseUrl = fake.urls.get(fake.urls.size() - 1);
        ok(browseUrl.startsWith(InnerTubeAccount.BROWSE_URL), "browse endpoint");
        eq("Bearer ACCESS_1",
                fake.headers.get(fake.headers.size() - 1).get("Authorization"),
                "browse bearer header");
        ok(fake.bodies.get(fake.bodies.size() - 1).contains("\"browseId\":\"FEmusic_history\""),
                "browse history id");
        ok(fake.bodies.get(fake.bodies.size() - 1).contains("\"clientName\":\"WEB_REMIX\""),
                "browse WEB_REMIX context");

        // Continuation goes in the query string.
        fake.responses.add(new HttpResponse(200, LIBRARY_JSON));
        Page<Playlist> library = account.fetchLibraryPlaylists("LIB_CONT");
        eq(2, library.items.size(), "wiring library playlists");
        ok(fake.urls.get(fake.urls.size() - 1).contains("continuation=LIB_CONT"),
                "continuation query param");
        ok(fake.bodies.get(fake.bodies.size() - 1)
                        .contains("\"browseId\":\"FEmusic_library_playlists\""),
                "browse library id");

        // Liked songs browses VLLM.
        fake.responses.add(new HttpResponse(200, LIKED_SONGS_JSON));
        eq(1, account.fetchLikedSongs(null).items.size(), "wiring liked songs");
        ok(fake.bodies.get(fake.bodies.size() - 1).contains("\"browseId\":\"VLLM\""),
                "liked songs browse id");

        // Refresh keeps the refresh token when the server omits it.
        fake.responses.add(new HttpResponse(200, REFRESH_JSON));
        Tokens refreshed = account.refresh();
        eq(InnerTubeAccount.TOKEN_URL, fake.urls.get(fake.urls.size() - 1), "refresh endpoint");
        ok(fake.bodies.get(fake.bodies.size() - 1).contains("grant_type=refresh_token"),
                "refresh grant type");
        eq("ACCESS_2", refreshed.accessToken, "refreshed access");
        eq("REFRESH_1", refreshed.refreshToken, "refreshed keeps refresh token");
    }

    private static void testBrowseErrorAndRevoke() throws Exception {
        FakeTransport fake = new FakeTransport();
        InnerTubeAccount account = new InnerTubeAccount("client-id", "client-secret",
                InnerTubeAccount.ClientProfile.WEB_REMIX, null, fake, 0L);
        // Signed-out browse fails before any network call.
        try {
            account.fetchHistory(null);
            throw new AssertionError("signed-out browse should throw");
        } catch (AccountException e) {
            eq(ErrorKind.NOT_SIGNED_IN, e.kind, "signed-out kind");
        }
        eq(0, fake.urls.size(), "no network while signed out");

        account.setTokens(InnerTubeAccount.parseTokens(
                new JSONObject(TOKEN_JSON), System.currentTimeMillis(), ""));
        fake.responses.add(new HttpResponse(401,
                "{\"error\":{\"code\":401,\"status\":\"UNAUTHENTICATED\"}}"));
        try {
            account.fetchHistory(null);
            throw new AssertionError("401 browse should throw");
        } catch (AccountException e) {
            eq(ErrorKind.UNAUTHORIZED, e.kind, "401 kind");
            eq(401, e.httpStatus, "401 status kept");
            ok(!e.getMessage().contains("ACCESS_1"), "error message has no token");
        }

        fake.responses.add(new HttpResponse(200, ""));
        account.revoke();
        eq(InnerTubeAccount.REVOKE_URL, fake.urls.get(fake.urls.size() - 1), "revoke endpoint");
        ok(fake.bodies.get(fake.bodies.size() - 1).contains("token=REFRESH_1"),
                "revoke prefers refresh token");
        ok(!account.isSignedIn(), "signed out after revoke");
        ok(account.tokens() == null, "tokens cleared after revoke");

        // Expired device code polls locally without network.
        DeviceCode stale = InnerTubeAccount.parseDeviceCode(
                new JSONObject(DEVICE_CODE_JSON), System.currentTimeMillis() - 3_600_000L);
        int before = fake.urls.size();
        eq(PollStatus.EXPIRED, account.pollOnce(stale).status, "stale device code expired");
        eq(before, fake.urls.size(), "no network for stale device code");
    }
}
