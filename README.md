# Classic Lantern D600

A firmware modification for the **Nikon D600 (firmware C 1.04)** that lets the camera run apps
from the memory card, in the spirit of Magic Lantern. You flash it once; after that, new apps and
new versions of apps are just files you copy to the card. No more flashing.

> **Classic Lantern is an independent project.** It is inspired by
> [Magic Lantern](https://www.magiclantern.fm/) (Canon), WonderLantern (Nikon Z) and the
> [NikonHacker](https://nikonhacker.com/) community, but it is not affiliated with any of them,
> and it is not affiliated with, endorsed or supported by Nikon.

## How it works

- The camera powers on and behaves exactly like stock. Nothing is loaded and the card is not read.
- Hold **only** the zoom-out (ISO) button for more than 2 seconds and release it: Classic Lantern
  loads the app in `D600MOD/` on the card in slot 1 and runs it.
- Apps stay active until you turn the camera off with the power switch.
- This repository contains no Nikon firmware, original or modified. The patcher applies the
  changes on your own computer to the official file you download from Nikon.

## Apps

| App | What it does |
|---|---|
| [Focus peaking](apps/peaking/README.md) | Marks in-focus edges in red in Live View, with automatic low-light noise filtering. |
| [Hello](apps/hello/hello.c) | Minimal example for developers: writes a text file on each long press. |

For now one app is loaded at a time (`D600MOD/D600APP.BIN`). A launcher app that runs several
apps from the card is planned; it will not need another flash.

Writing your own app: see [docs/APPS.md](docs/APPS.md).

## Risks: read this first

Classic Lantern patches the camera firmware (951 bytes) and runs a few dozen new instructions
every time a button changes state. It was tested in an FR emulator with the real patched code
and on one D600, but:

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

## What you need

- A Nikon D600 with firmware **C 1.04**: MENU → SETUP MENU (wrench) → Firmware version.
- The official firmware file `D600_0104.bin`, version 1.04, from Nikon's download center. Do not
  rename or edit it.
- Python 3 on your computer (no extra packages).
- From the Releases page of this repository: `cl_patch.py`, `d600_c104_loader_v1.json`, and the
  app you want (for example `D600APP.BIN` from focus peaking).

## 1. Patch the firmware (on your computer)

```
python3 cl_patch.py D600_0104.bin d600_c104_loader_v1.json
```

The patcher checks that your file is exactly the official 1.04 (size and SHA-256), applies the
changes and checks that the result is exactly the tested build. It writes
`patched/D600_0104.bin`. If either check fails, it writes nothing.

Expected SHA-256 of the result:
`8479c14e91e328e9f58d9587d994017a4c04f9ba936586b46abc3c9f089dd07e`

## 2. Flash it (on the camera, once)

1. Charge the battery fully. Put a card in **slot 1**.
2. Copy `patched/D600_0104.bin` to the **root** of the card as `D600_0104.bin`.
3. MENU → SETUP MENU → Firmware version → Update → Yes.
4. Wait until the screen says the update is complete. Do not touch anything or open the card door.
5. Turn the camera off with the power switch.
6. Delete `D600_0104.bin` from the card.

The firmware version still reads C 1.04.

## 3. Install an app (on the card)

In the root of the card in slot 1, create a folder `D600MOD` and copy the app into it as
`D600APP.BIN`, plus any settings file the app uses:

```
D600MOD/D600APP.BIN    the app
D600MOD/...            the app's own files (for example PEAKING.TXT)
LOGS/                  created by apps for their logs
```

To change app or update it, replace the file. No flashing.

## 4. Run it

1. Turn the camera on normally.
2. Hold **only** the zoom-out (ISO) button for more than 2 seconds, then release it. Loading
   happens when you release; the card light flashes briefly.
3. Use the app (for focus peaking: press **LV**).

- Holding another button at the same time cancels the long press. A short press keeps its normal
  function.
- Holding ISO for more than 2 seconds while turning the dial, or holding zoom-out in playback,
  also loads the app. It loads only once per power-on, but avoid doing it while recording video
  or while the card light is on.
- Once an app is running, later long presses are passed to the app (focus peaking uses them to
  write a log). The card is not read again.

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
