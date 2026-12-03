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

Keep `src/main.c` in step with esp32pc's `main/main.c`.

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

Checked on the Pi (2026-11-15, headless): the PC/XT (8088, CGA, 640 KB)
and the PC/AT (286, EGA, 1 MB extended) at 100%, 60 frames a second, to the
BIOS's "No boot disk"; the web page serves the packer (`/machine.js`).
Not yet: DOS from a disk (none here), the window by hand, sound heard,
folders as drives, the mouse, 8 and 12 MHz.
