package com.reaaurelis.levimusic.embedded;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/**
 * Authenticated YouTube Music (InnerTube) account access for Beta8:
 * OAuth 2.0 device-code sign-in (TV-client style, as used by ytmusicapi),
 * token refresh/revoke, and read-only browse calls for history, library
 * playlists and liked music.
 *
 * <p>Scope and boundaries:
 * <ul>
 *   <li>Read-only account surfaces only. No playback, no stream URLs, no
 *       like/subscribe/edit mutations.</li>
 *   <li>Token persistence is the caller's job: keep {@link Tokens} in
 *       encrypted/private storage, never in logs or plain settings files.
 *       This class never logs tokens, device codes or response bodies, and
 *       {@code toString()} of token-bearing types is redacted.</li>
 *   <li>All parser methods are static and pure (fixture-testable, see
 *       tests/InnerTubeAccountSmoke.java). Network methods are blocking;
 *       call them off the UI thread.</li>
 *   <li>Live behaviour is NOT verified by the smoke test: Google may reject
 *       the client version, scope or credentials below at any time. Treat
 *       {@link AccountException#kind} as the integration signal.</li>
 * </ul>
 */
public final class InnerTubeAccount {

    // ---- Endpoints -------------------------------------------------------
    public static final String DEVICE_CODE_URL = "https://oauth2.googleapis.com/device/code";
    public static final String TOKEN_URL = "https://oauth2.googleapis.com/token";
    public static final String REVOKE_URL = "https://oauth2.googleapis.com/revoke";
    public static final String BROWSE_URL = "https://music.youtube.com/youtubei/v1/browse";
    /** Scope ytmusicapi requests for InnerTube account access. */
    public static final String OAUTH_SCOPE = "https://www.googleapis.com/auth/youtube";
    static final String DEVICE_GRANT_TYPE = "urn:ietf:params:oauth:grant-type:device_code";

    // ---- Browse ids (WEB_REMIX account surfaces) --------------------------
    public static final String BROWSE_HISTORY = "FEmusic_history";
    public static final String BROWSE_LIBRARY_PLAYLISTS = "FEmusic_library_playlists";
    public static final String BROWSE_LIKED_PLAYLISTS = "FEmusic_liked_playlists";
    /** Liked songs is the special playlist "LM", browsed as "VL" + "LM". */
    public static final String LIKED_SONGS_PLAYLIST_ID = "LM";

    /*
     * Public TV-client identifiers, as shipped in YouTube TV clients and used
     * by open-source InnerTube clients (ytmusicapi / yt-dlp style device-code
     * flow). These identify the *client application*, not any user, and are
     * not a user secret -- but Google can revoke/rotate them, and a dedicated
     * OAuth client (Google Cloud console, type "TVs and Limited Input
     * devices", scope above) is preferable for release. Pass your own pair to
     * the constructor to override without touching this file.
     * TODO(beta8): confirm on device that Google still accepts this pair for
     * the youtube scope; if it returns invalid_client, ship our own client.
     */
    public static final String DEFAULT_CLIENT_ID =
            "861556708454-d6dlm3lh05idd8npek18k6be8ba3oc68.apps.googleusercontent.com";
    public static final String DEFAULT_CLIENT_SECRET = "SboVhoG9s0rNafixCSGGKXAT";

    private static final int MAX_RESPONSE_BYTES = 2_000_000;
    private static final int CONNECT_TIMEOUT_MS = 10_000;
    private static final int READ_TIMEOUT_MS = 15_000;
    /** Default minimum spacing between any two network calls from one instance. */
    public static final long DEFAULT_MIN_INTERVAL_MS = 350L;
    private static final long EXPIRY_SKEW_MS = 60_000L;

    /**
     * InnerTube client profile sent in the browse context. The FEmusic_*
     * account browse ids are WEB_REMIX surfaces; TVHTML5 is provided because
     * the OAuth grant is a TV-client grant, but TVHTML5 may not accept those
     * browse ids -- prefer WEB_REMIX for browse, verify on device.
     * TODO(beta8): client versions go stale; pass a current version to the
     * full constructor (e.g. the version InnerTubeClient already resolves)
     * if the server starts rejecting these defaults.
     */
    public enum ClientProfile {
        WEB_REMIX("WEB_REMIX", "1.20250101.01.00", "67",
                "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                        + "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36"),
        TVHTML5("TVHTML5", "7.20250101.19.00", "7",
                "Mozilla/5.0 (SMART-TV; Linux; Tizen 6.5) AppleWebKit/537.36 "
                        + "(KHTML, like Gecko) SamsungBrowser/4.0 TV Safari/537.36");

        public final String clientName;
        public final String defaultClientVersion;
        public final String clientNameHeaderId;
        public final String userAgent;

        ClientProfile(String clientName, String defaultClientVersion,
                      String clientNameHeaderId, String userAgent) {
            this.clientName = clientName;
            this.defaultClientVersion = defaultClientVersion;
            this.clientNameHeaderId = clientNameHeaderId;
            this.userAgent = userAgent;
        }
    }

    /** Classified failure; messages never contain tokens or response bodies. */
    public enum ErrorKind {
        AUTHORIZATION_PENDING, SLOW_DOWN, EXPIRED_TOKEN, ACCESS_DENIED,
        INVALID_GRANT, INVALID_CLIENT, INVALID_REQUEST, NOT_SIGNED_IN,
        UNAUTHORIZED, RATE_LIMITED, SERVER_ERROR, UNKNOWN
    }

    public static final class AccountException extends IOException {
        public final ErrorKind kind;
        public final int httpStatus; // 0 when not an HTTP failure
        public AccountException(ErrorKind kind, int httpStatus, String message) {
            super(message);
            this.kind = kind;
            this.httpStatus = httpStatus;
        }
    }

