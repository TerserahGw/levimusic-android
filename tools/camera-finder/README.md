# Aurelis Camera Finder Dev12 (0.12.0)

Experimental automatic repeat AFK camera on exact Minecraft 1.26.70.3 ARM64. Enabled by installing/enabling this standalone research mod. No CameraTest.txt or activation command is used; disable the mod in LeviLauncher to turn it off. Other native mods disabled; use a disposable open flat local world.

After validated tick/render warm-up and 10 seconds with stable player pose, raw camera quaternion/position and native perspective, a full-screen black overlay fades in over 800 ms. The Dev11 temporary perspective override and hand suppression settle under black, then a player-centered scene fades in. Eight shot paths (classic, elevated, low angle, spiral, dolly, arc, wide, crane), random nonconsecutive style, random azimuth/direction, 20–35 s per shot. Black fades across scene cuts; same player focus. Manual movement/rotation/perspective change immediately releases camera control, then a short 650 ms reveal, and idle detection restarts. World/frame/identity loss clears everything without fade. Fatal native validation errors stop for the process, not automatically retry.

Overlay uses the pinned preloader ModMenu RectFilled HUD API. Its visibility and layer ordering still need device validation. Native full Hide UI (hotbar, touch controls, etc.) is NOT implemented; no verified binding. First-person hand suppression retained. Idle uses pose/angle and perspective changes, not every touch/button event; input with no pose change is not yet detected. No collision avoidance. Avoid walls, tunnels, combat, multiplayer or steep terrain. Do not rely on automatic AFK during normal gameplay yet. All transforms retain exact binary, owner, paired epoch and 10-block displacement guards. Original renderer/player positions are not written. 

Test: install, enter flat open world, idle, observe 2–3 scenes, move camera, idle again, repeat in other perspectives. Quit fully before copying data/CameraDebug.txt. No release/tag. Source build includes standalone scene math test.
 
Dev11 reference: BedrockTools MIT, QYCottage/BedrockTools, perspective and hand rendering signatures; exact audited binary and existing local-player binding.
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
