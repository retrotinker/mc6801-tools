/* m6801ops.h - the MC6801 instruction set (and the HD6301's additions):
   each opcode's mnemonic and addressing mode, for objdump01's
   disassembler and the tests' simulator */

enum m6801_mode {
	M_ILL,			/* not an instruction */
	M_INH,			/* inherent: no operand */
	M_IMM,			/* 8-bit immediate */
	M_IMM16,		/* 16-bit immediate */
	M_DIR,			/* direct: 8-bit address in page zero */
	M_IDX,			/* indexed: 8-bit unsigned offset from X */
	M_EXT,			/* extended: 16-bit address */
	M_REL,			/* relative: 8-bit signed branch offset */
	M_BITDIR,		/* HD6301: 8-bit mask, then a direct address */
	M_BITIDX		/* HD6301: 8-bit mask, then an indexed offset */
};

struct m6801_op {
	const char *name;	/* mnemonic, in capitals */
	enum m6801_mode mode;
	int hd6301;		/* only on the HD6301 */
};

extern struct m6801_op m6801_ops[256];

void m6801_init_ops(void);	/* fill in m6801_ops */
/* the instruction for opcode code: an HD6301 one only if hd6301 is set
   (for the MC6801 it is an illegal opcode, M_ILL) */
const struct m6801_op *m6801_op(unsigned code, int hd6301);
unsigned m6801_oplength(enum m6801_mode mode);	/* bytes, with the opcode */
