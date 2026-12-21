# Tests

## Native bench (PC)

`native_bench.c` runs the same peaking core (`../apps/peaking/peak.h`) on a 640×480 8-bit luma
file and writes the painted Y/Cb/Cr planes. Used as the reference for the emulator tests.

```
gcc -O2 -o native_bench native_bench.c
./native_bench frame.y outY outCb outCr <images> <base> [B] [auto]
```

## Emulator tests (NikonHacker FR emulator)

They need the NikonHacker Java emulator classes on the classpath (not included), and the loader
built with `loader/build.sh`.

- `AppTest`: runs any app package through the real loader v1: first long press (load and run),
  second long press (callback). Example: `java -Droot=.. AppTest HELLO.BIN "long presses: 1" "long presses: 2"`.
  Extra card files with `-Dfiles="A:\APPS\PEAKING\PEAKING.BIN=path;A:\APPS\HELLO\HELLO.BIN=path"`;
  folder listing (`CF_opendir/readdir`) is simulated from those paths, which is how the launcher is
  tested with several apps.

- `LoaderTest`: full test of the loader with the focus peaking app. Runs the real loader v1 (`loader/build/keyhook.bin`) and the real module
  (`apps/peaking/out/D600APP.BIN`), simulating the card functions, `movie_malloc` and the OS
  calls: short/long/cancelled presses, loading, installation, callback, log and Live View capture,
  bad packages, and peaking output compared byte for byte with the native bench.

  ```
  java -Droot=.. LoaderTest frame.y REF noisy.y NREF
  ```
  where `REF{Y,Cb,Cr}` / `NREF{Y,Cb,Cr}` come from `native_bench` (1 image, base 6, auto; and 3
  images, base 6, auto).

- `SiteTest`: runs the real patched firmware code at the three button-task sites, using the full
  decrypted B image of the patched firmware (`-Dbimage=b910104a.bin`, not included).
