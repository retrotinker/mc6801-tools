Name:           sim6801
Version:        1.0.0
Release:        1%{?dist}
Summary:        Headless Motorola 6801 and Hitachi 6301 simulator for tests

License:        MIT
URL:            https://github.com/retrotinker/sim6801
Source0:        %{url}/archive/v%{version}/%{name}-%{version}.tar.gz

BuildRequires:  gcc
BuildRequires:  make
# for %%check: the test programs are assembled and linked with as01, ld01
# and objcopy01
BuildRequires:  mc6801-tools >= 2.3.0
BuildRequires:  python3
BuildRequires:  groff-base

%description
sim6801 is a command-line simulator for the Motorola MC6801/MC6803 and
the Hitachi HD6301/HD6303. It loads S-records, Intel hex or raw binary
files, runs them with no display, and reports the result through standard
output and its exit status, which makes it a good fit for automated tests.

It emulates the complete instruction sets, IRQ and NMI, each processor's
cycle counts, and a small memory-mapped I/O block with a timer and a cycle
counter, compatible with sim6809's.

%prep
%autosetup

%build
%set_build_flags
%make_build WERROR=

%install
%make_install PREFIX=%{_prefix} BINDIR=%{_bindir} MANDIR=%{_mandir} WERROR=

%check
make WERROR= test

%files
%license LICENSE
%doc README.md docs/sim6801.pdf
%{_bindir}/sim6801
%{_mandir}/man1/sim6801.1*

%changelog
* Sat Dec 05 2026 John W. Linville <linville@tuxdriver.com> - 1.0.0-1
- First package, split out of mc6801-tools 2.3.0: several files and ROM,
  the I/O block (--io) and sim6809's exit statuses, IRQ/NMI, WAI and SLP,
  and the MC6801's and HD6301's cycle counts
