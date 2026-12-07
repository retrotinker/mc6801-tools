/*
 * sim6801 - a headless MC6801 simulator for tests (and, with -c 6301, an
 * HD6301 one, with -c 6800 an MC6800 one), part of mc6801-tools: it
 * runs the programs of the regression tests, and decodes opcodes with
 * the instruction table objdump01 uses (ld/m6801ops.c/.h), so it decodes
 * every opcode as as01 encodes it.
 *
 * Loads programs (Motorola S-records, Intel hex, or raw binaries at -a;
 * several files, each loaded over the ones before), runs them from the
 * entry point until they stop, and prints the registers and any memory
 * ranges asked for with -d.  The options are listed by --help and
 * described in docs/sim6801.md and the man page.
 *
 * Memory is a flat 64 KB of RAM, initially zero, from --rom ADDR up
 * read-only.  The MC6801's internal registers ($00-$1F) are ordinary
 * memory.  The HD6301's own instructions (XGDX, SLP, AIM, OIM, EIM, TIM)
 * are illegal opcodes unless -c 6301 selects that processor; with -c 6800
 * (the MC6800, MC6802 and MC6808) so are the MC6801's additions (LDD, STD,
 * ADDD, SUBD, ASLD, LSRD, MUL, ABX, PSHX, PULX, BRN and JSR direct), and
 * CPX sets the flags as the MC6800 does.
 *
 * Interrupts come only from the I/O block (--io): IRQ and NMI lines the
 * program asserts itself, or its timer.  Execution stops normally (exit
 * status 0) at a -x or -r address, at a branch or jump to itself (the
 * usual "halt" loop) or WAI or SLP when no interrupt can come, or after
 * -n instructions; an illegal opcode or a runaway program is an error
 * (exit status 1).  With --io, the exit statuses are sim6809's.
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "m6801ops.h"

#define MAXADDRS	16

/* exit statuses with --io, as sim6809's (usage and load errors: 2) */
#define RC_LIMIT	124		/* the instruction limit */
#define RC_FAULT	125		/* an illegal opcode */
#define RUNAWAY		10000000UL	/* the default limit, without --io */
#define IO_RUNAWAY	100000000UL	/* with --io, as sim6809's */

/* condition code bits; bits 6 and 7 always read as 1 */
#define CC_H	0x20
#define CC_I	0x10
#define CC_N	0x08
#define CC_Z	0x04
#define CC_V	0x02
#define CC_C	0x01


static unsigned char mem[0x10000];
static int loaded[0x10000];		/* for -L: which bytes were loaded */
static unsigned a, b, x, sp, pc, cc;
/* the processor (-c): the MC6800 lacks the MC6801's added instructions
   and sets CPX's flags its own way; the HD6301 adds its own instructions */
static enum cpu { CPU_6800, CPU_6801, CPU_6301 } cpu = CPU_6801;

static const char *progname = "sim6801";
static int rc_usage = 1;		/* usage and load errors: 2 with --io */

static _Noreturn void fatal(const char *msg, const char *arg)
{
	fflush(stdout);
	fprintf(stderr, "%s: %s%s%s\n", progname, msg, arg ? ": " : "",
		arg ? arg : "");
	exit(rc_usage);
}

/* memory and the stack.  The instruction's own bytes (opcode, operands,
   immediate data) are fetched from mem[] directly; every other access goes
   through read8()/write8(), where writes to the ROM (--rom) are ignored. */

static unsigned rom_lo = 0x10000;	/* --rom: writes from here on are ignored */

/* the I/O block (--io BASE): its registers, as offsets from io_base */
enum {
	IO_PUTCH = 0,		/* write: a character to standard output */
	IO_GETCH = 1,		/* read: a character from stdin, 0 at its end */
	IO_EXIT = 2,		/* write: stop, with this exit status */
	IO_DECHI = 4,		/* write: the high byte for IO_DECLO */
	IO_DECLO = 5,		/* write: print the 16-bit number in decimal */
	IO_INTSET = 6,		/* write: assert lines (INT_*); read: the
				   lines asserted */
	IO_INTCLR = 7,		/* write: release lines */
	IO_TIMHI = 8,		/* write: the high byte for IO_TIMLO */
	IO_TIMLO = 9,		/* write: the timer period in instructions;
				   starts the timer (0 stops it) */
	IO_TIMLINE = 10,	/* write: the lines the timer asserts */
	IO_TIMMODE = 11,	/* write: TIM_CYCLES = the period counts cycles */
	IO_CYCLES = 12,		/* read +12..+15: the cycle counter,
				   big-endian; the read of +12 latches all
				   four bytes */
	IO_SIZE = 16
};

enum { TIM_CYCLES = 1 };

/* interrupt lines, as bits of IO_INTSET, IO_INTCLR and IO_TIMLINE: IRQ
   is level-triggered (asserted until released), NMI an edge (one NMI per
   assertion).  Bit 1 is sim6809's FIRQ, which the 6801 doesn't have:
   ignored. */
enum { INT_IRQ = 1, INT_NMI = 4 };

static int io_on;			/* --io given */
static unsigned io_base;
static unsigned dec_hi;			/* IO_DECHI's byte */
static int exit_req, exit_code;		/* IO_EXIT written, and its value */
static unsigned lines;			/* INT_IRQ if asserted */
static int nmi_pending;
static unsigned tim_hi;			/* IO_TIMHI's byte */
static unsigned timer_period, timer_count;	/* 0: the timer is off */
static unsigned timer_lines = INT_IRQ;
static int timer_cycles;		/* IO_TIMMODE: the period counts cycles */
static long timer_left;			/* then: cycles until it fires */

/* cycles, as the data sheets count them: completed before the current
   instruction (an interrupt's response and a step spent waiting count
   too); the current instruction's; instructions executed */
static uint64_t cycles;
static unsigned cur_cyc;
static uint64_t instructions;
static unsigned char cyc_latch[4];	/* IO_CYCLES, latched by +12 */

static int is_io(unsigned addr)
{
	return io_on && ((addr - io_base) & 0xFFFF) < IO_SIZE;
}

static unsigned io_read(unsigned reg)
{
	int c;

	switch (reg) {
	case IO_GETCH:
		c = getchar();
		return c == EOF ? 0 : (unsigned)c;
	case IO_INTSET:
		return lines;
	case IO_CYCLES:			/* latch the counter, low 32 bits */
		for (c = 0; c < 4; c++)
			cyc_latch[c] = (unsigned char)(cycles >> (24 - 8 * c));
		/* FALLTHROUGH */
	case IO_CYCLES + 1:
	case IO_CYCLES + 2:
	case IO_CYCLES + 3:
		return cyc_latch[reg - IO_CYCLES];
	}
	return 0;
}

