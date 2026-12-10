# Aurelis Camera Finder Dev11 (0.11.0)

Experimental custom camera for pinned Minecraft 1.26.70.3 ARM64. Builds upon Dev10's paired quaternion and stack matrix transform. LocalPlayer tick reads the audited state-vector and rotation bindings; stable/fresh pose required. Orbit uses a fixed world-space path centered on player position + 1.25 blocks, radius 3.5, camera elevation +1.1 above focus. Entry/exit blend native camera to custom camera, then restore native perspective. No renderer position or actor position writes.

Perspective getter and first-person hand rendering are independently unique static matches in the supplied exact ELF (SHA-256 0ce861be6f1cee8b7d401c858bdbe5c76b0a35c72f1186d2e794e6c4b5cbae3d). Candidate signatures/ABIs researched from MIT-licensed QYCottage/BedrockTools (Copyright 2026 RadiantByte), src/modules/visual/freelook.cpp, viewmodel.cpp, src/sdk/memory/Signatures.cpp. Concrete exact entry RVAs 0x7d4004c and 0xadb9f2c. The native getter is temporarily overridden to return 1, only for observed receiver and fresh player/render heartbeat; first-person hand pass suppressed only while the override is active. Original option value is not written. Full body rendering is a runtime acceptance criterion, not independently proven; no general actor visibility hook, collision, FOV or AFK integration claimed.

Default OFF; one-shot opt-in. Local disposable flat open world, other native mods OFF. Three 55s rounds: 5s baseline, 3s forced third-person settle, 4s blend in, 25s orbit, 4s blend out, 14s restored perspective switch break. Start Third Person Back, then Front, then First Person. Stay stationary during active phases. Observe full player body, no hands, center fixed on player, same orbit path and restored original camera. Stop if clipping, crash or unexpected visual movement. Send CameraDebug.txt and optional video.

Close Minecraft before writing ON followed by newline to config/CameraTest.txt. Consumed to OFF on enable. No release/tag.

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