    // ---- Value types -----------------------------------------------------

    /** Device-code grant in progress; show userCode + verificationUrl to the user. */
    public static final class DeviceCode {
        public final String deviceCode;       // secret-ish: never log/display
        public final String userCode;         // short code the user types
        public final String verificationUrl;  // page where the user types it
        public final long expiresInSec;
        public final long intervalSec;        // minimum polling interval
        public final long expiresAtMs;
        DeviceCode(String deviceCode, String userCode, String verificationUrl,
                   long expiresInSec, long intervalSec, long expiresAtMs) {
            this.deviceCode = deviceCode;
            this.userCode = userCode;
            this.verificationUrl = verificationUrl;
            this.expiresInSec = expiresInSec;
            this.intervalSec = intervalSec;
            this.expiresAtMs = expiresAtMs;
        }
        public boolean isExpired(long nowMs) { return nowMs >= expiresAtMs; }
        @Override public String toString() {
            return "DeviceCode{userCode=" + userCode + ", verificationUrl=" + verificationUrl
                    + ", expiresAtMs=" + expiresAtMs + ", intervalSec=" + intervalSec + "}";
        }
    }

    /** OAuth tokens. Caller persists (encrypted); never log. */
    public static final class Tokens {
        public final String accessToken;
        public final String refreshToken; // may be "" if server omitted it
        public final String tokenType;
        public final String scope;
        public final long expiresInSec;
        public final long expiresAtMs;
        Tokens(String accessToken, String refreshToken, String tokenType, String scope,
               long expiresInSec, long expiresAtMs) {
            this.accessToken = accessToken == null ? "" : accessToken;
            this.refreshToken = refreshToken == null ? "" : refreshToken;
            this.tokenType = tokenType == null || tokenType.isEmpty() ? "Bearer" : tokenType;
            this.scope = scope == null ? "" : scope;
            this.expiresInSec = expiresInSec;
            this.expiresAtMs = expiresAtMs;
        }
        public boolean accessExpired(long nowMs, long skewMs) {
            return accessToken.isEmpty() || nowMs + Math.max(0L, skewMs) >= expiresAtMs;
        }
        public boolean hasRefreshToken() { return !refreshToken.isEmpty(); }
        /** For caller-side encrypted storage only. Contains live tokens. */
        public JSONObject toJson() throws JSONException {
            return new JSONObject()
                    .put("access_token", accessToken)
                    .put("refresh_token", refreshToken)
                    .put("token_type", tokenType)
                    .put("scope", scope)
                    .put("expires_in", expiresInSec)
                    .put("expires_at_ms", expiresAtMs);
        }
        public static Tokens fromJson(JSONObject o) {
            if (o == null) return null;
            long expiresAt = o.optLong("expires_at_ms", 0L);
            long expiresIn = o.optLong("expires_in", 0L);
            if (expiresAt <= 0L && expiresIn > 0L) {
                expiresAt = System.currentTimeMillis() + expiresIn * 1000L;
            }
            Tokens t = new Tokens(o.optString("access_token", ""), o.optString("refresh_token", ""),
                    o.optString("token_type", "Bearer"), o.optString("scope", ""),
                    expiresIn, expiresAt);
            return t.accessToken.isEmpty() && t.refreshToken.isEmpty() ? null : t;
        }
        @Override public String toString() {
            return "Tokens{access=<redacted>, refresh=<"
                    + (refreshToken.isEmpty() ? "absent" : "redacted")
                    + ">, expiresAtMs=" + expiresAtMs + ", scope=" + scope + "}";
        }
    }

    public static final class Track {
        public final String videoId;
        public final String title;
        public final List<String> artists; // unmodifiable, may be empty
        public final String thumbnailUrl;  // "" when unknown
        Track(String videoId, String title, List<String> artists, String thumbnailUrl) {
            this.videoId = videoId;
            this.title = title;
            this.artists = Collections.unmodifiableList(new ArrayList<>(artists));
            this.thumbnailUrl = thumbnailUrl == null ? "" : thumbnailUrl;
        }
        public String artistsJoined() { return String.join(", ", artists); }
        @Override public String toString() { return "Track{" + videoId + " " + title + "}"; }
    }

    public static final class Playlist {
        public final String playlistId; // VL prefix already stripped (e.g. "LM", "PL...")
        public final String title;
        public final String subtitle;   // count/owner line as rendered, may be ""
        public final String thumbnailUrl;
        Playlist(String playlistId, String title, String subtitle, String thumbnailUrl) {
            this.playlistId = playlistId;
            this.title = title;
            this.subtitle = subtitle == null ? "" : subtitle;
            this.thumbnailUrl = thumbnailUrl == null ? "" : thumbnailUrl;
        }
        @Override public String toString() { return "Playlist{" + playlistId + " " + title + "}"; }
    }

    public static final class Page<T> {
        public final List<T> items;        // unmodifiable
        public final String continuation;  // "" when there is no next page
        Page(List<T> items, String continuation) {
            this.items = Collections.unmodifiableList(new ArrayList<>(items));
            this.continuation = continuation == null ? "" : continuation;
        }
        public boolean hasContinuation() { return !continuation.isEmpty(); }
    }

    public enum PollStatus { PENDING, SLOW_DOWN, SUCCESS, EXPIRED, DENIED, ERROR }

    public static final class PollResult {
        public final PollStatus status;
        public final Tokens tokens;        // non-null only on SUCCESS
        public final long retryAfterMs;    // suggested delay before next poll
        public final ErrorKind errorKind;  // non-null only on ERROR/EXPIRED/DENIED
        PollResult(PollStatus status, Tokens tokens, long retryAfterMs, ErrorKind errorKind) {
            this.status = status;
            this.tokens = tokens;
            this.retryAfterMs = retryAfterMs;
            this.errorKind = errorKind;
        }
    }

