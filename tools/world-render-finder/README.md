# Aurelis World Render Finder Dev1 (0.1.0)

Standalone research tool derived from Camera Finder Dev13; exact Minecraft 1.26.70.3 ARM64 build ID and native entry fingerprints required. Do not run together with Lyra or Camera Finder. No release/tag or main changes.

Dev1 adds paired before/after RenderLevel snapshots once per second: player position and angles, native renderer position, forward/up, secondary position, desired cinematic position, view/projection matrices, and raw candidate words at +0x1150..+0x117c. Candidate bytes and code windows are evidence only; their meaning is not yet established. No new visibility hooks, world state writes, culling changes or forced chunk loads. The inherited cinematic controller does modify camera transforms and perspective for the test, not terrain or actor position. Native renderer readbacks may represent the previous or current frame; frame/phase/setup values distinguish them. Memory map guards do not prove object lifetime. Runtime safety is not proven.

## Test

1. Disable Aurelis Lyra, Camera Finder and other native camera mods; install only this levipack on matching 1.26.70.3. Start a local open world with different landmarks in four directions.
2. Move native view slowly in all four directions, return to one heading, then remain still for at least 10 seconds. The inherited controller automatically starts cinematic shots. Watch for missing terrain/entity or abrupt chunk visibility changes. Observe several shots for 2-3 minutes.
3. Move to exit cinematic; test again with a different player facing direction, and optional third-person perspective. If any crash or freeze, stop and keep the log.
4. Exit Minecraft. Copy the mod data directory's WorldRenderDebug.txt and send it with observations (camera direction and when missing terrain occurred).

Candidate code windows include post-setup, frustum, visibility rebuild, occluders and chunk build paths. They are not independently revalidated symbols; no detours are installed there. No Minsa required.

Inherited source and licensing: see ../camera-finder/README.md and repository LICENSE. Dev11 camera reference: BedrockTools MIT (RadiantByte).
