# Spotify engine — v1.7.2 Beta 1 work in progress

This branch is not a released build. It leaves v1.7.1 stable and the existing lyric/rendering and playback pipeline unchanged.

## Implemented prototype

- `SpotifyLink`: canonical track/playlist URLs, localized links and Spotify URIs; strict host and ID validation; provider-specific track keys.
- `SpotifyCatalog`: experimental, authorized official Web API metadata adapter. Reads one track, search results and paginated playlist items (up to 300 unique tracks, with truncation indication). No audio URL is returned. The adapter is not wired into the UI or Bridge HTTP API yet. It needs an authorized access token supplied by a future login component; development-mode app owners require Premium under the February 2026 rules, and some playlists may be inaccessible.
- `tests/SpotifyLinkSmoke.java`: pure-Java regression coverage for accepted and rejected links. Run with:
  ```sh
  javac -d /tmp/levimusic-spotify-test companion/app/src/main/java/com/reaaurelis/levimusic/bridge/SpotifyLink.java tests/SpotifyLinkSmoke.java
  java -cp /tmp/levimusic-spotify-test SpotifyLinkSmoke
  ```

## Integration design

Reference: https://github.com/qwestttt666/myspoti- (GPL-3.0). The upstream `:api`, `:api-spotify` and `:host-android` use Kotlin, coroutines, Android WebView and a separate playback state machine. Its playback is via Spotify's web player and device DRM, not an ordinary Media3 audio URL. Do not assume the official Web API metadata prototype replaces that player or supports free-account playback.

Before release:
1. Isolate a Spotify provider adapter with login through Spotify itself, lifecycle, transport controls and current-track state. Confirm the runtime and dependency versions against the existing companion Gradle configuration. Respect provider playback restrictions; do not disable advertising, circumvent DRM or disguise the app's identity.
2. Add provider-specific catalog routing in Bridge search and URL import, and persist provider identity in `PlaylistStore` rather than reconstructing every track as YouTube. Retain compatibility with old playlists. Handle unsupported, inaccessible and truncated playlists explicitly.
3. Route selected tracks and playback commands to the correct engine, expose provider, title, artist, cover, position and duration via the authenticated loopback API, and prevent both engines playing simultaneously. Keep lyric timing and 3D rendering unchanged. WebView audio is separate from the existing Media3 PCM processing path; immersive effects and beat analysis cannot be assumed to work.
4. Any extension installer needs an explicit trusted source, signature/hash verification, version compatibility, restricted permissions, user consent and safe removal. Upstream download extensions use third-party catalogues, not Spotify audio; require authorization to download. Never accept an arbitrary executable extension or transfer Spotify login credentials to an extension.
5. Test login, DRM playback on Android, track/playlist URL routing, search, playlist persistence, queue/repeat/shuffle, pause/seek and fallback, including non-Premium behavior and actual lyrics sync in Minecraft.
6. Only after the implementation and build pass, prepare VERSION=1.7.2, RELEASE_CHANNEL=beta and BETA_ITERATION=1. Publish the matching signed Bridge APK and ARM64 LeviPack via the existing release workflow. No version bump or release trigger is part of this prototype.
