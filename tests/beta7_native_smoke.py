#!/usr/bin/env python3
"""Beta7 native assertions (source-level, no device)."""
from pathlib import Path
root=Path(__file__).resolve().parent.parent
levi=(root/"src/LeviMusic.cpp").read_text()
world=(root/"src/WorldLyrics3D.hpp").read_text()
newenv=(root/"src/NewEnvironments.hpp").read_text()
# Download pause protocol + old-engine fallback; cancel stays cancel.
assert '"cmd\\":\\"pause' in levi or 'cmd\":\"pause' in levi
assert levi.count('cmd\\":\\"cancel')>=2  # fallback + OfflineCancel
assert 'status=="paused"' in levi
# Spectrum idle gate + state JSON (backward compatible additions).
assert "spectrumIdle_" in levi and "activeParticles" in levi and "menuOpenMs" in levi
assert "lyra_newenv::activeParticles=newEnvRendered" in world
# Behind-camera cull + eased env fade + intensity smoothing.
assert "basis.forward.z<-3.f" in world
assert "fadeStep(env" in world and "intensitySmooth" in world
# Prefetch earlier; crossfade prefetches even without smartPrefetch.
assert "dur-pos<=90000" in levi and "(smartPrefetch_||crossfade_)" in levi
# Equal-power sleep fade (Beta10: smootherstep-shaped); per-env seeds.
assert "equalPowerOut(smoother(t))" in levi and "defaultFor(e,f)" in levi
assert "envDefaults" in newenv
print("beta7 native smoke ok")
