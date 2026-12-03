# Beta3 acceptance
- No new native bindings or launcher config registrations.
- Motion sample only changes with distinct player ticks; duplicate/stale samples, teleport recovery and prediction bounded.
- Adaptive six layouts; world anchored, legacy and ground unchanged.
- All nine controls in Classic/Modern UI; adaptive settings are global and deliberately excluded from positional legacy preset formats.
- Automated checks include synthetic high-speed motion, all supported layouts across three simulated views, combined renderer accounting, config budget, signed Android build and packaging.
- A physical device is required to validate actual smoothness, visibility and performance; no block occlusion handling.
