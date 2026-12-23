"""Beta8 profiles boundaries, updated for Beta9: the experimental Google
login was removed, so this now asserts profiles only. Full Beta9 checks
live in tests/beta9_profile_library_smoke.py.
"""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
native = (root / "src/LeviMusic.cpp").read_text()
web = (root / "webui/index.html").read_text()

assert '#include "Profiles.hpp"' in native
assert "loadProfiles();" in native and "switchProfile" in native and "deleteProfile" in native
assert 'savedSettings_.try_emplace("cineEnabled","true")' in native, "AFK default on, untouched only"
assert "levimusic-backup-2" in native and "backupExportAll" in native
assert "profileChip" in web
assert "Switch profile: " in native, "classic text switcher"
# Beta9: no account login surface anymore.
assert "InnerTubeAccount" not in native
assert all("remove" in line or '"account.token"' in line
           for line in native.splitlines() if "account.token" in line)
print("Beta8 profiles boundaries passed (login removed in Beta9)")