static void io_write(unsigned reg, unsigned value)
{
	switch (reg) {
	case IO_PUTCH:
		putchar((int)value);
		break;
	case IO_EXIT:
		if (!exit_req) {	/* only the first one counts */
			exit_req = 1;
			exit_code = value;
		}
		break;
	case IO_DECHI:
		dec_hi = value;
		break;
	case IO_DECLO:
		printf("%u\n", dec_hi << 8 | value);
		break;
	case IO_INTSET:
		lines |= value & INT_IRQ;
		if (value & INT_NMI)
			nmi_pending = 1;
		break;
	case IO_INTCLR:
		lines &= ~value;
		break;
	case IO_TIMHI:
		tim_hi = value;
		break;
	case IO_TIMLO:
		timer_period = timer_count = tim_hi << 8 | value;
		/* in cycles, the period starts after this instruction: its
		   cycles (counted after it) are added back */
		timer_left = (long)timer_period + cur_cyc;
		break;
	case IO_TIMLINE:
		timer_lines = value & (INT_IRQ | INT_NMI);
		break;
	case IO_TIMMODE:
		timer_cycles = value & TIM_CYCLES;
		break;
	}
}

static unsigned read8(unsigned addr)
{
	addr &= 0xFFFF;
	if (is_io(addr))
		return io_read(addr - io_base);
	return mem[addr];
}

static void write8(unsigned addr, unsigned value)
{
	addr &= 0xFFFF;
	value &= 0xFF;
	if (is_io(addr))
		io_write(addr - io_base, value);
	else if (addr < rom_lo)		/* ROM ignores writes */
		mem[addr] = value;
}

static unsigned read16(unsigned addr)
{
	unsigned hi = read8(addr);

	return (hi << 8) | read8(addr + 1);
}

static void write16(unsigned addr, unsigned value)
{
	write8(addr, value >> 8);
	write8(addr + 1, value & 0xFF);
}

/* memory without the CPU: the loader, -w, -d and fetches */
static unsigned peek16(unsigned addr)
{
	return (mem[addr & 0xFFFF] << 8) | mem[(addr + 1) & 0xFFFF];
}

static void poke16(unsigned addr, unsigned value)
{
	mem[addr & 0xFFFF] = value >> 8;
	mem[(addr + 1) & 0xFFFF] = value & 0xFF;
}

static void push8(unsigned value)
{
	write8(sp, value);
	sp = (sp - 1) & 0xFFFF;
}

static unsigned pull8(void)
{
	sp = (sp + 1) & 0xFFFF;
	return read8(sp);
}

/* 16-bit values go on the stack low byte first, so they read in order */
static void push16(unsigned value)
{
	push8(value & 0xFF);
	push8(value >> 8);
}

static unsigned pull16(void)
{
	unsigned hi = pull8();

	return (hi << 8) | pull8();
}

/* condition codes */

static void flag(unsigned bit, int set)
{
	if (set)
		cc |= bit;
	else
		cc &= ~bit;
}

static void nz8(unsigned r)
{
	flag(CC_N, r & 0x80);
	flag(CC_Z, (r & 0xFF) == 0);
}

static void nz16(unsigned r)
{
	flag(CC_N, r & 0x8000);
	flag(CC_Z, (r & 0xFFFF) == 0);
}

/* N, Z and V = 0, for loads, stores and logical operations */
static unsigned logic8(unsigned r)
{
	nz8(r);
	flag(CC_V, 0);
	return r & 0xFF;
}

static unsigned logic16(unsigned r)
{
	nz16(r);
	flag(CC_V, 0);
	return r & 0xFFFF;
}

/* V = N exclusive-or C, after a shift or rotate */
static void shiftv(void)
{
	flag(CC_V, !(cc & CC_N) != !(cc & CC_C));
}

static unsigned add8(unsigned m, unsigned n, unsigned carry)
{
	unsigned r = m + n + carry;

	flag(CC_H, (m ^ n ^ r) & 0x10);
	flag(CC_V, ~(m ^ n) & (m ^ r) & 0x80);
	flag(CC_C, r & 0x100);
	nz8(r);
	return r & 0xFF;
}

static unsigned sub8(unsigned m, unsigned n, unsigned borrow)
{
	unsigned r = m - n - borrow;

	flag(CC_V, (m ^ n) & (m ^ r) & 0x80);
	flag(CC_C, r & 0x100);
	nz8(r);
	return r & 0xFF;
}

static unsigned add16(unsigned m, unsigned n)
{
	unsigned r = m + n;

	flag(CC_V, ~(m ^ n) & (m ^ r) & 0x8000);
	flag(CC_C, r & 0x10000);
	nz16(r);
	return r & 0xFFFF;
}

static unsigned sub16(unsigned m, unsigned n)
{
	unsigned r = m - n;

	flag(CC_V, (m ^ n) & (m ^ r) & 0x8000);
	flag(CC_C, r & 0x10000);
	nz16(r);
	return r & 0xFFFF;
}

/* the MC6800's CPX: the high bytes are compared, then the low bytes, so
   Z is that of the whole 16-bit compare, but N and V are those of the
   high bytes' subtraction alone, and C isn't changed (the MC6800 data
   sheet's Table 3 and its notes 1 and 2) */
static void cpx6800(unsigned m)
{
	unsigned xh = x >> 8, mh = m >> 8, r = (xh - mh) & 0xFF;

	flag(CC_N, r & 0x80);
	flag(CC_V, (xh ^ mh) & (xh ^ r) & 0x80);
	flag(CC_Z, x == m);
}

/* NEG..CLR ($40-$7F) on the value m; returns the result */
static unsigned rmw(unsigned op, unsigned m)
{
	unsigned r = m;

	switch (op) {
	case 0x0:		/* NEG */
		r = (0 - m) & 0xFF;
		flag(CC_V, r == 0x80);
		flag(CC_C, r != 0);
		nz8(r);
		break;
	case 0x3:		/* COM */
		r = logic8(~m);
		flag(CC_C, 1);
		break;
	case 0x4:		/* LSR */
		flag(CC_C, m & 1);
		r = m >> 1;
		nz8(r);
		shiftv();
		break;
	case 0x6:		/* ROR */
		r = (m >> 1) | (cc & CC_C ? 0x80 : 0);
		flag(CC_C, m & 1);
		nz8(r);
		shiftv();
		break;
	case 0x7:		/* ASR */
		r = (m >> 1) | (m & 0x80);
		flag(CC_C, m & 1);
		nz8(r);
		shiftv();
		break;
	case 0x8:		/* ASL */
		r = (m << 1) & 0xFF;
		flag(CC_C, m & 0x80);
		nz8(r);
		shiftv();
		break;
	case 0x9:		/* ROL */
		r = ((m << 1) | (cc & CC_C)) & 0xFF;
		flag(CC_C, m & 0x80);
		nz8(r);
		shiftv();
		break;
	case 0xA:		/* DEC */
		r = (m - 1) & 0xFF;
		flag(CC_V, m == 0x80);
		nz8(r);
		break;
	case 0xC:		/* INC */
		r = (m + 1) & 0xFF;
		flag(CC_V, m == 0x7F);
		nz8(r);
		break;
	case 0xD:		/* TST */
		logic8(m);
		flag(CC_C, 0);
		break;
	case 0xF:		/* CLR */
		r = logic8(0);
		flag(CC_C, 0);
		break;
	}
	return r;
}

