# Camera test logs

These are the unedited log files written by a real Nikon D600 (firmware C 1.04 with the
Classic Lantern patch) to the `LOGS` folder of its card. Only the file names were kept; the
contents are exactly as the camera wrote them.

| Folder | Card | Versions |
|---|---|---|
| [fat32](fat32) | 16 GB SD, formatted in the camera (FAT32) | launcher 1.1, focus peaking 1.2, default settings |
| [exfat](exfat) | 16 GB SD, formatted on a PC (exFAT) | launcher 1.1, focus peaking 1.1, sensitivity level 2 |

## How to read them

- `LAUNCHER.TXT`: the launcher lists the folders it found in `APPS` and the apps it started.
  Both cards: `PEAKING (folder)` found, loaded, `apps running: 1`.
- `D600INST.TXT`: the focus peaking installer, step by step (P1 to P9). Every step reports the
  expected value, ending with `P9 installation finished`.
- `D600PK.TXT`: written on the second long press while in Live View. It shows how many Live View
  images were processed, how many got peaking, how long each image took and which noise
  threshold the automatic mode chose.

FAT32 run, for example: 519 Live View images received, 518 with peaking, 0 with an unexpected
format, 11 ms per image on average (16 ms at most), 0 overflows.