    /**
     * Minimum-interval rate limiter. {@link #reserve(long)} is pure
     * arithmetic (smoke-testable); {@link #await()} sleeps for the reserved
     * delay. Reservations queue up: rapid callers each get a later slot.
     */
    public static final class RateLimiter {
        private final long minIntervalMs;
        private long nextAllowedMs = Long.MIN_VALUE;
        public RateLimiter(long minIntervalMs) { this.minIntervalMs = Math.max(0L, minIntervalMs); }
        public long minIntervalMs() { return minIntervalMs; }
        /** Reserves the next slot at/after nowMs; returns delay to wait. */
        public synchronized long reserve(long nowMs) {
            if (minIntervalMs == 0L) return 0L;
            if (nowMs >= nextAllowedMs) {
                nextAllowedMs = nowMs + minIntervalMs;
                return 0L;
            }
            long delay = nextAllowedMs - nowMs;
            nextAllowedMs += minIntervalMs;
            return delay;
        }
        public void await() throws InterruptedException {
            long delay = reserve(System.currentTimeMillis());
            if (delay > 0L) Thread.sleep(delay);
        }
    }

    /** HTTP seam so smoke tests can run without network. */
    public interface Transport {
        HttpResponse post(String url, Map<String, String> headers,
                          String contentType, String body) throws IOException;
    }

    public static final class HttpResponse {
        public final int status;
        public final String body;
        public HttpResponse(int status, String body) {
            this.status = status;
            this.body = body == null ? "" : body;
        }
    }

    // ---- Instance state --------------------------------------------------

    private final String clientId;
    private final String clientSecret;
    private final ClientProfile profile;
    private final String clientVersion;
    private final Transport transport;
    private final RateLimiter rateLimiter;
    private volatile Tokens tokens;

    public InnerTubeAccount() {
        this(DEFAULT_CLIENT_ID, DEFAULT_CLIENT_SECRET);
    }

    public InnerTubeAccount(String clientId, String clientSecret) {
        this(clientId, clientSecret, ClientProfile.WEB_REMIX, null, null, DEFAULT_MIN_INTERVAL_MS);
    }

    /**
     * @param clientVersionOverride null/empty uses the profile default;
     *        otherwise must look like a dotted numeric InnerTube version.
     * @param transport null uses HttpURLConnection.
     */
    public InnerTubeAccount(String clientId, String clientSecret, ClientProfile profile,
                            String clientVersionOverride, Transport transport, long minIntervalMs) {
        if (clientId == null || clientId.isEmpty()) throw new IllegalArgumentException("clientId");
        if (clientSecret == null || clientSecret.isEmpty()) {
            throw new IllegalArgumentException("clientSecret");
        }
        this.clientId = clientId;
        this.clientSecret = clientSecret;
        this.profile = profile == null ? ClientProfile.WEB_REMIX : profile;
        this.clientVersion = clientVersionOverride != null
                && clientVersionOverride.matches("[0-9.]{4,40}")
                ? clientVersionOverride : this.profile.defaultClientVersion;
        this.transport = transport == null ? new UrlConnectionTransport() : transport;
        this.rateLimiter = new RateLimiter(minIntervalMs);
    }

    public ClientProfile profile() { return profile; }
    public String clientVersion() { return clientVersion; }
    public RateLimiter rateLimiter() { return rateLimiter; }
    public Tokens tokens() { return tokens; }
    public void setTokens(Tokens tokens) { this.tokens = tokens; }
    public void clearTokens() { this.tokens = null; }
    public boolean isSignedIn() {
        Tokens t = tokens;
        return t != null && (!t.accessToken.isEmpty() || t.hasRefreshToken());
    }

    // ---- OAuth device-code flow ------------------------------------------

    /** Step 1: request a device/user code pair to show the user. Blocking. */
    public DeviceCode requestDeviceCode() throws IOException {
        Map<String, String> form = new LinkedHashMap<>();
        form.put("client_id", clientId);
        form.put("scope", OAUTH_SCOPE);
        HttpResponse r = postForm(DEVICE_CODE_URL, form);
        JSONObject json = parseJsonBody(r);
        if (r.status < 200 || r.status >= 300) throw oauthException(json, r.status);
        DeviceCode code = parseDeviceCode(json, System.currentTimeMillis());
        if (code == null) {
            throw new AccountException(ErrorKind.UNKNOWN, r.status,
                    "Device code response missing required fields");
        }
        return code;
    }

    /**
     * Step 2 (single poll): check once whether the user finished signing in.
     * On SUCCESS the tokens are stored on this instance; the caller must
     * persist {@link #tokens()} itself. Poll no faster than
     * {@code retryAfterMs} / the device code's interval.
     */
    public PollResult pollOnce(DeviceCode device) throws IOException {
        if (device == null) throw new IllegalArgumentException("device");
        long now = System.currentTimeMillis();
        if (device.isExpired(now)) {
            return new PollResult(PollStatus.EXPIRED, null, 0L, ErrorKind.EXPIRED_TOKEN);
        }
        Map<String, String> form = new LinkedHashMap<>();
        form.put("client_id", clientId);
        form.put("client_secret", clientSecret);
        form.put("device_code", device.deviceCode);
        form.put("grant_type", DEVICE_GRANT_TYPE);
        HttpResponse r = postForm(TOKEN_URL, form);
        JSONObject json = parseJsonBody(r);
        if (r.status >= 200 && r.status < 300) {
            Tokens fresh = parseTokens(json, System.currentTimeMillis(), "");
            if (fresh == null || fresh.accessToken.isEmpty()) {
                return new PollResult(PollStatus.ERROR, null, 0L, ErrorKind.UNKNOWN);
            }
            tokens = fresh;
            return new PollResult(PollStatus.SUCCESS, fresh, 0L, null);
        }
        ErrorKind kind = classifyOAuthError(json, r.status);
        long intervalMs = Math.max(1L, device.intervalSec) * 1000L;
        switch (kind) {
            case AUTHORIZATION_PENDING:
                return new PollResult(PollStatus.PENDING, null, intervalMs, null);
            case SLOW_DOWN:
                // RFC 8628: increase the polling interval by 5 seconds.
                return new PollResult(PollStatus.SLOW_DOWN, null, intervalMs + 5000L, null);
            case EXPIRED_TOKEN:
                return new PollResult(PollStatus.EXPIRED, null, 0L, kind);
            case ACCESS_DENIED:
                return new PollResult(PollStatus.DENIED, null, 0L, kind);
            default:
                return new PollResult(PollStatus.ERROR, null, 0L, kind);
        }
    }

