# 1.8.1 Beta2 acceptance gate

Public release remains disabled while combined changes are validated.

Implemented in source (not yet device-certified):
- world radius 0.8–4.0 blocks, default 1.5; adjustable 360-degree world anchors
- independent entrance/idle/exit duration and intensity, six presets, legacy preset preservation
- dynamic text-only impact, echo, RGB split, glow, pulse, shake, rotation and dissolve geometry
- line-only and aligned word-timed grouping, with per-token pixel mapping and authentic source times; East Asian character grouping
- next-line world preview with opacity/distance controls, previous opacity, extra lifetime and persistent previous groups
- separate bounded 6-entry / 120,000-pixel raster cache and preview budget
- first-person placement variation and front/rear viewer-side adaptation
- cue-boundary director response and optional features, no native camera changes

Before publication: verify current CI, combined behavior, and actual on-device rendering/lyrics synchronization/performance. Additional refinements may be needed for mixed-script/unaligned source tokens (intentionally fall back to separate groups), full preset styling, and device visual verification of preview layout and dissolve. No release is authorized by this validation branch until acceptance is complete.
