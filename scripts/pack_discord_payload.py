"""Pack the optional private Discord component into one embedded payload.

LeviLauncher Android's .levipack importer requires exactly one .so in
the archive, so the Discord dex + SDK library must not be archive
entries.  A local build embeds this payload inside liblevimusic.so;
public/CI builds embed the empty payload and report unavailable.

Format: magic(8) + dex_len(u64le) + so_len(u64le) +
sha256(dex)(32) + sha256(so)(32) + dex + so.
"""
from pathlib import Path
import hashlib
import struct
import sys

MAGIC = b"LMDISC1\0"


def pack(output, dex_path=None, so_path=None):
    dex = Path(dex_path).read_bytes() if dex_path else b""
    so = Path(so_path).read_bytes() if so_path else b""
    assert bool(dex) == bool(so), "Discord payload needs both dex and .so or neither"
    header = MAGIC + struct.pack("<QQ", len(dex), len(so))
    header += hashlib.sha256(dex).digest() + hashlib.sha256(so).digest()
    Path(output).write_bytes(header + dex + so)
    print(f"Discord payload: {len(header) + len(dex) + len(so):,} bytes "
          f"(dex {len(dex):,}, so {len(so):,})")


if __name__ == "__main__":
    if len(sys.argv) == 2:
        pack(sys.argv[1])
    elif len(sys.argv) == 4:
        pack(sys.argv[1], sys.argv[2], sys.argv[3])
    else:
        raise SystemExit("usage: pack_discord_payload.py OUTPUT [DISCORD.DEX SDK.SO]")