    /**
     * Step 2 (blocking loop): poll until success, denial, expiry or the
     * timeout, honouring the server interval and slow_down. Prefer
     * {@link #pollOnce(DeviceCode)} from UI code that must stay cancellable
     * beyond thread interruption.
     */
    public Tokens awaitToken(DeviceCode device, long timeoutMs)
            throws IOException, InterruptedException {
        if (device == null) throw new IllegalArgumentException("device");
        long deadline = Math.min(device.expiresAtMs,
                System.currentTimeMillis() + Math.max(0L, timeoutMs));
        long intervalMs = Math.max(1L, device.intervalSec) * 1000L;
        while (true) {
            if (Thread.currentThread().isInterrupted()) throw new InterruptedException("Cancelled");
            PollResult result = pollOnce(device);
            switch (result.status) {
                case SUCCESS:
                    return result.tokens;
                case PENDING:
                    break;
                case SLOW_DOWN:
                    intervalMs += 5000L;
                    break;
                case EXPIRED:
                    throw new AccountException(ErrorKind.EXPIRED_TOKEN, 0, "Device code expired");
                case DENIED:
                    throw new AccountException(ErrorKind.ACCESS_DENIED, 0, "Sign-in denied");
                default:
                    throw new AccountException(result.errorKind, 0, "Device code poll failed");
            }
            long remaining = deadline - System.currentTimeMillis();
            if (remaining <= 0L) {
                throw new AccountException(ErrorKind.EXPIRED_TOKEN, 0,
                        "Timed out waiting for sign-in");
            }
            Thread.sleep(Math.min(intervalMs, remaining));
        }
    }

    /** Refresh the access token; keeps the old refresh token if none is re-issued. */
    public Tokens refresh() throws IOException {
        Tokens current = tokens;
        if (current == null || !current.hasRefreshToken()) {
            throw new AccountException(ErrorKind.NOT_SIGNED_IN, 0, "No refresh token");
        }
        Map<String, String> form = new LinkedHashMap<>();
        form.put("client_id", clientId);
        form.put("client_secret", clientSecret);
        form.put("refresh_token", current.refreshToken);
        form.put("grant_type", "refresh_token");
        HttpResponse r = postForm(TOKEN_URL, form);
        JSONObject json = parseJsonBody(r);
        if (r.status < 200 || r.status >= 300) throw oauthException(json, r.status);
        Tokens fresh = parseTokens(json, System.currentTimeMillis(), current.refreshToken);
        if (fresh == null || fresh.accessToken.isEmpty()) {
            throw new AccountException(ErrorKind.UNKNOWN, r.status, "Refresh response incomplete");
        }
        tokens = fresh;
        return fresh;
    }

    /** Refresh only when the access token is expired (or about to be). */
    public Tokens ensureFreshToken() throws IOException {
        Tokens current = tokens;
        if (current == null) {
            throw new AccountException(ErrorKind.NOT_SIGNED_IN, 0, "Not signed in");
        }
        if (!current.accessExpired(System.currentTimeMillis(), EXPIRY_SKEW_MS)) return current;
        return refresh();
    }

    /**
     * Revoke the refresh token (preferred) or access token server-side and
     * clear local tokens on success. On failure local tokens are kept so the
     * caller can retry or {@link #clearTokens()} for a local-only sign-out.
     */
    public void revoke() throws IOException {
        Tokens current = tokens;
        if (current == null) return;
        String token = current.hasRefreshToken() ? current.refreshToken : current.accessToken;
        if (token.isEmpty()) { tokens = null; return; }
        Map<String, String> form = new LinkedHashMap<>();
        form.put("token", token);
        HttpResponse r = postForm(REVOKE_URL, form);
        if (r.status < 200 || r.status >= 300) {
            throw oauthException(parseJsonBody(r), r.status);
        }
        tokens = null;
    }

    // ---- Authenticated browse --------------------------------------------

    /** Raw browse call; refreshes the access token first if needed. Blocking. */
    public JSONObject browseRaw(String browseId, String continuation) throws IOException {
        if (browseId == null || !browseId.matches("[A-Za-z0-9_-]{2,150}")) {
            throw new IllegalArgumentException("browseId");
        }
        if (continuation != null && continuation.length() > 8192) {
            throw new IllegalArgumentException("continuation");
        }
        Tokens fresh = ensureFreshToken();
        JSONObject payload;
        try {
            payload = buildBrowsePayload(profile, clientVersion, browseId);
        } catch (JSONException e) {
            throw new IOException("Browse payload build failed");
        }
        String url = BROWSE_URL + "?prettyPrint=false";
        if (continuation != null && !continuation.isEmpty()) {
            url += "&continuation=" + URLEncoder.encode(continuation, "UTF-8")
                    + "&ctoken=" + URLEncoder.encode(continuation, "UTF-8");
        }
        Map<String, String> headers = new LinkedHashMap<>();
        headers.put("Authorization", fresh.tokenType + " " + fresh.accessToken);
        headers.put("Origin", "https://music.youtube.com");
        headers.put("Referer", "https://music.youtube.com/");
        headers.put("X-YouTube-Client-Name", profile.clientNameHeaderId);
        headers.put("X-YouTube-Client-Version", clientVersion);
        headers.put("X-Goog-Api-Format-Version", "1");
        headers.put("User-Agent", profile.userAgent);
        awaitRateLimit();
        HttpResponse r = transport.post(url, headers,
                "application/json; charset=utf-8", payload.toString());
        JSONObject json = parseJsonBody(r);
        if (r.status < 200 || r.status >= 300) {
            ErrorKind kind = classifyBrowseError(json, r.status);
            throw new AccountException(kind, r.status, "Browse failed: HTTP " + r.status);
        }
        return json;
    }

