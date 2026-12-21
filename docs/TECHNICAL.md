# Classic Lantern D600: technical notes

How the firmware modification and its loader work. For writing apps see [APPS.md](APPS.md).

Firmware C 1.04. The B firmware runs on a Fujitsu FR80 core from NOR flash. The OS is µITRON 3.0
(REALOS); system calls are `INT #0x40` with the function code in R12. Addresses below are CPU
addresses in the B image (base 0x40000) unless noted.

## Firmware patch (951 bytes)

| Address | Change |
|---|---|
| 0x1124D8, 0x112E48, 0x114A1A | `LDI:32 #0x9E3D280C,R12 ; ST R4,@R12` → `LDI:32 #0x531C00,R12 ; CALL @R12` |
| 0x3CBCB8 | "Load settings" routine → `LDI:32 #0x531AE0,R12 ; JMP @R12` (loader v0, diagnostic entry) |
| 0x531AE0–0x531BEB | loader v0 (`loader/stub_v0.s`) |
| 0x531C00–0x531EA3 | loader v1 (`loader/keyhook_crt.s`, `loader/keyhook.c`) |
| end of block B | CRC-16 (CCITT) of block B |

The area 0x531ADC–0x536F84 is erased flash (0xFF) with no references. Block A is unchanged.
`loader/make_patch.py` rebuilds the patch from source; it needs the NikonHacker XOR tables,
which are not included here.

## Loader v1: long press of the zoom-out button

- The button task is task 0x33 (entry 0x112112, priority 20, 8 KB stack). Task table at 0xD393C,
  records of 0x1C bytes: +0 TCB, +4 id/priority, +0xC attributes, +0x10 entry, +0x14 stack, +0x18 exinf.
- The button map 0x9E3D280C (bit 0x04000000 = zoom-out/ISO) is written only by this task, at the
  three sites above, right after calling 0x1169DC (which is also called from another task, so the
  hook is on the stores, not on the function).
- The task's main function (0x112112–0x1150B1) never returns and never changes R14 after its
  `ENTER`. The R8–R11 values it saves at the top of the stack are never read again, so the loader
  keeps its state there, addressed through R14: +8 signature "LUPA", +0xC press time, +0x10 flags,
  +0x14 callback.
- `key_hook` does the original store first, saves every register except R12 (and MDH/MDL), and
  calls `key_hook_c`. That only acts if R14 is inside the task's stack, and only when the map is
  exactly 0x04000000 for 2–60 s and then released. Another button cancels.
- First long press: loads the app `A:\D600MOD\D600APP.BIN` ("D6MR" package, up to 256 KB) into memory
  from `movie_malloc` (0x695C0, pool 1), checks size, header and word sum, flushes the caches and
  calls `code(package, &callback_slot)`. At most 3 attempts that allocate memory per power-on.
- Later long presses: if the module registered a callback preceded by the word "D6CB", it is
  called with R4 = 1; no card access.
- Millisecond clock: 0x68003940. File functions: CF_stat 0x16E4C0, CF_open 0x16E214, CF_read
  0x16E2B0, CF_close 0x16E24C, CF_create 0x16E424, CF_write 0x16E30E, CF_mkdir 0x16E564.

## App format "D6MR"

16-byte header (big endian): magic 0x44364D52, code length, 32-bit word sum of the code,
reserved (0). The code starts with `bra; nop; .long table_offset; .long table_count`. The entry
code relocates itself with that table (offsets of 32-bit words, 2-byte aligned) before running
anything that was patched. `.bss` is included in the file as zeros. `sdk/mkapp.py` links the code
at three addresses to build and verify the table.

## Display and Live View (used by the focus peaking app)

- Display controller at 0x40040000. Layer 1 = Live View image + menus, YCbCr 4:2:2 planar
  640×480. Layer 2 = 320×240 ARGB overlay (AF rectangle). Layer 3 = 8-bit palette.
- Live View buffers at 0x1E015E00 + k·0x96040 (display addresses; CPU 0x9E… ). Descriptors at
  0x9E26E000 + k·0x34: +8 width, +0xC height, +0x28 Y, +0x2C Cb, +0x30 Cr.
- TftTask handler table in RAM at 0x9E51AE84. Entries equal to Update_Layer1 (0x1C7A8C) are
  wrapped, so marks are painted into the frame before it is queued (no flicker).
- Frame interrupt: sub-interrupt 0x65 in the RAM table 0x9E51AB20 (original 0x1AB50A).

## Focus peaking app: algorithm (`apps/peaking/peak.h`)

Edge-width criterion on the luma, even rows only, 2×2 marks. Threshold T = base + 2·median(step),
with base 9/6/4 for levels 1/2/3 (12 for level 0). Time budget: 8 slices of 60 rows, analysed in
turn until 8 ms are spent; all stored marks repainted every frame. Brightness-dependent threshold:
the noise of 8 brightness zones is estimated from the lower quartile of the steps (×2.11) and
each zone's threshold is base + 2·max(global median, strength·zone noise); the strength is
chosen from the global noise (B10/B20/B30).

Measured on the camera (firmware 1.04, Live View): 11–12 ms average per image, 15–19 ms max.

## Known compiler issue

GCC 14 for FR30 sometimes emits `ldi #off,rX ; addn rX,rX` when adding a large offset to a
pointer held in the same register, which is wrong. `sdk/mkapp.py` and `apps/peaking/mkmod.sh` fail the build if this
pattern appears. Keep large tables outside structs.

## Tests

See [../tests/README.md](../tests/README.md).
