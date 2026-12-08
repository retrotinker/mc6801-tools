#!/bin/sh
#
# Regression tests for the mc6801-tools.
#
# Assembles the test sources and the demo, links them in various ways,
# and compares every result (object files, executables, link maps,
# messages and exit statuses) with the reference copies in ref/.
#
# usage: run.sh [-u]
#   -u  update the reference copies from this build instead of comparing

top=$(cd "$(dirname "$0")/.." && pwd)
tests=$top/tests
out=$tests/out
ref=$tests/ref

AS=$top/as/as01
LD=$top/ld/ld01
AR=$top/ar/ar01
OD=$top/ld/objdump01
OC=$top/ld/objcopy01
# the MC6801 simulator built in sim6801/, or $SIM6801 (a path, or a
# name on PATH)
SIM=$(command -v "${SIM6801:-$top/sim6801/build/sim6801}") || {
	echo "${SIM6801:-$top/sim6801/build/sim6801} not found (make builds it)" >&2
	exit 2
}
CASDEC=$tests/sim/casdec

update=0
if [ "${1:-}" = "-u" ]; then
	update=1
fi

rm -rf "$out"
mkdir -p "$out"
cd "$out" || exit 1

# assemble NAME SOURCE: object file, listing and symbol file
assemble() {
	"$AS" -w- -o "$1.o" -l "$1.lst" -s "$1.sym" "$2" > /dev/null 2>&1
	echo $? > "$1.as.rc"
}

# link NAME OPTION...: executable, -m/-M map, messages and exit status
# (the map's last line, the linker's own memory use, isn't compared)
link() {
	name=$1
	shift
	"$LD" "$@" -o "$name.out" > "$name.map.tmp" 2> "$name.err"
	echo $? > "$name.rc"
	sed '/^Total memory used: /d' "$name.map.tmp" > "$name.map"
	rm -f "$name.map.tmp"
}

