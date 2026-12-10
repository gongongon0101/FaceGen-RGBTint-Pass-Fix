import struct, sys

def load(path):
    d = open(path, 'rb').read()
    p = 0
    def rd(fmt):
        nonlocal p
        v = struct.unpack_from(fmt, d, p); p += struct.calcsize(fmt); return v[0] if len(v) == 1 else v
    fmt = rd('<i')
    ver = rd('<4i')
    if fmt == 5:
        p += 64
        ptr = rd('<i'); rd('<i'); cnt = rd('<i')
        out = {}
        for i in range(cnt):
            out[i] = rd('<I')
        return ver, out
    nl = rd('<i'); p += nl
    ptr = rd('<i'); cnt = rd('<i')
    out = {}
    pid = po = 0
    def dec(t, prev):
        nonlocal p
        if t == 0: return rd('<Q')
        if t == 1: return prev + 1
        if t == 2: return prev + rd('<B')
        if t == 3: return prev - rd('<B')
        if t == 4: return prev + rd('<H')
        if t == 5: return prev - rd('<H')
        if t == 6: return rd('<H')
        if t == 7: return rd('<I')
        raise ValueError(t)
    for _ in range(cnt):
        t = rd('<B')
        i = dec(t & 15, pid)
        sc = (t & 128) != 0
        o = dec((t >> 4) & 7, po // 8 if sc else po)
        if sc: o *= 8
        out[i] = o
        pid, po = i, o
    return ver, out

if __name__ == '__main__':
    mode = sys.argv[1]
    ver, m = load(sys.argv[2])
    if mode == 'id':
        for a in sys.argv[3:]:
            i = int(a); print(f"{'.'.join(map(str,ver))} ID {i} RVA 0x{m.get(i,0):X}")
    elif mode == 'rva':
        inv = {v: k for k, v in m.items()}
        for a in sys.argv[3:]:
            r = int(a, 16); print(f"RVA 0x{r:X} -> ID {inv.get(r)}")
