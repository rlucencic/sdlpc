# rpi5pc

An IBM PC/XT or PC/AT for the Raspberry Pi 5, in a window of its own:
[esp32pc](https://github.com/rlucencic/esp32pc)'s PC (with esp32emu's x86
core) on the [rpi5emu](https://github.com/rlucencic/rpi5emu) runtime.

- The PC/XT (an 8088 at 4.77 MHz or an 8086 at 8 MHz) and the PC/AT (an
  80286 at 6, 8 or 12 MHz, with up to 15 MB of extended memory and
  protected mode), a CGA, Hercules, EGA or VGA card, an AdLib and a Sound
  Blaster, an 8087/287, two floppy drives and two hard disks for disk
  images or folders, a serial mouse, a printer port (PRINTER.TXT), a
  built-in BIOS: no ROM images needed.
- The setup screen (machine, processor, coprocessor, video, memory, sound,
  the drives), the web page for the disk images (files and folders dropped
  on it become a FAT disk in the browser), the console, as the rest of the
  family.

## Building

See [rpi5emu](https://github.com/rlucencic/rpi5emu#building): esp32emu,
rpi5emu, esp32pc and rpi5pc cloned side by side, then

```sh
cd rpi5pc && cmake -S . -B build -G Ninja && cmake --build build
```

## Running

```sh
build/rpi5pc                                  # the setup screen first
build/rpi5pc -S --choice Machine=PC/AT --choice Video=VGA
build/rpi5pc dos622.img                       # with a disk in A:
```

Disk images (IMG, IMA, VFD, FLP, HDD, VHD) and folders as drives live in
`~/rpi5emu/pc/`. The keyboard by position (US); the mouse after a click in
the window.

## Licence

MIT.
