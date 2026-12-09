#!/usr/bin/env python3
"""Read-only 1.26.70.3 ELF/signature/ABI audit; never uploads or installs game code."""
import argparse, hashlib, json, mmap, re, struct
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("elf", type=Path)
args = parser.parse_args()
header = Path(__file__).resolve().parents[1] / "src" / "NativeCandidate26703.hpp"
source = header.read_text()
expected_build = re.search(r'buildId="([0-9a-f]+)"', source).group(1)
expected_sha = re.search(r'sha256="([0-9a-f]+)"', source).group(1)
bindings = [(int(a, 16), bytes.fromhex(b)) for a, b in re.findall(r'\{(0x[0-9a-f]+),"([0-9A-F ]+)"\}', source)]
assert len(bindings) == 7

def audit(m):
    n = len(m)
    if n < 64 or m[:7] != b"\x7fELF\x02\x01\x01":
        raise ValueError("Expected little-endian ELF64")
    elf_type, machine = struct.unpack_from("<HH", m, 16)
    if elf_type != 3 or machine != 183:
        raise ValueError("Expected an AArch64 shared object")
    phoff, shoff = struct.unpack_from("<QQ", m, 32)
    phsize, phnum, shsize, shnum, shstr = struct.unpack_from("<HHHHH", m, 54)
    if phsize < 56 or phoff + phsize * phnum > n:
        raise ValueError("Incomplete program headers")
    if shsize < 64 or shoff + shsize * shnum > n or shstr >= shnum:
        raise ValueError("Incomplete section headers")
    ph = [struct.unpack_from("<IIQQQQQQ", m, phoff + i * phsize) for i in range(phnum)]
    required = max([phoff + phsize * phnum, shoff + shsize * shnum] + [h[2] + h[5] for h in ph])
    complete = n == required and all(h[2] <= n and h[5] <= n - h[2] for h in ph)
    loads = [h for h in ph if h[0] == 1]
    executable = [h for h in loads if h[1] & 1]

    def locate(rva, length, segments=executable):
        for h in segments:
            if h[3] <= rva and rva + length <= h[3] + h[5]:
                return h[2] + rva - h[3]
        return None

    def word(rva, delta=0):
        off = locate(rva + delta, 4)
        return None if off is None else struct.unpack_from("<I", m, off)[0]

    found = []
    for rva, sig in bindings:
        off = locate(rva, len(sig)); hits = []
        for h in executable:
            start, end = h[2], h[2] + h[5]
            while start < end:
                pos = m.find(sig, start, end)
                if pos < 0: break
                hits.append(hex(h[3] + pos - h[2])); start = pos + 1
        found.append({"rva": hex(rva), "matches": off is not None and m[off:off+len(sig)] == sig,
                      "hits_in_executable": hits})

    build_id = None
    for h in ph:
        if h[0] != 4 or h[2] + h[5] > n: continue
        pos, end = h[2], h[2] + h[5]
        while pos + 12 <= end:
            namesz, descsz, typ = struct.unpack_from("<III", m, pos); pos += 12
            desc = pos + ((namesz + 3) & ~3); nxt = desc + ((descsz + 3) & ~3)
            if nxt > end: break
            if typ == 3 and m[pos:pos+namesz] == b"GNU\0": build_id = m[desc:desc+descsz].hex()
            pos = nxt

    material = None
    at = bindings[-1][0]; a, b = word(at), word(at, 4)
    if a is not None and b is not None and a & 0x9f00001f == 0x90000000 and b & 0xff8003ff == 0x91000000:
        imm = ((a >> 5) & 0x7ffff) * 4 + ((a >> 29) & 3)
        if imm & (1 << 20): imm -= 1 << 21
        target = (at & ~0xfff) + imm * 4096 + (((b >> 10) & 0xfff) << (12 if b & 0x400000 else 0)) + 32
        material = {"rva": hex(target), "readable_load": any(h[3] <= target and target + 8 <= h[3] + h[6] and h[1] & 4 for h in loads)}

    # Exact instruction assertions document what is actually proven. They do
    # not infer adjacent C++ fields or approve object lifetime/ownership.
    abi = {
        "tick_x0_preserved_as_local_player": word(bindings[0][0], 0x28) == 0xaa0003f3,
        "render_arguments_x0_x1_x2_preserved": [word(bindings[1][0], d) for d in (0x34,0x38,0x40)] == [0xaa0003f3,0xaa0203f4,0xaa0103f5],
        "renderer_player_load_0x440": word(bindings[1][0], 0x70) == 0xf9422268,
        "camera_xyz_loads_0x61c_0x620_0x624": [word(bindings[1][0], d) for d in (0x80,0x84,0x90)] == [0xbd461d09,0xbd46210a,0xbd46250b],
        "tessellator_begin_x0_w2_w3_w4": [word(bindings[2][0], d) for d in (0x24,0x2c,0x34,0x38)] == [0xaa0003f3,0x2a0403f6,0x2a0303f4,0x2a0203f5],
        "tessellator_color_x0_s0_s1_s2_s3": [word(bindings[3][0], d) for d in (0x0c,0x10,0x14,0x18)] == [0x1e240800,0x1e240821,0x1e240842,0x1e240863],
        "tessellator_vertex_x0_s0_s1_s2": word(bindings[4][0], 0x4c) == 0xaa0003fa,
        "mesh_arguments_x0_x1_x2_x3": [word(bindings[5][0], d) for d in (0x1c,0x20,0x28,0x2c,0x30)] == [0xaa0003f6,0xaa0103e0,0xaa0303f4,0xaa0203f5,0xaa0103f3],
    }
    unresolved = ["actor_rotation_component", "actor_state_vector_position", "actor_level_dimension",
                  "render_context_tessellator_ownership", "dimension_block_source", "block_source_is_solid_vtable",
                  "elytra_flag", "on_ground_flag", "water_query", "native_camera_basis"]
    digest = hashlib.sha256(m).hexdigest()
    static_ok = (complete and digest == expected_sha and build_id == expected_build and
                 all(x["matches"] and x["hits_in_executable"] == [x["rva"]] for x in found) and
                 material is not None and material["readable_load"] and all(abi.values()))
    return {
        "bytes": n, "minimum_required_by_elf": required, "complete_exact_size": complete,
        "elf": {"class": 64, "endianness": "little", "type": "ET_DYN", "machine": "AArch64",
                "program_headers": phnum, "section_headers": shnum,
                "load_segments": [{"rva":hex(h[3]),"file_offset":hex(h[2]),"file_size":h[5],"memory_size":h[6],"flags":h[1]} for h in loads],
                "executable_segments": [{"rva":hex(h[3]),"file_offset":hex(h[2]),"size":h[5]} for h in executable]},
        "sha256": digest, "expected_sha256": expected_sha,
        "build_id": build_id, "expected_build_id": expected_build,
        "bindings": found, "material_candidate": material, "verified_calling_conventions": abi,
        "unresolved_native_layouts": unresolved, "static_checks_pass": static_ok,
        "native_abi_verified": False, "hook_ready": False,
    }

with args.elf.open("rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as m:
    result = audit(m)
print(json.dumps(result, indent=2))
raise SystemExit(0 if result["static_checks_pass"] else 2)
