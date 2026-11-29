# LeviMusic 1.7.2 Beta2 — Ore UI development branch

Status: experimental front end and native model, **not a releasable integrated LeviPack**. Branched from beta/1.7.2-spotify; the existing renderer, native audio engine, Bridge and Beta1 features remain the working fallback. No Gameface host is installed yet.

## Preview
Serve this directory using `python3 -m http.server 8000 --bind 127.0.0.1` and open `http://127.0.0.1:8000/preview.html?levimusicPreview=1`. This is a simulated browser preview, not the Minecraft renderer. The live front end intentionally does not silently simulate playback when the native host is absent.

## Native Gameface proof of concept (manual)
1. Obtain the exact Android Minecraft GUI assets from the user's own installation. Keep an untouched copy.
2. Install the compatible [Patch-Ore-UI](https://github.com/OpenMCBE/Patch-Ore-UI) mod and prepare its override directory as documented upstream.
3. Identify an existing Ore UI HTML entry loaded by an actual screen. On a **copy**, run `python3 install_probe.py /path/to/copied/gui/dist/hbui/ENTRY.html`. Do not assume a specific entry filename or use mismatched game versions.
4. Open that existing screen in Minecraft. The LeviMusic button should mount alongside its DOM if Gameface supports the used APIs and asset loading. The preview does not create a gameplay route or capture native input.
5. Close the panel and verify normal Minecraft input. Restore immediately if vanilla UI breaks: `python3 install_probe.py /path/to/ENTRY.html --restore`.

## Host protocol v1 (pending Android native implementation)
Bind with Gameface's native BindCall once its view is ready; see [Gameface communication](https://docs.coherent-labs.com/cpp-gameface/integration/ui_scripting/javascript_native/). Do not bind globally to unknown views. `LeviMusicSnapshot` accepts a JSON string {version:1} and returns a JSON string with version, title, artist, art, playing, compact, animation, elapsed/duration (ms), repeat (0/1/2), shuffle, volume, palette (three #RRGGBB strings), tracks, queue, playlists, playlistTracks, activePlaylist, lyrics and settings. Track: {id,title,artist,art}. Lyric: {ms,line,romanized,words:[{text,startMs,endMs}]}. Settings keys map to existing setConfig with native limits.
`LeviMusicCommand` accepts {version:1,action,value}. Validate types, limits, current track membership and playlist context. Allowlist toggle, stop, next, previous, seek, volume, repeat, shuffle, play, search, queueRefresh, queuePlay, queueAdd, queueRemove, playlistList, playlistCreate, playlistOpen, playlistPlay, playlistAdd, playlistRemove, setting, visibility. Do not expose tokens, arbitrary file access or arbitrary native calls. Playlist add needs a destination picker/host validation. Unknown commands fail closed.
The legacy renderer must remain active until a verified native route, input lifecycle and live host handshake are available. Disabling the mod must remove the panel and binding callbacks. Polling only occurs while open. Native cover color extraction must supply the palette from actual image pixels; preview uses preset colors.

## Release gates
- Identify exact ARM64 Build IDs and verified ABI/signatures for the Ore UI router, view lifecycle and binding callbacks.
- Test asset injection, in-world route, JavaScript/native round trip, input interception/release, world exit, mod disable, and coexistence with other mods.
- Connect real player data, cover palette, complete settings and playlist interactions.
- Validate Gameface CSS/DOM compatibility, device FPS and crash logs on 1.26.66 and 1.26.66.1.
- Build and publish only after native integration and actual device validation. No release tag or version metadata has been changed here.

## Automatic selection and native model
The exact 1.26.66.1 ELF Build ID and seven exported function addresses are checked by `src/OreUIProfile.hpp`. Other binaries retain legacy UI, even if their game version label looks similar. An exact match is a **candidate**, not a working Ore UI renderer. The native adapter must own a live route and input, complete binding registration, and call `oreClaimView` on the correct thread before legacy draw commands are suppressed. Renew that claim at least every 500 ms. A missing heartbeat (>2.2 s) restores legacy rendering; the host must release input and destroy/close its own view on failure, disable, or route exit. These lifecycle callbacks have not yet been wired to a Gameface view.
`LeviMusic::oreSnapshot` serializes real playback state, search, queue, playlist, word cues and settings. `oreCommand` validates bounded values and track membership before forwarding to existing job handlers; the transport must parse protocol v1 and handle visibility/close separately, only releasing the native route once input is restored. `src/OreUIPalette.hpp` extracts and caches colors from the existing decoded cover art, with a neutral fallback. The original 3D renderer is kept independent.
The JavaScript was syntax-parsed in a V8 runtime. No Android compilation or device test is confirmed. The asset generator and symbol check do not register or navigate a native route by themselves. Do not publish as Beta2 until that transport and lifecycle are validated.
