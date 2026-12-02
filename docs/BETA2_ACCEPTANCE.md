# 1.8.1 Beta2 acceptance gate

Publication is deliberately disabled. This branch is not a finished prerelease.

Implemented for validation:
- independent world radius 0.8–4.0 blocks (default 1.5), actual anchor bound in four surrounding layouts
- optional layered entrance/idle/exit, independent durations/strength, previous-cue hold
- text-only impact pulse, shake, glow, RGB split, echo and dissolve geometry, dynamic word emphasis/rotation
- cue-boundary energy-based director and six motion presets
- legacy preset format kept unchanged; no native camera binding changes

Still required before publication:
- next-line preview with independent raster cache and no fabricated timestamps
- configurable word/character grouping and phrase grouping without breaking provider timing or Unicode shaping
- full lifetime/persistence behavior, spatial distribution refinements for all views
- bounded multi-cue glyph cache and performance tests, preset integration
- regression testing of combined features and on-device visual checks
