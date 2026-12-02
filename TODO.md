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

1. **Windows 3.0 in the smoke test.** Add a second PC entry to
   `../sdlemu/tools/smoke.py`:
   - The choices: PC/AT, `80286 12 MHz`, VGA, `640 KB + 4 MB`.
   - The image: a smoke.conf name (say `pc-win`) for an MS-DOS 6.22 +
     Windows 3.0 image in the Pi's `~/sdlemu/pc/`, kept out of git. Use one
     whose CONFIG.SYS has had Windows' `SMARTDRV.SYS` line removed (see 5).
   - The steps: boot in warp, `T win\n`, wait for Program Manager, and
     compare its picture with a reference.

   Standard Mode leans on esp32pc's newest work: the CMOS shutdown byte 09h
   that returns Windows' DOS extender to real mode (esp32pc 895bd51), and the
   286's protected mode. Today nothing checks either nightly. Look at the
   recorded reference at its own size, and run the suite twice: the picture
   must not depend on timing (sdlemu's CLAUDE.md, Lessons).

2. **Sound, measured.** Record sdlpc's own PipeWire stream (sdlemu's
   CLAUDE.md: `pw-record --target 0`, then `pw-link` sdlpc's two outputs to
   it; never the default source, which is the microphone).
   - The PC speaker: QBasic's `SOUND 440, 18` and `PLAY` (MS-DOS 6.22 has
     QBASIC). Check the pitch from an FFT and look for holes (runs of exact
     zero).
   - The AdLib and the Sound Blaster: they need a program that plays through
     them, a game or a player from the user's images.

   Check `i`'s sound line after half a minute: the rate correction should
   settle well inside ±1%.

3. **The mouse in Windows 3.0, by hand.** Click in the window to give the
   machine the mouse, play Solitaire and drag in File Manager; Ctrl+Alt+G
   gives it back. esp32pc reports the serial mouse (COM1) in Windows on its
   host build and the Tab5's touchpad; nobody has tried sdlpc's window with
   a real mouse. On the Linux PC, xdotool can do it (sdlemu's CLAUDE.md:
   check the active window before every event).

4. **Folders as drives.** Put a folder of DOS programs into `~/sdlemu/pc/`
   and insert it as D: (it shows as `NAME/` in the drive lists). Check `DIR`,
   subfolders, and running a program from it; it is read-only.

5. **Notes.** CLAUDE.md's "Not yet" line is out of date: DOS boots from a
   disk (the smoke test, MS-DOS 6.22 above) and 12 MHz has run. Record one
   finding there: the "SMARTDrive: Incorrect DOS version" at boot comes from
   Windows 3.0 Setup's `device=C:\WINDOWS\smartdrv.sys` in CONFIG.SYS. That
   driver refuses DOS 6.22, real hardware too; it is not an emulation fault.
   Remove the line: DOS's own `SMARTDRV.EXE` in AUTOEXEC.BAT does the caching.
