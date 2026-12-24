from pathlib import Path
root = Path(__file__).resolve().parents[1]
native = (root / "src/LeviMusic.cpp").read_text()
assert "downloadPauseRequested" in native, "pause must stop the active transfer"
assert 'offlineStatus_="Paused: "+downloadActive.title' in native
assert 'offlineStatus_="Download cancelled"' in native
assert "offlineActiveId_" in native and "offlineQueuedIds_" in native
assert "shouldPrefetch" in native, "earlier prefetch (Beta15 StreamPolicy)"
print("Beta2 download control native boundaries passed")
