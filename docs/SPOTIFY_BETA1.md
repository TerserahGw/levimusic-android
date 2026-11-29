# Spotify engine — v1.7.2 Beta 1

Experimental integration adapted from Myspoti (GPL-3.0), pinned to f25ddfe4e012f22a4d2f7fe07d6d775adb2b61f5. Stable v1.7.1 is unchanged.

## Use
- Install the matching Bridge and LeviPack.
- Open Bridge Settings → Spotify Web Player (Experimental), sign in on Spotify's own page, then return to LeviMusic.
- Search with `spotify: song title artist` or paste an open.spotify.com track/playlist URL or Spotify URI.
- Import a Spotify playlist through the existing Import URL dialog; the limit is 300 unique available tracks.
- Spotify playback uses the device's WebView and its protected media support. The old Media3/NewPipe engine remains for YouTube and offline audio.
- Track IDs and metadata are persisted locally. Playback position is provided to the existing lyric system. The provider may refuse playback or controls based on account or device restrictions.

## Known limits
- Web Player services and persisted catalog operation descriptors are unofficial and may change without notice. The pinned operation table does not auto-update. The internal player does not guarantee Android WebView DRM support, background playback, free-account on-demand selection or login with every identity provider.
- No ad blocking, DRM bypass or Spotify audio extraction. No SpotiFLAC extension execution or offline Spotify download. The upstream download extension implementation is separate and has not been integrated.
- Immersive PCM processing and audio beats are only for the existing Media3 path. Spotify queue, repeat and shuffle behavior depends on provider restrictions; mixed-provider queue transitions and automatic playback need device testing.
- No account credentials are sent to Minecraft or the loopback API. Spotify login is in the WebView itself.
- The separate authorized Web API prototype is not used by the WebView runtime. It remains as reference for a future official catalog integration.
- CI only checks parser syntax and compilation; real account playback and 3D lyrics synchronization on Android/LeviLauncher must be validated on-device.