for f in "$top"/demo/*.s "$tests"/src/*.s; do
	assemble "$(basename "$f" .s)" "$f"
done

"$AR" rc libnum.a one.o two.o three.o 2> ar.err

# the demo program, as built by demo/Makefile, and variants
link demo	-m -M -lnum -Cstart -T0x434c main.o screen.o
link demo-s	-s -lnum -Cstart -T0x434c main.o screen.o
link demo-d	-d -lnum -Cstart -T0x434c main.o screen.o

# symbol names longer than 8 characters (msg_three) are kept whole,
# unless -y- asks for the old table, which cuts them
link demo-short	-y- -lnum -Cstart -T0x434c main.o screen.o
for f in demo demo-short; do
	"$OD" -n $f.out > $f.nm
done

# several location counters, common blocks, relocations between
# modules and counters
link segs	-m -M -T0 segs.o helper.o
link segs-TD	-m -M -T0x1000 -D0x8000 segs.o helper.o
link segs-i	-m -M -i -T0x1000 segs.o helper.o
link segs-H	-m -M -T0xe000 -H0x100 segs.o helper.o
link segs-d	-d -T0xe000 segs.o helper.o

# addresses that aren't a multiple of 4 (before per-module placement,
# symbol values and code disagreed in this case)
link segs-odd	-m -M -T0x1001 -D0x8003 segs.o helper.o
link segs-oddd	-d -T0x1001 segs.o helper.o

# location counter 2 moved to the next page
link page	-m -M -T0 page.o

# entry point selection
link mainent	-m -M mainent.o
link noentry	noentry.o

# linker scripts (copied here, so messages name them without a path)
cp "$tests"/scripts/*.ld .
link custom	-m -M -S custom.ld usesym.o segs.o helper.o
link custom-A	-m -M -S custom.ld -A __heap_top=0x6000 -A extra=7 \
		usesym.o segs.o helper.o
"$OD" -n custom.out > custom.nm	# __heap_top: a long script symbol
link orphan	-m -M -S orphan.ld segs.o helper.o
link orphan-Z	-Z -S orphan.ld segs.o helper.o
link orphan2	-m -M -S orphan2.ld segs.o helper.o
for f in syntax undef overlap range both settle entry unknown; do
	link err-$f -S err-$f.ld segs.o helper.o
done
link err-onepage -S err-onepage.ld page.o
# a ONEPAGE that its contents fill to the end of the page stays there
# ($1080 to $10FF); a byte more, and it moves to the next one
link fullpage	-M -S fullpage.ld fullpage.o
link fullpage2	-M -S fullpage.ld fullpage2.o
# from a review of bcc09's ld09, which shares this code (fixed): a
# definition in counter 15 is where it is (dev86's "15 means any
# segment" made it the importer's), in either order; an empty section
# doesn't decide the a.out's text; fill at the end of the data is data;
# a symbol used before it is assigned settles; an ASSERT in a ONEPAGE
# that moves is checked where it ends up; -d -i writes the code, its
# padding, then the data; -D0 is an address; a library member that only
# imports __end (which the script defines) isn't linked; and
# KEEP(*(COMMON)) keeps only modules with common blocks
link l15	-M -T 0x1000 l15use.o l15def.o
link l15r	-M -T 0x1000 l15def.o l15use.o
"$OD" -n l15.out | grep -w last > l15.nm
"$OD" -n l15r.out | grep -w last > l15r.nm
link emptysec	-M -S emptysec.ld plain.o
link fillend	-M -S fillend.ld plain.o
link fwdref	-M -S fwdref.ld plain.o
link dpassert	-M -S dpassert.ld dpmain.o dpdata.o
link di		-d -i -T 0x1000 plain.o
link d0		-M -T 0x1000 -D0 plain.o
"$AR" rc endlib.a endimp1.o endimp2.o 2>> ar.err
link endimp	-m -M endmain.o endlib.a
link keepcom	-m -M -S keepcom.ld endmain.o endlib.a
rm -f endlib.a
# a symbol the script (or -A) assigns satisfies an import: the module
# that defines it too isn't linked for it, from a library or named on
# the command line; one linked for another symbol is an error (as
# ld09's, in mc6809-tools)
"$AR" rc asglib.a asgdef.o 2>> ar.err
link asg-lib	-m -M -S asg.ld asgmain.o asglib.a
link asg-obj	-m -S asg.ld asgmain.o asgdef.o
link asg-A	-m -T 0x1000 -A value=0x4000 asgmain.o asglib.a
"$OD" -n asg-lib.out | grep -w value > asg-lib.nm
link err-asg	-S asg.ld asgmain2.o asglib.a
rm -f asglib.a

# ROM layout: MEMORY, AT>, NOLOAD, KEEP, FILL, BYTE, WORD, ASSERT,
# INCLUDE, and the __name_load symbols
link rom	-m -M -S rom.ld romcrt.o romvec.o segs.o helper.o
link rom-srec	-S rom-srec.ld romcrt.o romvec.o segs.o helper.o
link rom-ihex	-S rom-ihex.ld romcrt.o romvec.o segs.o helper.o
link design-rom	-m -M -S design-rom.ld crt0.o vectors.o
link bss	-m -M -S bss.ld segs.o helper.o
link err-assert	-S rom-nokeep.ld romcrt.o romvec.o segs.o helper.o
for f in at-aout region noregion lmaoverlap; do
	link err-$f -S err-$f.ld segs.o helper.o
done

# 2.0's default layout: .BSS (counter 4) and the common blocks are
# uninitialized data, not in the file; .bss in a pattern means the same
# as the default layout; initialized data under .BSS is an error; and
# 1.6's default script still gives 1.6's layout (demo-1.6.out is the
# same as 1.6's demo.out)
link bssprog	-m -M -T 0x1000 bssprog.o
link bss-pat	-S bss-pat.ld bssprog.o
if cmp -s bssprog.out bss-pat.out; then
	echo "ok   bss-pat.out is the same as bssprog.out"
else
	echo "DIFF bss-pat.out and bssprog.out"
fi > bss-pat.result
rm -f bss-pat.out
link bssinit	-T 0x1000 bssinit.o
link demo-1.6	-S default-1.6.ld -lnum -Cstart main.o screen.o

# initialized data in a NOLOAD section, which isn't written, is an
# error (once for each module and counter); reserved space isn't, and
# BYTE or WORD there is a script error
link err-noload	-S err-noload.ld noload.o
link noload-ok	-m -M -S noload-ok.ld noload.o
link err-noload-byte	-S err-noload-byte.ld noload.o

# EXCLUDE_FILE: the ROM layout with the vector table's section after
# .text, which excludes it, gives the same output as rom.ld; input that a
# section excludes and nothing else takes is an orphan, placed after a
# section that takes all files; and two syntax errors
link rom-excl	-m -M -S rom-excl.ld romcrt.o romvec.o segs.o helper.o
if cmp -s rom.out rom-excl.out; then
	echo "ok   rom-excl.out is the same as rom.out"
else
	echo "DIFF rom-excl.out and rom.out"
fi > excl.result
link excl-orphan	-m -M -S excl-orphan.ld segs.o helper.o
for f in excl1 excl2; do
	link err-$f -S err-$f.ld segs.o helper.o
done

# one-byte relocations (forced direct addresses, indexed offsets): in
# page zero they link; elsewhere each is an error naming the module, or
# the library member, the target and the address
link dp-zp	-m -M -S dpzp.ld dpref.o dpvars.o
link dp-far	-T 0xE000 -D 0x5000 dpref.o dpvars.o
"$AR" rc libdp.a dpref.o
link dp-lib	-T 0xE000 -D 0x5000 dpcall.o libdp.a dpvars.o
rm -f libdp.a

# an import under a different counter from its definition, and of an
# EQU constant: the definition wins, whichever module comes first, with
# a warning naming both counters (only for the variable); before, with
# the import first, the symbol ended up undefined
link imp-ab	-m -T 0x1000 impuse.o impdef.o
link imp-ba	-m -T 0x1000 impdef.o impuse.o

# a common block that a library member has too: not a reason to link
# the member; a member linked for something else, which has the same
# common block; and an import that only the member's common block
# satisfies, which links it
"$AR" rc libcomm.a commlib.o 2>> ar.err
link comm-quiet	-m -M -T 0x1000 -lcomm commmain.o
link comm-need	-m -M -T 0x1000 -lcomm commneed.o
link comm-ref	-m -M -T 0x1000 -lcomm commref.o
# an import under another counter than the member's common block (a
# bare import says nothing of the counter): the common block wins, with
# a warning naming both counters, read first or last (with the import
# first, ld01 kept it and the symbol was undefined)
link comm-seg	-m -M -T 0x1000 -lcomm commseg.o
link comm-seg2	-m -M -T 0x1000 commseg.o -lcomm
rm -f libcomm.a

# DPAGE: direct addresses, 8-bit immediates and FCB data with page-zero
# addresses; with counter 5 in page zero they link, elsewhere each is
# an error
link dpage	-m -M -S dpage.ld dpage.o dpshared.o
link dpage-far	-T 0xE000 -D 0x5000 dpage.o dpshared.o

# the default script, as printed by -P, and linking with it: the output
# must be the same as without a script, with or without the options
"$LD" -P > default.ld 2> default.err
echo $? > default.rc
"$LD" -P -S custom.ld > p-and-s.out 2> p-and-s.err
echo $? > p-and-s.rc
roundtrip() {
	rt=$1		# (link() uses $name)
	shift
	"$LD" -P "$@" > "$rt-P.ld"
	link "$rt-P" -S "$rt-P.ld" "$@" $objs
	link "$rt-Ponly" -S "$rt-P.ld" $flags $objs
	for v in P Ponly; do
		if cmp -s "$rt.out" "$rt-$v.out" &&
		   cmp -s "$rt.map" "$rt-$v.map" &&
		   cmp -s "$rt.rc" "$rt-$v.rc"; then
			echo "ok   $rt-$v"
		else
			echo "DIFF $rt-$v"
		fi
		rm -f "$rt-$v.out" "$rt-$v.map" "$rt-$v.err" "$rt-$v.rc"
	done >> roundtrip.result
}
objs="-lnum -Cstart main.o screen.o" flags="-m -M"
roundtrip demo -m -M -T0x434c
objs="segs.o helper.o"
roundtrip segs -m -M -T0
roundtrip segs-TD -m -M -T0x1000 -D0x8000
flags="-m -M -i"
roundtrip segs-i -m -M -i -T0x1000
flags="-m -M"
roundtrip segs-H -m -M -T0xe000 -H0x100
flags="-d"
roundtrip segs-d -d -T0xe000
flags="-m -M"
roundtrip segs-odd -m -M -T0x1001 -D0x8003
objs="page.o"
roundtrip page -m -M -T0
objs="mainent.o"
roundtrip mainent -m -M

# the linker script examples in the user's manual, linked as it shows,
# in a directory of their own since they use the same file names as other
# tests; their results are then renamed manual-*
mkdir manual
cd manual || exit 1
cp "$tests"/manual/* .
for f in *.s "$top"/demo/crtstart.s "$top"/demo/main.s "$top"/demo/screen.s \
    "$top"/demo/one.s "$top"/demo/two.s "$top"/demo/three.s; do
	assemble "$(basename "$f" .s)" "$f"
done
"$AR" rc libnum.a one.o two.o three.o 2> ar.err
link mc10	-M -S mc10.ld -lnum crtstart.o main.o screen.o
link rom	-M -S rom.ld crt0.o vectors.o prog.o
"$OC" -O srec -n MAIN mc10.out mc10.srec > objcopy.err 2>&1
echo $? > objcopy.rc
"$AR" t libnum.a > libnum.t
rm -f libnum.a
# each example file must appear, word for word, in the manual
for f in "$tests"/manual/*; do
	if awk -v RS='\001' 'NR == FNR { m = $0; next }
	    { exit index(m, $0) ? 0 : 1 }' "$top/doc/manual.md" "$f"; then
		echo "ok   $(basename "$f")"
	else
		echo "DIFF $(basename "$f") isn't in doc/manual.md"
	fi
done > insync.result
cd ..
for f in manual/*; do
	mv "$f" "manual-$(basename "$f")"
done
rmdir manual

# objdump01 -d: object modules (relocated operands by name, data in
# code) and an executable (labels, calls and branches by name)
for f in disasm dpage romcrt one longbr; do
	"$OD" -d $f.o | sed -n '/^DISASSEMBLY/,$p' > $f.dis
done
"$OD" -d demo.out | sed -n '/^DISASSEMBLY/,$p' > demo.dis

# warnings are on by default, and -w turns them off; either way the
# exit status is the same
"$AS" -o warn-on.o -l warn-on.lst "$tests"/src/warn.s > warn-on.out 2>&1
echo $? > warn-on.rc
"$AS" -w -o warn-off.o -l warn-off.lst "$tests"/src/warn.s > warn-off.out 2>&1
echo $? > warn-off.rc
rm -f warn-on.o warn-off.o
# * comments in the first column are quiet: nothing printed
"$AS" -o starcomm-q.o "$tests"/src/starcomm.s > starcomm.out 2>&1
echo $? > starcomm.rc
rm -f starcomm-q.o

# the HD6301 (tests/hd6301): its instructions in every form, assembled
# with -c 6301 (the object's revision byte, 2, marks the processor), and
# without it (each an error); the CPU directive alone, with -c agreeing
# and disagreeing, after an instruction and disagreeing with another;
# and the mask and address checks
# as6301 NAME SOURCE OPTION...: messages and exit status, and the object,
# listing and symbol file if they are written
as6301() {
	name=$1
	src=$tests/hd6301/$2
	shift 2
	"$AS" "$@" -o "$name.o" -l "$name.lst" -s "$name.sym" "$src" \
		> "$name.as.out" 2>&1
	echo $? > "$name.as.rc"
}
as6301 hd6301		hd6301.s -c 6301
as6301 hd6301-6801	hd6301.s
as6301 hddef		hddef.s
as6301 hddef-6301	hddef.s -c 6301
as6301 cpu		cpu.s
as6301 cpu-6301		cpu.s -c 6301
as6301 cpu-6801		cpu.s -c 6801
as6301 cpulate		cpulate.s
as6301 cpudiff		cpudiff.s
as6301 bitrange		bitrange.s -c 6301
as6301 hdfcb		hdfcb.s
"$AS" -c 6800 "$tests"/hd6301/cpu.s > cpu-6800.as.out 2>&1
echo $? > cpu-6800.as.rc
"$AS" -c 6809 "$tests"/hd6301/cpu.s > cpu-6809.as.out 2>&1
echo $? > cpu-6809.as.rc
# the revision byte (the 17th) of each object
for f in hd6301 hddef hddef-6301 cpu cpu-6301 hdfcb; do
	echo "$f.o: $(od -An -j16 -N1 -tu1 $f.o | tr -d ' ')"
done > revision.result

# ld01 marks the executable A_HD6301 (0x27) if any linked module is for
# the HD6301, else A_M6801 (0x1F) as before; a module with a revision
# byte it doesn't know (5, here) is an error naming the module, even in
# a library, if it is linked; objdump01 shows the processor of each, and -d decodes the
# HD6301's instructions only in an HD6301 module or executable
link hd-only	-m -M -S hd6301.ld hd6301.o hddef-6301.o
link hd-mixed	-m -M -S hd6301.ld hd6301.o hddef.o
link hd-m6801	-T 0x1000 hdfcb.o hddef.o
# (with counter 5 after the code, not in page zero: the direct
# addresses are errors)
link hd-far	-T 0xE000 hd6301.o hddef.o
cp hddef.o hdbad.o
printf '\005' | dd of=hdbad.o bs=1 seek=16 conv=notrunc 2> /dev/null
link hd-bad	-S hd6301.ld hd6301.o hdbad.o
"$AR" rc libhdbad.a hdbad.o 2>> ar.err
link hd-badlib	-S hd6301.ld hd6301.o -L. -lhdbad
# (a member that isn't linked doesn't matter)
link hd-unused	-S hd6301.ld hd6301.o hddef-6301.o -L. -lhdbad
rm -f libhdbad.a
for f in hd-only hd-mixed hd-m6801 hd-unused; do
	echo "$f.out: $("$OD" $f.out | grep '^CPU')"
done > hd-cpu.result
for f in hd6301 hddef hdbad; do
	"$OD" $f.o | grep '^CPU'
done > hd-objcpu.result
for f in hd6301 hdfcb; do
	"$OD" -d $f.o | sed -n '/^DISASSEMBLY/,$p' > $f.dis
done
for f in hd-only hd-m6801; do
	"$OD" -d $f.out | sed -n '/^DISASSEMBLY/,$p' > $f.dis
done
rm -f hdbad.o

# the MC6800 (tests/mc6800), assembled by as6301 too: the MC6801's
# added instructions and the HD6301's, each an error with -c 6800; JSR
# extended where the MC6801 would use direct, and the long branches;
# the warning for a conditional branch straight after CPX (MC6800
# only); the CPU directive alone, with -c agreeing and disagreeing,
# after an instruction, and as 6802 and 6808
# as6800 NAME SOURCE OPTION...: as for as6301
as6800() {
	name=$1
	src=$tests/mc6800/$2
	shift 2
	"$AS" "$@" -o "$name.o" -l "$name.lst" -s "$name.sym" "$src" \
		> "$name.as.out" 2>&1
	echo $? > "$name.as.rc"
}
as6800 m6801ops		m6801ops.s -c 6800
as6800 jsr-6800		jsr.s -c 6800
as6800 jsr-6801		jsr.s
as6800 jsrlt-6800	jsrlt.s -c 6800
as6800 jsrlt-6801	jsrlt.s
as6800 cpx-6800		cpx.s -c 6800
as6800 cpx-6801		cpx.s -c 6801
as6800 cpx-6301		cpx.s -c 6301
as6800 cpu00		cpu.s
as6800 cpu00-6800	cpu.s -c 6800
as6800 cpu00-6801	cpu.s -c 6801
as6800 cpu00-6301	cpu.s -c 6301
as6800 cpu68xx		cpu68xx.s
as6800 cpu68xx-6808	cpu68xx.s -c 6808
as6800 cpu68xx-6802	cpu68xx.s -c 6802
as6800 cpulate00	cpulate.s
as6800 m00main		main.s -c 6800
as6800 m00main-6801	main.s
as6800 m00sub		sub.s -c 6800
as6800 mul		mul.s
as6800 m00need		need.s -c 6800
as6800 m00fcb		m00fcb.s -c 6800
as6800 m00callhd	callhd.s -c 6800
# the object's mark: only the revision byte (the 17th) differs
cmp -l m00main.o m00main-6801.o > m00-mark.result 2>&1
for f in cpu00 cpu00-6800 cpu68xx cpu68xx-6808 m00main m00main-6801 m00sub \
    mul m00fcb; do
	echo "$f.o: $(od -An -j16 -N1 -tu1 $f.o | tr -d ' ')"
done > m00-revision.result

# ld01 marks the executable A_M6800 (0x23) only if every linked module is
# for the MC6800, A_HD6301 if any is for the HD6301, else A_M6801 (a
# library member that isn't linked doesn't count); -c rejects each
# linked module that needs more than it names, and never changes the
# mark; objdump01 shows each processor, and -d shows the MC6801's added
# opcodes as data in an MC6800 module or executable
"$AR" rc libm00.a m00sub.o mul.o 2>> ar.err
cp m00sub.o m00bad.o
printf '\003' | dd of=m00bad.o bs=1 seek=16 conv=notrunc 2> /dev/null
link m00-only		-m -T 0x1000 m00main.o -L. -lm00
link m00-mixed		-m -T 0x1000 m00need.o -L. -lm00
link m00-hd		-T 0x1000 m00callhd.o hddef-6301.o
link m00-c6800		-c 6800 -T 0x1000 m00main.o -L. -lm00
link m00-c6802		-c6802 -T 0x1000 m00main.o -L. -lm00
link m00-c6301		-c 6301 -T 0x1000 m00main.o -L. -lm00
link m00-need		-c 6800 -T 0x1000 m00need.o -L. -lm00
link m00-need-6801	-c 6801 -T 0x1000 m00need.o -L. -lm00
link m00-hd2		-c 6800 -S hd6301.ld hd6301.o hddef-6301.o
link m01-hd		-c 6801 -S hd6301.ld hd6301.o hddef.o
link m01-hd-6303	-c 6303 -S hd6301.ld hd6301.o hddef.o
link m00-bad		-c 6800 -T 0x1000 m00main.o m00bad.o
link m00-fcb		-T 0x1000 m00fcb.o
link m00-cunk		-c 6809 m00main.o m00sub.o
link m00-ctwice		-c 6800 -c 6801 m00main.o m00sub.o
rm -f libm00.a
for f in m00-only m00-mixed m00-hd m00-c6800 m00-c6802 m00-c6301 \
    m00-need-6801 m01-hd-6303 m00-fcb; do
	echo "$f.out: $("$OD" $f.out | grep '^CPU')"
done > m00-cpu.result
for f in m00main hddef hddef-6301 m00bad; do
	echo "$f.o: $("$OD" $f.o | grep '^CPU')"
done > m00-objcpu.result
"$OD" -d m00fcb.o | sed -n '/^DISASSEMBLY/,$p' > m00fcb.dis
"$OD" -d m00-fcb.out | sed -n '/^DISASSEMBLY/,$p' > m00-fcb.dis
rm -f m00bad.o

# relocatable output: an archive, compared by its contents since the
# member headers contain file dates
"$LD" -r -o rel.a segs.o helper.o > rel.err 2>&1
echo $? > rel.rc
"$OD" rel.a > rel.dump 2>&1
rm -f rel.a

# a file that isn't an object file: an error, and exit status 1
echo "not an object file" > notobj.txt
"$OD" notobj.txt > notobj.dump 2>&1
echo $? > notobj.rc
"$OD" -n notobj.txt > notobj-n.dump 2>&1
echo $? > notobj-n.rc
rm -f notobj.txt

# conversions of the demo executable
for f in srec ihex cas wav; do
	"$OC" -O $f -n MAIN demo.out demo.$f > /dev/null 2>&1
	echo $? > demo.$f.rc
done

# the data below the code (segs-low, -T0x8000 -D0x1000): S-records and
# Intel hex put each part at its address; binary and cas are one block,
# so -p writes one image from the data's address, the gap zeros; without
# -p, cas refuses; and code and data that overlap
link segs-low	-m -M -T0x8000 -D0x1000 segs.o helper.o
"$OC" -O srec -n SEGS segs-low.out segs-low.srec > /dev/null 2>&1
echo $? > segs-low.srec.rc
"$OC" -O ihex segs-low.out segs-low.ihex > /dev/null 2>&1
echo $? > segs-low.ihex.rc
"$OC" -O binary -p segs-low.out segs-low.bin > /dev/null 2>&1
echo $? > segs-low.bin.rc
"$OC" -O cas -p -n SEGS segs-low.out segs-low.cas > /dev/null 2>&1
echo $? > segs-low.cas.rc
# (the messages without objcopy01's directory)
"$OC" -O cas -n SEGS segs-low.out bad.out > segs-low-nop.err 2>&1
echo $? > segs-low-nop.rc
"$OC" -O binary -p -T 0x1000 -D 0x1004 segs-TD.out bad.out \
	> overlap.err 2>&1
echo $? > overlap.rc
sed -i 's|^.*/objcopy01: |objcopy01: |' segs-low-nop.err overlap.err
rm -f bad.out

