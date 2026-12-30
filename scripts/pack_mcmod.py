"""Create a catalog-compatible Android mcmod from the verified LeviPack."""
from pathlib import Path
import json
import re
import sys
import zipfile

PAYLOAD = ("manifest.json", "liblevimusic.so", "THIRD_PARTY_LICENSES.md", "LICENSE", "browser.dex")
ICON = "icon.jpg"

def pack(source, output, icon):
    source, output, icon = map(Path, (source, output, icon))
    assert source.resolve() != output.resolve()
    with zipfile.ZipFile(source) as old:
        assert old.testzip() is None
        assert len(old.namelist()) == len(set(old.namelist()))
        # Exactly the importer-accepted shape: exactly one .so, no extra
        # entries.  Beta5's first packages added libdiscord_partner_sdk.so
        # + discord.dex and could not be imported; the Discord component
        # is embedded inside liblevimusic.so instead.
        allowed = [set(PAYLOAD), set(PAYLOAD) | {ICON}]
        assert set(old.namelist()) in allowed, old.namelist()
        assert sum(n.endswith(".so") for n in old.namelist()) == 1
        manifest = json.loads(old.read("manifest.json"))
        assert manifest["type"] == "preload-native" and manifest["entry"] == "liblevimusic.so"
        assert re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", manifest["version"])
        manifest["name"] = "Aurelis-Lyra"
        assert re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]*", manifest["name"])
        data = {name: old.read(name) for name in PAYLOAD}
        data["manifest.json"] = (json.dumps(manifest, ensure_ascii=False, indent=2) + "\n").encode("utf-8")
        data[ICON] = icon.read_bytes()
        assert data[ICON].startswith(b"\xff\xd8") and data[ICON].endswith(b"\xff\xd9")
        if ICON in old.namelist():
            assert old.read(ICON) == data[ICON]
        with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED, compresslevel=9, allowZip64=False) as z:
            for name, payload in data.items():
                info = zipfile.ZipInfo(name, (2020, 1, 1, 0, 0, 0))
                info.external_attr = 0o100644 << 16
                z.writestr(info, payload, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
        with zipfile.ZipFile(output) as z:
            assert z.testzip() is None and z.namelist() == list(data)
            for name, payload in data.items():
                assert z.read(name) == payload
            for name in PAYLOAD[1:]:
                assert z.read(name) == old.read(name)
    print(f"MCMod: {output.stat().st_size:,} bytes")

if __name__ == "__main__":
    if len(sys.argv) != 4:
        raise SystemExit("usage: pack_mcmod.py SOURCE.levipack OUTPUT.mcmod ICON.jpg")
    pack(*sys.argv[1:])