    /** Listening history tracks (FEmusic_history). Pass ""/null first, then Page.continuation. */
    public Page<Track> fetchHistory(String continuation) throws IOException {
        return parseTracks(browseRaw(BROWSE_HISTORY, continuation));
    }

    /** Playlists in the user's library (FEmusic_library_playlists). */
    public Page<Playlist> fetchLibraryPlaylists(String continuation) throws IOException {
        return parsePlaylists(browseRaw(BROWSE_LIBRARY_PLAYLISTS, continuation));
    }

    /** Playlists the user liked/saved (FEmusic_liked_playlists). */
    public Page<Playlist> fetchLikedPlaylists(String continuation) throws IOException {
        return parsePlaylists(browseRaw(BROWSE_LIKED_PLAYLISTS, continuation));
    }

    /** Liked songs (special playlist LM, browsed as VLLM). */
    public Page<Track> fetchLikedSongs(String continuation) throws IOException {
        return fetchPlaylistTracks(LIKED_SONGS_PLAYLIST_ID, continuation);
    }

    /** Tracks of any playlist id ("LM", "PL...", or already "VL..."). */
    public Page<Track> fetchPlaylistTracks(String playlistId, String continuation)
            throws IOException {
        String id = normalizePlaylistId(playlistId);
        if (id.isEmpty()) throw new IllegalArgumentException("playlistId");
        return parseTracks(browseRaw("VL" + id, continuation));
    }

    // ---- Pure parsers / builders (static, fixture-testable) ---------------

    public static JSONObject buildContext(ClientProfile profile, String clientVersion)
            throws JSONException {
        ClientProfile p = profile == null ? ClientProfile.WEB_REMIX : profile;
        String version = clientVersion != null && clientVersion.matches("[0-9.]{4,40}")
                ? clientVersion : p.defaultClientVersion;
        JSONObject client = new JSONObject()
                .put("clientName", p.clientName)
                .put("clientVersion", version)
                .put("hl", "en")
                .put("gl", "US");
        return new JSONObject().put("client", client);
    }

    public static JSONObject buildBrowsePayload(ClientProfile profile, String clientVersion,
                                                String browseId) throws JSONException {
        return new JSONObject()
                .put("context", buildContext(profile, clientVersion))
                .put("browseId", browseId);
    }

    /** Parses a device/code response; null when required fields are missing. */
    public static DeviceCode parseDeviceCode(JSONObject json, long nowMs) {
        if (json == null) return null;
        String deviceCode = json.optString("device_code", "");
        String userCode = json.optString("user_code", "");
        String url = json.optString("verification_url", "");
        if (url.isEmpty()) url = json.optString("verification_uri", "");
        if (deviceCode.isEmpty() || userCode.isEmpty() || url.isEmpty()) return null;
        long expiresIn = json.optLong("expires_in", 1800L);
        if (expiresIn <= 0L) expiresIn = 1800L;
        long interval = json.optLong("interval", 5L);
        if (interval <= 0L) interval = 5L;
        return new DeviceCode(deviceCode, userCode, url, expiresIn, interval,
                nowMs + expiresIn * 1000L);
    }

    /**
     * Parses a token response. {@code fallbackRefreshToken} is kept when the
     * server omits refresh_token (normal on refresh). Null when unusable.
     */
    public static Tokens parseTokens(JSONObject json, long nowMs, String fallbackRefreshToken) {
        if (json == null) return null;
        String access = json.optString("access_token", "");
        if (access.isEmpty()) return null;
        String refresh = json.optString("refresh_token", "");
        if (refresh.isEmpty() && fallbackRefreshToken != null) refresh = fallbackRefreshToken;
        long expiresIn = json.optLong("expires_in", 3600L);
        if (expiresIn <= 0L) expiresIn = 3600L;
        return new Tokens(access, refresh, json.optString("token_type", "Bearer"),
                json.optString("scope", ""), expiresIn, nowMs + expiresIn * 1000L);
    }

    /** Classifies an OAuth error body ({"error":"..."}) plus HTTP status. */
    public static ErrorKind classifyOAuthError(JSONObject json, int httpStatus) {
        String error = "";
        if (json != null) {
            error = json.optString("error", "");
            if (error.isEmpty()) {
                JSONObject nested = json.optJSONObject("error");
                if (nested != null) error = nested.optString("status", "");
            }
        }
        return classifyOAuthError(error, httpStatus);
    }

    public static ErrorKind classifyOAuthError(String error, int httpStatus) {
        String e = error == null ? "" : error.trim().toLowerCase(java.util.Locale.ROOT);
        if (e.equals("authorization_pending")) return ErrorKind.AUTHORIZATION_PENDING;
        if (e.equals("slow_down")) return ErrorKind.SLOW_DOWN;
        if (e.equals("expired_token")) return ErrorKind.EXPIRED_TOKEN;
        if (e.equals("access_denied")) return ErrorKind.ACCESS_DENIED;
        if (e.equals("invalid_grant")) return ErrorKind.INVALID_GRANT;
        if (e.equals("invalid_client") || e.equals("unauthorized_client")) {
            return ErrorKind.INVALID_CLIENT;
        }
        if (e.equals("invalid_request") || e.equals("invalid_scope")
                || e.equals("unsupported_grant_type")) {
            return ErrorKind.INVALID_REQUEST;
        }
        if (httpStatus == 401 || httpStatus == 403) return ErrorKind.UNAUTHORIZED;
        if (httpStatus == 429) return ErrorKind.RATE_LIMITED;
        if (httpStatus >= 500) return ErrorKind.SERVER_ERROR;
        return ErrorKind.UNKNOWN;
    }

