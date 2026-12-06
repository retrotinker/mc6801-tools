# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

sim6801 is a headless Motorola MC6801/MC6803 simulator in C11 (with `-c 6301`, Hitachi HD6301/HD6303; with `-c 6800`, Motorola MC6800/MC6802/MC6808). It was the regression tests' simulator in [mc6801-tools](https://github.com/retrotinker/mc6801-tools) (`tests/sim/sim6801.c`), split out of it at mc6801-tools 2.3.0 with its history (and that of the instruction table and the simulator's own test programs), and extended into a test simulator compatible with [sim6809](https://github.com/retrotinker/sim6809) (local clone `~/claude/sim6809`, with its own CLAUDE.md): sim6809's I/O block, exit statuses (with `--io`), interrupts and cycle counter. Two projects depend on it, so keep its behavior compatible or change them in step:
- **mc6801-tools**' `tests/run.sh` runs many programs on it in report mode (no `--io`) and compares the report (stop reason, registers, `-d` dumps), `-L` listings and exit statuses 0/1 with its references. Nothing without `--io` may change what those see.
- **mc6801-tools 2.4.0** (planned, `doc/design/mc6800.md` there) adds `as01 -c 6800` and tests MC6800 programs with `sim6801 -c 6800` (1.1.0).
- **plm01**, the PL/M compiler for the 6801/6303 family (a fork of plm09), will run its test programs with `--io`, as plm09's run in sim6809.

`src/m6801ops.c`/`.h` is a copy of mc6801-tools' `ld/m6801ops.c`/`.h` (which objdump01 uses): keep it identical, so opcodes decode as as01 encodes them; change it there first. The cycle tables are in `sim6801.c`, not in the shared table, and so is the MC6800's subset: `cpu_op()` makes an opcode with no `cycles6800` count illegal for `-c 6800`, so the shared table didn't change for it.

**Status:** version 1.1.0, the MC6800 mode (`VERSION` in the Makefile, `Version` in `sim6801.spec`; bump both and add a `%changelog` entry together). GitHub: retrotinker/sim6801; 1.0.0 is tagged `v1.0.0`, 1.1.0 not yet. License MIT.

Requirements: gcc, make; for the tests as01, ld01 and objcopy01 from mc6801-tools 2.3.0 or later on PATH (2.3.0 for `-c 6301` and the long branches in `longbr.s`; Fedora 45's installed package may be older: then put a newer build first on PATH, e.g. `PATH=~/claude/mc6801-tools/as:~/claude/mc6801-tools/ld:$PATH`), python3 and groff.

## Commands

- `make` builds `build/sim6801` with `-std=c11 -Wall -Wextra -Werror` (`WERROR ?= -Werror`; `CFLAGS`/`LDFLAGS` default to `-O2 -g`/empty so rpmbuild's flags can replace them). `--version` prints `SIM6801_VERSION`.
- `make test` (= `make check`) runs `make sim-test` and `make man-test` through `tests/run_tests.sh sim|man`. On a mismatch it prints a diff and leaves every intermediate in `build/tests/`. `AS01=`, `LD01=`, `OBJCOPY01=` override the tools.
- `make install` copies `sim6801` to `$(DESTDIR)$(BINDIR)` and `docs/man/sim6801.1` to `$(DESTDIR)$(MANDIR)/man1`. Test it with `DESTDIR=/tmp/...`.
- `make rpm` / `make srpm` build `sim6801.spec` from `git archive v$(VERSION)` (HEAD until the version is tagged, so commit first) into `build/rpm`; `%check` runs `make test` (`BuildRequires: mc6801-tools >= 2.3.0`). Check with `rpmlint sim6801.spec` and `mock` (with mc6801-tools' RPM through `--addrepo` if the target's repositories lack 2.3.0).
- GitHub Actions CI (`.github/workflows/ci.yml`) runs `make test` with gcc and clang in a `fedora:44` container on every PR and push to master, with mc6801-tools built from retrotinker/mc6801-tools' master and put on PATH; failing runs upload `build/tests/`.
- `make docs` rebuilds `docs/sim6801.pdf` from `docs/sim6801.md` with pandoc + xelatex (`docs/tex/footnotehyper.sty` stands in for a missing package).

To check mc6801-tools against a changed sim6801 without touching it: copy the tree to /tmp, `make`, copy `build/sim6801` over its `tests/sim/sim6801` (after `make tests/sim/sim6801 tests/sim/casdec`), and run `sh tests/run.sh` there ("all N test files match").

**Test file conventions:**
- **sim:** `tests/X.s` + `X.out`. Each is assembled with `as01 -w- -b` (run from `tests/`, so `INCLUDE harness.inc` works; programs `ORG $1000`) and run as `sim6801 SIMARGS -a 0x1000 X.bin [LINKED]`. Header lines: `; SIMARGS: ...` (simulator options; give `-e 0x1000` or a start some other way), `; ASARGS: ...` (as01 options, e.g. `-c 6301`), `; LINK: FILE LD01-OPTIONS` (another source in `tests/`, relocatable with `ENTRY`, linked by `ld01 LD01-OPTIONS` and made S-records by `objcopy01 -O srec`, loaded after the binary). The expected output is stdout followed by a last line `rc=N`; `X.err`, if present, must match stderr; `X.in`, if present, is stdin. `allops*.s` are instead checked against as01's listing with `-L`. The cycles test is generated: `tests/cycles.py gen 6801|6301|6800` writes a program running every opcode (as FCB bytes, X and SP reset after each), run with `-t`; `cycles.py check` compares each instruction's `CYC=` difference with `tests/cycles.tab` (hand-written by instruction from the data sheets, independent of the simulator's tables; columns 6801, 6301, 6800) and checks every opcode ran. For 6800 it pushes RTS/RTI return addresses without PSHX. `cpu_ops` in `run_tests.sh` checks each MC6801-only and HD6301-only opcode is illegal for `-c 6800` (report mode, `--io`, `-L`) and runs on its own processor.
- **man:** `docs/man/sim6801.1` must format with no output from `groff -man -ww -z`, and every option `--help` lists (the first on each line starting with spaces and `-`) must appear in the page as a whole word, written with `\-`.

Tests in MC6800 code (`cpx6800`/`cpx6801`, sharing `cpx.inc`; `cycles6800`) `INCLUDE io6800.inc` instead of `harness.inc`, which uses MC6801 instructions: `PUTS`, `PUTHEX`, `PUTDEC`, and `MARK`/`ELAPSED`, which print the cycles between them; keep page-zero `JSR` out of them (as01 would make it the MC6801's direct `JSR`). Tests using the I/O block `INCLUDE harness.inc` (with `--io 0xFF00 -e 0x1000`): `TBEGIN`/`TEND` print `OK name`; `C value` (`JSR CHKA` + `FCB`) and `CD value` (`JSR CHKD` + `FDB`) check A and D; `JMP DONE` exits with the number of failures. Expected values are worked out by hand from the data sheets, so when a test fails, check the expected value as well as the simulator. Interrupt handlers in tests must be shorter than a timer period that can't be masked (NMI), or they nest.

as01 pitfalls: `ENTRY` is a directive (not a label name); `ORG` only with `-b`; `-b` images start at the lowest address and carry no start address; a relocatable module needs `ENTRY` for ld01 ("no start symbol").

## Documentation rule

Every changed or added feature updates, in the same commit: `docs/sim6801.md` (and `make docs` for the PDF), `docs/man/sim6801.1` when options, exit statuses or usage change, and `README.md` when anything users see changes. Quote real output from actual runs. Keep this file's status current.

## Architecture

| File | Contents |
|---|---|
| `src/sim6801.c` | everything: memory (`read8`/`write8` with the ROM and the I/O block; fetches read `mem[]` directly), the I/O block (`io_read`/`io_write`), interrupts (`interrupt()`, `can_interrupt()`, `waiting`), the processor (`cpu`, `cpu_op()`, `cpx6800()`), cycle tables (`cycles6800`, `cycles6801`, `cycles6301`, `add_cycles()`), `step()`, the loaders, options and the run loop with its report |
| `src/m6801ops.c`, `m6801ops.h` | the instruction table (mnemonic, mode, HD6301-only), shared with mc6801-tools |

**Two modes.** Without `--io` (report mode) there is no I/O block; the run stops at `-x`/`-r`, a branch or jump to itself, `WAI` or `SLP` (when no interrupt can come, which without the block is always), `-n`, or an illegal opcode, and prints `REASON at PC after N instructions`, the registers and the `-d` dumps on stdout; exit 0, or 1 for an illegal opcode, no stop in 10,000,000 instructions, or a usage/load error. With `--io BASE`, the report goes to stderr (after an exit through the port only the dumps), and the exit statuses are sim6809's: the port's byte, 124 at the limit (`-n` or 100,000,000), 125 illegal opcode, 2 usage/load error (`rc_usage`, set by a pre-scan of argv); the other stops give 0.

I/O block (`--io BASE`, `IO_*`; sim6809's layout):

| Offset | Access | Meaning |
|---|---|---|
| +0 | write | put a character |
| +1 | read | get a character (0 at EOF) |
| +2 | write | exit with that status (first write, after the instruction) |
| +4/+5 | write | print the 16-bit value in decimal and a newline; the write to +5 triggers it |
| +6 | write/read | assert lines (1 IRQ, 4 NMI; 2, FIRQ, ignored) / read the asserted lines |
| +7 | write | release lines (IRQ is level-triggered, NMI an edge) |
| +8/+9 | write | timer period in instructions (or cycles); the write to +9 starts it, 0 stops it |
| +10 | write | lines the timer asserts (default IRQ) |
| +11 | write | timer mode: 1 = the period counts cycles (it starts after the writing instruction) |
| +12..+15 | read | cycle counter, big-endian; reading +12 latches all four |

**Interrupts:** `step()` first calls `interrupt()` (NMI, then IRQ if I is clear: stack PC, X, A, B, CC unless `WAI` did, set I, vector $FFFC/$FFF8), then ticks the instruction-mode timer, then spends a waiting step (1 cycle) or runs an instruction. `WAI` stacks and waits only if `can_interrupt(0)`; `SLP` waits if `can_interrupt(1)` (a masked IRQ ends it without being taken); a branch/jump to itself keeps running if `can_interrupt(0)`. SWI always vectors ($FFFA).

**Cycles** (`cycles`, `instructions`): `cur_cyc` is the opcode's count, set before execution and added after it, so a read of the counter sees the count at its instruction's start; an interrupt adds 12 (`CYC_INTERRUPT`), 4 out of WAI (`CYC_WAI_WAKE`). `-t` lines end with `CYC=`; `--cycles` prints totals on stderr. The counts were checked entry by entry against the MC6801/MC6803 data sheet (https://datasheets.chipdb.org/Motorola/mc6801_3.pdf, Tables 9-14: all 220 opcodes) and the HD6301V1 data sheet (https://datasheets.chipdb.org/Hitachi/6301/HD6301V1.pdf, Table 13: all 230), both scans with no text layer, so read their pages as images; `SLP`'s wake-up follows the HD6301V1's sleep-mode text. The interrupt response (12) and WAI wake-up (4) aren't in either data sheet's tables: they are the simulator's choice, the same for all processors. The MC6800 counts (`-c 6800`) were checked the same way against Motorola's MC6800 data sheet (https://deramp.com/downloads/mfe_archive/050-Component%20Specifications/Motorola/CPUs/MC6800.pdf, Tables 2-5 with the cycle-by-cycle Tables 6-11: all 197 opcodes; a 31-page scan, pages 3-74 to 3-77, 3-82 and 3-85 to 3-90), whose Figures 9 and 11 also show the 12-cycle interrupt response and the 4-cycle wake-up out of WAI. **MC6800 mode:** the MC6801's 23 added opcodes and the HD6301's are illegal (`cpu_op()`), and `CPX` sets Z from the 16-bit compare, N and V from the high bytes' subtraction, C unchanged (`cpx6800()`, the data sheet's Table 3 notes); everything else (DAA, TAP/TPA, interrupts) is the MC6801's.
