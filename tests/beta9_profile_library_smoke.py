"""Beta9 boundaries: profiles stay, Google/InnerTube account login is gone,
URL playlist import can re-sync, Library upgrades present.

InnerTubeCatalog/InnerTubeClient (music source) are allowed; only the
account/login surface must be absent.
"""
from pathlib import Path

root = Path(__file__).resolve().parents[1]

assert (root / "VERSION").read_text().strip() != "1.9.8" or int((root / "BETA_ITERATION").read_text().strip()) in (0,) or int((root / "BETA_ITERATION").read_text().strip()) >= 9  # 1.9.9+ inherits, "BETA_ITERATION must be >= 9"

embedded = root / "embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded"
assert not (embedded / "InnerTubeAccount.java").exists(), "InnerTubeAccount.java must be removed"
assert not (root / "tests/InnerTubeAccountSmoke.java").exists(), "account smoke must be removed"

# No account-login references anywhere in native, web UI, or embedded engine.
banned = ["InnerTubeAccount", "accountLogin", "google.com/device",
          "Experimental Google login", "encodeToken", "decodeToken"]
scan_roots = [root / "src", root / "webui", root / "embedded_engine/src"]
offenders = []
for base in scan_roots:
    for path in base.rglob("*"):
        if path.is_file() and path.suffix in (".cpp", ".hpp", ".html", ".java", ".kt", ".js"):
            text = path.read_text(errors="ignore")
            for token in banned:
                if token in text:
                    offenders.append(f"{path.relative_to(root)}: {token}")
assert not offenders, "login references remain:\n" + "\n".join(offenders)

# Legacy account.token files may only be referenced to delete them
# (Beta8 upgrade cleanup), never to read/write a token.
for base in scan_roots:
    for path in base.rglob("*"):
        if path.is_file() and path.suffix in (".cpp", ".hpp", ".html", ".java", ".kt", ".js"):
            for line in path.read_text(errors="ignore").splitlines():
                if "account.token" in line:
                    assert "remove" in line or '"account.token"' in line, \
                        f"{path.relative_to(root)}: token use outside cleanup: {line.strip()}"

native = (root / "src/LeviMusic.cpp").read_text()
web = (root / "webui/index.html").read_text()

# Profiles remain (max 3, default Aurelis User, per-profile data).
assert '#include "Profiles.hpp"' in native
assert "loadProfiles();" in native and "switchProfile" in native and "deleteProfile" in native
assert "Aurelis User" in native + web
assert "profileChip" in web
assert 'savedSettings_.try_emplace("cineEnabled","true")' in native, "AFK default on, untouched only"

# URL import + re-sync of imported playlists.
assert "importYoutubePlaylist" in native, "existing URL playlist importer must stay"
assert "importSync" in native + web, "importSync command must be wired native+web"
assert "Sync imported playlist" in web

# Library upgrades.
for token in ["Sort tracks", "Search in this playlist", "Recently Added",
              "Save queue as playlist"]:
    assert token in web, f"Library upgrade missing: {token}"

print("Beta9 profile/library boundaries passed")