    /** Classifies an InnerTube browse error body ({"error":{code,status}}). */
    public static ErrorKind classifyBrowseError(JSONObject json, int httpStatus) {
        String status = "";
        if (json != null) {
            JSONObject error = json.optJSONObject("error");
            if (error != null) status = error.optString("status", "");
        }
        String s = status.trim().toUpperCase(java.util.Locale.ROOT);
        if (s.equals("UNAUTHENTICATED") || httpStatus == 401) return ErrorKind.UNAUTHORIZED;
        if (s.equals("PERMISSION_DENIED") || httpStatus == 403) return ErrorKind.UNAUTHORIZED;
        if (s.equals("RESOURCE_EXHAUSTED") || httpStatus == 429) return ErrorKind.RATE_LIMITED;
        if (s.equals("INVALID_ARGUMENT") || httpStatus == 400) return ErrorKind.INVALID_REQUEST;
        if (httpStatus >= 500) return ErrorKind.SERVER_ERROR;
        return ErrorKind.UNKNOWN;
    }

    /** All tracks in a browse response (history, liked songs, playlist page). */
    public static Page<Track> parseTracks(JSONObject root) {
        Collector c = collect(root);
        return new Page<>(c.tracks, extractContinuation(root));
    }

    /** All playlists in a browse response (library / liked playlists page). */
    public static Page<Playlist> parsePlaylists(JSONObject root) {
        Collector c = collect(root);
        return new Page<>(c.playlists, extractContinuation(root));
    }

    /** First continuation token in a browse response, or "". */
    public static String extractContinuation(JSONObject root) {
        String token = findContinuation(root, 0, new int[]{0});
        return token == null ? "" : token;
    }

    /** "VLPL..." -> "PL...", "VLLM" -> "LM"; "" when not a plausible playlist id. */
    public static String normalizePlaylistId(String id) {
        if (id == null) return "";
        String s = id.trim();
        if (s.startsWith("VL") && s.length() > 2) s = s.substring(2);
        return s.matches("[A-Za-z0-9_-]{2,128}") ? s : "";
    }

    // ---- HTTP plumbing -----------------------------------------------------

    private void awaitRateLimit() throws IOException {
        try {
            rateLimiter.await();
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            throw new IOException("Cancelled");
        }
    }

    private HttpResponse postForm(String url, Map<String, String> form) throws IOException {
        StringBuilder body = new StringBuilder();
        for (Map.Entry<String, String> entry : form.entrySet()) {
            if (body.length() > 0) body.append('&');
            body.append(URLEncoder.encode(entry.getKey(), "UTF-8"))
                    .append('=')
                    .append(URLEncoder.encode(entry.getValue(), "UTF-8"));
        }
        Map<String, String> headers = new LinkedHashMap<>();
        headers.put("Accept", "application/json");
        headers.put("User-Agent", profile.userAgent);
        awaitRateLimit();
        return transport.post(url, headers, "application/x-www-form-urlencoded", body.toString());
    }

    private static JSONObject parseJsonBody(HttpResponse response) {
        try {
            return new JSONObject(response.body);
        } catch (JSONException e) {
            return new JSONObject();
        }
    }

    private static AccountException oauthException(JSONObject json, int httpStatus) {
        ErrorKind kind = classifyOAuthError(json, httpStatus);
        return new AccountException(kind, httpStatus,
                "OAuth request failed: " + kind + " (HTTP " + httpStatus + ")");
    }

    /** Default transport: HttpURLConnection, bounded reads, no redirects. */
    private static final class UrlConnectionTransport implements Transport {
        @Override
        public HttpResponse post(String url, Map<String, String> headers,
                                 String contentType, String body) throws IOException {
            HttpURLConnection conn = (HttpURLConnection) new URL(url).openConnection();
            try {
                conn.setRequestMethod("POST");
                conn.setConnectTimeout(CONNECT_TIMEOUT_MS);
                conn.setReadTimeout(READ_TIMEOUT_MS);
                conn.setInstanceFollowRedirects(false);
                conn.setDoOutput(true);
                conn.setRequestProperty("Content-Type", contentType);
                for (Map.Entry<String, String> header : headers.entrySet()) {
                    conn.setRequestProperty(header.getKey(), header.getValue());
                }
                byte[] payload = body.getBytes(StandardCharsets.UTF_8);
                conn.setFixedLengthStreamingMode(payload.length);
                try (OutputStream out = conn.getOutputStream()) {
                    out.write(payload);
                }
                int status = conn.getResponseCode();
                InputStream in = status >= 200 && status < 300
                        ? conn.getInputStream() : conn.getErrorStream();
                String text = in == null ? "" : readBounded(in);
                return new HttpResponse(status, text);
            } finally {
                conn.disconnect();
            }
        }

        private static String readBounded(InputStream in) throws IOException {
            try (InputStream stream = in) {
                ByteArrayOutputStream buffer = new ByteArrayOutputStream();
                byte[] chunk = new byte[8192];
                int read;
                while ((read = stream.read(chunk)) != -1) {
                    if (buffer.size() + read > MAX_RESPONSE_BYTES) {
                        throw new IOException("Response too large");
                    }
                    buffer.write(chunk, 0, read);
                }
                return new String(buffer.toByteArray(), StandardCharsets.UTF_8);
            }
        }
    }