static int branch_taken(unsigned op)
{
	int n = !!(cc & CC_N), z = !!(cc & CC_Z);
	int v = !!(cc & CC_V), c = !!(cc & CC_C);
	int taken;

	switch (op >> 1) {
	case 0:			/* BRA, BRN */
		taken = 1;
		break;
	case 1:			/* BHI, BLS */
		taken = !(c | z);
		break;
	case 2:			/* BCC, BCS */
		taken = !c;
		break;
	case 3:			/* BNE, BEQ */
		taken = !z;
		break;
	case 4:			/* BVC, BVS */
		taken = !v;
		break;
	case 5:			/* BPL, BMI */
		taken = !n;
		break;
	case 6:			/* BGE, BLT */
		taken = !(n ^ v);
		break;
	default:		/* BGT, BLE */
		taken = !(z | (n ^ v));
		break;
	}
	return op & 1 ? !taken : taken;
}

/* running */

enum stop { RUNNING, AT_ADDRESS, SELF_LOOP, WAITING, COUNT, ILLEGAL,
	SLEEPING, EXITED };

static unsigned stops[MAXADDRS], nstops;
static unsigned outputs[MAXADDRS], noutputs;
static int trace;

static int listed(const unsigned *list, unsigned n, unsigned addr)
{
	unsigned i;

	for (i = 0; i < n; i++)
		if (list[i] == addr)
			return 1;
	return 0;
}

static void putout(unsigned ch)
{
	putchar(ch == 0x0D ? '\n' : (int)ch);
}

/* the timer's period has passed: assert its lines */
static void timer_fire(void)
{
	lines |= timer_lines & INT_IRQ;
	if (timer_lines & INT_NMI)
		nmi_pending = 1;
}

/* n cycles have passed: count them, and run down a cycle-mode timer */
static void add_cycles(unsigned n)
{
	cycles += n;
	if (timer_period && timer_cycles) {
		timer_left -= (long)n;
		while (timer_left <= 0) {
			timer_left += timer_period;
			timer_fire();
		}
	}
}

/* each opcode's cycles: the MC6801/MC6803 data sheet's (Motorola,
   https://datasheets.chipdb.org/Motorola/mc6801_3.pdf,
   Tables 9-14), and the HD6301V1 data sheet's (Hitachi,
   https://datasheets.chipdb.org/Hitachi/6301/HD6301V1.pdf,
   Table 13; the HD6303R's core is the same), which are fewer for most
   instructions; every entry checked against them; 0 for an illegal opcode.  WAI's and SLP's
   are the cycles before they wait.  Branches take 3 whether or not they
   are taken.  tests/cycles.tab has them by instruction. */
static const unsigned char cycles6801[256] = {
/*	 0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F */
/* 0 */	 0, 2, 0, 0, 3, 3, 2, 2, 3, 3, 2, 2, 2, 2, 2, 2,
/* 1 */	 2, 2, 0, 0, 0, 0, 2, 2, 0, 2, 0, 2, 0, 0, 0, 0,
/* 2 */	 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
/* 3 */	 3, 3, 4, 4, 3, 3, 3, 3, 5, 5, 3,10, 4,10, 9,12,
/* 4 */	 2, 0, 0, 2, 2, 0, 2, 2, 2, 2, 2, 0, 2, 2, 0, 2,
/* 5 */	 2, 0, 0, 2, 2, 0, 2, 2, 2, 2, 2, 0, 2, 2, 0, 2,
/* 6 */	 6, 0, 0, 6, 6, 0, 6, 6, 6, 6, 6, 0, 6, 6, 3, 6,
/* 7 */	 6, 0, 0, 6, 6, 0, 6, 6, 6, 6, 6, 0, 6, 6, 3, 6,
/* 8 */	 2, 2, 2, 4, 2, 2, 2, 0, 2, 2, 2, 2, 4, 6, 3, 0,
/* 9 */	 3, 3, 3, 5, 3, 3, 3, 3, 3, 3, 3, 3, 5, 5, 4, 4,
/* A */	 4, 4, 4, 6, 4, 4, 4, 4, 4, 4, 4, 4, 6, 6, 5, 5,
/* B */	 4, 4, 4, 6, 4, 4, 4, 4, 4, 4, 4, 4, 6, 6, 5, 5,
/* C */	 2, 2, 2, 4, 2, 2, 2, 0, 2, 2, 2, 2, 3, 0, 3, 0,
/* D */	 3, 3, 3, 5, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4,
/* E */	 4, 4, 4, 6, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
/* F */	 4, 4, 4, 6, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
};

static const unsigned char cycles6301[256] = {
/*	 0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F */
/* 0 */	 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
/* 1 */	 1, 1, 0, 0, 0, 0, 1, 1, 2, 2, 4, 1, 0, 0, 0, 0,
/* 2 */	 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
/* 3 */	 1, 1, 3, 3, 1, 1, 4, 4, 4, 5, 1,10, 5, 7, 9,12,
/* 4 */	 1, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1,
/* 5 */	 1, 0, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1,
/* 6 */	 6, 7, 7, 6, 6, 7, 6, 6, 6, 6, 6, 5, 6, 4, 3, 5,
/* 7 */	 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 4, 6, 4, 3, 5,
/* 8 */	 2, 2, 2, 3, 2, 2, 2, 0, 2, 2, 2, 2, 3, 5, 3, 0,
/* 9 */	 3, 3, 3, 4, 3, 3, 3, 3, 3, 3, 3, 3, 4, 5, 4, 4,
/* A */	 4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
/* B */	 4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 6, 5, 5,
/* C */	 2, 2, 2, 3, 2, 2, 2, 0, 2, 2, 2, 2, 3, 0, 3, 0,
/* D */	 3, 3, 3, 4, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4,
/* E */	 4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
/* F */	 4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
};

