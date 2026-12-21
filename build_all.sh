#!/bin/sh
# Builds the loader stubs and all apps, and refreshes the ready-to-copy card/ folder.
# Needs the fr30-elf toolchain (gcc + binutils) and Python 3 in PATH.
set -e
cd "$(dirname "$0")"
loader/build.sh
apps/peaking/mkmod.sh
python3 sdk/mkapp.py apps/hello/HELLO.BIN apps/hello/hello.c
python3 sdk/mkapp.py apps/launcher/LAUNCHER.BIN apps/launcher/launcher.c
mkdir -p card/D600MOD
cp apps/launcher/LAUNCHER.BIN   card/D600MOD/D600APP.BIN
rm -rf card/D600MOD/APPS card/D600MOD/APPS.TXT card/D600MOD/PEAKING.TXT card/APPS; mkdir -p card/APPS/PEAKING
cp apps/peaking/out/D600APP.BIN card/APPS/PEAKING/PEAKING.BIN
cp apps/peaking/PEAKING.TXT     card/APPS/PEAKING/PEAKING.TXT
# hello is an example: not installed by default
rm -f card/SHA256SUMS.txt
( cd card && find D600MOD APPS -type f | sort | xargs sha256sum ) > /tmp/cl_sums.txt && mv /tmp/cl_sums.txt card/SHA256SUMS.txt
cat card/SHA256SUMS.txt
