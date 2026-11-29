#!/usr/bin/env bash
# Read-only scan; do not use returned addresses as hooks without ABI verification.
set -euo pipefail
if [ "$#" -ne 1 ] || [ ! -f "$1" ]; then
  echo "Usage: bash scan_native.sh /path/to/libminecraftpe.so" >&2; exit 2
fi
bin="$1"
readelf=$(command -v llvm-readelf || command -v readelf || true)
if [ -z "$readelf" ]; then
  echo "Install Termux binutils (pkg install binutils) or LLVM readelf." >&2; exit 2
fi
echo '=== ELF header ==='
"$readelf" -h "$bin"
echo '=== Build ID ==='
"$readelf" -n "$bin" | grep -E 'Build ID|GNU' || true
echo '=== Candidate symbols (not verified callable) ==='
"$readelf" -Ws "$bin" | c++filt | grep -Ei 'OreUI|Hummingbird|cohtml::|createInGameRouter|createInGameSceneFromUrl|OnReadyForBindings|SceneProvider|RouterConfiguration' || true
echo '=== Candidate embedded strings (not function addresses) ==='
strings -a "$bin" | grep -Ei 'hbui|OreUI|createInGameRouter|createInGameSceneFromUrl|OnReadyForBindings|cohtml' | head -n 250 || true