/* the MC6800's (and MC6802's and MC6808's), from Motorola's MC6800 data
   sheet (https://deramp.com/downloads/mfe_archive/050-Component%20Specifications/Motorola/CPUs/MC6800.pdf,
   Tables 2-5, and the cycle-by-cycle Tables 6-11), every entry checked
   against them.  0 also marks the opcodes the MC6801 added: on the
   MC6800 they are illegal (cpu_op()).  Its 197 opcodes are the MC6801's
   too, many of them slower on the MC6800 (branches 4 cycles, indexed
   modes 5 to 8), CPX faster. */
static const unsigned char cycles6800[256] = {
/*	 0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F */
/* 0 */	 0, 2, 0, 0, 0, 0, 2, 2, 4, 4, 2, 2, 2, 2, 2, 2,
/* 1 */	 2, 2, 0, 0, 0, 0, 2, 2, 0, 2, 0, 2, 0, 0, 0, 0,
/* 2 */	 4, 0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
/* 3 */	 4, 4, 4, 4, 4, 4, 4, 4, 0, 5, 0,10, 0, 0, 9,12,
/* 4 */	 2, 0, 0, 2, 2, 0, 2, 2, 2, 2, 2, 0, 2, 2, 0, 2,
/* 5 */	 2, 0, 0, 2, 2, 0, 2, 2, 2, 2, 2, 0, 2, 2, 0, 2,
/* 6 */	 7, 0, 0, 7, 7, 0, 7, 7, 7, 7, 7, 0, 7, 7, 4, 7,
/* 7 */	 6, 0, 0, 6, 6, 0, 6, 6, 6, 6, 6, 0, 6, 6, 3, 6,
/* 8 */	 2, 2, 2, 0, 2, 2, 2, 0, 2, 2, 2, 2, 3, 8, 3, 0,
/* 9 */	 3, 3, 3, 0, 3, 3, 3, 4, 3, 3, 3, 3, 4, 0, 4, 5,
/* A */	 5, 5, 5, 0, 5, 5, 5, 6, 5, 5, 5, 5, 6, 8, 6, 7,
/* B */	 4, 4, 4, 0, 4, 4, 4, 5, 4, 4, 4, 4, 5, 9, 5, 6,
/* C */	 2, 2, 2, 0, 2, 2, 2, 0, 2, 2, 2, 2, 0, 0, 3, 0,
/* D */	 3, 3, 3, 0, 3, 3, 3, 4, 3, 3, 3, 3, 0, 0, 4, 5,
/* E */	 5, 5, 5, 0, 5, 5, 5, 6, 5, 5, 5, 5, 0, 0, 6, 7,
/* F */	 4, 4, 4, 0, 4, 4, 4, 5, 4, 4, 4, 4, 0, 0, 5, 6,
};

/* the instruction for opcode code on the processor chosen: the shared
   table's, but on the MC6800 an opcode it doesn't have (no cycle count:
   the MC6801's and HD6301's additions) is illegal */
static const struct m6801_op *cpu_op(unsigned code)
{
	static const struct m6801_op illegal = { 0, M_ILL, 0 };

	if (cpu == CPU_6800 && !cycles6800[code & 0xFF])
		return &illegal;
	return m6801_op(code, cpu == CPU_6301);
}

/* an interrupt's response: stacking the state and fetching the vector;
   out of WAI, which stacked it already, only the vector */
#define CYC_INTERRUPT	12
#define CYC_WAI_WAKE	4

/* can an interrupt still come, to be taken?  Only through the I/O block:
   an NMI pending, IRQ asserted while I is clear, or the timer running
   with a line that can be taken.  If none can, a program that waits for
   one (WAI, a branch to itself) has stopped. */
static int can_interrupt(int masked_too)
{
	unsigned ok = INT_NMI | (masked_too || !(cc & CC_I) ? INT_IRQ : 0);

	return nmi_pending || (lines & ok) || (timer_period && (timer_lines & ok));
}

/* waiting: 0 running, WAIT_WAI in WAI (the state stacked), WAIT_SLP
   asleep after SLP (HD6301) */
enum { WAIT_WAI = 1, WAIT_SLP = 2 };
static int waiting;

/* take a pending interrupt that isn't masked: stack the state (unless
   WAI did), set I, and go through the vector; returns its name, or 0 */
static const char *interrupt(void)
{
	const char *name;
	unsigned vector;

	if (nmi_pending) {
		nmi_pending = 0;
		name = "NMI";
		vector = 0xFFFC;
	} else if ((lines & INT_IRQ) && !(cc & CC_I)) {
		name = "IRQ";
		vector = 0xFFF8;
	} else {
		/* an asserted line ends SLP even if it is masked, and
		   execution goes on after the SLP */
		if (waiting == WAIT_SLP && (lines & INT_IRQ))
			waiting = 0;
		return 0;
	}
	add_cycles(waiting == WAIT_WAI ? CYC_WAI_WAKE : CYC_INTERRUPT);
	if (waiting != WAIT_WAI) {
		push16(pc);
		push16(x);
		push8(a);
		push8(b);
		push8(cc);
	}
	waiting = 0;
	cc |= CC_I;
	pc = read16(vector);
	return name;
}

/* for -t: the operand of the instruction at addr, in as01's syntax
   (a branch's target as an address) */
static void operand(char *buf, enum m6801_mode mode, unsigned addr)
{
	unsigned p = (addr + 1) & 0xFFFF;

	switch (mode) {
	case M_IMM:
		sprintf(buf, "#$%02X", mem[p]);
		break;
	case M_IMM16:
		sprintf(buf, "#$%04X", peek16(p));
		break;
	case M_DIR:
		sprintf(buf, "$%02X", mem[p]);
		break;
	case M_IDX:
		sprintf(buf, "$%02X,X", mem[p]);
		break;
	case M_EXT:
		sprintf(buf, "$%04X", peek16(p));
		break;
	case M_REL:
		sprintf(buf, "$%04X", (addr + 2 + (signed char)mem[p]) & 0xFFFF);
		break;
	case M_BITDIR:
		sprintf(buf, "#$%02X,$%02X", mem[p], mem[(p + 1) & 0xFFFF]);
		break;
	case M_BITIDX:
		sprintf(buf, "#$%02X,$%02X,X", mem[p], mem[(p + 1) & 0xFFFF]);
		break;
	default:
		buf[0] = 0;
		break;
	}
}

/* execute one instruction (or take an interrupt and execute the handler's
   first instruction, or spend a step waiting for one) */
