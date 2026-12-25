# Classic Lantern D600

**To install it on your camera, [download this zip](https://github.com/ClassicLantern/classic-lantern-d600/releases/latest/download/classic-lantern-d600.zip) and follow the steps below.** You do not need to know how to
program or how to use GitHub. You need a Nikon D600, a memory card and a computer.

> **Before you start:** this changes the software of your camera. It has been tested on **one** camera. If something goes wrong,
> the buttons could stop responding, and then only a service repair would help. Read the [risks](#risks-read-this-first). You do it at your own risk.

## How to install it, step by step

The zip has everything except the firmware (the software of the camera), which belongs to Nikon and cannot be shared here. You download it from
Nikon, for free, and a small program changes it on your computer. The same steps are in the zip, in `START-HERE.txt`.

### A. Prepare the firmware (on the computer, only once)

1. Unzip the file you downloaded.
2. Check the firmware of your D600: MENU, SETUP MENU (the wrench), Firmware version. It has to say C 1.04. If it is older, install the official update first.
3. Download the official firmware from Nikon: <https://downloadcenter.nikonimglib.com/en/download/fw/316.html> On Windows, run the file you downloaded; on a Mac, open it. You get a folder called D600Update with `D600_0104.bin` inside. Do not rename it.
4. Copy `D600_0104.bin` into the `patcher` folder of this zip.
5. Install Python 3 from <https://www.python.org/downloads/> if you do not have it.
6. Open a command window in the `patcher` folder. Windows: open the folder, click the address bar at the top, type cmd and press Enter. Mac: right-click the folder and choose New Terminal at Folder.
7. Type this and press Enter.

   ```
   Windows:       py cl_patch.py D600_0104.bin
   Mac or Linux:  python3 cl_patch.py D600_0104.bin
   ```

   It has to say OK. It makes a new file, `patched/D600_0104.bin`, inside the `patcher` folder. If it says ERROR, stop: your file is not the right one.

### B. Put it in the camera (only once)

1. Charge the battery fully.
2. Copy `patched/D600_0104.bin` to the card in slot 1, outside any folder. Do not rename it. Take the one in `patched`, not the one from Nikon: they have the same name.
3. In the camera: MENU, then SETUP MENU (the wrench), then Firmware version, then Update. Accept the update.
4. Do not touch the camera until it says that it has finished.
5. Turn the camera off and delete `D600_0104.bin` from the card.
6. Turn it on and check that all the buttons work as always. The version number does not change.

### C. Prepare the card

1. Open the `card` folder of this zip.
2. Copy everything inside it to the card in slot 1, outside any folder: D600MOD and APPS. Copy what is inside, not the `card` folder itself.
3. If you format the card, these files are deleted: copy them again.

### D. Use it

1. Turn the camera on.
2. Hold **only** the zoom-out button (the magnifying glass that also says ISO) for about 3 seconds, then release it.
3. Press **LV** to open Live View. The edges that are in focus are marked in red: turn the focus ring until the red is on what you want sharp.

The apps stay on until you turn the camera off. Next time, hold the button again.

Something is not clear or does not work? [Open an issue](https://github.com/ClassicLantern/classic-lantern-d600/issues) and tell us.

## What Classic Lantern is

A firmware modification for the **Nikon D600 (firmware C 1.04)** that lets the camera run apps
from the memory card, in the spirit of Magic Lantern. You flash it once; after that, new apps and
new versions of apps are just files you copy to the card. No more flashing.

> **Classic Lantern is an independent project.** It is inspired by
> [Magic Lantern](https://www.magiclantern.fm/) (Canon), WonderLantern (Nikon Z) and the
> [NikonHacker](https://nikonhacker.com/) community, but it is not affiliated with any of them,
> and it is not affiliated with, endorsed or supported by Nikon.

## How it works, in simple words

- **What it is:** a small change to the camera that lets it run extra programs, called *apps*, from the memory card. The main one is
  **focus peaking**: in Live View it marks what is in focus, which makes manual lenses much easier to use.
- **How it works:** when you hold the button, the camera reads the card and starts the apps. If you do not, it works as always. Focus peaking
  does not touch your photos: the marks are only on the screen.
- **Settings:** `APPS/PEAKING/PEAKING.TXT` holds one number: `0` for fewest marks, up to `3` for most. You can change it on a computer with any text editor.
- **More apps:** on the computer, copy its folder into `APPS`. To remove it, delete the folder. You do not have to change the camera again.
- **How apps are made:** only if you want to make your own. An app is a small program written in C. You write it on a computer, turn it into a file
  the camera understands, copy it to the card and hold the button to try it. Start from the [hello](apps/hello/hello.c) example, which only
  writes a text file, and follow [docs/APPS.md](docs/APPS.md).

## The Classic Lantern family

Classic Lantern is one project for different Nikon DSLRs, with one goal: letting them run apps from the
memory card, starting with focus peaking for manual lenses. Each camera has its own repository:

| Camera | Firmware | Repository |
|---|---|---|
| Nikon D600 | C 1.04 | this repository |
| Nikon D3300 | 1.02 | [classic-lantern-d3300](https://github.com/ClassicLantern/classic-lantern-d3300) |
| Nikon D700 | A 1.04 / B 1.03 | [classic-lantern-d700](https://github.com/ClassicLantern/classic-lantern-d700) |

They share the card layout, the idea of apps in folders and the focus peaking algorithm. **Their files are not
interchangeable:** each camera has a different processor or firmware. Never flash or load the files of one
camera on another.

## How it works, in more detail

- The camera powers on and behaves exactly like stock. Nothing is loaded and the card is not read.
- Hold **only** the zoom-out (ISO) button for more than 2 seconds and release it: Classic Lantern
  loads every app in the `APPS` folder of the card in slot 1 and runs them.
- Apps stay active until you turn the camera off with the power switch.
- This repository contains no Nikon firmware, original or modified. The patcher applies the
  changes on your own computer to the official file you download from Nikon.

## Apps

| App | What it does |
|---|---|
| [Launcher](apps/launcher/launcher.c) | Loads every app in the `APPS` folder. Installed by default. |
| [Focus peaking](apps/peaking/README.md) | Marks in-focus edges in red in Live View, with automatic low-light noise filtering. |
| [Hello](apps/hello/hello.c) | Minimal example for developers: writes a text file on each long press. |

Ready-to-copy binaries of all of them are in the [card](card) folder of this repository.

Writing your own app: see [docs/APPS.md](docs/APPS.md).

## Tested on a real camera

Everything in this repository has been run on a real Nikon D600 (firmware C 1.04), not only in
an emulator. The results below come from the logs the camera itself wrote to the card; the
unedited files are in [docs/camera-tests](docs/camera-tests).

- **Firmware patch:** flashed on the camera, which powers on and behaves exactly like stock.
  Loading apps with a long press of the zoom-out (ISO) button works.
- **Launcher:** finds the app folders in `APPS` and starts them, on a card formatted in the
  camera (FAT32) and on one formatted on a PC (exFAT).
- **Focus peaking:** on the camera it takes 11–12 ms per Live View image on average (16–19 ms at
  most). The Live View frame rate does not drop; changing camera settings while in Live View can
  feel slightly slower. In the FAT32 run, 518 of 519 Live View images got peaking and none had
  an unexpected format.
- **Low light:** on a dark scene captured from the camera's own Live View, the automatic noise
  filter cut isolated false marks from 462 to 183 while keeping the real edges.
- Used in real shooting with manual-focus lenses, including a 24 mm f/1.4 wide open.

It has been tested on **one** camera so far. If you try it on yours, please open an issue with
your `LOGS` folder, whether it works or not.

## Risks: read this first

Classic Lantern patches the camera firmware (951 bytes) and runs a few dozen new instructions
every time a button changes state. It was tested in an FR emulator with the real patched code
and on one D600 (launcher and focus peaking, with FAT32 and exFAT cards), but:

- **If something went wrong in the button handling, the buttons could stop responding.** Without
  buttons you cannot reach the firmware update menu to go back, and the camera would need a
  service repair. This has not happened in testing, but it is the main risk.
- Flashing any firmware carries a risk if the battery runs out or the card is removed during the
  update.
- Apps run inside the camera's own software. A faulty app can freeze the camera until you turn it
  off (removing the battery if needed); because nothing loads at power-on, the camera then starts
  normally.
- No warranty of any kind. Nikon does not support this.

Use a fully charged battery and keep a copy of the official `D600_0104.bin`.

## Installing it, in more detail

The same steps as [above](#how-to-install-it-step-by-step), with the technical details.

### What you need

- A Nikon D600 with firmware **C 1.04**: MENU → SETUP MENU (wrench) → Firmware version.
- The official firmware file `D600_0104.bin`, version 1.04, from Nikon's download center. Do not
  rename or edit it.
- Python 3 on your computer (no extra packages).
- The [zip of the latest release](https://github.com/ClassicLantern/classic-lantern-d600/releases/latest/download/classic-lantern-d600.zip), which has the `patcher` and
  `card` folders.

### 1. Patch the firmware (on your computer)

```
python3 cl_patch.py D600_0104.bin d600_c104_loader_v1.json
```

The patcher checks that your file is exactly the official 1.04 (size and SHA-256), applies the
changes and checks that the result is exactly the tested build. It writes
`patched/D600_0104.bin`. If either check fails, it writes nothing.

Expected SHA-256 of the result:
`8479c14e91e328e9f58d9587d994017a4c04f9ba936586b46abc3c9f089dd07e`

### 2. Flash it (on the camera, once)

1. Charge the battery fully. Put a card in **slot 1**.
2. Copy `patched/D600_0104.bin` to the **root** of the card as `D600_0104.bin`.
3. MENU → SETUP MENU → Firmware version → Update → Yes.
4. Wait until the screen says the update is complete. Do not touch anything or open the card door.
5. Turn the camera off with the power switch.
6. Delete `D600_0104.bin` from the card.

The firmware version still reads C 1.04.

### 3. Install the apps (on the card)

Copy the contents of the `card` folder of this repository to the **root** of the card in slot 1:

```
D600MOD/D600APP.BIN        the launcher (Classic Lantern runs this file; do not move it)
APPS/PEAKING/PEAKING.BIN   focus peaking: each app in its own folder,
APPS/PEAKING/PEAKING.TXT   with the program named like the folder, plus its own files
LOGS/                      created by the apps for their logs
```

- **Add an app:** copy its folder into `APPS`. **Remove it:** delete or move its folder.
  **Disable it without deleting:** rename its `.BIN` (for example to `PEAKING.OFF`).
- Folder names: 1–8 letters, digits, `_` or `-`. Apps load in alphabetical order, up to 8.
- Optional: an `APPS/APPS.TXT` with one folder name per line loads only those, in that order.
- `LOGS/LAUNCHER.TXT` shows what was found and loaded. Checksums are in `card/SHA256SUMS.txt`.

No flashing for any of this. You can also skip the launcher and put a single app directly as
`D600MOD/D600APP.BIN`.

### 4. Run it

1. Turn the camera on normally.
2. Hold **only** the zoom-out (ISO) button for more than 2 seconds, then release it. Loading
   happens when you release; the card light flashes briefly.
3. Use the apps (for focus peaking: press **LV**).

- Holding another button at the same time cancels the long press. A short press keeps its normal
  function.
- Holding ISO for more than 2 seconds while turning the dial, or holding zoom-out in playback,
  also loads the apps. They load only once per power-on, but avoid doing it while recording video
  or while the card light is on.
- Once the apps are running, later long presses are passed to them (focus peaking uses them to
  write a log and a capture). The card is not read for loading again.

## Going back to the official firmware

Flash the unmodified `D600_0104.bin` from Nikon with the same steps as in section 2.

## The settings-menu entry point (developers)

The firmware patch also keeps an older entry point used during development: if a file
`D600APP.BIN` with the old "D6AP" format is in the **root** of the card, entering
SETUP MENU → Save/load settings runs it. Without that file the menu works as stock. Apps belong in
`D600MOD`, not in the root.

## For developers

- [docs/APPS.md](docs/APPS.md): how to write and build an app.
- [docs/TECHNICAL.md](docs/TECHNICAL.md): how the firmware modification works.
- [tests/README.md](tests/README.md): emulator and PC tests.

## Credits

- [NikonHacker](https://nikonhacker.com/) for the firmware format, the FR disassembler and the
  emulator that made this possible.
- Magic Lantern and WonderLantern for showing the way.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). Nikon, D600 and other names are trademarks of their
respective owners.
