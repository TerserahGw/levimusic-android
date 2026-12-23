from pathlib import Path
root = Path(__file__).resolve().parents[1]
native = (root / "src/LeviMusic.cpp").read_text()
web = (root / "webui/index.html").read_text()
java = (root / "embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/LocalEngine.java").read_text()
assert '#include "Profiles.hpp"' in native
assert "loadProfiles();" in native and "switchProfile" in native and "deleteProfile" in native
assert 'savedSettings_.try_emplace("cineEnabled","true")' in native, "AFK default on, untouched only"
assert "account.token" in native and "encodeToken" in native and "decodeToken" in native
# tokens never exported: backup code must not reference token files
backup = native[native.index("bool exportBackup"):native.index("int importBackup")]
assert "account.token" not in backup and "Token" not in backup
assert "levimusic-backup-2" in native and "backupExportAll" in native
assert "['Advanced',['Account','Engine & connection','Keybinds']]" in web
assert "Experimental Google login" in web and "google.com/device" in web
assert "profileChip" in web and "accountPanel" in web
assert 'cmd.equals("sync")' in java and "InnerTubeAccount" in java
assert "Switch profile: " in native, "classic text switcher"
print("Beta8 profiles/account boundaries passed")
