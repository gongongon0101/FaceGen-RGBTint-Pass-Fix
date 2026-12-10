"""Static check of the 0.3.3 UpdatePlayerTints guard against an unpacked SkyrimSE.exe.

Usage: py -3.12 -I check-tint-guard.py <SkyrimSE.exe> <versionlib.bin> <id>
Replicates TintGuard::fingerprint and TintGuard::instructionLength from TintPassFix.cpp.
This is a static check of the guard's install conditions, not a game execution test.
"""
import struct, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import addrlib


def file_offset(d, rva):
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    n = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    for i in range(n):
        s = pe + 24 + opt + i * 40
        size, va = struct.unpack_from('<II', d, s + 8)
        raw = struct.unpack_from('<I', d, s + 20)[0]
        if va <= rva < va + size:
            return rva - va + raw
    raise SystemExit('RVA outside sections')


def length(p):
    if 0x53 <= p[0] <= 0x57 and p[0] != 0x54: return 1
    if p[0] == 0x40 and 0x53 <= p[1] <= 0x57 and p[1] != 0x54: return 2
    if p[0] == 0x41 and 0x54 <= p[1] <= 0x57: return 2
    if p[0] == 0x48 and p[1] == 0x83 and p[2] == 0xEC: return 4
    if p[0] == 0x48 and p[1] == 0x81 and p[2] == 0xEC: return 7
    if (p[0], p[1], p[2]) in ((0x48, 0x8B, 0xC4), (0x4C, 0x8B, 0xDC)): return 3
    if p[0] == 0x48 and p[1] == 0x89 and (p[2] & 0xC7) == 0x44 and p[3] == 0x24: return 5
    if p[0] == 0x48 and p[1] == 0x89 and (p[2] & 0xC7) == 0x40: return 4
    return 0


def fingerprint(c):
    for i in range(0x200):
        p = c[i:i + 7]
        if p[0] == 0x48 and p[1] == 0x89 and (p[2] & 0xF8) == 0x80 and p[2] != 0x84 and p[3:7] == b'\xA0\0\0\0':
            for j in range(i + 7, i + 0x40):
                if c[j:j + 3] == b'\xF0\x0F\xC1':
                    return i, j
    return None


exe, db, ident = sys.argv[1], sys.argv[2], int(sys.argv[3])
ver, table = addrlib.load(db)
rva = table[ident]
d = open(exe, 'rb').read()
o = file_offset(d, rva)
code = d[o:o + 0x260]
fp = fingerprint(code)
if not fp:
    raise SystemExit(f'FAIL: fingerprint not found at RVA 0x{rva:X}')
n = 0
while n < 5:
    k = length(code[n:])
    if not k:
        raise SystemExit(f'FAIL: prologue byte {code[n]:02X} at +{n}')
    n += k
print(f"runtime={'.'.join(map(str, ver))} id={ident} rva=0x{rva:X}")
print(f"prologue={code[:n].hex(' ')} copied={n}")
print(f"store [reg+0xA0] at +0x{fp[0]:X}: {code[fp[0]:fp[0]+7].hex(' ')}; lock xadd at +0x{fp[1]:X}")
print('PASS: guard would install (fingerprint + relocatable prologue). Static check only; game execution not tested.')
