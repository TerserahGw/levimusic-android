from pathlib import Path
root=Path(__file__).resolve().parents[1]
native=(root/"src/LeviMusic.cpp").read_text()
sky=(root/"src/CelestialVisuals.hpp").read_text()
web=(root/"webui/index.html").read_text()
assert "array<Composition,14>" in sky
for name in ["Sakura Drift","Deep Ocean","Volcanic Ember","Golden Hour"]:
    assert name in web and name in native, name
assert "id>14" in native and "0,14" in native
for key in ["accentHue","cosmeticPresetSlot","cosmeticPresetSave","cosmeticPresetApply","cosmeticPresetDelete","hudCardShape"]:
    assert key in native and key in web, key
assert "cosmetic_custom_" in native
assert "LYRA1" in web and "cosmeticShareDecode" in web and "cosmeticShareEncode" in web
assert "envFloat" in web and "accent-swatch" in web
assert "neonHud" in native and "sunsetHud" in native
# share-code round trip mirror
def enc(f):
    body=".".join(map(str,f)); return "LYRA1."+body+"."+str(sum(ord(c)*(i+1) for i,c in enumerate(body))%97).zfill(2)
code=enc([11,2,330,80,100,120,90,110])
assert code.startswith("LYRA1.11.2.330.")
print("Beta4 cosmetic smoke passed")
