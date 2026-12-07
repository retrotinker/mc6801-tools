/*
 * Copyright (c) 2026 John W. Linville
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * SPDX-License-Identifier: MIT
 */

/* m6801ops.c - the MC6801 instruction set (and the HD6301's additions):
   each opcode's mnemonic and addressing mode, for objdump01's
   disassembler and the tests' simulator (the regression tests check the
   table against as01) */

#include "m6801ops.h"

struct m6801_op m6801_ops[256];

static void setop(int code, const char *name, enum m6801_mode mode)
{
	m6801_ops[code].name = name;
	m6801_ops[code].mode = mode;
}

static void sethd(int code, const char *name, enum m6801_mode mode)
{
	setop(code, name, mode);
	m6801_ops[code].hd6301 = 1;
}

void m6801_init_ops(void)
{
	static const char *inh[0x40] = {
		[0x01] = "NOP", [0x04] = "LSRD", [0x05] = "ASLD",
		[0x06] = "TAP", [0x07] = "TPA", [0x08] = "INX",
		[0x09] = "DEX", [0x0A] = "CLV", [0x0B] = "SEV",
		[0x0C] = "CLC", [0x0D] = "SEC", [0x0E] = "CLI",
		[0x0F] = "SEI", [0x10] = "SBA", [0x11] = "CBA",
		[0x16] = "TAB", [0x17] = "TBA", [0x19] = "DAA",
		[0x1B] = "ABA", [0x30] = "TSX", [0x31] = "INS",
		[0x32] = "PULA", [0x33] = "PULB", [0x34] = "DES",
		[0x35] = "TXS", [0x36] = "PSHA", [0x37] = "PSHB",
		[0x38] = "PULX", [0x39] = "RTS", [0x3A] = "ABX",
		[0x3B] = "RTI", [0x3C] = "PSHX", [0x3D] = "MUL",
		[0x3E] = "WAI", [0x3F] = "SWI",
	};
	static const char *branch[16] = {
		"BRA", "BRN", "BHI", "BLS", "BCC", "BCS", "BNE", "BEQ",
		"BVC", "BVS", "BPL", "BMI", "BGE", "BLT", "BGT", "BLE",
	};
	/* $40-$7F: NEG..CLR on A, B, indexed and extended memory */
	static const char *rmw[16] = {
		"NEG", 0, 0, "COM", "LSR", 0, "ROR", "ASR",
		"ASL", "ROL", "DEC", 0, "INC", "TST", "JMP", "CLR",
	};
	static const char *rmwa[16] = {
		"NEGA", 0, 0, "COMA", "LSRA", 0, "RORA", "ASRA",
		"ASLA", "ROLA", "DECA", 0, "INCA", "TSTA", 0, "CLRA",
	};
	static const char *rmwb[16] = {
		"NEGB", 0, 0, "COMB", "LSRB", 0, "RORB", "ASRB",
		"ASLB", "ROLB", "DECB", 0, "INCB", "TSTB", 0, "CLRB",
	};
	/* $80-$BF and $C0-$FF, by the low four bits */
	static const char *aops[16] = {
		"SUBA", "CMPA", "SBCA", "SUBD", "ANDA", "BITA", "LDAA", "STAA",
		"EORA", "ADCA", "ORAA", "ADDA", "CPX", "JSR", "LDS", "STS",
	};
	static const char *bops[16] = {
		"SUBB", "CMPB", "SBCB", "ADDD", "ANDB", "BITB", "LDAB", "STAB",
		"EORB", "ADCB", "ORAB", "ADDB", "LDD", "STD", "LDX", "STX",
	};
	static const enum m6801_mode modes[4] = { M_IMM, M_DIR, M_IDX, M_EXT };
	/* the HD6301's mask and memory instructions, in $6x and $7x */
	static const int bitops[4] = { 0x1, 0x2, 0x5, 0xB };
	static const char *bitnames[4] = { "AIM", "OIM", "EIM", "TIM" };
	int i, m;

	for (i = 0; i < 0x40; i++)
		if (inh[i])
			setop(i, inh[i], M_INH);
	for (i = 0; i < 16; i++) {
		setop(0x20 + i, branch[i], M_REL);
		if (rmwa[i])
			setop(0x40 + i, rmwa[i], M_INH);
		if (rmwb[i])
			setop(0x50 + i, rmwb[i], M_INH);
		if (rmw[i]) {
			setop(0x60 + i, rmw[i], M_IDX);
			setop(0x70 + i, rmw[i], M_EXT);
		}
		for (m = 0; m < 4; m++) {
			enum m6801_mode mode = modes[m];

			/* 16-bit immediate operands */
			if (mode == M_IMM && (i == 0x3 || i == 0xC || i == 0xE))
				mode = M_IMM16;
			setop(0x80 + 0x10 * m + i, aops[i], mode);
			setop(0xC0 + 0x10 * m + i, bops[i], mode);
		}
	}
	/* immediate stores don't exist; $8D is BSR, not JSR */
	m6801_ops[0x87].mode = m6801_ops[0x8F].mode = M_ILL;
	m6801_ops[0xC7].mode = m6801_ops[0xCD].mode =
	    m6801_ops[0xCF].mode = M_ILL;
	setop(0x8D, "BSR", M_REL);

	/* the HD6301's, in opcodes the MC6801 doesn't use */
	sethd(0x18, "XGDX", M_INH);
	sethd(0x1A, "SLP", M_INH);
	for (i = 0; i < 4; i++) {
		sethd(0x60 + bitops[i], bitnames[i], M_BITIDX);
		sethd(0x70 + bitops[i], bitnames[i], M_BITDIR);
	}
}

const struct m6801_op *m6801_op(unsigned code, int hd6301)
{
	static const struct m6801_op illegal = { 0, M_ILL, 0 };
	const struct m6801_op *op = &m6801_ops[code & 0xFF];

	return op->hd6301 && !hd6301 ? &illegal : op;
}

unsigned m6801_oplength(enum m6801_mode mode)
{
	switch (mode) {
	case M_INH:
		return 1;
	case M_IMM16:
	case M_EXT:
	case M_BITDIR:
	case M_BITIDX:
		return 3;
	default:
		return 2;
	}
}
