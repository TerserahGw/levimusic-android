# 1.8.1 Beta2 acceptance gate

Public release remains disabled while combined changes are validated.

Implemented in source (not yet device-certified):
- world radius 0.8–4.0 blocks, default 1.5; adjustable 360-degree world anchors
- independent entrance/idle/exit duration and intensity, six presets, legacy preset preservation
- dynamic text-only impact, echo, RGB split, glow, pulse, shake, rotation and dissolve geometry
- line-only word/phrase grouping and East Asian character grouping; real provider token boundaries take precedence
- next-line world preview with opacity/distance controls, previous opacity, extra lifetime and persistent previous groups
- separate bounded 6-entry / 120,000-pixel raster cache and preview budget
- first-person placement variation and front/rear viewer-side adaptation
- cue-boundary director response and optional features, no native camera changes

Before publication: verify current CI, combined behavior, and actual on-device rendering/lyrics synchronization/performance. Additional refinements may be needed: timed grouping across several different source timestamps (intentionally preserved as individual tokens), true per-word emphasis inside a multi-word raster panel, full preset styling, and visual verification of preview layout and dissolve. These are not represented as complete.
