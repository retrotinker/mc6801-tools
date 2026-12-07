# sim6801

`sim6801` is a headless simulator for the Motorola MC6801/MC6803 8-bit
microprocessor and, with `-c 6301`, the Hitachi HD6301/HD6303, or with
`-c 6800`, the Motorola MC6800 (MC6802, MC6808). It loads a
program in Motorola S-record, Intel hex or raw binary format, runs it with
no display, and reports the result through standard output and its exit
status. That makes it a good fit for automated tests, scripts and
continuous integration.

It is part of mc6801-tools (the as01 assembler, ld01 linker and their
companions), whose regression tests run on it. It was a project of its
own from mc6801-tools 2.3.0 until 2.5.0 (sim6801 1.0.0 and 1.1.0), and
has mc6801-tools' version since. It is compatible with
[sim6809](https://github.com/retrotinker/sim6809), which runs the test
programs of the plm09 PL/M compiler, so that plm01, its fork for the
6801/6303 family, can run the same tests. It decodes opcodes with
mc6801-tools' own instruction table, `ld/m6801ops.c`/`.h`, which
`objdump01 -d` uses too, so opcodes decode as as01 encodes them.

Features:

- the complete MC6801 instruction set, and the HD6301's `XGDX`, `SLP`,
  `AIM`, `OIM`, `EIM` and `TIM` with `-c 6301`
- with `-c 6800`, the MC6800: the MC6801's added instructions are
  illegal opcodes, and `CPX` sets the flags as the MC6800 does (Z from the
  16-bit compare, N and V from the high bytes, C unchanged)
- several files at once (a program and a stand-in ROM), ROM regions,
  `--entry`/`--reset`
- by default, a report of where and why the program stopped, the
  registers and memory dumps (what mc6801-tools' tests compare)
- with `--io BASE`, sim6809's 16-byte I/O block (character I/O, decimal
  output, exit status, interrupt lines, a timer and a cycle counter) and
  its exit statuses
- IRQ and NMI with the 6801's full stack frame, `SWI`, `WAI` and `SLP`
- cycle counts from the MC6801 data sheet, or the HD6301/HD6303's or the
  MC6800's own (every opcode checked against them; links in the manual):
  in the trace, as a total (`--cycles`), and as a counter and a cycle
  timer in the I/O block
- a per-instruction trace, a listing mode, and an instruction limit

## Building

`sim6801` is plain C11 with no dependencies beyond the C library. It is
built, tested and installed with the rest of mc6801-tools, from the top
of the source tree:

```
make                  # the tools, and sim6801/build/sim6801
make check            # the tools' regression tests, then sim6801's own
                      # (make -C sim6801 test: need python3 and groff)
make install          # PREFIX=/usr/local/m6801-tools, MANDIR, DESTDIR
make -C doc           # sim6801/docs/sim6801.pdf too (pandoc, LaTeX)
```

mc6801-tools' Fedora spec packages it as the `sim6801` subpackage.

## Usage

```
sim6801 [options] file...
as01 -b hello.bin hello.s && sim6801 --io 0xFF00 -a 0x1000 -e 0x1000 hello.bin; echo $?
sim6801 -a 0x1000 -e 0x1000 -d 0x80-0x8F test.bin
sim6801 --io 0xFF00 --rom 0xF000 -a 0x1000 prog.bin rom.srec
```

Without `--io`, the exit status is 0 when the program stopped (at a `-x`
or `-r` address, a branch to itself, `WAI` or `SLP`, or after `-n`
instructions) and 1 on an illegal opcode, a runaway program or an error.
With `--io`, it is the byte the program wrote to the exit port, 124 at the
instruction limit, 125 on an illegal opcode, and 2 on a usage or load
error.

The full manual is [docs/sim6801.md](docs/sim6801.md) (also as
[PDF](docs/sim6801.pdf)), and the man page is `sim6801(1)`.

## License

MIT; see [LICENSE](LICENSE). (The rest of mc6801-tools is under the GPL;
see `COPYING` at the top of the tree.)