static enum stop step(void)
{
	unsigned start, op, lo, ea = 0, m = 0, mask = 0;
	const struct m6801_op *o;
	enum m6801_mode mode;
	const char *took;

	if ((took = interrupt()) && trace)
		fprintf(stderr, "---- %s\n", took);
	if (timer_period && !timer_cycles && --timer_count == 0) {
		timer_count = timer_period;
		timer_fire();
	}
	if (waiting) {
		add_cycles(1);		/* a step spent waiting: one cycle */
		return RUNNING;
	}
	start = pc;
	if (listed(stops, nstops, pc))
		return AT_ADDRESS;
	if (listed(outputs, noutputs, pc)) {
		putout(a);
		pc = pull16();
		return RUNNING;
	}

	op = mem[pc];
	o = cpu_op(op);
	mode = o->mode;
	if (trace) {
		char arg[16];

		operand(arg, mode, pc);
		fprintf(stderr, "%04X  %02X %-5s %-9s A=%02X B=%02X X=%04X "
			"SP=%04X CC=%02X CYC=%" PRIu64 "\n", pc, op,
			mode == M_ILL ? "???" : o->name, arg, a, b, x, sp, cc,
			cycles);
	}
	if (mode == M_ILL)
		return ILLEGAL;
	cur_cyc = (cpu == CPU_6800 ? cycles6800
		   : cpu == CPU_6301 ? cycles6301 : cycles6801)[op];
	pc = (pc + 1) & 0xFFFF;

	switch (mode) {
	case M_IMM:
		ea = pc;
		pc = (pc + 1) & 0xFFFF;
		break;
	case M_IMM16:
		ea = pc;
		pc = (pc + 2) & 0xFFFF;
		break;
	case M_DIR:
		ea = mem[pc];
		pc = (pc + 1) & 0xFFFF;
		break;
	case M_IDX:
		ea = (x + mem[pc]) & 0xFFFF;
		pc = (pc + 1) & 0xFFFF;
		break;
	case M_EXT:
		ea = peek16(pc);
		pc = (pc + 2) & 0xFFFF;
		break;
	case M_REL:
		ea = (pc + 1 + (signed char)mem[pc]) & 0xFFFF;
		pc = (pc + 1) & 0xFFFF;
		break;
	case M_BITDIR:		/* the mask, then the address */
		mask = mem[pc];
		ea = mem[(pc + 1) & 0xFFFF];
		pc = (pc + 2) & 0xFFFF;
		break;
	case M_BITIDX:		/* the mask, then the offset */
		mask = mem[pc];
		ea = (x + mem[(pc + 1) & 0xFFFF]) & 0xFFFF;
		pc = (pc + 2) & 0xFFFF;
		break;
	default:
		break;
	}

