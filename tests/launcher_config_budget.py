# Guard the pinned preloader's hard 128-config registration limit.
# All advanced settings remain available through the internal settings router.
from pathlib import Path
import re
source = Path("src/LeviMusic.cpp").read_text()
start = source.index("bool ok=pl::modmenu::ModuleBuilder")
end = source.index("}).registerModule();", start)
block = source[start:end]
keys = re.findall(r'\.config\("([^"]+)"', block)
assert len(keys) == len(set(keys)), "Duplicate launcher config key"
assert len(keys) <= 128, f"Preloader rejects {len(keys)} configs (limit 128)"
assert len(keys) == 118, f"Expected Beta1-compatible registration; got {len(keys)}"
assert not any(k.startswith(("lyricV2","lyricV3","lyricV4","lyricV5")) for k in keys)
ui = Path("webui/index.html").read_text()
rows = re.findall(r'\{"(lyricV2[^"]+)"\s*,', source)
assert len(set(rows)) == 30, f"Missing internal Beta2 controls: {len(set(rows))}"
for key in set(rows):
    assert f'if(k=="{key}")' in source, f"Missing config routing: {key}"
    assert f'allSettings.set("{key}"' in ui, f"Missing Modern UI setting: {key}"
motion = set(re.findall(r'\{"(lyricV3[^"]+)"\s*,', source))
assert len(motion) == 9
for key in motion:
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui
print(f"Launcher configs: {len(keys)}/128; {len(set(rows))} Beta2 and {len(motion)} Beta3 internal controls preserved")
flight = set(re.findall(r'\{"(lyricV4[^"]+)"\s*,', source))
assert len(flight) == 7
for key in flight:
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui
print(f"Beta4 flight settings: {len(flight)}; native registry unchanged")

dynamics = set(re.findall(r'\{"(lyricV5[^"]+)"\s*,', source))
assert len(dynamics) == 12
for key in dynamics:
    assert f'if(k=="{key}")' in source and f'allSettings.set("{key}"' in ui
print(f"Beta5 dynamics controls: {len(dynamics)}; native registry unchanged")
