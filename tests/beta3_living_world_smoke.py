from pathlib import Path
root = Path(__file__).resolve().parents[1]
native = (root / "src/LeviMusic.cpp").read_text()
world = (root / "src/WorldLyrics3D.hpp").read_text()
webui = (root / "webui/index.html").read_text()
java = (root / "embedded_engine/src/main/java/com/reaaurelis/levimusic/embedded/EmbeddedDownloads.java").read_text()

# Auto-theme settings, defaults off, cave=Silent Night(3), water=Ethereal Garden(5)
for key in ("ambientAutoTheme", "ambientCaveTheme", "ambientWaterTheme", "ambientLivingBeat"):
    assert key in native and key in webui, key
assert 'try_emplace("ambientAutoTheme","false")' in native
assert 'try_emplace("ambientLivingBeat","false")' in native
assert "autoThemeBaselineDirty_" in native, "manual change becomes new baseline"
assert "applyCompositionPersisted" in native
assert "ambient_custom_composition" in native  # custom preset path untouched

# Living beat: runtime gain only, capped, stored intensities untouched
assert "ambientLivingBeatGain" in world
assert "std::min(1.5f,ambientFireflyIntensity" in world
assert "std::min(1.5f,ambientStardustIntensity" in world

# Download speed/ETA: byte counters from Java, formatted in native status
assert '"bytes"' in java and '"total"' in java
assert "MB/s" in native and "s left" in native

# Sleep timer command + state
assert 'action=="sleepTimer"' in native
assert "sleepRemainingSec" in native and "sleepEndOfTrack" in native
assert "sleepTimerMenu" in webui

# Backup format validation + merge, secrets excluded
assert "levimusic-backup-1" in native
assert 'k=="bridgeKey"||k=="apiKey"' in native
assert "backupMenu" in webui

# Bonus: classic parity + discover cold start
assert 'info_="Download cancelled"' in native
assert "Play a few songs first" in native
print("Beta3 Living World boundaries passed")
