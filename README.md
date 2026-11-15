<h1 align="center">rpi5pc</h1>

<p align="center">
  <b>An IBM PC/XT or PC/AT on the Raspberry Pi 5, in a window of its own.</b><br>
  The PC/XT (an 8088 at 4.77 MHz, or an 8086 at 8 MHz) and the PC/AT (an 80286 at 6, 8 or 12 MHz, with up to 15 MB of extended memory and protected mode), a CGA, Hercules, EGA or VGA card, an AdLib and a Sound Blaster, an 8087/287 coprocessor, two floppy drives and two hard disks for disk images or folders, a serial mouse, a printer port, a built-in BIOS: no ROM images needed.
</p>

<p align="center">
  <img alt="Raspberry Pi 5" src="https://img.shields.io/badge/Raspberry%20Pi-5-c51a4a">
  <img alt="Linux arm64" src="https://img.shields.io/badge/Linux-arm64-333">
  <img alt="SDL 3" src="https://img.shields.io/badge/SDL-3-1d4ed8">
  <img alt="x86" src="https://img.shields.io/badge/CPU-8088%20%7C%208086%20%7C%2080286-555">
  <img alt="MIT licence" src="https://img.shields.io/badge/licence-MIT-green">
</p>

<p align="center">
  <b>Work in progress:</b> not everything has been tested, and games and demos may or may not
  work satisfactorily.
</p>

<p align="center">
  <img alt="The built-in BIOS on the PC/XT: esp32pc BIOS, PC/XT, 8088 at 4.77 MHz, 640 KB; no boot disk" src="docs/images/xt-bios.png" width="49%">
  <img alt="The built-in BIOS on the PC/AT with EGA: 80286 at 6.00 MHz, 640 KB + 1024 KB extended; no boot disk" src="docs/images/at-bios.png" width="49%">
  <br>
  <sub>The built-in BIOS starting the PC/XT (CGA) and the PC/AT (EGA, 1 MB of extended memory)
  on the Pi, waiting for a boot disk.</sub>
</p>