# from a review of bcc09's objcopy09, which shares this code (fixed):
# data linked just after the code (-D at __etext, where ld01 pads the
# code to 16 bytes) is at its address, not after the padding (srec,
# binary -p); data that follows the code moves with it (-T); -T 0 is an
# address; code alone linked with -D is one block (cas); the code past
# $FFFF is an error; and the default name leaves out the directory
# oc NAME OPTION...: objcopy01's messages and exit status
oc() {
	name=$1
	shift
	"$OC" "$@" > "$name.oc.err" 2>&1
	echo $? > "$name.oc.rc"
	sed -i 's|^.*/objcopy01: |objcopy01: |' "$name.oc.err"
}
link ocdata	-M -T 0x3000 -D 0x300C ocdata.o
oc ocdata-srec	-O srec -n D ocdata.out ocdata.srec
oc ocdata-p	-O binary -p ocdata.out ocdata.bin
oc ocmove	-O srec -n M -T 0x1000 ocdata.out ocmove.srec
oc oczero	-O srec -n Z -T 0 ocdata.out oczero.srec
link occode	-M -T 0x3000 -D 0x6000 occode.o
oc occode-cas	-O cas -n C occode.out occode.cas
oc ocwrap	-O srec -T 0xFFF8 ocdata.out bad.out
mkdir -p ocsub
oc ocdir	-O srec ocdata.out ocsub/name.srec
mv ocsub/name.srec ocdir.srec
rm -rf ocsub bad.out

