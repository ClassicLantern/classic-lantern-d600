# Writing apps for Classic Lantern D600

An app is a small program, written in C (or FR assembly), that the Classic Lantern loader reads
from the card and runs inside the camera. This page explains the contract between the loader and
an app. Start from the example in [apps/hello/hello.c](../apps/hello/hello.c).

Everything here is for the Nikon D600 with firmware **C 1.04** only. Firmware addresses are
different in any other version.

## Toolchain

- GNU binutils and GCC for the `fr30-elf` target (tested with binutils 2.42 and GCC 14.2),
  with `fr30-elf-gcc`, `fr30-elf-as`, `fr30-elf-objcopy` and `fr30-elf-objdump` in `PATH`.
- Python 3.

Build an app:

```
python3 sdk/mkapp.py D600APP.BIN apps/hello/hello.c
```

Put it on the card as `APPS/MYAPP/MYAPP.BIN` (folder and program with the same name, 1–8 letters,
digits, `_` or `-`), together with any files of its own. The launcher loads every app in `APPS`
with exactly the same contract as the Classic Lantern loader, so an app also works on its own as
`D600MOD/D600APP.BIN`. `./build_all.sh` rebuilds everything and refreshes the `card` folder.

## When and where an app runs

1. The user holds the zoom-out (ISO) button alone for 2–60 seconds and releases it.
2. The loader (in the patched firmware) reads `A:\D600MOD\D600APP.BIN`, allocates memory for it,
   checks it, flushes the caches and calls the app's entry code. Normally that file is the
   launcher, which does the same for each app in the `APPS` folder.
3. The entry code in `sdk/app_crt.s` relocates the app to wherever it was loaded and calls

   ```c
   int app_main(u32 package_address, u32 *callback_slot, const cl_ctx *ctx);
   ```

   `cl_app_dir(ctx)` returns the app's folder (for example `"A:\APPS\MYAPP"`) when it was loaded
   by the launcher, or 0 when it was loaded directly. Use it to find the app's own files.

4. If the app registered a long-press handler, every later long press calls

   ```c
   void app_on_long_press(u32 event);   /* event = 1 */
   ```

   and the card is not read again (with the launcher, every app that registered one is called in
   order). If it did not, later long presses do nothing for that app until power-off.

Both run **in the camera's button task** (µITRON task 0x33, 8 KB stack). While your code runs,
the camera does not process buttons. Return within a second or so. Card access and short sleeps
(`cl_dly_tsk`) are fine; endless loops are not.

## Memory

- The memory that holds the app is **never freed** until power-off. Code and global variables
  stay valid after `app_main` returns, so the app can stay resident: keep state in globals and
  register a long-press handler.
- Global variables start at zero (`.bss` is stored in the file as zeros).
- More memory: `cl_malloc(size)` (firmware pool 1). It returns 0 if there is not enough; large
  blocks (hundreds of KB) are usually refused.
- Maximum app size: 256 KB.

## Running code at other times

To run code in other parts of the camera (for example on every Live View image), an app has to
hook the firmware itself, as the focus peaking app does:

- it wraps entries of the TftTask handler table (RAM 0x9E51AE84) to process each Live View frame
  before it is shown;
- it replaces the frame interrupt entry 0x65 in the RAM interrupt table (0x9E51AB20) to count
  frames.

Code that runs there must be short, must not call blocking OS functions and must preserve the
registers the firmware expects. Read [apps/peaking](../apps/peaking) and
[TECHNICAL.md](TECHNICAL.md) before trying this.

## SDK (sdk/)

| File | What it is |
|---|---|
| `d600.h` | Firmware functions and addresses: card files and folders (`CF_*`), `cl_malloc`, millisecond clock, button map, long-press registration, launcher context. |
| `app_crt.s` | Entry code (self-relocation), long-press trampoline, `cl_dly_tsk`, `flush_caches`. |
| `app.ld` | Linker script. |
| `mkapp.py` | Builds the package: links at three addresses, builds and checks the relocation table, writes the header. |

Card paths need a drive letter and 8.3 names: `A:\LOGS\HELLO.TXT` (`A:` is slot 1).
Write logs to `A:\LOGS`, and keep your app's other files in its own folder.

## Package format ("D6MR")

16-byte header, big endian: magic `0x44364D52`, code length, 32-bit word sum of the code, 0.
The code starts with `bra; nop; .long table_offset; .long table_count`, followed by the app and
then the relocation table (offsets of 32-bit words that hold addresses). The loader only accepts
this format from `D600MOD`.

## Testing

`tests/AppTest.java` runs any app through the real loader on the NikonHacker FR emulator,
simulating the card and the OS calls:

```
java -Droot=. AppTest D600APP.BIN "text expected after the first press" "after the second"
```

Test on the emulator first, then on a camera.

## Known compiler issue

GCC 14 for FR30 sometimes emits `ldi #off,rX ; addn rX,rX` when adding a large offset to a
pointer held in the same register, which is wrong. `mkapp.py` stops the build if this happens.
Keep large arrays outside structs.
