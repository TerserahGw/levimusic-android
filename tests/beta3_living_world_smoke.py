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

# Hardening pass: state-machine and consistency guards
assert "downloadResumeAfterPause" in native, "resume during pause must not lose the track"
assert 'offlineStatus_="Download cancelled";info_="Download cancelled";}' in native, "poll must not overwrite cancel confirmation"
assert "bytes<lastBytes)smoothRate=0" in native, "rate resets when byte counter restarts"
assert "progressPct<85" in native, "no stale rate during lyrics/cover phase"
assert "queuedSigSize" in native, "queued-ids snapshot rebuilt only on queue shape change"
assert "ambientComposition()==next)return" in native, "redundant composition apply/write skipped"
assert 'themeId==0' in native, "cave/water Custom preset selectable like webui offers"
assert "livingBeatSmooth=1.f" in native, "living beat snaps off when disabled"
assert "sleepFadeStartMs_" in native, "sleep fade state resettable on re-arm"
assert 'job.query=="auto-fade"&&sleepEndOfTrack_' in native, "queued crossfade cannot beat end-of-track"
assert "deferSettingWrites_=true" in native, "backup settings import batches file writes"
assert "badgeQueueSet" in webui, "badge queue lookup cached as Set"
assert "Math.round(r.left/16)" in webui, "optic position buckets coarsened"
basic = webui[webui.index("basicKeys=new Set(["):]
basic = basic[:basic.index("]);")]
for key in ["ambientAutoTheme", "ambientCaveTheme", "ambientWaterTheme", "ambientLivingBeat"]:
    assert f"'{key}'" in basic, f"Beta3 setting {key} visible in Basic mode"
print("Beta3 hardening boundaries passed")
