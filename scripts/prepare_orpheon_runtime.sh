#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PIN=773dcc7be06f254ac7e6291f643f1e5a51946f0e
DEST="$ROOT/companion/orpheon-runtime/upstream"
if [[ -f "$DEST/.revision" && "$(cat "$DEST/.revision")" == "$PIN" ]]; then exit 0; fi
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
git init -q "$TMP/repo"
git -C "$TMP/repo" remote add origin https://github.com/kota-zo/Orpheon.git
git -C "$TMP/repo" -c protocol.version=2 fetch --depth=1 --filter=blob:none origin "$PIN"
test "$(git -C "$TMP/repo" rev-parse FETCH_HEAD)" = "$PIN"
git -C "$TMP/repo" checkout -q --detach FETCH_HEAD
mkdir -p "$DEST"
cp -R "$TMP/repo/base/extensions/src/main" "$DEST/extensions"
cp -R "$TMP/repo/base/api/src/main" "$DEST/api"
cp "$TMP/repo/LICENSE" "$DEST/LICENSE"
# OkHttp 4.x has a nullable body; the pinned upstream builds with 5.x.
python3 - "$DEST" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1])/"extensions/kotlin/app/myspoti/extensions/Host.kt"
s=p.read_text()
s=s.replace("r.body.source()", '(r.body ?: throw java.io.IOException("Empty response")).source()')
p.write_text(s)
# This host accepts direct streams and DASH, but not the optional native attestation/auth UI.
PY
printf '%s\n' "$PIN" > "$DEST/.revision"