	lo = op & 0x0F;
	if (op < 0x20) {
		unsigned d;

		switch (op) {
		case 0x01:	/* NOP */
			break;
		case 0x04:	/* LSRD */
			d = (a << 8) | b;
			flag(CC_C, d & 1);
			d >>= 1;
			nz16(d);
			shiftv();
			a = d >> 8;
			b = d & 0xFF;
			break;
		case 0x05:	/* ASLD */
			d = (a << 8) | b;
			flag(CC_C, d & 0x8000);
			d = (d << 1) & 0xFFFF;
			nz16(d);
			shiftv();
			a = d >> 8;
			b = d & 0xFF;
			break;
		case 0x06:	/* TAP */
			cc = a | 0xC0;
			break;
		case 0x07:	/* TPA */
			a = cc;
			break;
		case 0x08:	/* INX */
			x = (x + 1) & 0xFFFF;
			flag(CC_Z, x == 0);
			break;
		case 0x09:	/* DEX */
			x = (x - 1) & 0xFFFF;
			flag(CC_Z, x == 0);
			break;
		case 0x0A:	/* CLV */
		case 0x0B:	/* SEV */
			flag(CC_V, op & 1);
			break;
		case 0x0C:	/* CLC */
		case 0x0D:	/* SEC */
			flag(CC_C, op & 1);
			break;
		case 0x0E:	/* CLI */
		case 0x0F:	/* SEI */
			flag(CC_I, op & 1);
			break;
		case 0x10:	/* SBA */
			a = sub8(a, b, 0);
			break;
		case 0x11:	/* CBA */
			sub8(a, b, 0);
			break;
		case 0x16:	/* TAB */
			b = logic8(a);
			break;
		case 0x17:	/* TBA */
			a = logic8(b);
			break;
		case 0x18:	/* XGDX (HD6301): no flags */
			d = (a << 8) | b;
			a = x >> 8;
			b = x & 0xFF;
			x = d;
			break;
		case 0x1A:	/* SLP (HD6301): sleep until an interrupt */
			if (!can_interrupt(1))
				return SLEEPING;
			waiting = WAIT_SLP;
			break;
		case 0x19:	/* DAA */
			{
				unsigned msn = a & 0xF0, lsn = a & 0x0F;
				unsigned fix = 0;

				if ((cc & CC_H) || lsn > 9)
					fix |= 0x06;
				if ((cc & CC_C) || msn > 0x90
				    || (msn > 0x80 && lsn > 9))
					fix |= 0x60;
				a = logic8(a + fix);
				if (fix & 0x60)
					flag(CC_C, 1);
			}
			break;
		case 0x1B:	/* ABA */
			a = add8(a, b, 0);
			break;
		}
	} else if (op < 0x30) {
		if (branch_taken(lo)) {
			if (op == 0x20 && ea == start && !can_interrupt(0)) {
				pc = start;
				return SELF_LOOP;
			}
			pc = ea;
		}
	} else if (op < 0x40) {
		switch (op) {
		case 0x30:	/* TSX */
			x = (sp + 1) & 0xFFFF;
			break;
		case 0x31:	/* INS */
			sp = (sp + 1) & 0xFFFF;
			break;
		case 0x32:	/* PULA */
			a = pull8();
			break;
		case 0x33:	/* PULB */
			b = pull8();
			break;
		case 0x34:	/* DES */
			sp = (sp - 1) & 0xFFFF;
			break;
		case 0x35:	/* TXS */
			sp = (x - 1) & 0xFFFF;
			break;
		case 0x36:	/* PSHA */
			push8(a);
			break;
		case 0x37:	/* PSHB */
			push8(b);
			break;
		case 0x38:	/* PULX */
			x = pull16();
			break;
		case 0x39:	/* RTS */
			pc = pull16();
			break;
		case 0x3A:	/* ABX */
			x = (x + b) & 0xFFFF;
			break;
		case 0x3B:	/* RTI */
			cc = pull8() | 0xC0;
			b = pull8();
			a = pull8();
			x = pull16();
			pc = pull16();
			break;
		case 0x3C:	/* PSHX */
			push16(x);
			break;
		case 0x3D:	/* MUL */
			{
				unsigned d = a * b;

				a = d >> 8;
				b = d & 0xFF;
				flag(CC_C, b & 0x80);
			}
			break;
		case 0x3E:	/* WAI: stack the state, wait for an interrupt */
			if (!can_interrupt(0))
				return WAITING;
			push16(pc);
			push16(x);
			push8(a);
			push8(b);
			push8(cc);
			waiting = WAIT_WAI;
			break;
		case 0x3F:	/* SWI */
			push16(pc);
			push16(x);
			push8(a);
			push8(b);
			push8(cc);
			flag(CC_I, 1);
			pc = read16(0xFFFA);
			break;
		}
	} else if (op < 0x50) {
		a = rmw(lo, a);
	} else if (op < 0x60) {
		b = rmw(lo, b);
	} else if (mode == M_BITDIR || mode == M_BITIDX) {
		/* HD6301: N and Z from the result, V cleared, C kept */
		switch (lo) {
		case 0x1:	/* AIM */
			write8(ea, logic8(mask & read8(ea)));
			break;
		case 0x2:	/* OIM */
			write8(ea, logic8(mask | read8(ea)));
			break;
		case 0x5:	/* EIM */
			write8(ea, logic8(mask ^ read8(ea)));
			break;
		case 0xB:	/* TIM */
			logic8(mask & read8(ea));
			break;
		}
	} else if (op < 0x80) {
		if (lo == 0xE) {	/* JMP */
			if (ea == start && !can_interrupt(0)) {
				pc = start;
				return SELF_LOOP;
			}
			pc = ea;
		} else {
			m = rmw(lo, read8(ea));
			if (lo != 0xD)	/* TST doesn't write */
				write8(ea, m);
		}
	} else {
		int isb = op >= 0xC0;
		unsigned *r = isb ? &b : &a;
		unsigned d = (a << 8) | b;

		/* the operand, read once (an I/O port may change on a read):
		   immediate data is part of the instruction */
		if (lo == 0x7 || lo == 0xD || lo == 0xF)
			;		/* stores, BSR and JSR read nothing */
		else if (lo == 0x3 || lo == 0xC || lo == 0xE)
			m = mode == M_IMM16 ? peek16(ea) : read16(ea);
		else
			m = mode == M_IMM ? mem[ea] : read8(ea);

		switch (lo) {
		case 0x0:	/* SUB */
			*r = sub8(*r, m, 0);
			break;
		case 0x1:	/* CMP */
			sub8(*r, m, 0);
			break;
		case 0x2:	/* SBC */
			*r = sub8(*r, m, cc & CC_C);
			break;
		case 0x3:	/* SUBD, ADDD */
			d = isb ? add16(d, m) : sub16(d, m);
			a = d >> 8;
			b = d & 0xFF;
			break;
		case 0x4:	/* AND */
			*r = logic8(*r & m);
			break;
		case 0x5:	/* BIT */
			logic8(*r & m);
			break;
		case 0x6:	/* LDA */
			*r = logic8(m);
			break;
		case 0x7:	/* STA */
			write8(ea, logic8(*r));
			break;
		case 0x8:	/* EOR */
			*r = logic8(*r ^ m);
			break;
		case 0x9:	/* ADC */
			*r = add8(*r, m, cc & CC_C);
			break;
		case 0xA:	/* ORA */
			*r = logic8(*r | m);
			break;
		case 0xB:	/* ADD */
			*r = add8(*r, m, 0);
			break;
		case 0xC:	/* CPX, LDD */
			if (isb) {
				d = logic16(m);
				a = d >> 8;
				b = d & 0xFF;
			} else if (cpu == CPU_6800)
				cpx6800(m);
			else
				sub16(x, m);
			break;
		case 0xD:	/* BSR, JSR, STD */
			if (isb)
				write16(ea, logic16(d));
			else {
				push16(pc);
				pc = ea;
			}
			break;
		case 0xE:	/* LDS, LDX */
			if (isb)
				x = logic16(m);
			else
				sp = logic16(m);
			break;
		case 0xF:	/* STS, STX */
			write16(ea, logic16(isb ? x : sp));
			break;
		}
	}
	/* counted after the instruction, so a read of the cycle counter
	   sees the count at its instruction's start */
	instructions++;
	add_cycles(cur_cyc);
	return RUNNING;
}

/* loading */

static int hexval(const char *s, int digits, unsigned *value)
{
	unsigned v = 0;
	int i;

	for (i = 0; i < digits; i++) {
		int c = s[i];

		v <<= 4;
		if (c >= '0' && c <= '9')
			v |= c - '0';
		else if (c >= 'A' && c <= 'F')
			v |= c - 'A' + 10;
		else if (c >= 'a' && c <= 'f')
			v |= c - 'a' + 10;
		else
			return 0;
	}
	*value = v;
	return 1;
}

/* load S-records; returns 1 and sets *entry if there was an S9 record */
static int load_srec(FILE *f, const char *name, unsigned *entry)
{
	char line[600];
	int have_entry = 0;

	while (fgets(line, sizeof line, f)) {
		unsigned count, sum, v, addr = 0, i;
		size_t len = strcspn(line, "\r\n");

		line[len] = 0;
		if (len == 0)
			continue;
		if (line[0] != 'S' || len < 4 || !hexval(line + 2, 2, &count)
		    || len != 4 + 2 * (size_t)count)
			fatal("bad S-record", name);
		sum = count;
		for (i = 0; i < count; i++) {
			if (!hexval(line + 4 + 2 * i, 2, &v))
				fatal("bad S-record", name);
			sum += v;
		}
		if ((sum & 0xFF) != 0xFF)
			fatal("S-record checksum error", name);
		switch (line[1]) {
		case '1':
			hexval(line + 4, 4, &addr);
			for (i = 0; i + 3 < count; i++) {
				hexval(line + 8 + 2 * i, 2, &v);
				mem[(addr + i) & 0xFFFF] = v;
				loaded[(addr + i) & 0xFFFF] = 1;
			}
			break;
		case '9':
			hexval(line + 4, 4, entry);
			have_entry = 1;
			break;
		case '0':
		case '5':
			break;
		default:
			fatal("unsupported S-record type", name);
		}
	}
	return have_entry;
}

/* load Intel hex; returns 1 and sets *entry if it gives a start address
   (a start address record, or the end of file record's address) */
