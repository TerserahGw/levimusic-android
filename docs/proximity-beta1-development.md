# 1.9.4 Beta1 development status

Work in progress; not an installable multiplayer beta yet.

- Pure C++ spatial attenuation, stereo gain, fade, authenticated-peer/session intake contract, bounded peer table and sequence replay rejection.
- Explicit opt-in outbound snapshots; never rebroadcast a received track or transmit a local filename/URL.
- Timestamp prediction and load/play/pause/seek/stop decisions. Music Resonance threshold prepared for Beta2.
- Cinematic AFK View defaults ON, 60 seconds, supported Minecraft 1.26.70.3 only; existing persisted choices preserved.

## Blocking integration gates

1. Prove native remote-player identity, current server/world and dimension, and lifecycle on each supported Minecraft binary. Local Actor/Level addresses are process-local, not a shared room ID.
2. Implement an authenticated transport and session discovery, including NAT/relay strategy if needed; no unverified broadcasting or raw local-file/stream credentials.
3. Bind only supported/authorized catalog tracks to a separate receive playback path; apply smoothed distance and stereo gains, handle mute and local playback priority, clear state on world change.
4. Add settings and diagnostics only after the transport is functional; defaults off. Test with two Android clients and two different worlds.
5. Build dual packages as Actions artifacts only after integration. No GitHub release/tag for Beta.

No external companion application, root, Shizuku or Bridge Engine. No Universal Music Detection.