# programs run on the MC6801 simulator: the output is the registers and
# memory at the end (and any characters printed), and the exit status

# its instruction decoding must match the assembler's: every instruction
# in every addressing mode, at the addresses in as01's listing (the
# result is the differences, so it should be empty, and the count); for
# the MC6801 (allops.s), and the HD6301's own (allops6301.s, with -c 6301
# for as01 and the simulator: objdump01 takes the processor from the
# object)
# allops NAME OPTION...
allops() {
	n=$1
	shift
	"$AS" -w- "$@" -b $n.bin -l $n.lst "$tests"/sim/$n.s > /dev/null 2>&1
	awk -F'\t' '/^[0-9][0-9][0-9][0-9][0-9] [0-9A-F][0-9A-F][0-9A-F][0-9A-F] / {
		split($1, f, " "); print f[2], substr(f[3], 1, 2), toupper($2) }' \
		$n.lst > $n.as
	"$SIM" "$@" -L -a 0 $n.bin | awk '{ print $1, $2, $3 }' > $n.sim
	diff $n.as $n.sim > sim-$n.diff
	wc -l < $n.as | tr -d ' ' > sim-$n.count
	# objdump01 -d uses the same table, on an object file: it must
	# agree too
	"$AS" -w- "$@" -o $n.o "$tests"/sim/$n.s > /dev/null 2>&1
	"$OD" -d $n.o | sed -n '/^DISASSEMBLY/,$p' | awk '
		/^[0-9a-f][0-9a-f][0-9a-f][0-9a-f]  / {
			m = substr($0, 26, 6); sub(/ +$/, "", m)
			print toupper(substr($0, 1, 4)), toupper(substr($0, 7, 2)), toupper(m) }' \
		> $n.od
	diff $n.as $n.od > od-$n.diff
	rm -f $n.bin $n.lst $n.as $n.sim $n.o $n.od
}
allops allops
allops allops6301 -c 6301
allops allops6800 -c 6800

