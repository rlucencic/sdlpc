<h1 align="center">sdlpc</h1>

<p align="center">
  <b>An IBM PC/XT, PC/AT, 386 or 486 in an SDL 3 window on Linux or macOS.</b><br>
  The PC/XT (an 8088 at 4.77 MHz, or an 8086 at 8 MHz), the PC/AT (an 80286 at 6, 8 or 12 MHz, with up to 15 MB of extended memory and protected mode), a 386 (an 80386SX at 16 MHz or a DX at 20, 25 or 33 MHz) and a 486 (an 80486SX at 25 MHz, a DX at 33 or a DX2 at 66), a CGA, Hercules, EGA or VGA card (the 386's and 486's a Video Seven Super VGA too), an AdLib and a Sound Blaster, an 8087, 287 or 387 coprocessor (the 486DX's on the chip), two floppy drives and two hard disks for disk images or folders, a serial mouse, a printer port, a built-in BIOS: no ROM images needed.
</p>

<p align="center">
  <img alt="Raspberry Pi 5" src="https://img.shields.io/badge/Raspberry%20Pi-5-c51a4a">
  <img alt="Linux arm64 and amd64" src="https://img.shields.io/badge/Linux-arm64%20%7C%20amd64-333">
  <img alt="macOS arm64" src="https://img.shields.io/badge/macOS-arm64-333">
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

sdlpc runs [esp32pc](https://github.com/rlucencic/esp32pc)'s PC on 64-bit Linux (arm64 and amd64) and Apple Silicon macOS. SDL 3 provides the window, sound and input. The machine is the
same code as on the ESP32 boards: esp32pc's platform-independent core with its own BIOS
and [esp32emu](https://github.com/rlucencic/esp32emu)'s x86 core, on
[sdlemu](https://github.com/rlucencic/sdlemu), the family's desktop runtime: a setup
screen in the window, sound, the host's keyboard and mouse, a web page on your network and a
console.

No ROM images are needed: the BIOS is part of the emulator, written for it. It has IBM's
entry points and tables where programs look for them, and it works the emulated chips
through their ports, as the real one does.

It belongs to the SDL desktop family of the ESP32 emulators:
[sdlzx](https://github.com/rlucencic/sdlzx) (ZX Spectrum),
[sdlcpc](https://github.com/rlucencic/sdlcpc) (Amstrad CPC),
[sdlcbm](https://github.com/rlucencic/sdlcbm) (Commodore 64 and 128),
[sdlcoco](https://github.com/rlucencic/sdlcoco) (Tandy Color Computer 2 and 3),
[sdlgs](https://github.com/rlucencic/sdlgs) (Apple IIGS),
[sdlmsx](https://github.com/rlucencic/sdlmsx) (MSX1 and MSX2),
[sdlxl](https://github.com/rlucencic/sdlxl) (Atari 800XL and 130XE),
[sdlste](https://github.com/rlucencic/sdlste) (Atari STE),
[sdlmac](https://github.com/rlucencic/sdlmac) (Macintosh Plus, SE, Classic),
[sdlmac2](https://github.com/rlucencic/sdlmac2) (Macintosh LC and II),
[sdlmac3](https://github.com/rlucencic/sdlmac3) (Macintosh LC II and LC III),
[sdlarc](https://github.com/rlucencic/sdlarc) (Acorn Archimedes),
[sdlami](https://github.com/rlucencic/sdlami) (Amiga 500, 2000, 600, 1200),
[sdlql](https://github.com/rlucencic/sdlql) (Sinclair QL),
[sdlelectron](https://github.com/rlucencic/sdlelectron) (Acorn Electron),
[sdloric](https://github.com/rlucencic/sdloric) (Oric Atmos),
[sdlcoupe](https://github.com/rlucencic/sdlcoupe) (SAM Coupé),
[sdlpcw](https://github.com/rlucencic/sdlpcw) (Amstrad PCW).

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
- **The 386**: real, protected and V86 mode, paging, a 387; MS-DOS with EMM386, Windows
  3.1's 386 Enhanced Mode with its DOS boxes.
- **The 486**: the 386's and its own instructions (BSWAP, XADD, CMPXCHG, CPUID on the DX2,
  INVLPG), the FPU on the chip, the alignment check, its clocks with an 8 KB cache; the
  DX2-66 at full speed on the Pi 5 in Windows 3.1's 386 Enhanced Mode.
- **CGA and Hercules**, drawn from the 6845's registers; **EGA and VGA** with 256 KB in
  four planes and the cards' logic, drawn from their registers: mode 13h, mode X, 640 x 480
  in 16 colours, 80 x 50 text, the split screen, panning, the VGA's DAC.
- **A Video Seven VGA** on the 386 and 486: 1 MB, 256 or 16 colours up to 1024 x 768, 132-column
  text, its hardware mouse pointer, its BIOS's functions and VESA's. Windows 3.1's own Video 7 drivers (up to 1024 x 768 in 256 colours, in 386
  Enhanced and Standard Mode) and its Super VGA driver (800 x 600 in 16) run on it.
- **The speaker**, an **AdLib** (OPL2 through emu8950) and a **Sound Blaster 2.0**
  (`SET BLASTER=A220 I7 D1 T3`).
- **The coprocessor**: an 8087 beside the XT's 8088 or a 287 beside the AT's 286, exact to
  the last bit.
- **A Microsoft serial mouse** on COM1, **a printer** on LPT1 whose pages go into
  `PRINTER.TXT` in the data folder's `pc/`.

**Drives**
- Floppies of 160 KB to 2.88 MB (`.img`, `.ima`, `.vfd`, `.flp`), hard disks (`.hdd`,
  `.vhd`, or a large `.img`) up to 504 MB. The Disks page creates formatted
  hard disks from 10 to 256 MB, rounded down to whole cylinders.
- **Folders as hard disks**: a folder inside `~/sdlemu/pc` goes into C: or D: as a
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
  mouse to the machine, Ctrl+Alt+G takes it back; a gamepad gives keys (the d-pad or the
  left stick the cursor keys, A and X Space, B and Y Return, Start Return, Back Esc)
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

- 64-bit Linux (including Raspberry Pi 5), Apple Silicon macOS, or Windows x64 or ARM64
  (Visual Studio's C compiler) with SDL 3.4 or newer. See [desktop build dependencies](https://github.com/rlucencic/sdlemu#building).
- [esp32emu](https://github.com/rlucencic/esp32emu), [sdlemu](https://github.com/rlucencic/sdlemu)
  and [esp32pc](https://github.com/rlucencic/esp32pc), cloned next to this project
- A DOS to boot: FreeDOS's floppy edition is a good first disk

### 2. Build

```sh
git clone https://github.com/rlucencic/esp32emu.git
git clone https://github.com/rlucencic/sdlemu.git
git clone https://github.com/rlucencic/esp32pc.git
git clone https://github.com/rlucencic/sdlpc.git && cd sdlpc
cmake -S . -B build -G Ninja && cmake --build build
```

### 3. First start

1. `build/sdlpc`: the setup screen opens in a window.
2. Choose the machine, processor, video and memory, and click **Start**.
3. Put disk images (or a folder of DOS programs) into `~/sdlemu/pc/`, drop them on the
   window or the web page, and insert them on the setup screen's **Disks** page. Without
   a boot disk the BIOS waits for one.

## Using it

| To | Do |
|---|---|
| Get back to the setup screen | Ctrl+Alt+M (the machine waits meanwhile) |
| Full screen | Ctrl+Alt+F |
| Give the mouse to the machine, take it back | A click in the window; Ctrl+Alt+G (a DOS mouse driver, CTMOUSE or MOUSE.COM, finds it on COM1) |
| Run as fast as it goes (warp) | Ctrl+Alt+W, again for real speed |
| Take a screenshot | Ctrl+Alt+S (into `~/sdlemu/screenshots`), or the console's `s` |
| Insert an image | The setup screen's **Disks** page, drop it on the window or the web page, or name it on the command line: `build/sdlpc freedos.img` |
| Use a folder as a hard disk | Put it into `~/sdlemu/pc/`; it shows as `NAME/` in the drive lists |
| Start straight into the machine | `build/sdlpc -S`, with the setup screen's rows as `--choice`: `build/sdlpc -S --choice Machine=PC/AT --choice Video=VGA` |
| Make a blank hard disk bootable | FreeDOS's `SYS C:`, or DOS's `FORMAT C: /S` |
| Show the window on another computer | Log in with `ssh -C -Y <the Pi>` and start it there: fine for still pictures; games want the Pi's own monitor |

Images live in `~/sdlemu/pc/`, settings in `~/.config/sdlemu/settings.ini`; the inserted
images are remembered across starts. `build/sdlpc --help` lists the options.

For Windows for Workgroups 3.11 on the 486, select **Video 7 (1Mb, 1024x768
256 colors, small fonts)** in Windows Setup using the Workgroups disks.
To start a prepared image named `WFW311V7.hdd`, run
`build/sdlpc -S --choice Machine=486 --choice 'Video=Video 7' ~/sdlemu/pc/WFW311V7.hdd`
and type `win` at the DOS prompt.

### Windows 95 RTM on the 486

Start a prepared disk with
`build/sdlpc -S --choice Machine=486 --choice 'Video=Video 7' ~/sdlemu/pc/WIN95V7.hdd`.
To install from your own media, start with a bootable MS-DOS 6.22 FAT16
disk (256 MB tested). Put the CD's `WIN95` directory under
`~/sdlemu/pc/W95RTM/` and select `W95RTM/` as D: on the Disks page before
booting. At the DOS prompt run `D:`, `CD WIN95`, then `SETUP`.
Choose Typical, skip the startup floppy, and use your own product ID.

Windows detects **Video Seven VRAM/VRAM II/1024i**. In Display Properties,
select 256 Color and 1024 × 768 on the Settings tab, then restart.
The desktop boots without D: afterwards. Keep the installation files
available for adding components. To open a windowed MS-DOS Prompt,
choose Start > Run and enter `command`.

For the English desktop smoke test, disable the Welcome screen at startup,
shut down Windows, and set `pc-win95 = WIN95V7.hdd` in `~/sdlemu/smoke.conf`.
The `pc-win95` test opens Notepad, types text and right-clicks through
the serial mouse. The `pc-win95-dos` test uses the same disk to scroll
text in a DOS window and check that the desktop stays intact.
The console command `M dx dy buttons` sends relative motion with
button mask 1 for left, 2 for right or 0 to release both.

### CD-ROM

The AT, 386 and 486 machines have an ATAPI CD-ROM drive on the secondary
IDE channel (170h, IRQ 15) for data CDs as `.iso` images. Put one in the
**CD-ROM** drive on the Disks page, or name it on the command line after
the hard disk:
`build/sdlpc -S --choice Machine=486 --choice 'Video=Video 7' ~/sdlemu/pc/WIN95CD.hdd ~/sdlemu/pc/mydisc.iso`.
On the 386 and 486 the drive is there from the start, empty until a disc
goes in, so Windows 95, 98, NT 3.51 and NT 4.0 find it without one (the
AT's appears with the first image and stays, empty, after an eject).
Discs can be changed and ejected while it runs. A change leaves the drive
empty for 4.5 seconds first, as changing a disc by hand would, so that
Windows NT notices the old one go; reading it in that time gets "not
ready" (Retry). Audio tracks (CUE/BIN) aren't supported.

- **DOS** needs a CD-ROM driver and an extension: for example
  `DEVICE=C:\UDVD2.SYS /D:SDLCD` in CONFIG.SYS and `SHSUCDX /D:SDLCD` (or
  MS-DOS's `MSCDEX /D:SDLCD`) in AUTOEXEC.BAT. The disc is then the next
  drive letter.
- **Windows 95** has its own driver. Start it once with a disc in, run
  Start > Run `control sysdm.cpl,Add New Hardware` and let it search: it
  finds a second **Standard IDE/ESDI Hard Disk Controller**. Click Finish,
  restart, and the disc is D: in Explorer, with no DOS drivers. With the
  DOS drivers above instead, it uses them in MS-DOS compatibility mode.
- **Windows 98, NT 4.0 and NT 3.51** set up from their CDs use their own
  drivers. NT 3.51 asks for a disc (Abort, Retry, Ignore) when one it was
  reading has gone: put one in and choose Retry.

`WIN95CD.hdd` is `WIN95V7.hdd` set up that way. The `pc-win95-cd` smoke test
(`pc-win95-cd = WIN95CD.hdd` in `~/sdlemu/smoke.conf`) makes its own ISO and
opens its README.TXT in Notepad.

### Windows 95 OSR 2.5 from its CD

OSR 2.5 (4.00.950 C, with Internet Explorer 4) installs straight from its
ISO. Start the 486 with a bootable MS-DOS 6.22 disk (256 MB tested) whose
CONFIG.SYS and AUTOEXEC.BAT load a CD-ROM driver (UDVD2 and SHSUCDX from
FreeDOS's repositories work), and the ISO in the CD-ROM drive. Run
`D:\WIN95\SETUP`. The product key boxes move on by themselves as you type.
Choose Typical, tick **CD-ROM Drive** on the Analyzing Your Computer page,
and skip the startup disk. Setup finds the secondary IDE controller itself,
so Windows uses its own CD-ROM driver after the first restart. Internet
Explorer 4's setup follows (about 10 minutes in warp). Then set 256 colours
and 1024 × 768 in Display Properties (Setup picks the Video Seven), restart,
and REM the DOS CD-ROM lines that Setup leaves in CONFIG.SYS and AUTOEXEC.BAT.

`WIN95OSR25.hdd` is such a disk. The `pc-win95-osr25` smoke test
(`pc-win95-osr25 = WIN95OSR25.hdd`) opens the generated CD's README.TXT on it.

### More than 16 MB

The 486 and the 386DX also offer **640 KB + 31 MB** and **640 KB + 63 MB**
on the Memory row (the 286's and 386SX's 24-bit bus stops at 15 MB). DOS
and Windows find it through the BIOS (INT 15h AH=88h, E801h, E820h):
MS-DOS 6.22's MEM shows 64,512 KB of XMS, and Windows 95 reports 64 MB.

### Network

Set **Network** to On on the setup screen (the AT, 386 and 486) for an
NE2000 at I/O 300h, IRQ 3, connected to a private network through this
computer: 192.0.2.0/24, with the PC at 192.0.2.15 (handed out by DHCP),
the gateway and this computer at 192.0.2.2 (its 127.0.0.1), and DNS at
192.0.2.3. The PC can reach this computer, the LAN and the internet with
no setup on the host and no privileges. To reach the PC from outside,
forward ports with `SDLPC_FORWARDS=<port>:<the PC's port>[,...]`
(127.0.0.1 only).

- **DOS**: a packet driver such as Crynwr's `NE2000 0x60 3 0x300` and
  mTCP (`DHCP`, then `PING`, `HTGET`, `FTP`, `TELNET`); both are in
  FreeDOS's repositories.
- **Windows 95**: Add New Hardware finds an **NE2000 Compatible** card and
  installs the network from the Windows CD. Add the TCP/IP protocol in
  the Network control panel, which uses DHCP by default, and restart.
  Choosing **Windows Logon** as the primary network logon avoids the logon
  box at every start. `winipcfg` shows the address.

`WIN95NET.hdd` is `WIN95OSR25.hdd` set up that way. The `pc-win95-net` smoke
test (`pc-win95-net = WIN95NET.hdd`) checks its address in `winipcfg`.

## How it works

```mermaid
flowchart LR
  subgraph emu [Emulation thread]
    EMU["8088 · 8086 · 80286 · 80386 · 80486 · 8087/287/387<br>8259 · 8253 · 8255 · 8237 · 765<br>CGA · Hercules · EGA · VGA · Video Seven · AdLib · SB"]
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
  DATA[("~/sdlemu<br>pc")]
  EMU <--> DATA
  WEB <--> DATA
```

- **[esp32pc](https://github.com/rlucencic/esp32pc)'s `components/ibmpc`**: the PC and its
  BIOS, platform independent: the same code runs on the ESP32 boards.
- **`src/`**: the glue, esp32pc's `main/main.c` ported: memory, settings, keyboard map,
  drives and status; the picture copier a thread of its own.
- **[sdlemu](https://github.com/rlucencic/sdlemu)**: the window, the setup screen, sound,
  input, the web page (with esp32pc's packer for dropped files), the console, the data
  folder and the settings.
- **[esp32emu](https://github.com/rlucencic/esp32emu)**: the x86 core, the 765 floppy
  controller and the OPL2 (emu8950).

## Development

```sh
../sdlemu/tools/pi.sh sdlpc build        # from another computer: sync to the Pi, build there
../sdlemu/tools/pi.sh sdlpc run          # its window on this computer (ssh -C -Y)
../sdlemu/tools/pi.sh sdlpc headless     # no window: drive it through the console
../sdlemu/tools/console.sh i 's /tmp/shot.png'
```

`CLAUDE.md` has the details: the layout, how it was ported, the checks; esp32pc's own
`CLAUDE.md` and `docs/architecture.md` have the machine's.

## Limitations

- Checked on the Pi through its console and screenshots: the PC/XT and the PC/AT at full
  speed to the BIOS (no DOS disk at hand yet). Not yet by hand in the window, with the
  sound heard, or with DOS and its programs.
- Over X forwarding (`ssh -Y`) every changed picture crosses the network: 8 to 15 a second.
- No Sound Blaster Pro or 16, no MIDI, no network; the folder drives are read only.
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
