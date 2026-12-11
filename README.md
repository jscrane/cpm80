# CP/M

CP/M hardware emulator on Pico, ESP8266 and ESP32, using [r65emu](jscrane/r65emu).

- Digital Research manual for [CP/M 2.2](http://www.gaby.de/cpm/manuals/archive/cpm22htm/)
- useful info [here](http://cpuville.com/Code/CPM-on-a-new-computer.html)
- [cpmtools](https://github.com/lipro-cpm4l/cpmtools) for linux
- software: [z80.eu](http://www.z80.eu/cpmsoft.html), [cpmarchives](http://cpmarchives.classiccmp.org/), [cpm.z80.de](http://www.cpm.z80.de/)

## Building it

```bash
make t=esp32 b=wrover p=cpm30
```

## Creating disks

Install `cpmtools`:

```
$ sudo apt install cpmtools
```

Create a disk image:

```
$ mkfs.cpm foo
```

Copy files into it:

```
$ cpmcp foo bar baz 0:
```

Put it into ```disks/```:

```
$ mv foo disks
```

Edit `disks/drivemap.txt` to assign the new disk to a drive.

## SD Card layout

Use of SD card storage is recommended. Create one with the following layout:

```
/cpm80
  /cpm22
  /cpm30
  /fuzix
  /mpm
  /ucsd
```

Then setting `PROGRAMS` in `config.h` or `Makefile` will run that version.
(Note: `PSRAM` is required to run `cpm30` and `fuzix`.)

If `BOOT_MENU` is set, a boot menu will run before startup, see `Makefile`.

```
boot:

 0 cpm22
>1 cpm30
 2 fuzix
 3 mpm
 4 ucsd
-
FUZIX version 0.4
Copyright (c) 1988-2002 by H.F.Bower, D.Braun, S.Nitschke, H.Peraza
Copyright (c) 1997-2001 by Arcady Schekochikhin, Adriano C. R. da Cunha
Copyright (c) 2013-2015 Will Sowerbutts <will@sowerbutts.com>
Copyright (c) 2014-2023 Alan Cox <alan@etchedpixels.co.uk>
Devboot
484kB total RAM, 420kB available to processes (15 processes max)
Enabling interrupts ... ok.
bootdev: 
Mounting root fs (root_dev=0, ro): OK
Starting /init
init version 0.9.1
Checking root file system.

 ^ ^
 n n   Fuzix 0.4
 >@<
       Welcome to Fuzix
 m m

login: root

Welcome to FUZIX.
# shutdown
Halted.
halt: Invalid argument
```

## Function Keys

- `F1`: machine reset
- `F6`: checkpoint machine state to disk
- `F7`: restore machine state from disk
- `F9`: report current CPU speed
- `F10`: toggle CPU debugging (if compiled with debugging enabled)

## Processors

By default the `z80` processor is used.  The `i8080` processor emulation may be enabled with the compiler flag `-DUSE_I8080`.
It will _not_ work with `Fuzix`!

## History

### CP/M in ROM

The first system was a "CP/M in ROM".

This consisted of two files (see the directory [system](system)):
- `CBIOS.ASM` the "skeletal CBIOS" from Appendix B of the
  [CP/M 2.2 manual](http://www.gaby.de/cpm/manuals/archive/cpm22htm/)
- `CPM22.ASM` CP/M 2.2 itself, from [here](http://cpuville.com/Code/cpm22_asm.txt)

Each of these was assembled to its corresponding `.bin` file by [asm8080](https://sourceforge.net/p/asm8080/)
and from there to `.h` by [makerom](https://github.com/jscrane/emul8/tree/master/util):

```
$ asm8080 CPM22.ASM
$ makerom -bp CPM22.h cpm22 > cpm22.h
```

The ROMs were loaded at addresses `0xe400` (cpm22) and `0xfa00` (cbios), leaving 57kB free.

### Booting CP/M from disk

The next system loaded CP/M from disk, as nature intended. The boot disk `cpma.cpm` comes
from the excellent [emu8080](https://st.sdf-eu.org/i8080/index.html).

A modified 8080 port-mapping supports the BIOS found on this disk (see `io.cpp`). The file
`system/bios8080.asm` (from [z80pack](https://github.com/udo-munk/z80pack/tree/master/cpmsim/srccpm2))
is compatible with this port-mapping scheme --- it's a near ancestor of the BIOS in _emu8080_.

The system tracks for this are broken out into `system/system.bin`. This can be used to create
bootable disk-images as follows:

```
$ mkfs.cpm -b system.bin foo.cpm
```

### z80pack

The current implementation uses a bootable system image produced by [putsys](https://github.com/udo-munk/z80pack/tree/master/cpmsim/srccpm2)
from [z80pack](https://github.com/udo-munk/z80pack) in conjunction with `mkfs.cpm` from `cpmtools`.

The current emulation is now of the machine defined by `z80pack`'s port interface and has successfully booted:
- CP/M 2.2 and 3.0
- [MP/M](https://en.wikipedia.org/wiki/MP/M)
- [UCSD-IV](https://hackaday.com/2025/04/21/remembering-ucsd-p-system-the-pascal-virtual-machine/)
- [Fuzix](https://github.com/etchedpixels/fuzix)

This [BIOS](https://github.com/udo-munk/z80pack/blob/master/cpmsim/srccpm2/bios.asm) has support for hard-disk images (4MB).
