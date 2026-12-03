# Beta4 acceptance (validation only)

Source adds a camera-relative soft motion solver, filtered visual player offset, stable gaze and flight direction, perspective dwell, and four flight spawn styles. Approach/Cinematic/Flight Corridor retain temporary world anchors after actual reveal and move them at the near plane to retain readable active vocals. Front camera uses safe camera-relative side placement. Settings preserve 118 registered launcher configurations and old preset formats. New controls are internal only. Shared immutable cached glyphs reduce copies; word emphasis and preview depth are smoothed; outgoing holds shorten at high speed.

Before publication: validate all automated tests, signed packaging and actual visual performance. Remaining planned refinements: real-device jitter and turn behavior, true three-camera projection accuracy, high-speed overlap with wide CJK/romanization meshes, full Director/FX polish. No block queries or new camera bindings.
