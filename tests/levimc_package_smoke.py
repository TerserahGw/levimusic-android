"""Verify catalog metadata and both archive layouts without Android tooling."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import tomllib
import zipfile

ROOT = Path(__file__).resolve().parents[1]
meta = tomllib.loads((ROOT / "metadata/levimc.toml").read_text())
version = (ROOT / "VERSION").read_text().strip()
# Package manifest carries the beta display version (zero-padded
# 3-digit iteration appended to the patch: 1.9.9 Beta11 -> 1.9.9011);
# metadata/levimc.toml stays at VERSION for stable/LeviMC sync.
channel = (ROOT / "RELEASE_CHANNEL").read_text().strip()
beta = (ROOT / "BETA_ITERATION").read_text().strip()
package_version = version + beta.zfill(3) if channel == "beta" else version
assert meta["format"] == 4 and meta["version"] == version
assert meta["id"] == "github.com/TerserahGw/Aurelis-Lyra"
entry, = meta["variants"][""]
assert entry["side"] == "client" and entry["platform"] == "android-arm64"
assert entry["deps"]["github.com/LiteLDev/minecraft"] == "1.26.52 || 1.26.60 || 1.26.62-patch.1 || 1.26.66-patch.1 || 1.26.70-patch.3 || 1.26.71-patch.1"
asset, = entry["assets"]
assert asset["type"] == "mcmod"
assert asset["urls"][0].replace("{{version}}", version).endswith(f"/v{version}/Aurelis-Lyra-{version}-arm64-v8a.mcmod")
icon = ROOT / "assets/icon.jpg"

def verify(levi, mcmod):
    with zipfile.ZipFile(levi) as a, zipfile.ZipFile(mcmod) as b:
        assert a.testzip() is None and b.testzip() is None
        assert len(a.namelist()) == len(set(a.namelist()))
        assert len(b.namelist()) == len(set(b.namelist()))
        assert set(a.namelist()) == set(b.namelist())
        # Importer-accepted shape exactly (Beta4): six entries, one .so.
        # Beta5's first packages added libdiscord_partner_sdk.so +
        # discord.dex (eight entries, two .so) and LeviLauncher Android
        # refused to import them: its .levipack validation requires
        # exactly one .so.  Discord travels embedded in liblevimusic.so.
        expected = {"manifest.json", "liblevimusic.so", "THIRD_PARTY_LICENSES.md",
                    "LICENSE", "browser.dex", "icon.jpg"}
        assert set(a.namelist()) == expected, a.namelist()
        assert sum(n.endswith(".so") for n in a.namelist()) == 1
        assert a.getinfo("liblevimusic.so").file_size > 0
        old, new = (json.loads(z.read("manifest.json")) for z in (a, b))
        assert old["name"] == "Aurelis Lyra" and new["name"] == "Aurelis-Lyra"
        assert old["version"] == new["version"] == package_version
        assert new["type"] == "preload-native" and new["entry"] == "liblevimusic.so"
        assert {**old, "name": new["name"]} == new
        for name in a.namelist():
            if name != "manifest.json":
                assert a.read(name) == b.read(name)
        assert old["icon"] == new["icon"] == "icon.jpg"
        assert b.read("icon.jpg") == icon.read_bytes()

if len(sys.argv) == 3:
    verify(*sys.argv[1:])
elif len(sys.argv) == 1:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        levi, mcmod = root / "test.levipack", root / "test.mcmod"
        with zipfile.ZipFile(levi, "w") as z:
            z.write(ROOT / "manifest.json", "manifest.json")
            z.write(icon, "icon.jpg")
            for name in ("liblevimusic.so", "browser.dex", "LICENSE", "THIRD_PARTY_LICENSES.md"):
                z.writestr(name, name.encode())
        subprocess.run([sys.executable, str(ROOT / "scripts/pack_mcmod.py"), str(levi), str(mcmod), str(icon)], check=True)
        verify(levi, mcmod)
        # Regression: Beta5's rejected eight-entry shape (second .so +
        # discord.dex) must fail both packers, never ship again.
        levi2 = root / "rejected.levipack"
        with zipfile.ZipFile(levi2, "w") as z:
            z.write(ROOT / "manifest.json", "manifest.json")
            z.write(icon, "icon.jpg")
            for name in ("liblevimusic.so", "browser.dex", "LICENSE",
                         "THIRD_PARTY_LICENSES.md",
                         "libdiscord_partner_sdk.so", "discord.dex"):
                z.writestr(name, name.encode())
        bad = subprocess.run([sys.executable, str(ROOT / "scripts/pack_mcmod.py"),
                              str(levi2), str(root / "bad.mcmod"), str(icon)])
        assert bad.returncode != 0, "eight-entry Beta5 shape must be rejected by pack_mcmod"
        packdir = root / "packdir"
        packdir.mkdir()
        for name in ("manifest.json", "liblevimusic.so", "browser.dex", "LICENSE",
                     "THIRD_PARTY_LICENSES.md", "icon.jpg",
                     "libdiscord_partner_sdk.so", "discord.dex"):
            (packdir / name).write_bytes(name.encode())
        bad = subprocess.run([sys.executable, str(ROOT / "scripts/pack_levipack.py"),
                              str(packdir), str(root / "bad.levipack")])
        assert bad.returncode != 0, "eight-entry Beta5 shape must be rejected by pack_levipack"
else:
    raise SystemExit("usage: levimc_package_smoke.py [LEVIPACK MCMOD]")
print("LeviMC metadata and dual archive payload verified")
