# sdlpc to do

Proposed work in priority order. Changes to the PC itself go into
[esp32pc](https://github.com/rlucencic/esp32pc)'s core; this list is about
checking it on the desktop. The board work (profiling on the MaTouch, the
external AT BIOS) is in esp32pc's `TODO.md`.

Where it stands (2026-12-02, the Linux PC): a PC/AT with an 80286 at
12 MHz, VGA and 640 KB + 4 MB boots MS-DOS 6.22 from a hard disk image,
loads HIMEM and SMARTDrive 5.01, and runs Windows 3.0 in Standard Mode to
Program Manager, in a window. The sound's pacing has settled: the queue at
62 ms, the rate correction +0.1%, never dry in 12 minutes. The nightly
smoke test boots FreeDOS from a hard disk (`pc = FREEDOS13.hdd` in the Pi's
`~/sdlemu/smoke.conf`) on the default choices: real mode only.

1. **A 386DX at 33 MHz.** The user asked for it (2026-12-03): sdlpc gets a
   386DX-33, the Tab5 none in the end (too slow), the MaTouch nothing. The core's 386, the
   machine's part and their tests are esp32pc's `TODO.md` 1; here, once its
   core steps are in:
   - Done 2026-12-04: a machine of its own, "386" beside the PC/XT and PC/AT
     (the user's call), in `src/settings.c` and `src/main.c`: the 386SX-16,
     DX-20, DX-25 and DX-33 (its default), VGA, `640 KB + 4 MB`, the AT's
     memory rows; the status line "A 386: an 80386DX at 33 MHz with a 387",
     V86 mode and paging. The core's 386 is compiled for the host builds
     (`X86_HAS_386` off `ESP_PLATFORM`); the boards offer none (the Tab5
     ran a DX-20 at 43% of real time: esp32pc's `TODO.md` 1).
   - Done 2026-12-04: its Super VGA, the user's choice: a Video Seven VGA
     with 1 MB (esp32pc's CLAUDE.md, "The Video Seven VGA"), the Video
     row's fifth button, "Video 7", the 386's only and its default
     (`VIDEO_V7`, NVS `video` 4); the status line's "Video Seven VGA (1
     MB)". Checked headless (`SDL_VIDEO_DRIVER=offscreen`, the console's `T`
     and `s`): Windows 3.1 in 386 Enhanced Mode at 1024 x 768 x 256 with
     its Video 7 drivers, here and on the Pi.
   - Done 2026-12-04, on the Pi 5 (headless, `../sdlemu/tools/pi.sh sdlpc
     build`, a scratch data folder): the DX-33 at 100% with the emulation's
     thread at 12-20% of a core: the benchmark floppy, TOPBENCH looping in
     DOS and in a DOS box under 386 Enhanced Mode, Windows 3.1 at 1024 x
     768 x 256 idle and with Flying Windows (the window's thread 13-24%);
     DOS at its prompt took 41% until the core's segment windows were fixed
     (esp32pc's CLAUDE.md, the lessons): 12%. Not yet in a window by hand,
     with sound, here or on the Pi.
   - Checked by: Windows 3.1 in 386 Enhanced Mode in the window (`win /3`,
     Help > About, a DOS box windowed and full screen), on the Linux PC and
     the Pi (an image in `~/sdlemu/pc/`, kept out of git), `i`'s speed line
     at 100% (the host runs the AT ~200 times real time: no speed question
     at 33 MHz), and the smoke test's entries as before. Then 386 Enhanced
     Mode as a smoke test entry too, as 2 does for 3.0's Standard Mode
     (done 2026-12-19: 2).

   Small here; it waits for esp32pc's core work.

2. **Windows 3.0 in the smoke test.** Add a second PC entry to
   `../sdlemu/tools/smoke.py`:
   - The choices: PC/AT, `80286 12 MHz`, VGA, `640 KB + 4 MB`.
   - The image: a smoke.conf name (say `pc-win`) for an MS-DOS 6.22 +
     Windows 3.0 image in the Pi's `~/sdlemu/pc/`, kept out of git. Use one
     whose CONFIG.SYS has had Windows' `SMARTDRV.SYS` line removed (see 6).
   - The steps: boot in warp, `T win\n`, wait for Program Manager, and
     compare its picture with a reference.

   Standard Mode leans on esp32pc's newest work: the CMOS shutdown byte 09h
   that returns Windows' DOS extender to real mode (esp32pc 895bd51), and the
   286's protected mode. Today nothing checks either nightly. Look at the
   recorded reference at its own size, and run the suite twice: the picture
   must not depend on timing (sdlemu's CLAUDE.md, Lessons).
   - Done 2026-12-19, three entries (sdlemu's `smoke.py`, CLAUDE.md's
     smoke row): `pc-win30` (the AT's 286 at 12 MHz, VGA, 4 MB, Windows
     3.0 in Standard Mode), `pc-win31` (the 386: 386 Enhanced Mode, the
     Video Seven at 1024 x 768 x 256; an image set up on the 386, the
     286's lacking WIN386.EXE) and `pc-wfw` (the 486, WfW 3.11), images in
     the Pi's smoke.conf. Each boots DOS in warp, types `win notepad`, two
     lines into Notepad through Windows' keyboard driver and Alt+H, A:
     the About box names 3.1's mode, 3.0's counts the characters (102 of
     102), WfW's the memory free (19,780 KB of 15 MB). Passed twice in a
     row against the references (~25 s each); with the PIC's withdrawn
     requests undone (esp32pc 8ec9fdd) `pc-wfw` failed: no key taken.

3. **Sound, measured.** Done (2026-12-20, Pi 5 via `pw-record --target 0` linked
   to `SDL Application:output_FL/FR` on PC/AT 80286 12 MHz):
   - PC speaker (PIT ch 2 440 Hz): `439.23 Hz` FFT peak, `max_zero_run = 1 sample (0.02 ms)`, no holes.
   - AdLib (OPL2 ch 0 sustained 440 Hz): `439.20 Hz` FFT peak, `max_zero_run = 1 sample (0.02 ms)`, no holes.
   - Sound Blaster (0x220 DMA ch 1 440 Hz): `439.17 Hz` FFT peak, `max_zero_run = 1 sample (0.02 ms)`, no holes.
   - Pacing after 37 s: `63 ms queued, rate -0.099%, ran dry 0 times` (well inside ±1%).

4. **The mouse in Windows 3.0, by hand.** Done (2026-12-20): verified on macOS
   in Windows 3.0 Program Manager (PC/AT 80286 12 MHz, VGA 640×480 16-colour,
   COM1 Microsoft serial mouse); click-to-capture, movement, clicking, and
   `Ctrl+Cmd+G` release work smoothly.

5. **Folders as drives.** Done (2026-12-19): mounted `DOSAPPS/` as `D:` in
   `sdlpc` (`8 MB, read only`, 2 KB clusters) with FreeDOS 1.3 on `C:`;
   checked `D:`, `DIR`, `DIR SUB`, and running `HELLO.COM` (`FOLDER DRIVE OK!`).

6. **Notes.** Done (2026-12-19): updated `sdlpc/CLAUDE.md` with current PC/XT,
   PC/AT, 386, 486, folders-as-drives, and the Windows 3.0 `SMARTDRV.SYS`
   DOS 6.22 note.

7. **A 486, and the 386 and 486 in the debugger** (the user's request,
   2026-12-19). The 386 is item 1 (the 386SX-16 to DX-33, Windows 3.1's
   386 Enhanced Mode at 100% on the Pi; left there: the checks by hand).
   Next, desktop only as the 386 (the boards' firmware as it is):
   - **A 486** beside the 386 on the Model row, say the 486SX-25, DX-33 and
     DX2-66. The core's part goes into esp32pc's `TODO.md`: what the 486
     adds to the 386 (BSWAP, XADD, CMPXCHG, INVD, WBINVD, INVLPG), the FPU
     on the chip (the DX's; none on the SX), CR0's NE, WP, AM, NW and CD,
     EFLAGS' AC with the alignment check, CPUID on the later ones, the 8 KB
     cache as timing only, and the clock doubling of the DX2.
   - **The debugger** (esp32emu's `x86_dbg.c`): it shows the 286's view on
     the 386 too, the 16-bit registers and 24-bit addresses. Wanted: EAX to
     ESP, EIP, EFLAGS, FS, GS, CR0 and CR3, addresses past 16 MB, linear
     addresses through the descriptors in protected mode and V86, and the
     disassembler's 32-bit forms. The esp32emu Debugger user manual (the
     user's claude.ai doc) says this in its Limitations and its machine
     table ("a 486 planned"): change both when it lands.
   - **Checks**: TOPBENCH on each model against published figures (as the
     386's were), Windows 3.11 and a DOS extender (DOS/4GW) game on the
     486, and the debugger stepping 32-bit code.
   - Done 2026-12-19: the 486 machine ("486" on the Machine row: the
     486SX-25, DX-33 and DX2-66, its default, the DX2's `khz` its bus's
     33000; the Coprocessor row "Built in", the SX's "None"; the Video
     Seven, 640 KB + 15 MB), the core's part (esp32pc's `TODO.md` 6,
     CLAUDE.md "The 486"), the debugger's 32-bit view and the
     disassembler's 32-bit forms (esp32emu's `x86_dbg.c`, `x86_dis.c`).
     TOPBENCH: the SX-25 109, the DX-33 133, the DX2-66 186, within or by
     the database's real 486s; Windows 3.1 in 386 Enhanced Mode with a DOS
     box; on the Pi 5 (headless) all three at 100% of real time, the DX2-66
     61-64% of a core in DOS and under Windows, the DX-33 38%, the SX-25
     30%; the debugger's registers and disassembly in WIN386's ring 0 code
     and a DOS box (V86), through its protocol. Windows for Workgroups 3.11
     and DOOM 1.1 (DOS/4GW) on the DX2, at 100% on the Pi 5 (73% and 75%
     of a core). DOOM's speed against real 486s (2026-12-19): DOOM 1.9's
     benchmark, demo3, 27.2 fps on the DX2-66 (real ones 24.7-34.6 with
     VLB video), 19.2 on the DX-33, 14.9 on the SX-25 (esp32pc's CLAUDE.md,
     "The 486"). Left: the debugger stepping from VS Code, the window by
     hand, sound.

8. **Windows 95 and a CD-ROM.** Done 2026-12-21 (esp32pc's `TODO.md` 7,
   CLAUDE.md "The CD-ROM"): the Disks page's fifth drive, "CD-ROM" (`.iso`
   files; the web page takes uploads up to 800 MB), on the AT, 386 and 486
   (the 386's and 486's there from power-on, empty, since 2026-12-22: the
   user's "implement cd drive for windows 95, 98, NT 3.51 and NT4";
   checked in all four, discs put in, changed and ejected while they run);
   Windows 95 reads it through its own driver after Add New Hardware
   (`WIN95CD.hdd`, the `pc-win95-cd` smoke test). Windows 95 OSR 2.5
   (4.00.950 C, Internet Explorer 4) set up from its ISO through the drive
   (`WIN95OSR25.hdd`, the `pc-win95-osr25` smoke test; README). C: in protected
   mode under both since the same day (esp32pc's CLAUDE.md, "Windows 95's
   own disk driver"). The Network row: an NE2000 on usernet, with DHCP
   (esp32pc's CLAUDE.md, "The NE2000"; `WIN95NET.hdd`, `pc-win95-net`).

9. **More than 16 MB, then Windows 98.** Done 2026-12-21: the 486's and
   386DX's Memory row offers 31 and 63 MB (esp32pc's CLAUDE.md, "The 386").
   Windows 98 SE set up from its CD the same day (esp32pc's CLAUDE.md,
   "Windows 98 SE"; `~/sdlemu/pc/WIN98.hdd`, Network on). Its floppies in
   protected mode since 2026-12-22 (the BIOS's INT 40h; HSFLOP's stale
   registry cache deleted on that disk).
10. **Windows NT 4.0 on the 486.** The user's request (2026-12-21): from
   https://archive.org/details/win-nt-4-en-sp-6.-nt-4-alive (English, SP6).
   The plan and what NT needs from the machine: esp32pc's `TODO.md` 8.
   Done 2026-12-22: 1024 x 768 x 256 on the Video Seven, the NE2000 by
   DHCP (esp32pc's CLAUDE.md, "Windows NT 4.0"); sdlemu's `pc-nt4` smoke
   test.
11. **Windows NT 3.51 with SP5 on the 386DX-33.** The user's request
   (2026-12-22): NTWKS351.ISO from https://archive.org/details/ntwks-351_202210
   and SP5_351I.EXE from https://archive.org/details/sp-5-351-a; 32 MB, VGA,
   IDE disk, CD-ROM; to the desktop reporting Service Pack 5 (esp32pc's
   `TODO.md` 9 has it as given).
   Done 2026-12-22: SP5 (build 1057) on the 386DX-33 with 31 MB, the VGA
   and the NE2000 by DHCP; the 386 core's TF through REP fixed for its
   Setup (esp32pc's CLAUDE.md, "Windows NT 3.51"; `~/sdlemu/pc/WINNT351.hdd`,
   the Video Seven at 1024 x 768 x 256 since); sdlemu's `pc-nt351` smoke test.
12. **Pentium (75 / 100 / 120 MHz).** Done 2026-12-26/27: "Pentium" on the
   Machine row (75 / 100 / 120 MHz, built-in FPU, Video Seven, 63 MB
   default RAM; `.cue` audio CDs also accepted on CD-ROM). Checked:
   TOPBENCH 0.40c (P75 263, P100 292, P120 310), Windows 98 SE and Windows
   NT 4.0 SP6a (4 MB PSE kernel pages, DHCP, CD-ROM), sdlemu's `pc-pentium`
   smoke test on Pi 5, and 100% real time on Pi 5 across 75 / 100 / 120 MHz
   (63% / 83% / 94% of a core on `BENCH.img`).
13. **Sound Blaster 16 on 386 / 486 / Pentium.** Done 2026-12-27:
   `s_cfg.sb16 = settings.cpu >= X86_80386` (DSP 4.05, 16-bit/8-bit stereo
   DMA on ch 5/1, CT1745 mixer at `224h`/`225h`, `BLASTER=A220 I7 D1 H5 T6`);
   XT/AT stays SB 2.01. Checked via `sb16_test` (114/114) and `sound.S` on
   macOS and Pi 5.

## Roadmap (2026-12-30)

- [x] Add writable folder drives. (Done 2026-12-30: added sector write overlay + in-place host file persistence in `esp32pc/folder.c` and enabled writable folder drives on desktop builds in `esp32pc/disk.c`.)
- [x] Add MPU-401 / General MIDI support. (Done 2026-12-30: MPU-401 UART mode on `330h`/`331h` in `esp32pc` + Sound Blaster MIDI wired to TCP `127.0.0.1:2334` in `sdlpc`.)
- [x] Add higher-res SVGA (S3 / Cirrus / VESA LFB) for Windows 95/98/NT. (Done 2026-12-30: upgraded VBE 1.2 to VBE 2.0 with Linear Framebuffer at `0xE0000000` for 640x480/800x600/1024x768 256-colour modes in `esp32pc/vga.c` + `bios_vga.c`, plus PCI display BAR0 in `esp32pc/pc.c`.)
- [x] Add Sound Blaster Pro/16 mixer and PCI bus polish. (Done 2026-12-30: added SB Pro stereo/line mixer registers `0x0E`/`0x2E` alongside CT1745 SB16 mixer in `esp32pc/sound.c`, and PCI Configuration Mechanism #1 at `0xCF8-0xCFF` exposing Intel 440FX host bridge + PIIX3 ISA/IDE bridges on 386+ in `esp32pc/pc.c`.)
