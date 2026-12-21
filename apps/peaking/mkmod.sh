#!/bin/sh
# Builds the relocatable "D6MR" peaking module for the Classic Lantern loader: out/D600APP.BIN
# Needs the fr30-elf GNU toolchain (gcc + binutils) in PATH. GPL-3.0-or-later.
set -e
cd "$(dirname "$0")"
TOOLS=../../tools
CF="-O2 -fno-tree-loop-distribute-patterns -ffreestanding -fno-builtin -nostdlib -Wall"
# 1) resident part, linked at three addresses to find its relocations
fr30-elf-gcc $CF -c res.c -o res.o
fr30-elf-as res_crt.s -o res_crt.o
for B in 0x10000000 0x20000000 0x9E3A1E00; do
  fr30-elf-gcc -nostdlib -Wl,--defsym=RESBASE=$B -Wl,--no-warn-rwx-segments -T res.ld -o res_$B.elf res_crt.o res.o -lgcc
  fr30-elf-objcopy -O binary -j .text -j .data res_$B.elf res_$B.bin
done
TOTAL=$(( 0x$(fr30-elf-nm res_0x10000000.elf | awk '/ _res_end$/{print $1}') - 0x10000000 ))
python3 $TOOLS/relgen.py res_0x10000000.bin res_0x20000000.bin $TOTAL res_img.h
# 2) relocatable installer, linked at three addresses
fr30-elf-gcc $CF -c inst.c -o inst.o
fr30-elf-as inst_crt.s -o inst_crt.o
for B in 0x10000000 0x20000000 0x9E3A1E00; do
  fr30-elf-gcc -nostdlib -Wl,--defsym=MODBASE=$B -Wl,--no-warn-rwx-segments -T inst.ld -o inst_$B.elf inst_crt.o inst.o -lgcc
  fr30-elf-objcopy -O binary inst_$B.elf inst_$B.bin
done
mkdir -p out
python3 - <<'PY'
import struct
a=open('inst_0x10000000.bin','rb').read(); b=open('inst_0x20000000.bin','rb').read(); c=open('inst_0x9E3A1E00.bin','rb').read()
assert len(a)==len(b)==len(c) and len(a)%4==0, (len(a),len(b),len(c))
rel=[]; i=0
while i+2<=len(a):
    if a[i:i+2]!=b[i:i+2]:
        x,=struct.unpack_from('>I',a,i); y,=struct.unpack_from('>I',b,i)
        assert y-x==0x10000000 and a[i+2:i+4]==b[i+2:i+4], hex(i)
        rel.append(i); i+=4
    else: i+=2
img=bytearray(a)
tab=b''.join(struct.pack('>I',r) for r in rel)
struct.pack_into('>II',img,4,len(img),len(rel))
code=bytes(img)+tab
# check: relocating to 0x9E3A1E00 (like inst_crt.s does) must give the image linked there
t=bytearray(code); d=0x9E3A1E00-0x10000000
for r in rel:
    v,=struct.unpack_from('>I',t,r); struct.pack_into('>I',t,r,(v+d)&0xffffffff)
cc=bytearray(c); struct.pack_into('>II',cc,4,len(img),len(rel))
assert bytes(t[:len(img)])==bytes(cc), 'relocation check failed'
s=sum(struct.unpack('>%dI'%(len(code)//4),code))&0xffffffff
open('out/D600APP.BIN','wb').write(struct.pack('>4I',0x44364D52,len(code),s,0)+code)
print('D600APP.BIN',16+len(code),'bytes;',len(rel),'relocations; relocation check: ok')
PY
for E in res_0x9E3A1E00.elf inst_0x9E3A1E00.elf; do
fr30-elf-objdump -d $E | python3 -c '
import re,sys
t=sys.stdin.read().splitlines(); bad=[]
for i in range(1,len(t)):
    m=re.search(r"addn (r\d+),\1\s*$",t[i])
    if m and re.search(r"ldi:(8|20|32)\s+\S+,"+m.group(1)+r"\s*$",t[i-1]): bad.append(t[i-1].strip()+" | "+t[i].strip())
if bad:
    print("ERROR: ldi+addn rX,rX pattern (GCC FR30 bug, see docs):"); [print("  ",b) for b in bad]; sys.exit(1)
print("ldi+addn check: ok")'
done
printf "2" > out/PEAKING.TXT
sha256sum out/D600APP.BIN 2>/dev/null || true
