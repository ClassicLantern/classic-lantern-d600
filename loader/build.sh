#!/bin/sh
# Builds the two loader stubs that go into the firmware patch (needs the fr30-elf GNU toolchain in PATH).
set -e
cd "$(dirname "$0")"; mkdir -p build
CF="-O2 -fno-tree-loop-distribute-patterns -ffreestanding -fno-builtin -nostdlib -Wall"
fr30-elf-as stub_v0.s -o build/stub_v0.o
fr30-elf-ld -Ttext=0x00531AE0 -o build/stub_v0.elf build/stub_v0.o
fr30-elf-objcopy -O binary build/stub_v0.elf build/stub_v0.bin
fr30-elf-gcc $CF -c keyhook.c -o build/keyhook.o
fr30-elf-as keyhook_crt.s -o build/keyhook_crt.o
fr30-elf-gcc -nostdlib -Wl,--no-warn-rwx-segments -T keyhook.ld -o build/keyhook.elf build/keyhook_crt.o build/keyhook.o
fr30-elf-objcopy -O binary build/keyhook.elf build/keyhook.bin
ls -l build/stub_v0.bin build/keyhook.bin
