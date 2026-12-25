"""Beta10 part C boundaries: metadata, download queue reorder, sleep
end-of-playlist + smoother fade, Classic parity entries, diagnostics.

Context Mix / Moments worker ops are placeholders in this part; the
parent wires the real implementation under the same command names.
"""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
native = (root / "src/LeviMusic.cpp").read_text()
web = (root / "webui/index.html").read_text()

assert (root / "VERSION").read_text().strip() != "1.9.8" or int((root / "BETA_ITERATION").read_text().strip()) in (0,) or int((root / "BETA_ITERATION").read_text().strip()) >= 10  # 1.9.9+ inherits  # Beta11+ keeps Beta10 features
assert "Beta10" in (root / "docs/1.9.8-BETA10.md").read_text()
assert (root / "docs/1.9.8-BETA10.md").exists()

# Download queue state carries title/cover; reorder touches pending only.
for token in ["offlineQueueJson_", '\\"offlineQueue\\"', "downloadQueueMove",
              "order-sensitive signature"]:
    assert token in native, f"native download queue: {token}"
assert "state.offlineQueue" in web and "downloadQueueMove" in web
assert "Move to top" in web
assert "offlineQueuedIds" in native + web, "badge ids kept for compat"

# Sleep: end-of-playlist (-2), countdown, 30s smootherstep fade.
for token in ["sleepEndOfPlaylist_", "sleepTracksLeft_", 'value=="-2"',
              "deadline-30000", "stopped at end of playlist"]:
    assert token in native, f"native sleep: {token}"
assert "End of playlist" in web and "sleepEndOfPlaylist" in web
assert "sleepChoice" in native + web, "per-profile last choice kept"

# Classic parity head entries + agreed command names.
for token in ["Context Mix: ", "Sync import: ", "Weekly recap: ",
              "Moment: Capture", "contextMixPlay", "momentCapture",
              "momentPlay", "beta10ClassicState"]:
    assert token in native, f"classic parity: {token}"
assert '"importSync\\n\\n"' in native, "classic sync uses real importSync"

# Diagnostics bridge fields native + web.
for token in ['\\"activeContext\\"', '\\"momentsCount\\"']:
    assert token in native, f"diagnostics state: {token}"
assert "state.activeContext" in web and "state.momentsCount" in web

print("Beta10 part C boundaries passed")
