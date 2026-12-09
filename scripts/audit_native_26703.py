#!/usr/bin/env python3
"""Read-only 1.26.70.3 ELF/signature/ABI audit; never uploads or installs game code."""
import argparse, hashlib, json, mmap, re, struct
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("elf", type=Path)
parser.add_argument("--baseline-26661", type=Path, help="optional exact working 1.26.66.1 ELF for differential evidence")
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

    def bytes_at(rva, size):
        off = locate(rva, size)
        return None if off is None else bytes(m[off:off+size])

    def ldr64(rva, rt, rn, offset):
        w = word(rva)
        return w is not None and w & 0xffc003ff == 0xf9400000 | (rn << 5) | rt and ((w >> 10) & 0xfff) * 8 == offset

    def direct_branch(rva, target, link=False):
        w = word(rva)
        opcode = 0x94000000 if link else 0x14000000
        if w is None or w & 0xfc000000 != opcode: return False
        imm = w & 0x03ffffff
        if imm & 0x02000000: imm -= 0x04000000
        return rva + imm * 4 == target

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
    layout = {
        # The matched water query reads these fields directly from its Actor
        # receiver.  This is independent of the renderer signature.
        "water_actor_dimension_0x1e0": ldr64(0xf569210,19,20,0x1e0),
        "water_actor_state_vector_0x230": ldr64(0xf569248,8,20,0x230),
        "water_actor_aabb_0x238": ldr64(0xf569250,9,20,0x238),
        # A unique two-getter sequence and a second movement function both
        # identify the rotation component and Level pointer.
        "rotation_component_0x240": ldr64(0xf58c1c0,8,0,0x240) and ldr64(0xf58cac4,8,20,0x240),
        "actor_level_0x1f0": ldr64(0xf58cae0,0,20,0x1f0),
        "actor_dimension_0x1e0": ldr64(0xf58cb14,23,20,0x1e0),
        # A direct call site loads the Tessellator pointer from context + b0
        # and immediately calls the independently verified Begin function.
        "render_context_tessellator_0xb0": ldr64(0x8d1daf4,26,25,0xb0) and direct_branch(0x8d1db08,bindings[2][0],True),
        "elytra_wrapper": bytes_at(0xf2ae3a0,8) == bytes.fromhex("01 04 80 52 79 EA 0A 14") and direct_branch(0xf2ae3a4,0xf568d88),
        "on_ground_ecs_query": bytes_at(0xface91c,16) == bytes.fromhex("09 04 40 F9 0A 14 8F 52 0A 52 B8 72 2B A1 43 A9"),
        "water_query": bytes_at(0xf5691e4,24) == bytes.fromhex("FF 43 01 D1 FD 7B 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 83 00 91 56 D0 3B D5"),
        "block_source_solid_slot_0x1c0": bytes_at(0xfca1bf8,24) == bytes.fromhex("09 00 40 F9 23 08 40 B9 28 08 40 29 24 E1 40 F9 E1 03 08 2A 80 00 1F D6"),
        "native_camera_forward_up": bytes_at(0xad75088,40) == bytes.fromhex("75 82 11 BD 72 16 43 FD 10 2A 33 1E 76 86 11 BD 31 2A 34 1E 77 8A 11 BD 67 8E 11 BD 70 92 11 BD D0 08 25 1E 71 96 11 BD"),
    }
    digest = hashlib.sha256(m).hexdigest()
    static_ok = (complete and digest == expected_sha and build_id == expected_build and
                 all(x["matches"] and x["hits_in_executable"] == [x["rva"]] for x in found) and
                 material is not None and material["readable_load"] and all(abi.values()) and all(layout.values()))
    return {
        "bytes": n, "minimum_required_by_elf": required, "complete_exact_size": complete,
        "elf": {"class": 64, "endianness": "little", "type": "ET_DYN", "machine": "AArch64",
                "program_headers": phnum, "section_headers": shnum,
                "load_segments": [{"rva":hex(h[3]),"file_offset":hex(h[2]),"file_size":h[5],"memory_size":h[6],"flags":h[1]} for h in loads],
                "executable_segments": [{"rva":hex(h[3]),"file_offset":hex(h[2]),"size":h[5]} for h in executable]},
        "sha256": digest, "expected_sha256": expected_sha,
        "build_id": build_id, "expected_build_id": expected_build,
        "bindings": found, "material_candidate": material, "verified_calling_conventions": abi,
        "verified_object_layouts_and_queries": layout, "unresolved_native_layouts": [],
        "runtime_validation_required": ["Android hook installation", "live Actor/RenderContext pointer lifetime", "in-game camera perspectives", "Elytra/water/terrain behavior"],
        "static_checks_pass": static_ok, "native_abi_verified": static_ok, "hook_ready": static_ok,
    }

