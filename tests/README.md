# Tests

## Native bench (PC)

`native_bench.c` runs the same peaking core (`../modules/peaking/peak.h`) on a 640×480 8-bit luma
file and writes the painted Y/Cb/Cr planes. Used as the reference for the emulator tests.

```
gcc -O2 -o native_bench native_bench.c
./native_bench frame.y outY outCb outCr <images> <base> [B] [auto]
```

## Emulator tests (NikonHacker FR emulator)

They need the NikonHacker Java emulator classes on the classpath (not included).

- `LoaderTest`: runs the real loader v1 (`loader/build/keyhook.bin`) and the real module
  (`modules/peaking/out/D600APP.BIN`), simulating the card functions, `movie_malloc` and the OS
  calls: short/long/cancelled presses, loading, installation, callback, log and Live View capture,
  bad packages, and peaking output compared byte for byte with the native bench.

  ```
  java -Droot=.. LoaderTest frame.y REF noisy.y NREF
  ```
  where `REF{Y,Cb,Cr}` / `NREF{Y,Cb,Cr}` come from `native_bench` (1 image, base 6, auto; and 3
  images, base 6, auto).

- `SiteTest`: runs the real patched firmware code at the three button-task sites, using the full
  decrypted B image of the patched firmware (`-Dbimage=b910104a.bin`, not included).
