# Beta2 release acceptance

Source implementation covers the planned independent motion, grouping, composition, lyric-only impact, Director, six presets, spatial radius, and cache features. Release workflow requires all automated regression tests, Android build and permanent signing. The final combined renderer test checks actual vertex accounting. No native camera hook changes.

Known limitations: grouping only joins reliably aligned compatible raster tokens; otherwise uses safe original segmentation. Radius is the maximum horizontal anchor radius for advanced surrounding layouts, not the width of glyphs or a bound on world-anchored text after player movement. Visual quality, sync against actual vocals and frame rate still require physical-device checks. This is a prerelease.
