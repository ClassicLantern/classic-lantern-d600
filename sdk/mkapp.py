#!/usr/bin/env python3
"""Build a Classic Lantern D600 app ("D6MR" relocatable package).

    python3 sdk/mkapp.py OUT.BIN app1.c [app2.c ...]

Needs fr30-elf-gcc / fr30-elf-objcopy / fr30-elf-objdump in PATH. The app is linked at three addresses;
the words that differ form the relocation table, and the result is checked against the third link.
Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
"""
import os, re, struct, subprocess, sys, tempfile
SDK = os.path.dirname(os.path.abspath(__file__))
CF = ['-O2', '-fno-tree-loop-distribute-patterns', '-ffreestanding', '-fno-builtin', '-nostdlib', '-Wall', '-I', SDK]
def run(*a): subprocess.run(a, check=True)
out, srcs = sys.argv[1], sys.argv[2:]
tmp = tempfile.mkdtemp()
objs = [os.path.join(tmp, 'app_crt.o')]
run('fr30-elf-as', os.path.join(SDK, 'app_crt.s'), '-o', objs[0])
for s in srcs:
    o = os.path.join(tmp, os.path.basename(s) + '.o'); run('fr30-elf-gcc', *CF, '-c', s, '-o', o); objs.append(o)
bins = {}
for base in (0x10000000, 0x20000000, 0x9E3A1E00):
    elf = os.path.join(tmp, '%x.elf' % base); b = os.path.join(tmp, '%x.bin' % base)
    run('fr30-elf-gcc', '-nostdlib', '-Wl,--defsym=MODBASE=0x%x' % base, '-Wl,--no-warn-rwx-segments', '-T', os.path.join(SDK, 'app.ld'), '-o', elf, *objs, '-lgcc')
    run('fr30-elf-objcopy', '-O', 'binary', elf, b); bins[base] = open(b, 'rb').read()
    if base == 0x9E3A1E00:   # known GCC FR30 bug: "ldi #c,rX ; addn rX,rX"
        dis = subprocess.run(['fr30-elf-objdump', '-d', elf], capture_output=True, text=True).stdout.splitlines()
        for i in range(1, len(dis)):
            m = re.search(r'addn (r\d+),\1\s*$', dis[i])
            if m and re.search(r'ldi:(8|20|32)\s+\S+,' + m.group(1) + r'\s*$', dis[i - 1]):
                sys.exit('ERROR: ldi+addn rX,rX pattern (GCC FR30 bug):\n  ' + dis[i - 1] + '\n  ' + dis[i])
a, b, c = bins[0x10000000], bins[0x20000000], bins[0x9E3A1E00]
assert len(a) == len(b) == len(c) and len(a) % 4 == 0
rel = []; i = 0
while i + 2 <= len(a):
    if a[i:i + 2] != b[i:i + 2]:
        x, = struct.unpack_from('>I', a, i); y, = struct.unpack_from('>I', b, i)
        assert y - x == 0x10000000 and a[i + 2:i + 4] == b[i + 2:i + 4], hex(i)
        rel.append(i); i += 4
    else: i += 2
img = bytearray(a); struct.pack_into('>II', img, 4, len(img), len(rel))
code = bytes(img) + b''.join(struct.pack('>I', r) for r in rel)
t = bytearray(code)
for r in rel:
    v, = struct.unpack_from('>I', t, r); struct.pack_into('>I', t, r, (v + 0x9E3A1E00 - 0x10000000) & 0xffffffff)
cc = bytearray(c); struct.pack_into('>II', cc, 4, len(img), len(rel))
assert bytes(t[:len(img)]) == bytes(cc), 'relocation check failed'
s = sum(struct.unpack('>%dI' % (len(code) // 4), code)) & 0xffffffff
open(out, 'wb').write(struct.pack('>4I', 0x44364D52, len(code), s, 0) + code)
print('%s: %d bytes, %d relocations' % (out, 16 + len(code), len(rel)))