def compare_baseline(path):
    expected = "3c24bf3a20471be41449f1e5cd9354c657995468e412d1631d9828b3f3824892"
    with path.open("rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as m:
        if m[:7] != b"\x7fELF\x02\x01\x01": raise ValueError("1.26.66.1 baseline is not ELF64 little-endian")
        phoff = struct.unpack_from("<Q",m,32)[0]
        phsize,phnum=struct.unpack_from("<HH",m,54)[:2]
        loads=[struct.unpack_from("<IIQQQQQQ",m,phoff+i*phsize) for i in range(phnum)]
        def at(rva,n):
            for h in loads:
                if h[0]==1 and h[3]<=rva and rva+n<=h[3]+h[5]:
                    off=h[2]+rva-h[3];return bytes(m[off:off+n])
            return None
        evidence={
            "renderer_player_0x430": at(0xb7a3cec,4)==bytes.fromhex("68 1A 42 F9"),
            "camera_position_0x614": at(0xb7a3cfc,4)==bytes.fromhex("09 15 46 BD"),
            "state_vector_0x228": at(0xfd8dbcc,4)==bytes.fromhex("88 16 41 F9"),
            "rotation_component_0x238": at(0xfdb0594,12)==bytes.fromhex("08 1C 41 F9 00 05 40 BD C0 03 5F D6"),
            "level_0x1f0": at(0xfdb0eb4,4)==bytes.fromhex("80 FA 40 F9"),
            "dimension_0x1e0": at(0xfd8db94,4)==bytes.fromhex("93 F2 40 F9"),
            "elytra_wrapper": at(0xfa861f8,8)==bytes.fromhex("01 04 80 52 44 1D 0C 14"),
            "on_ground_query": at(0x101bf8e4,16)==bytes.fromhex("09 04 40 F9 0A 14 8F 52 0A 52 B8 72 2B A1 43 A9"),
            "water_query": at(0xfd8db68,20)==bytes.fromhex("FF 43 01 D1 FD 7B 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 83 00 91"),
            "solid_slot_0x1b8": at(0x10374160,24)==bytes.fromhex("09 00 40 F9 23 08 40 B9 28 08 40 29 24 DD 40 F9 E1 03 08 2A 80 00 1F D6"),
            "camera_forward_up_0x1178_0x1184": at(0xb7d02a8,40)==bytes.fromhex("75 7A 11 BD 72 12 43 FD 10 2A 33 1E 76 7E 11 BD 31 2A 34 1E 77 82 11 BD 67 86 11 BD 70 8A 11 BD D0 08 25 1E 71 8E 11 BD"),
        }
        digest=hashlib.sha256(m).hexdigest()
        return {"path":str(path),"bytes":len(m),"sha256":digest,"expected_sha256":expected,
                "verified_working_layout":evidence,"checks_pass":digest==expected and all(evidence.values())}

with args.elf.open("rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as m:
    result = audit(m)
if args.baseline_26661:
    result["baseline_26661"] = compare_baseline(args.baseline_26661)
    result["differential_checks_pass"] = result["baseline_26661"]["checks_pass"] and result["static_checks_pass"]
print(json.dumps(result, indent=2))
raise SystemExit(0 if result["static_checks_pass"] and result.get("differential_checks_pass",True) else 2)