rpi5pc runs [esp32pc](https://github.com/rlucencic/esp32pc)'s PC on a Raspberry Pi 5 with
64-bit Linux, in a window of its own (X11 or Wayland, through SDL 3). The machine is the
same code as on the ESP32 boards: esp32pc's platform-independent core with its own BIOS
and [esp32emu](https://github.com/rlucencic/esp32emu)'s x86 core, on
[rpi5emu](https://github.com/rlucencic/rpi5emu), the family's Linux runtime: a setup
screen in the window, sound, the Pi's keyboard and mouse, a web page on your network and a
console.

No ROM images are needed: the BIOS is part of the emulator, written for it. It has IBM's
entry points and tables where programs look for them, and it works the emulated chips
through their ports, as the real one does.

It's one of the rpi5 family, the Raspberry Pi versions of the esp32 emulators:
[rpi5zx](https://github.com/rlucencic/rpi5zx) (ZX Spectrum),
[rpi5cpc](https://github.com/rlucencic/rpi5cpc) (Amstrad CPC),
[rpi5cbm](https://github.com/rlucencic/rpi5cbm) (Commodore 64 and 128),
[rpi5coco](https://github.com/rlucencic/rpi5coco) (Tandy Color Computer 2 and 3),
[rpi5gs](https://github.com/rlucencic/rpi5gs) (Apple IIGS),
[rpi5msx](https://github.com/rlucencic/rpi5msx) (MSX1 and MSX2),
[rpi5xl](https://github.com/rlucencic/rpi5xl) (Atari 800XL and 130XE),
[rpi5ste](https://github.com/rlucencic/rpi5ste) (Atari STE),
[rpi5mac](https://github.com/rlucencic/rpi5mac) (Macintosh Plus, SE, Classic),
[rpi5mac2](https://github.com/rlucencic/rpi5mac2) (Macintosh LC and II),
[rpi5mac3](https://github.com/rlucencic/rpi5mac3) (Macintosh LC II and LC III),
[rpi5arc](https://github.com/rlucencic/rpi5arc) (Acorn Archimedes),
[rpi5ami](https://github.com/rlucencic/rpi5ami) (Amiga 500, 2000, 600, 1200).

## Features

**The machines**
- **The 8088**: every instruction, documented or not, with the flags the chip really
  leaves, checked against the 3 million hardware-recorded tests of the
  [SingleStepTests 8088 suite](https://github.com/SingleStepTests/8088) (and the 8086
  model against its own); its speed from the documented clock counts and a model of its
  prefetch queue.
- **The 80286**: its own instructions, faults and timing, checked against the 1.5 million
  tests of the 286's real mode suite (all but 17 pass); and its **protected mode**:
  descriptor tables, segment limits and rights, the four privilege levels, call, interrupt,
  trap and task gates, task switches, exceptions with their error codes, the double fault
  and the shutdown that brings a program back to real mode, and LOADALL. Minix 2's 16-bit
  kernel runs on it.
- **The PC/XT**: its interrupt controller, timer and keyboard port; 256 to 640 KB.
- **The PC/AT**: up to 15 MB of extended memory (XMS drivers and DOS in the HMA work), the
  keyboard controller (A20 gate, the CPU's reset), the CMOS clock with the Pi's time, the
  second interrupt and DMA controllers, the hard disk controller, the BIOS's extended
  memory and protected mode services.
- **CGA and Hercules**, drawn from the 6845's registers; **EGA and VGA** with 256 KB in
  four planes and the cards' logic, drawn from their registers: mode 13h, mode X, 640 x 480
  in 16 colours, 80 x 50 text, the split screen, panning, the VGA's DAC.
- **The speaker**, an **AdLib** (OPL2 through emu8950) and a **Sound Blaster 2.0**
  (`SET BLASTER=A220 I7 D1 T3`).
- **The coprocessor**: an 8087 beside the XT's 8088 or a 287 beside the AT's 286, exact to
  the last bit.
- **A Microsoft serial mouse** on COM1, **a printer** on LPT1 whose pages go into
  `PRINTER.TXT` in the data folder's `pc/`.

**Drives**
- Floppies of 160 KB to 2.88 MB (`.img`, `.ima`, `.vfd`, `.flp`), hard disks (`.hdd`,
  `.vhd`, or a large `.img`) up to 504 MB; blank ones come formatted
- **Folders as hard disks**: a folder inside `~/rpi5emu/pc` goes into C: or D: as a
  read-only DOS disk of its files and subfolders
- **Files without disk images on the web page**: files, folders or a ZIP dropped on it are
  put together on one disk image in the browser and uploaded

**Around it**
- **A window** of its own on the Pi's desktop (X11 or Wayland), resizable, full screen
  with Ctrl+Alt+F; every mode in 4:3, smoothly scaled
- **Setup screen** in the window, first thing at start and any time with Ctrl+Alt+M:
  machine, processor, coprocessor, video, memory, the sound's volume, the drives and their
  images (insert, eject, new blank ones), Start / Back / Restart, Reset
- **The Pi's keyboard and mouse**: keys by position (US); a click in the window gives the
  mouse to the machine, Ctrl+Alt+G takes it back
- **Web page** at `http://<the Pi>:8080/`: drop images, files or folders onto it, insert
  them, make blank ones, and watch the machine and its drives live
- **Sound** through SDL (PipeWire, PulseAudio or ALSA), the machine paced by the clock
- **Console** on the terminal and on `127.0.0.1:6400`: keys, typing, drives, screenshots

<p align="center">
  <img src="docs/images/setup.png" width="80%" alt="The setup screen in the window: Machine PC/XT or PC/AT, Processor, Coprocessor, Video CGA, Hercules, EGA or VGA, Memory, the sound, Disks and Start">
  <br><sub>The setup screen in the window, before the PC starts</sub>
</p>

## Getting started

### 1. What you need

- A Raspberry Pi 5 with 64-bit Linux (developed on Ubuntu 26.04; any Linux with SDL 3.2 or
  later should do)
- The tools and libraries:
  `sudo apt install build-essential cmake ninja-build pkg-config libsdl3-dev libsdl3-ttf-dev libpng-dev`
- [esp32emu](https://github.com/rlucencic/esp32emu), [rpi5emu](https://github.com/rlucencic/rpi5emu)
  and [esp32pc](https://github.com/rlucencic/esp32pc), cloned next to this project
- A DOS to boot: FreeDOS's floppy edition is a good first disk

### 2. Build

```sh
git clone https://github.com/rlucencic/esp32emu.git
git clone https://github.com/rlucencic/rpi5emu.git
git clone https://github.com/rlucencic/esp32pc.git
git clone https://github.com/rlucencic/rpi5pc.git && cd rpi5pc
cmake -S . -B build -G Ninja && cmake --build build
```

### 3. First start

1. `build/rpi5pc`: the setup screen opens in a window.
2. Choose the machine, processor, video and memory, and click **Start**.
3. Put disk images (or a folder of DOS programs) into `~/rpi5emu/pc/`, drop them on the
   window or the web page, and insert them on the setup screen's **Disks** page. Without
   a boot disk the BIOS waits for one.

## Using it

| To | Do |
|---|---|
| Get back to the setup screen | Ctrl+Alt+M (the machine waits meanwhile) |
| Full screen | Ctrl+Alt+F |
| Give the mouse to the machine, take it back | A click in the window; Ctrl+Alt+G (a DOS mouse driver, CTMOUSE or MOUSE.COM, finds it on COM1) |
| Run as fast as it goes (warp) | Ctrl+Alt+W, again for real speed |
| Take a screenshot | Ctrl+Alt+S (into `~/rpi5emu/screenshots`), or the console's `s` |
| Insert an image | The setup screen's **Disks** page, drop it on the window or the web page, or name it on the command line: `build/rpi5pc freedos.img` |
| Use a folder as a hard disk | Put it into `~/rpi5emu/pc/`; it shows as `NAME/` in the drive lists |
| Start straight into the machine | `build/rpi5pc -S`, with the setup screen's rows as `--choice`: `build/rpi5pc -S --choice Machine=PC/AT --choice Video=VGA` |
| Make a blank hard disk bootable | FreeDOS's `SYS C:`, or DOS's `FORMAT C: /S` |
| Show the window on another computer | Log in with `ssh -C -Y <the Pi>` and start it there: fine for still pictures; games want the Pi's own monitor |

Images live in `~/rpi5emu/pc/`, settings in `~/.config/rpi5emu/settings.ini`; the inserted
images are remembered across starts. `build/rpi5pc --help` lists the options.

## How it works

```mermaid
flowchart LR
  subgraph emu [Emulation thread]
    EMU["8088 · 8086 · 80286 · 8087/287<br>8259 · 8253 · 8255 · 8237 · 765<br>CGA · Hercules · EGA · VGA · AdLib · SB"]
  end
  subgraph main [Main thread]
    WIN["Window · setup screen<br>SDL 3"]
  end
  subgraph others [Other threads]
    COPY[Picture copier]
    WEB[Web page :8080]
    CON[Console :6400]
  end
  EMU -- frame --> COPY -- picture --> WIN
  EMU -- sound --> SND[SDL audio]
  WIN -- keys · mouse --> EMU
  DATA[("~/rpi5emu<br>pc")]
  EMU <--> DATA
  WEB <--> DATA
```

- **[esp32pc](https://github.com/rlucencic/esp32pc)'s `components/ibmpc`**: the PC and its
  BIOS, platform independent: the same code runs on the ESP32 boards.
- **`src/`**: the glue, esp32pc's `main/main.c` ported: memory, settings, keyboard map,
  drives and status; the picture copier a thread of its own.
- **[rpi5emu](https://github.com/rlucencic/rpi5emu)**: the window, the setup screen, sound,
  input, the web page (with esp32pc's packer for dropped files), the console, the data
  folder and the settings.
- **[esp32emu](https://github.com/rlucencic/esp32emu)**: the x86 core, the 765 floppy
  controller and the OPL2 (emu8950).

## Development

```sh
../rpi5emu/tools/pi.sh rpi5pc build        # from another computer: sync to the Pi, build there
../rpi5emu/tools/pi.sh rpi5pc run          # its window on this computer (ssh -C -Y)
../rpi5emu/tools/pi.sh rpi5pc headless     # no window: drive it through the console
../rpi5emu/tools/console.sh i 's /tmp/shot.png'
```

`CLAUDE.md` has the details: the layout, how it was ported, the checks; esp32pc's own
`CLAUDE.md` and `docs/architecture.md` have the machine's.

## Limitations

- Checked on the Pi through its console and screenshots: the PC/XT and the PC/AT at full
  speed to the BIOS (no DOS disk at hand yet). Not yet by hand in the window, with the
  sound heard, or with DOS and its programs.
- Over X forwarding (`ssh -Y`) every changed picture crosses the network: 8 to 15 a second.
- No 386: programs that need one (DOS/4GW games, Windows 3.1's enhanced mode) won't start.
  No Sound Blaster Pro or 16, no MIDI, no network; the folder drives are read only.
- Copy-protected floppies need more of the 765's track-level behaviour than is emulated.
  Timing is per instruction, not per bus cycle: demos that count cycles won't look right.

## Credits

- The character sets are IBM's as the
  [Ultimate Oldschool PC Font Pack](https://int10h.org/oldschool-pc-fonts/) by VileR
  reproduces them (CC BY-SA 4.0).
- The 8088's undefined flags after DIV, IDIV and the BCD instructions follow
  [MartyPC](https://github.com/dbalsom/martypc) (MIT).
- The CPU tests are Daniel Balsom's [SingleStepTests](https://github.com/SingleStepTests)
  (MIT).
- The AdLib's OPL2 is Mitsutaka Okazaki's
  [emu8950](https://github.com/digital-sound-antiques/emu8950) (MIT).
- [SDL](https://libsdl.org) 3 for the window, the sound and the input

## Licence

[MIT](LICENSE); the fonts in esp32pc's `components/ibmpc/font.c` are CC BY-SA 4.0.