# instructions and their condition codes, worked out from the data sheet
# (the sources' "expect" comments)
for t in arith branch stack; do
	"$AS" -w- -b $t.bin "$tests"/sim/$t.s > /dev/null 2>&1
	"$SIM" -a 0x1000 -e 0x1000 -d 0x0080-0x00CF $t.bin \
		> sim-$t.run 2>&1
	echo $? > sim-$t.rc
	rm -f $t.bin
done
# the long branches, each in both forms (the listing shows which), taken
# and not taken
"$AS" -w- -b longbr.bin -l sim-longbr.lst "$tests"/sim/longbr.s > /dev/null 2>&1
"$SIM" -a 0x1000 -e 0x1000 -d 0x0080-0x00C3 longbr.bin > sim-longbr.run 2>&1
echo $? > sim-longbr.rc
rm -f longbr.bin
# the HD6301's instructions, on the simulator's HD6301
"$AS" -w- -c 6301 -b hd6301.bin "$tests"/sim/hd6301.s > /dev/null 2>&1
"$SIM" -c 6301 -a 0x1000 -e 0x1000 -d 0x0080-0x00B7 hd6301.bin \
	> sim-hd6301.run 2>&1
echo $? > sim-hd6301.rc
rm -f hd6301.bin
# an MC6800 program, on the simulator's MC6800
"$AS" -w- -c 6800 -b m6800.bin "$tests"/sim/m6800.s > /dev/null 2>&1
"$SIM" -c 6800 -a 0x1000 -e 0x1000 -d 0x0080-0x0087 m6800.bin \
	> sim-m6800.run 2>&1