static int load_ihex(FILE *f, const char *name, unsigned *entry)
{
	char line[600];
	int have_entry = 0;

	while (fgets(line, sizeof line, f)) {
		unsigned count, addr = 0, type = 0, sum, v = 0, i;
		size_t len = strcspn(line, "\r\n");

		line[len] = 0;
		if (len == 0)
			continue;
		if (line[0] != ':' || len < 11 || !hexval(line + 1, 2, &count)
		    || len != 11 + 2 * (size_t)count)
			fatal("bad Intel hex record", name);
		for (sum = 0, i = 0; i < count + 5; i++) {
			if (!hexval(line + 1 + 2 * i, 2, &v))
				fatal("bad Intel hex record", name);
			sum += v;
		}
		if (sum & 0xFF)
			fatal("Intel hex checksum error", name);
		hexval(line + 3, 4, &addr);
		hexval(line + 7, 2, &type);
		switch (type) {
		case 0:		/* data */
			for (i = 0; i < count; i++) {
				hexval(line + 9 + 2 * i, 2, &v);
				mem[(addr + i) & 0xFFFF] = v;
				loaded[(addr + i) & 0xFFFF] = 1;
			}
			break;
		case 1:		/* end of file, often with the start */
			*entry = addr;
			return 1;
		case 2:		/* extended addresses: only 0 fits */
		case 4:
			hexval(line + 9, 4, &v);
			if (count != 2 || v != 0)
				fatal("Intel hex address beyond 64K", name);
			break;
		case 3:		/* start address: CS:IP or 32 bits */
		case 5:
			if (count != 4)
				fatal("bad Intel hex start address", name);
			hexval(line + 13, 4, entry);
			have_entry = 1;
			break;
		default:
			fatal("unsupported Intel hex record type", name);
		}
	}
	return have_entry;
}

static void load_binary(FILE *f, unsigned addr)
{
	int c;

	while ((c = getc(f)) != EOF) {
		if (addr > 0xFFFF)
			fatal("binary file doesn't fit in memory", 0);
		mem[addr] = c;
		loaded[addr++] = 1;
	}
}

/* -L: decode the loaded bytes, in address order */
static void list(void)
{
	unsigned addr = 0;

	while (addr <= 0xFFFF) {
		const struct m6801_op *o;

		if (!loaded[addr]) {
			addr++;
			continue;
		}
		o = cpu_op(mem[addr]);
		printf("%04X  %02X  %s\n", addr, mem[addr],
		       o->mode == M_ILL ? "???" : o->name);
		addr += o->mode == M_ILL ? 1 : m6801_oplength(o->mode);
	}
}

/* the command line */

/* a number: C-style (0x1234, 4660 or 011064), or $1234 */
static unsigned number(const char *s, unsigned max)
{
	char *end;
	unsigned long v;
	int base = 0;

	if (*s == '$') {
		s++;
		base = 16;
	}
	v = strtoul(s, &end, base);
	if (*s == 0 || *end != 0 || v > max)
		fatal("bad number", s);
	return v;
}

/* load one file (a raw binary at loadaddr if raw); returns 1 and sets
   *entry if it gives a start address */
static int load_file(const char *file, int raw, unsigned loadaddr,
		     unsigned *entry)
{
	int have_entry = 0;
	FILE *f;

	if (!(f = fopen(file, raw ? "rb" : "r")))
		fatal("cannot open", file);
	if (raw)
		load_binary(f, loadaddr);
	else {
		int c = getc(f);

		ungetc(c, f);
		if (c == ':')
			have_entry = load_ihex(f, file, entry);
		else
			have_entry = load_srec(f, file, entry);
	}
	fclose(f);
	return have_entry;
}

static void usage(FILE *f)
{
	fprintf(f,
		"usage: %s [options] file...\n"
		"  -a addr       load the next file as a raw binary at addr (default:\n"
		"                S-records or Intel hex)\n"
		"  -c cpu        the processor: 6801 or 6803 (the default), 6301 or\n"
		"                6303 (the HD6301), or 6800, 6802 or 6808 (the MC6800)\n"
		"  -e, --entry addr\n"
		"                start at addr (default: the last start address a file\n"
		"                gives, or the reset vector at $FFFE)\n"
		"  --reset       start at the address in the reset vector ($FFFE)\n"
		"  --rom addr    memory from addr to $FFFF is ROM: writes are ignored\n"
		"  --io base     the I/O block at base (16 bytes; none by default), and\n"
		"                sim6809's exit statuses\n"
		"  -s addr       initial stack pointer (default $00FF)\n"
		"  -r addr       call the program as a subroutine returning to addr\n"
		"  -x addr       stop when execution reaches addr (repeatable)\n"
		"  -p addr       character output: at addr, write the character in A\n"
		"                and return (repeatable)\n"
		"  -w addr=word  store a 16-bit word before running (repeatable)\n"
		"  -n count      stop after count instructions (default 10000000, an\n"
		"                error; with --io 100000000, exit status 124)\n"
		"  -d from-to    after the run, dump memory from from to to (repeatable)\n"
		"  -t            trace each instruction on standard error, with the\n"
		"                cycles run before it (CYC=)\n"
		"  --cycles      print the cycles and instructions run on standard\n"
		"                error at the end\n"
		"  -L            list the loaded bytes as instructions instead of\n"
		"                running them\n"
		"  -h, --help    print this summary\n"
		"  --version     print the version\n", progname);
}

static _Noreturn void bad_usage(void)
{
	usage(stderr);
	exit(rc_usage);
}

