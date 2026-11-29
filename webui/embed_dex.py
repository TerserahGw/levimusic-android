"""Embed the trusted build-time DEX into the native mod, not a runtime file."""
from pathlib import Path
import sys
source, target = map(Path, sys.argv[1:])
data = source.read_bytes()
assert data.startswith(b"dex\n") and 112 <= len(data) <= 8 * 1024 * 1024, "Invalid WebUI DEX"
target.parent.mkdir(parents=True, exist_ok=True)
rows = [",".join(f"0x{b:02x}" for b in data[i:i+24]) for i in range(0, len(data), 24)]
target.write_text("#pragma once\nnamespace lm_webui {\nalignas(8) inline constexpr unsigned char dex[] = {\n" + ",\n".join(rows) + "\n};\n}\n", encoding="ascii")
