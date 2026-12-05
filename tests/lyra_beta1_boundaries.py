from pathlib import Path
import json
cpp=Path("src/LeviMusic.cpp").read_text()
ui=Path("webui/index.html").read_text()
assert not Path("companion").exists()
assert json.loads(Path("manifest.json").read_text())["name"]=="Aurelis Lyra"
assert json.loads(Path("manifest.json").read_text())["entry"]=="liblevimusic.so"
assert json.loads(Path("levimod.json").read_text())["id"]=="levimusic"
for removed in ("bridgeGet(", "automaticBridgeToken", "clipboardToken", "nativeClipboard", "webPairStatus_"):
    assert removed not in cpp, removed
for removed in ("showPair(", "Connect Bridge", "pairStatus", "pairInput"):
    assert removed not in ui, removed
assert 'const std::atomic<bool> useBridge_{false}' in cpp
assert "LeviMusic-playlists-backup.json" in cpp and "importLegacyPlaylistBackup" in cpp
assert "std::move(previous)" in cpp and "saveLocalPlaylists()" in cpp
assert "lyra-brand" in cpp and "AURELIS LYRA" in ui
assert "lyra_migration::merge" in cpp and "LeviMusic-playlists-backup.imported.json" in cpp
print("Lyra source boundaries passed")
