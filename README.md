# Classic Lantern D600

Focus peaking in Live View for the **Nikon D600 (firmware C 1.04)**, loaded from the memory card
with a long press of the zoom-out (ISO) button. Part of Classic Lantern: open-source extensions for
classic Nikon DSLRs, one repository per camera.

> **Classic Lantern is an independent project.** It is inspired by
> [Magic Lantern](https://www.magiclantern.fm/) (Canon), WonderLantern (Nikon Z) and the
> [NikonHacker](https://nikonhacker.com/) community, but it is not affiliated with any of them,
> and it is not affiliated with, endorsed or supported by Nikon.

- The camera powers on exactly like stock. Nothing is loaded and the card is not read until you
  hold the zoom-out button.
- Peaking marks in red the edges that are in focus. It measures how wide each edge transition is,
  not just its contrast, so out-of-focus edges with strong contrast are not marked.
- In low light the threshold adapts to the image noise, so isolated noisy dots are mostly
  filtered out while real edges stay marked.
- This repository contains no Nikon firmware, original or modified. The patcher applies the
  changes on your own computer to the official file you download from Nikon.

## Risks: read this first

Classic Lantern patches the camera firmware (951 bytes) and runs a few dozen new instructions
every time a button changes state. It was tested in an FR emulator with the real patched code
and on one D600, but:

- **If something went wrong in the button handling, the buttons could stop responding.** Without
  buttons you cannot reach the firmware update menu to go back, and the camera would need a
  service repair. This has not happened in testing, but it is the main risk.
- Flashing any firmware carries a risk if the battery runs out or the card is removed during the
  update.
- No warranty of any kind. Nikon does not support this.

Use a fully charged battery and keep a copy of the official `D600_0104.bin`.

## What you need

- A Nikon D600 with firmware **C 1.04**: MENU → SETUP MENU (wrench) → Firmware version.
- The official firmware file `D600_0104.bin`, version 1.04, from Nikon's download center. Do not
  rename or edit it.
- Python 3 on your computer (no extra packages).
- From the Releases page of this repository: `cl_patch.py`, `d600_c104_loader_v1.json`,
  `D600APP.BIN` and `PEAKING.TXT`.

## 1. Patch the firmware (on your computer)

```
python3 cl_patch.py D600_0104.bin d600_c104_loader_v1.json
```

The patcher checks that your file is exactly the official 1.04 (size and SHA-256), applies the
changes and checks that the result is exactly the tested build. It writes
`patched/D600_0104.bin`. If either check fails, it writes nothing.

Expected SHA-256 of the result:
`8479c14e91e328e9f58d9587d994017a4c04f9ba936586b46abc3c9f089dd07e`

## 2. Flash it (on the camera)

1. Charge the battery fully. Put a card in **slot 1**.
2. Copy `patched/D600_0104.bin` to the **root** of the card as `D600_0104.bin`.
3. MENU → SETUP MENU → Firmware version → Update → Yes.
4. Wait until the screen says the update is complete. Do not touch anything or open the card door.
5. Turn the camera off with the power switch.
6. Delete `D600_0104.bin` from the card.

The firmware version still reads C 1.04.

## 3. Prepare the card

In the root of the card in slot 1, create a folder `D600MOD` and put inside:

```
D600MOD/D600APP.BIN    the peaking module
D600MOD/PEAKING.TXT    settings (optional)
```

Logs are written to a `LOGS` folder in the root of the card.

## 4. Use it

1. Turn the camera on normally.
2. Hold **only** the zoom-out (ISO) button for more than 2 seconds, then release it. Loading
   happens when you release; the card light flashes briefly.
3. Press **LV**. In-focus edges are shown in red.

Peaking stays active until you turn the camera off with the power switch.

- Holding another button at the same time cancels the long press. A short press keeps its normal
  function.
- Holding ISO for more than 2 seconds while turning the dial, or holding zoom-out in playback,
  also loads the modules. This is harmless (they load only once per power-on), but avoid it while
  recording video or while the card light is on.
- A second long press after loading writes `LOGS/D600PK.TXT` (statistics) and, in Live View, saves
  the current image without marks as `LOGS/CAPnn.BIN` (640×480, 8-bit grey). There is a short
  pause while it saves.

## PEAKING.TXT

One line of text. Examples: `2`, `0`, `0 B20`, `2 B0`.

| Value | Meaning |
|---|---|
| `0`, `1`, `2`, `3` | Sensitivity level: `0` fewest marks … `3` most marks. Default `2`. |
| `10` … `40` | Threshold base set directly (level 1 = 9, level 0 = 12). Higher = fewer marks. |
| `B0` … `B30` | Fix the strength of the low-light filter. `B0` = off. Without a `B` it is automatic. |

Automatic mode (recommended) uses B10 in clean images, B20 with moderate noise and B30 in low
light at high ISO. A fixed `B30` cleans low light very well but loses real marks in good light (fine
detail such as hair), so it is not recommended as a permanent setting.

The file is read when the module loads: after changing it, turn the camera off and load again.

## Going back to the official firmware

Flash the unmodified `D600_0104.bin` from Nikon with the same steps as in section 2.

## The settings-menu entry point (developers)

The firmware patch also keeps an older entry point used for development: if a file
`D600APP.BIN` with the old "D6AP" format is in the **root** of the card, entering
SETUP MENU → Save/load settings runs it. Without that file the menu works as stock. Do not put the
peaking module in the root of the card; it belongs in `D600MOD`.

## Credits

- [NikonHacker](https://nikonhacker.com/) for the firmware format, the FR disassembler and the
  emulator that made this possible.
- Magic Lantern and WonderLantern for showing the way.

## For developers

Sources, build scripts and tests are in this repository; see [docs/TECHNICAL.md](docs/TECHNICAL.md)
and [tests/README.md](tests/README.md).

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). Nikon, D600 and other names are trademarks of their
respective owners.
