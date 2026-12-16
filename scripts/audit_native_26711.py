#!/usr/bin/env python3
"""Audit the exact Android 26.71.1 ELF before enabling its native profile."""
import argparse
import hashlib
import mmap
from pathlib import Path
import re
import struct

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("elf", type=Path)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
header = (root / "src/NativeCandidate26711.hpp").read_text()
camera = (root / "src/LyraCinematic.cpp").read_text()
expected_sha = re.search(r'sha256="([0-9a-f]+)"', header).group(1)
expected_id = bytes.fromhex(re.search(r'buildId="([0-9a-f]+)"', header).group(1))

with args.elf.open("rb") as f:
    assert hashlib.file_digest(f, "sha256").hexdigest() == expected_sha
    with mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
        assert data[:6] == b"\x7fELF\x02\x01"
        assert struct.unpack_from("<H", data, 18)[0] == 183
        phoff = struct.unpack_from("<Q", data, 32)[0]
        entsize, count = struct.unpack_from("<HH", data, 54)
        ph = [struct.unpack_from("<IIQQQQQQ", data, phoff + i * entsize) for i in range(count)]
        loads = [h for h in ph if h[0] == 1]
        assert any(expected_id in data[h[2]:h[2] + h[5]] for h in ph if h[0] == 4)

        def read(rva, size):
            for _, flags, offset, vaddr, _, filesz, _, _ in loads:
                if flags & 5 == 5 and vaddr <= rva and rva + size <= vaddr + filesz:
                    start = offset + rva - vaddr
                    return data[start:start + size]
            raise AssertionError(f"Address outside executable ELF: {rva:#x}")

        def check(rva, signature):
            expected = bytes.fromhex(signature)
            assert read(rva, len(expected)) == expected, hex(rva)

        def word(rva):
            return struct.unpack("<I", read(rva, 4))[0]

        def branch(rva, target):
            insn = word(rva)
            assert insn & 0x7c000000 == 0x14000000
            displacement = ((insn & 0x3ffffff) ^ 0x2000000) - 0x2000000
            assert rva + displacement * 4 == target, hex(rva)

        fingerprints = re.findall(r'\{(0x[0-9a-f]+),"([0-9A-F ]+)"\}', header)
        for rva, signature in fingerprints:
            check(int(rva, 16), signature)
        assert len(fingerprints) == 27
        for rva, target in (
            (0x8d431c8, 0xa1ed7d0), (0xa1e0a24, 0xa1e0870),
            (0xda03308, 0x1364d67c), (0xda04500, 0x137dc1b0),
            (0xf2d45d4, 0xf58efdc), (0x92ace30, 0xad9a6c8),
            (0xad9a804, 0x8f801c0), (0xad9aa70, 0x8f801c0),
        ):
            branch(rva, target)

        location = 0x902bccc
        first, second = word(location), word(location + 4)
        assert first & 0x9f00001f == 0x90000000 and second & 0xff8003ff == 0x91000000
        imm = (((first >> 5) & 0x7ffff) * 4 + ((first >> 29) & 3))
        imm = (imm ^ 0x100000) - 0x100000
        group = (location & ~0xfff) + imm * 4096 + (((second >> 10) & 0xfff) << (12 if second & 0x400000 else 0)) + 32
        assert group == 0x141bece8
        assert any(h[1] & 4 and h[3] <= group and group + 8 <= h[3] + h[6] for h in loads)

        setup, transform = 0xad9a6c8, 0x8f801c0
        for name, address in (("Setup70", setup), ("Basis70", setup + 0x47c)):
            check(address, re.search(r'\b' + name + r'="([0-9A-F ]+)"', camera).group(1))
        for base, name in ((setup, "setup"), (transform, "transform")):
            for offset, signature in re.findall(r'verify\(im,native->' + name + r'\+(0x[0-9a-f]+),"([0-9A-F ]+)"\)', camera):
                check(base + int(offset, 16), signature)
        leaf = re.search(r'verify\(im,native->transform,"([0-9A-F ]+)"\)', camera).group(1)
        assert len(bytes.fromhex(leaf)) == 488
        check(transform, leaf)
        profile = camera.split("constexpr CameraNativeProfile Camera26711{", 1)[1].split("};", 1)[0]
        caller_a, caller_b, predecessor, setup_caller = re.findall(r'"([0-9A-F ]+)"', profile)
        for location, signature in ((setup + 0x134, caller_a), (setup + 0x3a0, caller_b),
                                    (transform - 8, predecessor), (0x92ace34 - 20, setup_caller)):
            check(location, signature)
        for name, address in (("perspective", 0x7d6570c), ("hand", 0xaddf9e8)):
            check(address, re.search(r'installExact\(native->' + name + r',"([0-9A-F ]+)"', camera).group(1))
print("26.71.1 ELF identity, renderer, material, flight and cinematic fingerprints verified")
