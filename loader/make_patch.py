#!/usr/bin/env python3
"""Developer tool: rebuilds the firmware patch from source.

    python3 make_patch.py D600_0104.bin XORTABS_DIR [out.json]

Needs the official D600_0104.bin and a file XORTABS_DIR/xortabs.py defining T = [table1, table2, table3]
(three lists of 256 bytes): the XOR tables of the Nikon firmware cipher published by the NikonHacker
project (see its "firmware decode" tools). They are not included here.
Run build.sh first. Writes the patched firmware next to the JSON and the patch file used by cl_patch.py.
Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
"""
import sys, os, struct, hashlib, json
here = os.path.dirname(os.path.abspath(__file__))
src, tabdir = sys.argv[1], sys.argv[2]
outj = sys.argv[3] if len(sys.argv) > 3 else os.path.join(here, '..', 'patcher', 'd600_c104_loader_v1.json')
sys.path.insert(0, tabdir)
from xortabs import T

BASE = 0x40000
V0_HOOK, V0_STUB, V0_ORIG = 0x003CBCB8, 0x00531AE0, bytes.fromhex('170817810F89C040')
V1_STUB = 0x00531C00
SITES = [0x001124D8, 0x00112E48, 0x00114A1A]          # button task: stores of the button map
SITE_ORIG = bytes.fromhex('9F8C9E3D280C14C4')         # LDI:32 #0x9E3D280C,R12 ; ST R4,@R12
OFFICIAL_SHA = '61a75874490076b7d893f7cd0c936e8a50d7352613029c975582e389910953af'

def xor(b):
    t1, t2, t3 = T
    return bytes(x ^ t1[i & 0xff] ^ t2[(i >> 8) & 0xff] ^ t3[(i >> 16) & 0xff] for i, x in enumerate(b))
def crc(b):
    r = 0
    for x in b:
        r ^= x << 8
        for _ in range(8):
            r = ((r << 1) ^ 0x1021) if r & 0x8000 else r << 1
            r &= 0xffff
    return r

raw = open(src, 'rb').read()
assert hashlib.sha256(raw).hexdigest() == OFFICIAL_SHA, 'not the official D600_0104.bin'
pkg = bytearray(xor(raw)); orig = bytes(pkg)
n = struct.unpack('>I', pkg[0x20:0x24])[0]
blocks = [struct.unpack('>II', pkg[0x30 + 32 * k + 16:0x30 + 32 * k + 24]) for k in range(n)]
for off, ln in blocks:
    assert crc(pkg[off:off + ln - 2]) == struct.unpack('>H', pkg[off + ln - 2:off + ln])[0], 'bad CRC: wrong tables?'
boff = blocks[1][0]
def B(a): return boff + (a - BASE)
v0 = open(os.path.join(here, 'build', 'stub_v0.bin'), 'rb').read()
v1 = open(os.path.join(here, 'build', 'keyhook.bin'), 'rb').read()
assert bytes(pkg[B(V0_HOOK):B(V0_HOOK) + 8]) == V0_ORIG
assert all(x == 0xFF for x in orig[B(V0_STUB) - 4:B(V1_STUB) + len(v1) + 256]), 'free area is not empty'
pkg[B(V0_STUB):B(V0_STUB) + len(v0)] = v0
pkg[B(V0_HOOK):B(V0_HOOK) + 8] = b'\x9f\x8c' + struct.pack('>I', V0_STUB) + b'\x97\x0c'      # LDI:32 #stub,R12 ; JMP @R12
pkg[B(V1_STUB):B(V1_STUB) + len(v1)] = v1
for s in SITES:
    assert bytes(pkg[B(s):B(s) + 8]) == SITE_ORIG, hex(s)
    pkg[B(s):B(s) + 8] = b'\x9f\x8c' + struct.pack('>I', V1_STUB) + b'\x97\x1c'           # LDI:32 #stub,R12 ; CALL @R12
for off, ln in blocks:
    c = crc(pkg[off:off + ln - 2]); pkg[off + ln - 2] = c >> 8; pkg[off + ln - 1] = c & 0xff
enc = xor(bytes(pkg))
runs = []
for i in range(len(raw)):
    if raw[i] != enc[i]:
        if runs and i == runs[-1][0] + len(runs[-1][1]): s, b = runs[-1]; runs[-1] = (s, b + enc[i:i + 1])
        else: runs.append((i, enc[i:i + 1]))
patch = {"format": "classic-lantern-patch-1", "camera": "Nikon D600", "firmware": "C 1.04 (D600_0104.bin)",
         "name": "Classic Lantern loader v1 (zoom-out button long press)",
         "input": {"size": len(raw), "sha256": OFFICIAL_SHA},
         "output": {"size": len(enc), "sha256": hashlib.sha256(enc).hexdigest()},
         "note": "Offsets and bytes refer to the encrypted update file as distributed by Nikon. Only new bytes are stored; no Nikon code is included.",
         "changes": [{"offset": s, "bytes": b.hex()} for s, b in runs]}
json.dump(patch, open(outj, 'w'), indent=1)
print('changed bytes:', sum(len(b) for _, b in runs), 'output SHA-256:', patch['output']['sha256'])
