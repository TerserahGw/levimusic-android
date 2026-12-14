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

## Second development pass

- Recovered the previously supplied 1.26.70.3 ELF; SHA-256 and GNU Build ID match the existing exact profile.
- Located five ADRP/ADD references to PlayerList add/remove, RemoveActor disconnect/delete and remote-player ticking diagnostic strings. The read-only audit script verifies the expected SHA and resolves each reference. These references are not callable hook entrypoints and do not establish a remote actor ABI.
- Versioned bounded binary message codec and inbound gate now require transport-authenticated identity plus fresh independently observed same-room/same-dimension actor position. Source distance uses the observed position, never an unchecked remote coordinate. Actor removal invalidates playback and retains replay protection.
- Unit tests cover malformed packets, identity spoofing, stale observations, local playback priority and world isolation. The transport, actual game observation adapter and playback are still unimplemented. No raw audio is sent.

## Automatic discovery pass

Exact local audit of the complete 343,574,896-byte 1.26.70.3 ELF (SHA-256 and GNU Build ID match) found one executable signature match each: LevelGetRuntimeActorList, ActorIsPlayer, ActorGetNameTag, BlockSourceGetDimensionId, PlayerListPacketRead. References are pinned to BedrockTools commit 4e44324d215987e1bef5cbe249151c844b678d1d (MIT). The candidate header remains deviceValidated=false; no unverified function is called. One alternate library copy was truncated and excluded. Packet UUID layout and remote actor association, actual server/world identity and dimension ABI remain unproven. No game ELF is committed.

- relay/core.mjs and server.mjs implement HTTPS-fronted polling with short-lived signed identity/world tickets, mutual observed-player filtering, bounded messages, rate limiting and session expiration. Relay does not host audio. Room identity is an internal verified session attribute, not a code entered by users.
- Embedded Engine exposes an asynchronous proximityRelay JNI command (start/result/cancel) using its isolated OkHttp client with bounded HTTPS requests and no redirects. It is not yet invoked by the native worker.
- Required: automatic trusted ticket issuance from verified session evidence, native remote-player/world/dimension adapter, deployment URL/TLS, native poll scheduling, playback integration and two-device tests. No public relay deployed; no manual room or insecure client-chosen world fallback. A successful host test is not an Android build or multiplayer validation.
