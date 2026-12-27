# sdlpc: the IBM PC/XT and PC/AT on Linux and macOS through SDL 3

esp32pc's PC (`../esp32pc/components/ibmpc`, platform independent, its own
BIOS) on the sdlemu runtime (`../sdlemu`, its CLAUDE.md: the workflow,
the Pi, the lessons), the x86, uPD765 and emu8950 esp32emu's. The
machine's own behaviour, lessons and tests are esp32pc's CLAUDE.md; this
project is the glue.

## Layout

| Path | What |
|---|---|
| `src/main.c` | The PC as an `emu_machine_t`: esp32pc's `main/main.c` through `../sdlemu/tools/port_glue.py` (the Tab5's branches) and `port_finish.py`, then by hand: the picture copier a thread (SDL's semaphore for the task notification: macOS has no unnamed POSIX ones), the render lock a mutex, the AT's 16 MB at start (a bigger setting allocated at the restart), the time by `clock_gettime()`, the web script built in |
| `src/settings.c` | esp32pc's, over `emu/nvs.h` (section `pc`), the Tab5's processor and memory rows |
| `CMakeLists.txt` | `sdlemu_embed()` builds in esp32pc's `main/web/pcfiles.js` (the web page's packer) as `pcfiles_js` |

Keep `src/main.c` in step with esp32pc's `main/main.c`. sdlpc's own: the
fifth drive, "CD-ROM" (`CD_DRIVE`: `.iso` and `.cue` audio CD images into
esp32pc's `atapi.c`, which the boards don't build; on the 386, 486 and
Pentium there from power-on, empty: `s_cfg.cdrom`; esp32pc's CLAUDE.md,
"The CD-ROM"), and the
Network row (NVS `net`): the NE2000 on esp32emu's usernet (`net_start()`,
`net_poll()` each frame; esp32pc's CLAUDE.md, "The NE2000").

## Build, run, check

```sh
../sdlemu/tools/pi.sh sdlpc build
../sdlemu/tools/pi.sh sdlpc headless     # or run: the window here
../sdlemu/tools/console.sh i c
../sdlemu/tools/pi.sh sdlpc shot out.png
```

Console: the runtime's (`h`) and esp32pc's: `k <hex>` tap a key by its
scan code (set 1, E0xx extended), `K <hex> 0|1`, `T <text>` (`\n` Enter).

Software for DOS, Windows and OS/2 can be found online at
https://hobbesgram.org/ (the user, 2026-12-03); the installed DOS and
Windows disks and OS/2 1.1's are in `~/sdlemu/pc` (`WIN30.hdd`, `WIN31.hdd`,
`OS2.hdd`), how they were made in esp32pc's CLAUDE.md (Testing).

Checked on the Pi and Mac (headless and smoke tests): PC/XT (8088), PC/AT
(286, 12 MHz, Windows 3.0 Standard Mode), 386 (DX-33, Video Seven 1024 x
768 x 256, Windows 3.1 386 Enhanced Mode, Windows NT 3.51 SP5), 486
(SX-25/DX-33/DX2-66, Windows for Workgroups 3.11, Windows 95 RTM/OSR 2.5,
Windows 98 SE, Windows NT 4.0 SP6a, DOOM 1.1/1.9, FreeDOS 1.3), and
Pentium (75/100/120 MHz, 100% real time on Pi 5, TOPBENCH 263/292/310,
Windows 98 SE, Windows NT 4.0 SP6a); folders as drives
(`NAME/` as D: — `DIR`, subfolders, and running `.COM` programs).
Note: "SMARTDrive: Incorrect DOS version" at boot comes from Windows 3.0
Setup's `device=C:\WINDOWS\smartdrv.sys` in CONFIG.SYS (it refuses DOS 6.22
on real hardware too; remove that line and use DOS 6.22's `SMARTDRV.EXE`).
Left: interactive mouse/window check by hand and recorded PipeWire audio
measurement.
