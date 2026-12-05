#!/usr/bin/env bash
# sim6801 test runner.
#   run_tests.sh sim    the simulator's self-tests (tests/*.s)
#   run_tests.sh man    the man page in docs/man
set -u

ROOT=$(cd "$(dirname "$0")/.." && pwd)
BUILD=$ROOT/build
SIM=$BUILD/sim6801
OUT=$BUILD/tests
AS01=${AS01:-as01}
LD01=${LD01:-ld01}
OBJCOPY01=${OBJCOPY01:-objcopy01}

pass=0
fail=0
mkdir -p "$OUT"

ok()  { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); echo "FAIL $1: $2"; }

# compare actual file $2 with expected $3; name $1
check_diff() {
    if diff -u "$3" "$2" >"$2.diff" 2>&1; then
        return 0
    fi
    bad "$1" "output differs (see $2.diff)"
    head -20 "$2.diff"
    return 1
}

# the value of header line "; KEY: value" in source $1 ($2 = KEY)
header() {
    sed -n "s/^; $2: *//p" "$1" | head -1
}

# assemble source $1 into the absolute binary $2 (listing alongside);
# extra as01 options follow
assemble() {
    local src=$1 bin=$2
    shift 2
    (cd "$(dirname "$src")" &&
        "$AS01" -w- "$@" -b "$bin" -l "${bin%.bin}.lst" "$(basename "$src")") \
        >"$bin.err" 2>&1
}

# allops tests: every instruction in every addressing mode must decode at
# the address and with the mnemonic as01's listing shows (sim6801 -L)
allops_one() {    # $1 = source
    local name base bin args
    base=$(basename "$1" .s)
    name=sim/$base
    bin=$OUT/$base.bin
    args=$(header "$1" ASARGS)
    # shellcheck disable=SC2086
    if ! assemble "$1" "$bin" $args; then bad "$name" "as01 failed"; cat "$bin.err"; return; fi
    awk -F'\t' '/^[0-9][0-9][0-9][0-9][0-9] [0-9A-F][0-9A-F][0-9A-F][0-9A-F] / {
        split($1, f, " "); print f[2], substr(f[3], 1, 2), toupper($2) }' \
        "${bin%.bin}.lst" >"$bin.want"
    # shellcheck disable=SC2086
    "$SIM" $args -L -a 0 "$bin" | awk '{ print $1, $2, $3 }' >"$bin.got"
    if [ ! -s "$bin.want" ]; then bad "$name" "no instructions in the listing"; return; fi
    check_diff "$name" "$bin.got" "$bin.want" || return
    echo "  $name: $(wc -l <"$bin.want") instructions decode as as01 lists them"
    ok
}

# sim test: assemble with as01 -b (ORG $1000), run, compare stdout and
# "rc=N" with X.out (and stderr with X.err, if there is one).  Header
# lines in the source: "; SIMARGS: ..." simulator options, "; ASARGS:
# ..." as01 options, "; LINK: FILE LD01-OPTIONS..." another source in
# tests/ (relocatable), linked by ld01 with those options (-T ADDR ...),
# made S-records by objcopy01 and loaded after the test's binary.  X.in, if there is one, is the standard input.
sim_one() {    # $1 = source
    local name base bin args asargs link more=() in=/dev/null
    base=$(basename "$1" .s)
    name=sim/$base
    bin=$OUT/$base.bin
    args=$(header "$1" SIMARGS)
    asargs=$(header "$1" ASARGS)
    link=$(header "$1" LINK)
    # shellcheck disable=SC2086
    if ! assemble "$1" "$bin" $asargs; then bad "$name" "as01 failed"; cat "$bin.err"; return; fi
    if [ -n "$link" ]; then
        # shellcheck disable=SC2086
        local lsrc=${link%% *} lopts=${link#* } lbase
        lbase=$OUT/$base-$(basename "$lsrc" .s)
        if ! "$AS01" -w- -o "$lbase.o" "$ROOT/tests/$lsrc" >"$lbase.err" 2>&1 ||
           ! "$LD01" $lopts -o "$lbase.out" "$lbase.o" >>"$lbase.err" 2>&1 ||
           ! "$OBJCOPY01" -O srec "$lbase.out" "$lbase.srec" >>"$lbase.err" 2>&1; then
            bad "$name" "building $lsrc failed"; cat "$lbase.err"; return
        fi
        more=("$lbase.srec")
    fi
    [ -e "${1%.s}.in" ] && in=${1%.s}.in
    # shellcheck disable=SC2086
    "$SIM" $args -a 0x1000 "$bin" "${more[@]}" <"$in" >"$bin.stdout" 2>"$bin.stderr"
    echo "rc=$?" >>"$bin.stdout"
    check_diff "$name" "$bin.stdout" "${1%.s}.out" || return
    if [ -e "${1%.s}.err" ]; then
        check_diff "$name (stderr)" "$bin.stderr" "${1%.s}.err" || return
    fi
    ok
}

suite_sim() {
    local f
    for f in "$ROOT"/tests/*.s; do
        [ -e "$f" ] || continue
        case $(basename "$f") in
        allops*) allops_one "$f" ;;
        *)       sim_one "$f" ;;
        esac
    done
}

# The man page in docs/man: it must format without groff warnings, and
# must mention every option --help lists.
suite_man() {
    local p=sim6801 warn missing
    if [ ! -e "$ROOT/docs/man/$p.1" ]; then bad "man/$p" "no docs/man/$p.1"; return; fi
    warn=$(groff -man -ww -z "$ROOT/docs/man/$p.1" 2>&1)
    [ -n "$warn" ] && { bad "man/$p" "groff warnings"; echo "$warn"; return; }
    # each option, written \- in roff, as a whole word
    missing=$("$BUILD/$p" --help 2>&1 | python3 -I -c '
import re, sys
page = open(sys.argv[1]).read()
for o in re.findall(r"^ +(-[-a-zA-Z0-9]+)", sys.stdin.read(), re.M):
    roff = re.escape(o.replace("-", "\\-"))
    if not re.search(r"(^|[^-A-Za-z0-9\\])" + roff + r"($|[^-A-Za-z0-9\\])", page, re.M):
        print(o, end=" ")
' "$ROOT/docs/man/$p.1")
    [ -n "$missing" ] && { bad "man/$p" "options missing from the page: $missing"; return; }
    ok
}

case ${1:-} in
    sim)   suite_sim ;;
    man)   suite_man ;;
    *)     sed -n '2,4s/^# \{0,1\}//p' "$0" >&2; exit 2 ;;
esac

echo "${1}: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
