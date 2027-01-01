# Third-party licenses

## Lucide Icons

Source: https://github.com/lucide-icons/lucide

LeviMusic embeds SVG vector artwork from Lucide Icons: play, pause, skip-back, skip-forward, square, search, x, chevron-left, chevron-right, disc-3, settings-2, volume-2, list-music, audio-lines. These assets are rasterized using lunaSVG on Android.

ISC License

Copyright (c) 2026 Lucide Icons and Contributors

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

---

The following Lucide icons are derived from the Feather project:

airplay, alert-circle, alert-octagon, alert-triangle, aperture, arrow-down-circle, arrow-down-left, arrow-down-right, arrow-down, arrow-left-circle, arrow-left, arrow-right-circle, arrow-right, arrow-up-circle, arrow-up-left, arrow-up-right, arrow-up, at-sign, calendar, cast, check, chevron-down, chevron-left, chevron-right, chevron-up, chevrons-down, chevrons-left, chevrons-right, chevrons-up, circle, clipboard, clock, code, columns, command, compass, corner-down-left, corner-down-right, corner-left-down, corner-left-up, corner-right-down, corner-right-up, corner-up-left, corner-up-right, crosshair, database, divide-circle, divide-square, dollar-sign, download, external-link, feather, frown, hash, headphones, help-circle, info, italic, key, layout, life-buoy, link-2, link, loader, lock, log-in, log-out, maximize, meh, minimize, minimize-2, minus-circle, minus-square, minus, monitor, moon, more-horizontal, more-vertical, move, music, navigation-2, navigation, octagon, pause-circle, percent, plus-circle, plus-square, plus, power, radio, rss, search, server, share, shopping-bag, sidebar, smartphone, smile, square, table-2, tablet, target, terminal, trash-2, trash, triangle, tv, type, upload, x-circle, x-octagon, x-square, x, zoom-in, zoom-out

The MIT License (MIT) (for the icons listed above)

Copyright (c) 2013-present Cole Bemis

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.


## lunaSVG

Source: https://github.com/sammycage/lunasvg

LunaSVG is distributed under the MIT License. See its upstream repository for the complete notice and third-party dependencies.


## NewPipeExtractor and Media3 (APK)
NewPipeExtractor: https://github.com/TeamNewPipe/NewPipeExtractor (GPL-3.0)
The companion APK includes NewPipeExtractor and is distributed under GNU GPL v3; the license text and source are available in LICENSE.
AndroidX Media3: https://developer.android.com/media/media3 (Apache License 2.0).
OkHttp: https://github.com/square/okhttp (Apache License 2.0).
Kuromoji IPADIC: https://github.com/atilika/kuromoji (Apache License 2.0). Japanese reading tokenizer bundled with the Android app; copyright Atilika Inc. and contributors. See the upstream LICENSE.md and NOTICE.md for notices.
The app icon is original vector artwork, not Apple or Spotify branding.

## BedrockTools (world renderer reference)

Source: https://github.com/QYCottage/BedrockTools

GPL-3.0. The optional 3D renderer uses the native render/material path documented by BedrockTools. Latin glyph bitmaps in src/WorldLyrics3D.hpp were independently authored. No BedrockTools binaries are redistributed.

## World Analysis (Android world renderer and game binding reference)

Source: https://github.com/callmehuda/World-Analysis (commit 4669e3072f79ede9b074d7d1ac19df4b9de88cee)

Copyright © 2026 Ekowat. World Analysis is a GPL-3.0-only derivative of BedrockTools (original author RadiantByte). LeviMusic adapts its render-stage approach, hashed material lookup, Tessellator and MeshHelpers ABI, and audited 1.26.52 and 1.26.60 ARM64 bindings. Relevant code is in src/WorldLyrics3D.hpp and src/WorldLyricsBindings.hpp. The source remains GPL-3.0; no World Analysis binary or art is bundled. Build-specific profiles are deliberately checked before a hook is installed.


## Myspoti (experimental Spotify Web Player adapter)

GPL-3.0. Adapted player-bridge.js and four operation descriptors from [qwestttt666/myspoti-](https://github.com/qwestttt666/myspoti-/tree/f25ddfe4e012f22a4d2f7fe07d6d775adb2b61f5), based on Myspoti by kota-zo and contributors. Local changes restrict the bridge to catalog reads and normal playback; advertising and protected media remain handled by the Web Player. See repository LICENSE (GPL-3.0). The Spotify service is not affiliated with LeviMusic.

## Orpheon extension runtime

GPL-3.0, kota-zo and contributors, [pinned corresponding source](https://github.com/kota-zo/Orpheon/tree/773dcc7be06f254ac7e6291f643f1e5a51946f0e/base/extensions). The build script retrieves the exact revision and includes its GPL source and license; the LeviMusic adapter uses the upstream sandbox and package parser. Rhino 1.8.1 (MPL-2.0), Kotlin and kotlinx libraries (Apache-2.0). No extensions or audio catalogues are bundled.

## Embedded Engine (Beta6 mod)
The GPL-3.0 LeviMusic mod now also bundles NewPipeExtractor v0.27.3 (GPL-3.0), OkHttp 4.12.0 (Apache-2.0), and their resolved runtime dependencies. Upstream corresponding source: https://github.com/TeamNewPipe/NewPipeExtractor/tree/v0.27.3 and https://github.com/square/okhttp/tree/parent-4.12.0 . Build instructions and pinned coordinates: embedded_engine/build.gradle and .github/workflows/build.yml. Dependency license/notice resources are retained in the bundled archive. The local adapter is original LeviMusic code; no Bridge APK or unrelated mod binary is embedded. Streaming availability remains subject to source permissions and upstream service restrictions.

## Embedded Media3 (1.7.4 beta)
The embedded runtime also includes AndroidX Media3 1.3.0 (Apache-2.0), with its transitive AndroidX dependencies. Corresponding sources: https://github.com/androidx/media/tree/1.3.0 . The original LeviMusic PCM processor is shared with the Bridge. See embedded_engine/build.gradle for pinned dependencies and LICENSE for LeviMusic/NewPipe's GPL-3.0.


## BedrockTools camera binding reference (MIT)




MIT License

Copyright (c) 2026 RadiantByte

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.


## d3-celestial astronomical catalog

Source: https://github.com/ofrohn/d3-celestial/tree/7e720a3de062059d4c5400a379146a601d9010e0/data ; stars.6.json, constellations.lines.json, constellations.json. Derived J2000 vectors from XHIP (Anderson & Francis, 2012, VizieR V/137D), constellation line art and labels. The figures are not official IAU boundaries.

Copyright (c) 2015, Olaf Frohn
All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.


## Discord Rich Presence bridge (no Discord SDK bundled)

Aurelis Lyra does not bundle, link or redistribute the Discord Social
SDK or any other Discord proprietary component. Discord Rich Presence
is implemented by Aurelis' own bridge code, which communicates with
the Discord application already installed on the user's device.
Interface descriptors and transaction codes used for that interop are
facts of the wire protocol; no Discord code is copied. Discord is a
trademark of Discord Inc.; Aurelis Lyra is not affiliated with or
endorsed by Discord Inc.
