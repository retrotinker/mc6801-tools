# mc6801-tools

Unix-style development tools for the Motorola MC6801 and MC6803
microprocessors, and for machines built around them such as the Tandy
MC-10: an assembler, a linker, a librarian, tools to inspect and
convert the results, and a simulator to run them in tests.

| Tool | Does |
|:-----|:-----|
| `as01` | Assembles a source file into a relocatable object module, or an absolute binary image |
| `ld01` | Links object modules and libraries into a program, laid out by default or by a linker script |
| `ar01` | Builds and maintains libraries of object modules |
| `objdump01` | Shows what's in object files, libraries and executables, including a disassembly; also installed as `nm01` and `size01` |
| `objcopy01` | Converts a program to S-records, Intel hex, a raw binary, or an MC-10 cassette file or audio |
| `sim6801` | Runs MC6801, HD6301 and MC6800 programs with no display, for automated tests (see [sim6801/README.md](sim6801/README.md)) |

## Features

* **Modules and libraries.** Split a program into modules that import
  and export symbols, and collect reusable modules into libraries.
* **Linker scripts**, a subset of GNU `ld`'s: place code and data in
  ROM and RAM, keep initialized data in ROM and copy it to RAM at
  start-up, put a vector table at `$FFF0`, define symbols, and write
  S-records or Intel hex directly.
* **Page zero.** Variables that a script puts in the MC6801's internal
  RAM get short direct addressing (`DPAGE`), and the linker checks that
  they really are in page zero.
* **The HD6301 and the MC6800 too.** `as01 -c 6301` adds the Hitachi
  HD6301/HD6303's instructions (`AIM`, `OIM`, `EIM`, `TIM`, `XGDX`,
  `SLP`); `as01 -c 6800` keeps to the MC6800/MC6802/MC6808's, and warns
  about a branch its `CPX` can't support. Objects and programs record
  which processor they need, and `ld01 -c` checks a program needs no
  more than its processor has.
* **Uninitialized data** (`.BSS`, common blocks) takes no space in the
  program file.
* **A simulator for tests.** `sim6801` loads S-records, Intel hex or
  raw binaries and reports where and why the program stopped, with the
  registers and memory; or, with `--io`, gives it sim6809's I/O block
  (character I/O, exit status, interrupts, a timer and a cycle counter),
  with each processor's cycle counts from its data sheet.
* **Tested by running.** `make check` compares over 500 outputs of the
  tools with references, and runs programs that the tools build on
  `sim6801`, including cassette files decoded as the MC-10 would load
  them; then it runs the simulator's own tests.

## Installing

Fedora packages are attached to each
[release](https://github.com/retrotinker/mc6801-tools/releases):
`mc6801-tools` (the tools and their man pages), `mc6801-tools-doc`
(the user's manual and a demo program) and `sim6801` (the simulator,
its man page and manual).

To build from source, you need a C compiler and `make`:

    make
    make check          # optional: the regression tests (need python3, groff)
    sudo make install

This installs the tools (with `sim6801`) in `/usr/local/m6801-tools`,
so add that to your `PATH`, and the man pages in `/usr/local/share/man`.
Set `PREFIX` and `MANDIR` to install elsewhere.

## An example

This program prints a message on the MC-10's screen, using the output
routine in the MC-10's ROM:

    ; hello.s - print a message on the MC-10 screen
            LOC     0
            ENTRY   start

    start   ldx     #msg
    loop    ldaa    ,x              ; next character
            beq     done            ; zero byte ends the string
            inx
            pshx
            ldx     $ffde           ; ROM character output routine
            jsr     ,x
            pulx
            bra     loop
    done    rts

    msg     fcc     "HELLO, WORLD!"
            fcb     $0d,0

Assemble it, link it to load at `$434C`, and convert it to a cassette
audio file:

    as01 -o hello.o hello.s
    ld01 -T0x434c -o hello.aout hello.o
    objcopy01 -O wav -n HELLO hello.aout hello.wav

Play `hello.wav` into the MC-10's cassette input (or load it into an
emulator), type `CLOADM`, then `EXEC`. For other machines,
`objcopy01 -O srec` writes S-records instead.

The `demo` directory has a larger program, built from several modules
and a library.

## Documentation

* `doc/mc6801-tools-manual.pdf`: the user's manual, from a first
  program through modules, libraries and linker scripts to a complete
  ROM program, with every instruction's opcodes. (`make -C doc` rebuilds
  it, with `pandoc` and LaTeX.)
* `doc/man/`: the manual pages, installed by `make install`.
* `sim6801/docs/sim6801.pdf`: the simulator's manual, and
  `sim6801/docs/man/sim6801.1` its manual page.
* `doc/design/`: the design documents for linker scripts, direct-page
  addressing, the 2.0 layout and the MC6800.
* `doc/history/`: the
  [blog post](doc/history/2024-01-expanded-tool-demo.md) that
  introduced the tools' modules, libraries and start-up code in 2024.

## Heritage

The tools are derived from the MC6809 configuration of the tools of
Bruce Evans' C compiler, as maintained in the
[dev86](https://github.com/lkundrak/dev86) package for Linux.

The assembler's syntax follows (and may be compatible with) section C.5
of the
[Introl-C Compiler Reference Manual](http://www.swtpc.com/mholley/Introl/REF.pdf).
Its object files are in the Introl linkable binary file format, described
in the
[Introl Linker and Loader Reference Manual](http://www.swtpc.com/mholley/Introl/LOAD.pdf).

## License

GNU General Public License, version 2 (see `COPYING`); a few files are
under the GPL version 2 or later, or the LGPL version 2 or later, as
their notices say. The simulator, `sim6801/`, is under the MIT license
(see `sim6801/LICENSE`), as is the instruction table it shares with
`objdump01`, `ld/m6801ops.c` and `ld/m6801ops.h`.