echo $? > sim-m6800.rc
rm -f m6800.bin

# the demo, called like the MC-10's EXEC, printing through the ROM's
# output routine (its address is at $FFDE): ONE, TWO and THREE, and a
# cleared screen
"$SIM" -s 0x4FFF -r 0xFF00 -w 0xFFDE=0xFF10 -p 0xFF10 -d 0x4000-0x401F \
	demo.srec > sim-demo.run 2>&1
echo $? > sim-demo.rc

# the user's manual's ROM example, from the reset vector: its data copied
# to RAM, and 45 times round main's loop
"$SIM" -n 200 -d 0x0000-0x0003 -d 0x0080-0x008C -d 0x00F8-0x00FF \
	manual-rom.out > sim-manual-rom.run 2>&1
echo $? > sim-manual-rom.rc

# dpref.s linked with its data in page zero: each one-byte reference
# reads the right byte (A=$99 from local+2, after $17 and B=$42)
"$SIM" -n 4 dp-zp.out > sim-dp-zp.run 2>&1
echo $? > sim-dp-zp.rc

# dpage.s linked with counter 5 in page zero: the page-zero data it
# changed, its registers, and its table of addresses
t=$((0x$(awk '$2 == "table" { print $4 }' dpage.map)))	# from the map
"$SIM" -d 0x0080-0x008F -d $t-$((t + 5)) dpage.out > sim-dpage.run 2>&1
echo $? > sim-dpage.rc

