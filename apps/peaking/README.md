# Focus peaking (Classic Lantern D600 app)

Marks in red, in Live View, the edges that are in focus. It measures how wide each edge
transition is, not just its contrast, so out-of-focus edges with strong contrast are not marked.
In low light the threshold adapts to the image noise, so isolated noisy dots are mostly filtered
out while real edges stay marked.

## Install

With the launcher (default): the folder `APPS/PEAKING` with `PEAKING.BIN` and, optionally,
`PEAKING.TXT`. Without the launcher: copy `PEAKING.BIN` as `D600MOD/D600APP.BIN`; the settings file
is then `D600MOD/PEAKING.TXT`. The log shows which settings file was used.

Then: turn the camera on, hold the zoom-out (ISO) button for more than 2 seconds and release it,
and press **LV**. Peaking stays active until you turn the camera off with the power switch.

## PEAKING.TXT

One line of text. Examples: `0`, `2`, `0 B20`, `2 B0`.

| Value | Meaning |
|---|---|
| `0`, `1`, `2`, `3` | Sensitivity level: `0` fewest marks … `3` most marks. Default `0`. |
| `10` … `40` | Threshold base set directly (level 1 = 9, level 0 = 12). Higher = fewer marks. |
| `B0` … `B30` | Fix the strength of the low-light filter. `B0` = off. Without a `B` it is automatic. |

Automatic mode (recommended) uses B10 in clean images, B20 with moderate noise and B30 in low
light at high ISO. A fixed `B30` cleans low light very well but loses real marks in good light
(fine detail such as hair), so it is not recommended as a permanent setting.

The file is read when the app loads: after changing it, turn the camera off and load again.

## Log and capture

A second long press of the zoom-out button, once peaking is running, writes `LOGS/D600PK.TXT`
(settings, thresholds, timing) and, in Live View, saves the current image without marks as
`LOGS/CAPnn.BIN` (640×480, 8-bit grey, up to 20 per power-on). There is a short pause while it
saves. The installation log is `LOGS/D600INST.TXT`.

## Performance

Measured on the camera: 11–12 ms per Live View image on average, 15–19 ms at most. The analysis
has a time budget per image, so detailed scenes refresh the marks a bit more slowly instead of
slowing the camera down.

## Build

```
./mkmod.sh        # needs the fr30-elf toolchain in PATH; writes out/D600APP.BIN
```

How the algorithm works: [peak.h](peak.h) and [docs/TECHNICAL.md](../../docs/TECHNICAL.md).
