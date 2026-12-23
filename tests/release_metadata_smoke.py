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

declared = {
    "manifest.json": manifest["version"],
    "levimod.json": levimod["version"],
    "metadata/levimc.toml": levimc_version,
}
for name, value in declared.items():
    assert value == version, f"{name} declares {value}, VERSION declares {version}"

labels = levimod["release_assets"]["labels"]
assert labels, "levimod.json release asset labels must not be empty"
for asset in labels:
    assert version in asset, f"release asset {asset!r} does not contain {version}"

channel = (root / "RELEASE_CHANNEL").read_text().strip()
beta = (root / "BETA_ITERATION").read_text().strip()
assert channel in ("beta", "stable"), f"unknown RELEASE_CHANNEL {channel!r}"
if channel == "beta":
    assert beta.isdigit() and int(beta) >= 1, "beta channel needs BETA_ITERATION >= 1"
else:
    assert beta == "0", "stable channel needs BETA_ITERATION 0"

print(f"Release metadata consistent at {version} ({channel} {beta})")
