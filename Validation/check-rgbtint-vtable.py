"""Check that AE ID 254751 is the BSLightingShaderMaterialFacegenTint vftable in an unpacked SkyrimSE.exe.

Usage: py -3.12 -I check-rgbtint-vtable.py <SkyrimSE.exe> <versionlib.bin>
Reads the MSVC RTTI complete-object locator at vtable[-1] and lists the 14 material slots.
Static check only.
"""
import struct, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import addrlib

exe, db = sys.argv[1], sys.argv[2]
ver, table = addrlib.load(db)
d = open(exe, 'rb').read()
pe = struct.unpack_from('<I', d, 0x3C)[0]
n = struct.unpack_from('<H', d, pe + 6)[0]
opt = struct.unpack_from('<H', d, pe + 20)[0]
base = struct.unpack_from('<Q', d, pe + 24 + 24)[0]
secs = []
for i in range(n):
    s = pe + 24 + opt + i * 40
    name = d[s:s + 8].rstrip(b'\0').decode()
    size, va = struct.unpack_from('<II', d, s + 8)
    raw = struct.unpack_from('<I', d, s + 20)[0]
    ch = struct.unpack_from('<I', d, s + 36)[0]
    secs.append((name, va, size, raw, ch))

def off(rva):
    for name, va, size, raw, ch in secs:
        if va <= rva < va + size:
            return rva - va + raw
    raise SystemExit(f'RVA 0x{rva:X} outside sections')

def executable(rva):
    return any(va <= rva < va + size and (ch & 0x20000000) for _, va, size, _, ch in secs)

rva = table[254751]
o = off(rva)
col = struct.unpack_from('<Q', d, o - 8)[0] - base
td = struct.unpack_from('<I', d, off(col) + 12)[0]
name = d[off(td) + 16:off(td) + 80].split(b'\0')[0].decode()
print(f"runtime={'.'.join(map(str, ver))} id=254751 rva=0x{rva:X} rtti={name}")
ok = name == '.?AVBSLightingShaderMaterialFacegenTint@@'
for i in range(14):
    t = struct.unpack_from('<Q', d, o + i * 8)[0] - base
    ex = executable(t)
    ok &= ex
    print(f"  slot {i:X}: rva=0x{t:X} executable={ex}")
print('PASS' if ok else 'FAIL', '- static check only')
