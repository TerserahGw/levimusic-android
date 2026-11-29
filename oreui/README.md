# LeviMusic 1.7.2 Beta3 — native Ore UI host

This branch keeps every Beta1 playback, Bridge, Spotify-conversion, playlist,
lyrics, 3D lyrics, cinematic and fallback feature. Minecraft 1.26.66.1 is the
only native Gameface profile currently enabled.

## Runtime design

- The mod verifies the exact `libminecraftpe.so` Build ID and instruction
  fingerprints before installing any Gameface hook.
- The persistent `/hbui/index.html` document is preferred as the independent
  host, so LeviMusic can open during ordinary gameplay. Gameplay documents are
  used only as a secondary host; the Death Screen is not a dependency.
- `oreui/levimusic.js` is embedded in the LeviPack at build time. No GUI ZIP,
  Patch-Ore-UI installation or on-disk Minecraft asset override is required.
- C++ pushes a bounded versioned state snapshot into JavaScript. JavaScript
  sends audited commands through the `LeviMusicCommand` Gameface binding.
- Native takeover has a short heartbeat. If the exact profile, document,
  binding or mount is unavailable, the established LeviLauncher DrawCommand UI
  remains active automatically.
- Normal and Compact layouts are intentionally different. Both use graphical
  SVG controls, ambient cover-derived colors and motion that can be disabled.

## Safety and validation

Unknown builds fail closed. The native host never edits the vanilla React or
Solid root, never changes a game route, and removes only its own `.lm-root`.
CI syntax-checks the JavaScript, generates the embedded header, runs the Ore UI
palette/thumbnail smoke test and then performs the signed ARM64 Android build.

Useful device diagnostics:

```text
logcat -d -s LeviMusicOreUI
```

Expected successful lifecycle messages include the persistent host document,
the JavaScript-C++ command binding and the independent LeviMusic mount.