# bssprog.s: its uninitialized data starts as garbage ($AA), and the
# start-up code clears it before the program stores its values
"$OC" -O srec bssprog.out bssprog.srec > /dev/null 2>&1
bss=$("$OD" -n bssprog.out | awk '$3 == "__bss_start" { print $1 }')
bss=$((0x$bss))
"$SIM" -w $bss=0xAAAA -w $((bss + 2))=0xAAAA -w $((bss + 4))=0xAAAA \
	-d $((bss - 1))-$((bss + 6)) bssprog.srec > sim-bssprog.run 2>&1
echo $? > sim-bssprog.rc
rm -f bssprog.srec

# the other output formats, run rather than just compared: the demo
# from objcopy01's Intel hex, and decoded from its cassette file and
# audio (as the MC-10 would load them), runs as from its S-records; so
# does castest.s, which takes several cassette blocks; and ld01's Intel
# hex output loads the same bytes as its S-records
demo_run() {
	"$SIM" -s 0x4FFF -r 0xFF00 -w 0xFFDE=0xFF10 -p 0xFF10 \
		-d 0x4000-0x401F "$@" 2>&1
}
same() {	# NAME FILE1 FILE2
	if cmp -s "$2" "$3"; then
		echo "ok   $1"
	else
		echo "DIFF $1"
	fi
}
{
	demo_run demo.ihex > run.tmp
	same "demo.ihex runs as demo.srec" sim-demo.run run.tmp
	"$CASDEC" demo.cas > dec.srec 2> demo-cas.dec
	demo_run dec.srec > run.tmp
	same "demo.cas, decoded, runs as demo.srec" sim-demo.run run.tmp
	"$CASDEC" -w demo.wav > dec.srec 2> demo-wav.dec
	demo_run dec.srec > run.tmp
	same "demo.wav, decoded, runs as demo.srec" sim-demo.run run.tmp

	"$LD" -T 0x1000 -o castest.out castest.o
	for f in srec cas wav; do
		"$OC" -O $f -n CASTEST castest.out castest.$f
	done
	"$SIM" castest.srec > castest.run 2>&1
	"$CASDEC" castest.cas > dec.srec 2> castest-cas.dec
	"$SIM" dec.srec > run.tmp 2>&1
	same "castest.cas, decoded, runs as castest.srec" castest.run run.tmp
	"$CASDEC" -w castest.wav > dec.srec 2> castest-wav.dec
	"$SIM" dec.srec > run.tmp 2>&1
	same "castest.wav, decoded, runs as castest.srec" castest.run run.tmp

	"$SIM" -L rom-srec.out > rom-srec.list
	"$SIM" -L rom-ihex.out > run.tmp
	same "rom-ihex.out loads as rom-srec.out" rom-srec.list run.tmp
} > formats.result
rm -f run.tmp dec.srec castest.out castest.srec castest.cas castest.wav \
	rom-srec.list