int main(int argc, char **argv)
{
	static const char *reasons[] = {
		"", "stopped", "branch to itself", "WAI",
		"instruction count reached", "illegal opcode", "SLP",
		"exit",
	};
	unsigned dumps[MAXADDRS][2], ndumps = 0;
	unsigned words[MAXADDRS][2], nwords = 0;
	unsigned long count = 0, limit = RUNAWAY;
	int have_limit = 0, have_entry = 0, raw = 0, listing = 0;
	unsigned loadaddr = 0, entry = 0, i;
	int have_return = 0, have_start = 0, reset = 0, nfiles = 0;
	int show_cycles = 0;
	unsigned retaddr = 0, start = 0;
	enum stop why;
	FILE *rep;
	int argn;

	/* with --io, sim6809's exit statuses: 2 for usage and load errors */
	for (argn = 1; argn < argc; argn++)
		if (strcmp(argv[argn], "--io") == 0) {
			rc_usage = 2;
			limit = IO_RUNAWAY;
		}

	m6801_init_ops();
	sp = 0x00FF;
	cc = 0xC0 | CC_I;

	/* options and files in any order; the files are loaded in order,
	   each over the ones before, before -w and the run */
	for (argn = 1; argn < argc; argn++) {
		const char *opt = argv[argn];
		const char *arg;

		if (opt[0] != '-' || opt[1] == 0) {
			unsigned e;

			if (load_file(opt, raw, loadaddr, &e)) {
				entry = e;	/* the last one wins */
				have_entry = 1;
			}
			raw = 0;
			nfiles++;
			continue;
		}
		if (strcmp(opt, "-h") == 0 || strcmp(opt, "--help") == 0) {
			usage(stdout);
			return 0;
		}
		if (strcmp(opt, "--version") == 0) {
			/* in the format of as01 -v and ld01 -v */
			printf("sim6801 version: %s\n", VERSION);
			return 0;
		}
		if (strcmp(opt, "-t") == 0) {
			trace = 1;
			continue;
		}
		if (strcmp(opt, "-L") == 0) {
			listing = 1;
			continue;
		}
		if (strcmp(opt, "--reset") == 0) {
			reset = 1;
			continue;
		}
		if (strcmp(opt, "--cycles") == 0) {
			show_cycles = 1;
			continue;
		}
		if (++argn >= argc)
			bad_usage();
		arg = argv[argn];
		if (strcmp(opt, "--entry") == 0)
			opt = "-e";
		else if (strcmp(opt, "--io") == 0) {
			io_base = number(arg, 0x10000 - IO_SIZE);
			io_on = 1;
			continue;
		}
		else if (strcmp(opt, "--rom") == 0) {
			rom_lo = number(arg, 0xFFFF);
			continue;
		} else if (strlen(opt) != 2)
			bad_usage();
		switch (opt[1]) {
		case 'a':
			loadaddr = number(arg, 0xFFFF);
			raw = 1;
			break;
		case 'c':
			if (strcmp(arg, "6301") == 0
			    || strcmp(arg, "6303") == 0)
				cpu = CPU_6301;
			else if (strcmp(arg, "6801") == 0
				 || strcmp(arg, "6803") == 0)
				cpu = CPU_6801;
			else if (strcmp(arg, "6800") == 0
				 || strcmp(arg, "6802") == 0
				 || strcmp(arg, "6808") == 0)
				cpu = CPU_6800;
			else {
				char msg[100];

				snprintf(msg, sizeof msg, "unknown processor %.20s "
					 "(use 6800, 6802, 6808, 6801, 6803, 6301 "
					 "or 6303)", arg);
				fatal(msg, 0);
			}
			break;
		case 'e':
			start = number(arg, 0xFFFF);
			have_start = 1;
			break;
		case 's':
			sp = number(arg, 0xFFFF);
			break;
		case 'r':
			retaddr = number(arg, 0xFFFF);
			have_return = 1;
			/* FALLTHROUGH */
		case 'x':
			if (nstops == MAXADDRS)
				fatal("too many -x addresses", 0);
			stops[nstops++] = number(arg, 0xFFFF);
			break;
		case 'p':
			if (noutputs == MAXADDRS)
				fatal("too many -p addresses", 0);
			outputs[noutputs++] = number(arg, 0xFFFF);
			break;
		case 'w':
			{
				char buf[64], *eq;

				if (nwords == MAXADDRS)
					fatal("too many -w words", 0);
				if (strlen(arg) >= sizeof buf
				    || !(eq = strchr(strcpy(buf, arg), '=')))
					fatal("bad -w argument", arg);
				*eq = 0;
				words[nwords][0] = number(buf, 0xFFFF);
				words[nwords][1] = number(eq + 1, 0xFFFF);
				nwords++;
			}
			break;
		case 'n':
			limit = number(arg, 0xFFFFFFFFU);
			have_limit = 1;
			break;
		case 'd':
			{
				char buf[64], *dash;

				if (ndumps == MAXADDRS)
					fatal("too many -d ranges", 0);
				if (strlen(arg) >= sizeof buf
				    || !(dash = strchr(strcpy(buf, arg + (*arg == '$')), '-')))
					fatal("bad -d argument", arg);
				*dash = 0;
				dumps[ndumps][0] = number(buf, 0xFFFF);
				dumps[ndumps][1] = number(dash + 1, 0xFFFF);
				if (dumps[ndumps][1] < dumps[ndumps][0])
					fatal("bad -d argument", arg);
				ndumps++;
			}
			break;
		default:
			bad_usage();
		}
	}
	if (nfiles == 0 || raw)		/* no file, or -a with no file after it */
		bad_usage();
	for (i = 0; i < nwords; i++)
		poke16(words[i][0], words[i][1]);

	if (listing) {
		list();
		return 0;
	}

	pc = have_start ? start : have_entry && !reset ? entry
	    : peek16(0xFFFE);
	if (have_return)
		push16(retaddr);

	for (;;) {
		why = step();
		if (why != RUNNING)
			break;
		count++;
		if (exit_req) {
			why = EXITED;
			break;
		}
		if (count == limit) {
			why = COUNT;
			break;
		}
	}

	fflush(stdout);
	if (show_cycles)
		fprintf(stderr, "%s: %" PRIu64 " cycles, %" PRIu64
			" instructions\n", progname, cycles, instructions);
	if (why == COUNT && !have_limit && !io_on) {
		fprintf(stderr, "%s: no stop after %lu instructions\n",
			progname, count);
		return 1;
	}
	/* the report: on stdout, or with --io (where stdout is the
	   program's) on stderr, with only the dumps after an exit */
	rep = io_on ? stderr : stdout;
	if (why != EXITED) {
		fprintf(rep, "%s at %04X after %lu instructions\n",
			reasons[why], pc, count);
		fprintf(rep, "A=%02X B=%02X X=%04X SP=%04X CC=%02X\n",
			a, b, x, sp, cc);
	}
	for (i = 0; i < ndumps; i++) {
		unsigned addr;

		for (addr = dumps[i][0]; addr <= dumps[i][1]; addr++) {
			if (addr == dumps[i][0] || addr % 16 == 0)
				fprintf(rep, "%s%04X:", addr == dumps[i][0]
					? "" : "\n", addr);
			fprintf(rep, " %02X", mem[addr]);
		}
		fprintf(rep, "\n");
	}
	if (why == ILLEGAL) {
		fflush(stdout);
		fprintf(stderr, "%s: illegal opcode %02X at %04X\n",
			progname, mem[pc], pc);
		return io_on ? RC_FAULT : 1;
	}
	if (why == EXITED)
		return exit_code;
	if (why == COUNT && io_on)
		return RC_LIMIT;
	return 0;
}
