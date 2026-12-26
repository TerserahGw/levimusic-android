import json
import re
from pathlib import Path

root = Path(__file__).resolve().parents[1]

version = (root / "VERSION").read_text().strip()
assert re.fullmatch(r"\d+\.\d+\.\d+", version), f"VERSION is not semver: {version!r}"

manifest = json.loads((root / "manifest.json").read_text())
levimod = json.loads((root / "levimod.json").read_text())
levimc = (root / "metadata/levimc.toml").read_text()
levimc_version = re.search(r'^version\s*=\s*"([^"]+)"', levimc, re.M).group(1)

channel = (root / "RELEASE_CHANNEL").read_text().strip()
beta = (root / "BETA_ITERATION").read_text().strip()
assert channel in ("beta", "stable"), f"unknown RELEASE_CHANNEL {channel!r}"
if channel == "beta":
    assert beta.isdigit() and int(beta) >= 1, "beta channel needs BETA_ITERATION >= 1"
else:
    assert beta == "0", "stable channel needs BETA_ITERATION 0"

# Beta version format: zero-padded 3-digit iteration appended to the
# patch component (1.9.9 Beta11 -> 1.9.9011, 1.9.12 Beta1 -> 1.9.12001).
# manifest.json/levimod.json carry that beta version; stable carries
# plain VERSION. metadata/levimc.toml always stays at VERSION: it is
# the distribution/stable sync identity and its v{{version}} URLs must
# keep resolving to the stable release during beta.
display_version = version + beta.zfill(3) if channel == "beta" else version
declared = {
    "manifest.json": manifest["version"],
    "levimod.json": levimod["version"],
}
for name, value in declared.items():
    assert value == display_version, \
        f"{name} declares {value}, expected {display_version}"
assert levimc_version == version, \
    f"metadata/levimc.toml declares {levimc_version}, VERSION declares {version} (stable sync)"

labels = levimod["release_assets"]["labels"]
assert labels, "levimod.json release asset labels must not be empty"
for asset in labels:
    assert display_version in asset, \
        f"release asset {asset!r} does not contain {display_version}"

print(f"Release metadata consistent at {display_version} ({channel} {beta}, levimc sync {version})")
