Name:           mc6801-tools
Version:        2.5.2
Release:        1%{?dist}
Summary:        Assembler, linker and binary utilities for the Motorola MC6801

# ld/objcopy.c is GPL-2.0-only, ar/ar.c is GPL-2.0-or-later,
# ld/x86_aout.h is LGPL-2.0-or-later, ld/m6801ops.c/.h (objdump01's and
# sim6801's instruction table) are MIT, and the rest is under the GPLv2
# in COPYING, except sim6801/ (MIT, sim6801/LICENSE), which is packaged
# in its own subpackage.
License:        GPL-2.0-only AND GPL-2.0-or-later AND LGPL-2.0-or-later AND MIT
URL:            https://github.com/retrotinker/mc6801-tools
Source0:        %{url}/archive/v%{version}/%{name}-%{version}.tar.gz

BuildRequires:  gcc
BuildRequires:  make
# for %%check: sim6801's own tests
BuildRequires:  python3
BuildRequires:  groff-base

%description
Unix-style development tools for the Motorola MC6801 and MC6803
microprocessors, and for machines built around them such as the Tandy
MC-10:

 - as01, an assembler producing relocatable object modules or absolute
   binaries
 - ld01, a linker
 - ar01, to build and maintain libraries of object modules
 - objdump01 (also installed as nm01 and size01), to inspect object
   files, libraries and executables
 - objcopy01, to convert executables to S-records, Intel hex, raw
   binaries and cassette images

The tools are derived from the 6809 tools of Bruce Evans' C compiler, as
maintained in the dev86 package.

%package doc
Summary:        Documentation and a demo program for %{name}
BuildArch:      noarch

%description doc
The user's manual for the mc6801-tools assembler, linker and binary
utilities, as a PDF, and a small modular demo program for the Tandy
MC-10 that shows how the tools are used together.

%package -n sim6801
Summary:        Headless Motorola 6801, 6800 and Hitachi 6301 simulator for tests
# sim6801/ is MIT, and so is the instruction table it is built with,
# ld/m6801ops.c/.h (their notices say so).
License:        MIT

%description -n sim6801
sim6801 is a command-line simulator for the Motorola MC6801/MC6803, the
Hitachi HD6301/HD6303 and the Motorola MC6800/MC6802/MC6808. It loads
S-records, Intel hex or raw binary files, runs them with no display, and
reports the result through standard output and its exit status, which
makes it a good fit for automated tests.

It emulates the complete instruction sets, IRQ and NMI, each processor's
cycle counts, and a small memory-mapped I/O block with a timer and a cycle
counter, compatible with sim6809's.

%prep
%autosetup

%build
# (WERROR= keeps sim6801's -Wall -Wextra but not -Werror, for compilers
# newer than the code)
%make_build CFLAGS="%{build_cflags}" LDFLAGS="%{build_ldflags}" WERROR=

%install
%make_install PREFIX=%{_bindir} MANDIR=%{_mandir}

%check
test "$(as/as01 -v)" = "as01 version: v%{version}"
test "$(ld/ld01 -v)" = "ld01 version: v%{version}"
test "$(sim6801/build/sim6801 --version)" = "sim6801 version: v%{version}"
# The regression tests, on the simulator just built, and the simulator's
# own tests.
%make_build check WERROR=
# Build the demo program with the new tools, in a copy so that the
# packaged demo stays clean.
cp -a demo demo-check
PATH="$PWD/as:$PWD/ld:$PWD/ar:$PATH" %make_build -C demo-check
test -s demo-check/main.wav

%files
%license COPYING
%doc README.md
%{_bindir}/ar01
%{_bindir}/as01
%{_bindir}/ld01
%{_bindir}/nm01
%{_bindir}/objcopy01
%{_bindir}/objdump01
%{_bindir}/size01
%{_mandir}/man1/ar01.1*
%{_mandir}/man1/as01.1*
%{_mandir}/man1/ld01.1*
%{_mandir}/man1/nm01.1*
%{_mandir}/man1/objcopy01.1*
%{_mandir}/man1/objdump01.1*
%{_mandir}/man1/size01.1*

%files doc
%license COPYING
%doc doc/mc6801-tools-manual.pdf demo

%files -n sim6801
%license sim6801/LICENSE
%doc sim6801/README.md sim6801/docs/sim6801.pdf
%{_bindir}/sim6801
%{_mandir}/man1/sim6801.1*

%changelog
* Tue Dec 08 2026 John W. Linville <linville@tuxdriver.com> - 2.5.2-1
- Update to 2.5.2: ld01 doesn't link a module (a library member, or an
  object file) for a symbol the linker script or -A assigns, which then
  failed as "defined by both the script and" the module; the script's
  value satisfies the import

* Tue Dec 08 2026 John W. Linville <linville@tuxdriver.com> - 2.5.1-1
- Update to 2.5.1: as01 no longer prints each * comment line (a * in
  the first column) as it assembles; objdump01 -d doesn't decode an
  instruction across a label (data just before code no longer swallows
  the code's first bytes)

* Sun Dec 06 2026 John W. Linville <linville@tuxdriver.com> - 2.5.0-1
- Update to 2.5.0: sim6801, the MC6801/HD6301/MC6800 simulator the tests
  run programs on, is part of mc6801-tools again (it was its own project,
  retrotinker/sim6801, from 2.3.0 to its 1.1.0), with its history: it is
  built with the tools' instruction table, has their version (sim6801
  --version prints it like as01 -v), and its tests run in make check
- New sim6801 subpackage (MIT), with the command, its man page and
  manual, replacing the standalone sim6801 package; no BuildRequires on
  sim6801 any more

