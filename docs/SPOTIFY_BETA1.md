# Spotify catalog + Orpheon extensions — v1.7.2 Beta 1 (rebuilt)

Spotify supplies song and playlist metadata; the audio is resolved by installed Orpheon-compatible extensions and played by the existing native Media3 engine. The Spotify WebView is for catalog sign-in/search/import only. No Web Player audio fallback, advertising alteration, Spotify media extraction or DRM bypass.

## Setup
1. Install the matching Beta 1 Bridge APK and LeviPack.
2. Bridge Settings → **Extensions & audio sources**. Browse community GitHub repositories (topics `myspoti-extension` and `orpheon-extension`), add a trusted `index.json` repository, paste an HTTPS ZIP/GitHub address, or select a local extension ZIP.
3. Review the package's requested actions, hosts, source and SHA-256 and accept only sources you trust and have rights to use. An index package must match its published SHA-256; direct packages display their computed hash, not a signature. Enable/disable, move a source to first priority, configure supported settings or remove it.
4. Bridge Settings → **Spotify catalog login**; sign in on Spotify's own page. Search using `spotify: title artist`, paste a Spotify track/playlist URL or import playlist. Saved tracks can be played with the extension engine even without opening the Spotify catalog session again.
5. Installed audio sources are asked in order; if no source answers the song is unavailable. An installed download-source can provide a direct authorized FLAC/M4A/MP3 download to private Offline storage; duration and file signature are checked.

## Runtime and safety
Uses the actual GPL-3.0 Orpheon Rhino extension core pinned at `773dcc7be06f254ac7e6291f643f1e5a51946f0e`. Run `bash scripts/prepare_orpheon_runtime.sh` before local Gradle builds. The source is reproducibly obtained from upstream; the build script applies a nullable OkHttp 4 body compatibility patch. The sandbox and permission checks are upstream; app host grants audio, download, storage, network and settings actions only. No account token is shared. Safe network DNS and redirect checks refuse local addresses and credentials are not forwarded across origins. HTTPS direct media and unencrypted DASH streaming are supported by Media3. The download hook supports direct files only, not DASH remux.

## Beta limits
- Not all Orpheon extensions are compatible: extension-specific WebView auth, attestation, settings buttons/events, UI/lyrics hooks, and other optional host actions are not implemented. No promise any particular provider works. Direct packages are community code, not verified by LeviMusic. No automatic updates.
- Spotify catalog still uses the prior experimental WebView catalog login and pinned operation table; login and catalog access may fail if the provider changes. A free account is not a guarantee of catalog or provider access.
- Audio is decoded in Media3, so existing lyric timing, Immersive Sound and Beats paths remain available in principle; real-device audio, extension services and Minecraft compatibility need testing.
- CI fixture tests use mock extension answers, not third-party music or live audio endpoints.
