# Aurelis Camera Finder Dev13 (0.13.0)

Final planned standalone camera research iteration based on device-validated Dev12. Exact Minecraft 1.26.70.3 ARM64 only for cinematic. Automatic on mod enable, no activation command. No release/tag; not integrated into Lyra.

24 distinct paths across four shot families. Shuffle bag covers all 24 before refill, prefers family alternation, avoids adjacent duplicates. Procedural distance/height/travel/angle/direction/framing variation. Quintic motion, restrained roll and framing, endpoint-stationary drift, 18–35s shots. Player anchor retained. Animated black letterbox bars (9% of screen height each edge), black fade 800ms, black hold 160ms before and after cut. Exit returns native control immediately, reveals gameplay and removes bars within 650ms. Overlay clears on stale render, disable or world loss.

World render: same Dev12 native view transform and paired basis, no actor or renderer position writes. Conservative distance envelope (horizontal path <=5 blocks, height relative to focus -0.35..3.15, native-to-desired <=9.8) and measured final view/basis guard; two consecutive inconsistent sampled frames trigger native restoration and idle retry. This does NOT change frustum/chunk culling, force chunk loading, or guarantee all loaded terrain renders from every direction. Visual coverage needs Android testing. No verified collision or Hide UI binding; first-person hand suppression retained. No native FOV changes. Input detection remains pose/raw camera/perspective (entry motion guard added); menu-only or buttons without pose change not independently covered. Fatal native errors stop for process. Test flat open local world with other native mods OFF.

CI checks 24-shot coverage, adjacent duplicates, geometry, transition timing, bars and displacement envelope, then ARM64 build/package. Test idle ~10s after warmup, watch multiple shots, verify bars/fade/world visibility, move camera and verify restore + idle retry, test all perspectives, quit before copying data/CameraDebug.txt. No activation command.

Dev11 reference: BedrockTools MIT, QYCottage/BedrockTools, perspective and hand rendering signatures.
## Reference license notice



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