# an illegal opcode ($02, after a NOP) is an error; so is the HD6301's
# XGDX ($18) unless -c 6301 selects it
printf '\001\002' > illegal.bin
"$SIM" -a 0 -e 0 illegal.bin > sim-illegal.run 2>&1
echo $? > sim-illegal.rc
printf '\001\030\001\076' > illegal.bin
"$SIM" -a 0 -e 0 illegal.bin > sim-illegal6301.run 2>&1
echo $? > sim-illegal6301.rc
"$SIM" -c 6301 -a 0 -e 0 illegal.bin > sim-legal6301.run 2>&1
echo $? > sim-legal6301.rc
# and the MC6801's MUL ($3D) on the MC6800
printf '\001\075\001\076' > illegal.bin
"$SIM" -c 6800 -a 0 -e 0 illegal.bin > sim-illegal6800.run 2>&1
echo $? > sim-illegal6800.rc
rm -f illegal.bin

# the library also has file dates in its member headers: keep only the
# member list
"$AR" t libnum.a > libnum.t
rm -f libnum.a

if [ $update = 1 ]; then
	rm -rf "$ref"
	mkdir -p "$ref"
	cp -p "$out"/* "$ref"/
	echo "updated $(ls "$ref" | wc -l) reference files"
	exit 0
fi

failed=0
for f in "$ref"/*; do
	name=$(basename "$f")
	if [ ! -f "$out/$name" ]; then
		echo "MISSING $name"
		failed=$((failed + 1))
	elif ! cmp -s "$f" "$out/$name"; then
		echo "FAIL    $name"
		failed=$((failed + 1))
	fi
done
for f in "$out"/*; do
	name=$(basename "$f")
	if [ ! -f "$ref/$name" ]; then
		echo "NEW     $name (not in ref/)"
		failed=$((failed + 1))
	fi
done

total=$(ls "$ref" | wc -l)
if [ $failed = 0 ]; then
	echo "all $total test files match"
	exit 0
fi
echo "$failed of $total test files differ (outputs are in $out)"
exit 1