    // ---- Browse response walking (tolerant, bounded, deduped) --------------

    private static final class Collector {
        final List<Track> tracks = new ArrayList<>();
        final List<Playlist> playlists = new ArrayList<>();
        final Set<String> seenTracks = new LinkedHashSet<>();
        final Set<String> seenPlaylists = new LinkedHashSet<>();
        int visits;
    }

    private static Collector collect(JSONObject root) {
        Collector c = new Collector();
        walk(root, 0, c);
        return c;
    }

    private static void walk(Object node, int depth, Collector c) {
        if (node == null || depth > 24 || c.visits++ >= 16000) return;
        if (c.tracks.size() >= 500 && c.playlists.size() >= 500) return;
        if (node instanceof JSONArray) {
            JSONArray array = (JSONArray) node;
            for (int i = 0; i < array.length(); i++) walk(array.opt(i), depth + 1, c);
            return;
        }
        if (!(node instanceof JSONObject)) return;
        JSONObject object = (JSONObject) node;
        JSONObject responsive = object.optJSONObject("musicResponsiveListItemRenderer");
        if (responsive != null) { addResponsive(responsive, c); return; }
        JSONObject twoRow = object.optJSONObject("musicTwoRowItemRenderer");
        if (twoRow != null) { addTwoRow(twoRow, c); return; }
        JSONObject panel = object.optJSONObject("playlistPanelVideoRenderer");
        if (panel != null) { addPanel(panel, c); return; }
        // Descend into content trees only, never menus/badges/endpoints.
        String[] keys = {
                "contents", "content", "items", "tabs", "tabRenderer",
                "singleColumnBrowseResultsRenderer", "twoColumnBrowseResultsRenderer",
                "secondaryContents", "sectionListRenderer", "musicShelfRenderer",
                "musicPlaylistShelfRenderer", "gridRenderer", "musicGridRenderer",
                "musicCarouselShelfRenderer", "musicImmersiveCarouselShelfRenderer",
                "continuationContents", "musicShelfContinuation",
                "musicPlaylistShelfContinuation", "gridContinuation",
                "sectionListContinuation", "onResponseReceivedActions",
                "onResponseReceivedCommands", "appendContinuationItemsAction",
                "continuationItems"
        };
        for (String key : keys) walk(object.opt(key), depth + 1, c);
    }

    private static void addTrack(Collector c, String videoId, String title,
                                 List<String> artists, String thumbnail) {
        if (!isVideoId(videoId) || title == null || title.trim().isEmpty()) return;
        if (c.tracks.size() >= 500 || !c.seenTracks.add(videoId)) return;
        String thumb = thumbnail;
        if (thumb == null || thumb.isEmpty()) {
            thumb = "https://i.ytimg.com/vi/" + videoId + "/hqdefault.jpg";
        }
        c.tracks.add(new Track(videoId, bound(title.trim(), 400), artists, bound(thumb, 1000)));
    }

    private static void addPlaylist(Collector c, String browseId, String title,
                                    String subtitle, String thumbnail) {
        String id = normalizePlaylistId(browseId);
        // Only VL-prefixed browse ids (or the bare LM/PL forms) are playlists;
        // albums (MPRE...), artists (UC...) etc. must not leak in.
        boolean playlistShaped = browseId != null && (browseId.startsWith("VL")
                || browseId.startsWith("PL") || browseId.startsWith("OLAK")
                || browseId.equals(LIKED_SONGS_PLAYLIST_ID));
        if (!playlistShaped || id.isEmpty() || title == null || title.trim().isEmpty()) return;
        if (c.playlists.size() >= 500 || !c.seenPlaylists.add(id)) return;
        c.playlists.add(new Playlist(id, bound(title.trim(), 400),
                bound(subtitle == null ? "" : subtitle.trim(), 350),
                bound(thumbnail == null ? "" : thumbnail, 1000)));
    }

    private static void addResponsive(JSONObject r, Collector c) {
        JSONObject title = column(r, 0);
        JSONObject byline = column(r, 1);
        String name = text(title);
        String videoId = value(r.optJSONObject("playlistItemData"), "videoId");
        if (!isVideoId(videoId)) videoId = watchVideoId(firstRun(title));
        if (!isVideoId(videoId)) {
            JSONObject overlay = at(r, "overlay", "musicItemThumbnailOverlayRenderer",
                    "content", "musicPlayButtonRenderer", "playNavigationEndpoint",
                    "watchEndpoint");
            videoId = value(overlay, "videoId");
        }
        if (isVideoId(videoId)) {
            addTrack(c, videoId, name, artists(byline), artwork(r));
            return;
        }
        String browseId = value(at(r, "navigationEndpoint", "browseEndpoint"), "browseId");
        if (browseId.isEmpty()) browseId = browseIdOf(firstRun(title));
        addPlaylist(c, browseId, name, text(byline), artwork(r));
    }

    private static void addTwoRow(JSONObject r, Collector c) {
        JSONObject title = r.optJSONObject("title");
        JSONObject subtitle = r.optJSONObject("subtitle");
        String name = text(title);
        String videoId = value(at(r, "navigationEndpoint", "watchEndpoint"), "videoId");
        if (!isVideoId(videoId)) videoId = watchVideoId(firstRun(title));
        if (isVideoId(videoId)) {
            addTrack(c, videoId, name, artists(subtitle), artwork(r));
            return;
        }
        String browseId = value(at(r, "navigationEndpoint", "browseEndpoint"), "browseId");
        if (browseId.isEmpty()) browseId = browseIdOf(firstRun(title));
        addPlaylist(c, browseId, name, text(subtitle), artwork(r));
    }

