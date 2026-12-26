from pathlib import Path

root = Path(__file__).resolve().parents[1]
java = (root / "standalone_browser/src/com/reaaurelis/levimusic/standalone/MusicPanel.java").read_text()
gradle = (root / "embedded_engine/build.gradle").read_text()
native = (root / "src/LeviMusic.cpp").read_text()

assert "NewPipeExtractor:v0.27.2" in gradle
assert "NewPipeExtractor:v0.27.1" not in gradle
assert 'studioStatus' in native  # dormant compatibility state; Modern UI never requests it
for boundary in (
    "setConnectTimeout(3000)",
    "setReadTimeout(4000)",
    "setInstanceFollowRedirects(false)",
    "total>262144",
    "UPDATE_TTL=TimeUnit.HOURS.toMillis(6)",
    "if(compareVersions(latest,installed)<=0)return",
):
    assert boundary in java, boundary
assert "http://" not in java[java.index("private static String queryUpdate"):]
# Beta12: beta-format decode so stable outranks beta
for token in ("patch>=1000", "stage=patch%1000", "patch/=1000"):
    assert token in java, token
print("NewPipe pin and update checker network/version boundaries passed")