* Sun Dec 06 2026 John W. Linville <linville@tuxdriver.com> - 2.4.0-1
- Update to 2.4.0: the MC6800/MC6802/MC6808 (as01 -c 6800 and the CPU
  directive): the MC6801's added instructions and the HD6301's are
  errors, JSR is never direct, and a conditional branch other than BEQ
  or BNE right after a CPX gets a warning; objects record the MC6800,
  ld01 marks an executable with the most capable processor its modules
  need and checks it against the new ld01 -c, and objdump01 shows and
  disassembles MC6800 modules and executables; the tests need sim6801
  1.1.0

* Sat Dec 05 2026 John W. Linville <linville@tuxdriver.com> - 2.3.0-1
- Update to 2.3.0: the HD6301/HD6303 instructions (as01 -c 6301 and the
  CPU directive: XGDX, SLP, AIM, OIM, EIM, TIM), with each object's
  processor recorded in its header, executables marked by ld01, and
  objdump01 showing and disassembling them; and long branches (LBRA,
  LBSR, LBcc), which as01 makes short or long as each target needs

* Wed Dec 02 2026 John W. Linville <linville@tuxdriver.com> - 2.2.2-1
- Update to 2.2.2: fixes from a review of bcc09's ld09 and objcopy09,
  which share this code: ld01's LOC 15 definitions, empty script
  sections, fill at the end of the data, forward references, ASSERTs
  in a moved ONEPAGE, -d -i, -D0, imports of undefined symbols and
  KEEP(*(COMMON)); objcopy01's data linked just after the text, -p,
  -T moving the data, -T 0 and -D 0, $FFFF checks, long S0 names and
  the default name

* Thu Nov 12 2026 John W. Linville <linville@tuxdriver.com> - 2.2.1-1
- Update to 2.2.1: ld01 leaves a ONEPAGE whose contents end exactly at
  the end of a page in that page (it moved them to the next page)

* Wed Nov 11 2026 John W. Linville <linville@tuxdriver.com> - 2.2.0-1
- Update to 2.2.0: ld01 no longer links a library member only because it
  has a common block of the same name; an import under another location
  counter than a common block links, whichever is read first;
  objcopy01 -p writes binary, wav and cas output for data apart from the
  text, above it or below (binary -p wrote a 4 GB file for data below);
  dev86's leftovers removed

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 2.1.1-1
- Update to 2.1.1: COPYING and ar.c give the FSF's current address

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 2.1.0-2
- Move the user's manual and the demo program into a -doc subpackage

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 2.1.0-1
- Update to 2.1.0: as01 uses direct addressing for forward references to
  page zero (DPAGE symbols and EQU constants)

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 2.0.1-1
- Update to 2.0.1: .BSS symbols and sizes are reported as bss in object
  files and executables, and counter 1 symbols as text

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 2.0.0-1
- Update to 2.0.0: .BSS uses location counter 4 and is left out of the
  executable, with the common blocks; no padding between modules and no
  rounding of common blocks; as01 warnings on by default

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 1.6.1-1
- Update to 1.6.1: ld01 reports initialized data, or BYTE and WORD, in
  a NOLOAD section instead of silently leaving it out

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 1.6.0-1
- Update to 1.6.0: executables keep symbol names longer than 8
  characters (ld01 -y is the default), and objdump01 -d shows them

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 1.5.0-1
- Update to 1.5.0: EXCLUDE_FILE in ld01 linker script patterns; ORG and
  BLOCK in a relocatable module are now errors in as01

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 1.4.0-1
- Update to 1.4.0: objdump01 -d disassembles executables and object
  modules, showing relocated operands by name

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 1.3.1-1
- Update to 1.3.1: ld01 links an import to its definition whatever the
  order of the object files, warning if their location counters differ;
  as01 lists each error once; nm01 and size01 name themselves in errors

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 1.3.0-1
- Update to 1.3.0: the as01 DPAGE directive gives page-zero variables
  placed by a linker script direct addressing, and allows their
  addresses in 8-bit immediates and FCB data

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 1.2.4-1
- Update to 1.2.4: as01 and ld01 report one-byte addresses that don't
  fit in a byte, instead of silently truncating them; the regression
  tests run programs on an MC6801 simulator

* Sat Nov 07 2026 John W. Linville <linville@tuxdriver.com> - 1.2.3-1
- Update to 1.2.3: fix ar01 corrupting an archive after a failed run,
  as01 crashing on long -n names and rejecting long paths, and objdump01
  exiting 0 after errors; run the regression tests in %%check

* Fri Nov 06 2026 John W. Linville <linville@tuxdriver.com> - 1.2.2-1
- Update to 1.2.2: ar01 keeps the .o suffix when truncating a long
  member name given with a directory, and the build has no -Wall warnings

* Fri Nov 06 2026 John W. Linville <linville@tuxdriver.com> - 1.2.1-1
- Update to 1.2.1: report failed reads and writes in as01, ar01 and
  objdump01 instead of producing bad output, and build without warnings

* Wed Nov 04 2026 John W. Linville <linville@tuxdriver.com> - 1.2.0-1
- Update to 1.2.0: linker scripts for ld01, S-record and Intel hex output
  from ld01, regression tests, and fixes

* Sun Nov 01 2026 John W. Linville <linville@tuxdriver.com> - 1.1.3-1
- Update to 1.1.3: objcopy01 accepts c10 as another name for the cas format

* Sun Nov 01 2026 John W. Linville <linville@tuxdriver.com> - 1.1.2-1
- Initial package