    private static void addPanel(JSONObject r, Collector c) {
        JSONObject byline = r.optJSONObject("longBylineText");
        if (byline == null) byline = r.optJSONObject("shortBylineText");
        addTrack(c, value(r, "videoId"), text(r.optJSONObject("title")),
                artists(byline), artwork(r));
    }

    private static String findContinuation(Object node, int depth, int[] visits) {
        if (node == null || depth > 24 || visits[0]++ >= 16000) return null;
        if (node instanceof JSONArray) {
            JSONArray array = (JSONArray) node;
            for (int i = 0; i < array.length(); i++) {
                String token = findContinuation(array.opt(i), depth + 1, visits);
                if (token != null) return token;
            }
            return null;
        }
        if (!(node instanceof JSONObject)) return null;
        JSONObject object = (JSONObject) node;
        JSONObject item = object.optJSONObject("continuationItemRenderer");
        if (item != null) {
            String token = value(at(item, "continuationEndpoint", "continuationCommand"), "token");
            if (isContinuationToken(token)) return token;
        }
        JSONArray continuations = object.optJSONArray("continuations");
        if (continuations != null) {
            for (int i = 0; i < Math.min(8, continuations.length()); i++) {
                String token = value(continuations.optJSONObject(i) == null ? null
                        : continuations.optJSONObject(i).optJSONObject("nextContinuationData"),
                        "continuation");
                if (isContinuationToken(token)) return token;
            }
        }
        Iterator<String> keys = object.keys();
        while (keys.hasNext()) {
            String token = findContinuation(object.opt(keys.next()), depth + 1, visits);
            if (token != null) return token;
        }
        return null;
    }

    private static boolean isContinuationToken(String token) {
        return token != null && !token.isEmpty() && token.length() <= 8192;
    }

    // ---- Small JSON helpers --------------------------------------------------

    private static boolean isVideoId(String s) {
        return s != null && s.matches("[A-Za-z0-9_-]{11}");
    }

    private static String bound(String s, int max) {
        if (s == null) return "";
        return s.length() <= max ? s : s.substring(0, max);
    }

    private static String value(JSONObject o, String key) {
        return o == null ? "" : o.optString(key, "");
    }

    private static JSONObject at(JSONObject o, String... path) {
        for (String key : path) {
            if (o == null) return null;
            o = o.optJSONObject(key);
        }
        return o;
    }

    private static JSONObject column(JSONObject r, int index) {
        JSONArray columns = r.optJSONArray("flexColumns");
        if (columns == null) return null;
        return at(columns.optJSONObject(index),
                "musicResponsiveListItemFlexColumnRenderer", "text");
    }

    private static JSONArray runs(JSONObject o) {
        return o == null ? null : o.optJSONArray("runs");
    }

    private static JSONObject firstRun(JSONObject o) {
        JSONArray runs = runs(o);
        return runs == null ? null : runs.optJSONObject(0);
    }

    private static String text(JSONObject o) {
        if (o == null) return "";
        JSONArray runs = runs(o);
        if (runs == null) return o.optString("simpleText", "");
        StringBuilder out = new StringBuilder();
        for (int i = 0; i < Math.min(30, runs.length()); i++) {
            out.append(value(runs.optJSONObject(i), "text"));
        }
        return out.toString();
    }

    private static String watchVideoId(JSONObject run) {
        return value(at(run, "navigationEndpoint", "watchEndpoint"), "videoId");
    }

    private static String browseIdOf(JSONObject run) {
        return value(at(run, "navigationEndpoint", "browseEndpoint"), "browseId");
    }

    /**
     * Artist names from a byline: runs linking to a channel (UC...) win;
     * otherwise the first plausible text segment (skipping type labels,
     * separators, durations and view counts).
     */
    private static List<String> artists(JSONObject byline) {
        List<String> names = new ArrayList<>();
        JSONArray runs = runs(byline);
        if (runs == null) {
            String simple = text(byline).trim();
            if (!simple.isEmpty()) names.add(bound(simple, 350));
            return names;
        }
        for (int i = 0; i < Math.min(30, runs.length()); i++) {
            JSONObject run = runs.optJSONObject(i);
            if (browseIdOf(run).startsWith("UC")) {
                String name = value(run, "text").trim();
                if (!name.isEmpty() && !names.contains(name)) names.add(bound(name, 350));
            }
        }
        if (!names.isEmpty()) return names;
        for (int i = 0; i < Math.min(30, runs.length()); i++) {
            String candidate = value(runs.optJSONObject(i), "text").trim();
            if (candidate.isEmpty() || candidate.equals("•") || candidate.equals("·")
                    || candidate.equals("-") || candidate.matches("[0-9:., ]+")
                    || candidate.matches("(?i)song|video|album|artist|single|ep|playlist"
                            + "|[0-9.]+[kmb]? views?")) {
                continue;
            }
            names.add(bound(candidate, 350));
            break;
        }
        return names;
    }

    /** Largest https thumbnail from the shapes account renderers use, or "". */
    private static String artwork(JSONObject r) {
        JSONObject[] holders = {
                at(r, "thumbnail", "musicThumbnailRenderer", "thumbnail"),
                at(r, "thumbnailRenderer", "musicThumbnailRenderer", "thumbnail"),
                at(r, "thumbnail", "croppedSquareThumbnailRenderer", "thumbnail"),
                at(r, "thumbnail", "musicThumbnailRenderer"),
                r.optJSONObject("thumbnail")
        };
        for (JSONObject holder : holders) {
            if (holder == null) continue;
            JSONArray thumbs = holder.optJSONArray("thumbnails");
            if (thumbs == null) continue;
            for (int i = Math.min(thumbs.length(), 16) - 1; i >= 0; i--) {
                String url = value(thumbs.optJSONObject(i), "url");
                if (url.startsWith("https://") && url.length() <= 1000) return url;
            }
        }
        return "";
    }
}
