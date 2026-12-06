/* mops.c - handle pseudo-ops */

#include "syshead.h"
#include "const.h"
#include "type.h"
#include "globvar.h"
#include "opcode.h"
#include "scan.h"
#undef EXTERN
#define EXTERN
#include "address.h"

#define is8bitadr(offset) ((offset_t) offset < 0x100)
#define is8bitsignedoffset(offset) ((offset_t) (offset) + 0x80 < 0x100)
#define pass2 (pass==last_pass)

FORWARD void mshort2 P((void));
FORWARD reg_pt regchk P((void));
FORWARD void reldata P((void));

/* 6801/6803 opcode constants */

/* bits for indexed addressing */

#define INDIRECTBIT 0x10
#define INDEXBIT    0x80	/* except 5 bit offset */
#define RRBITS      0x60	/* register select bits */

PRIVATE opcode_t rrindex[] =	/* register and index bits for indexed adr */
{
	0x00,		/* X */
};

FORWARD void doaltind P((void));
FORWARD void fixupind P((void));
FORWARD void getindexnopost P((void));
FORWARD void inderror P((char *err_str));
FORWARD reg_pt indreg P((reg_pt maxindex));

/* common code for all-mode ops, alterable-mode ops, indexed ops */

PRIVATE void doaltind(void)
{
	bool_t byteflag;	/* set if direct or short indexed adr forced */
	char *oldlineptr;
	char *oldsymname;
	reg_pt reg;
	bool_t wordflag;	/* set if extended or long indexed adr forced */

	mcount += 0x2;

	if (sym == SUBOP) {	/* could be -R or - in expression */
		oldlineptr = lineptr;	/* save state */
		oldsymname = symname;
		getsym();
		reg = regchk();
		lineptr = oldlineptr;
		symname = oldsymname;
		if (reg != NOREG) {
			error(ILLMOD);	/* it's -R, no auto-decrement on 6801 */
			getindexnopost();
			return;
		}
		sym = SUBOP;
	} else if (sym == COMMA) {
		lastexp.offset = 0;	/* hack to simulate "0,x" */
		getsym();
		if (indreg(MAXINDREG) != NOREG) {
			fixupind();
			return;
		}
	}
	if (sym == PREDECOP) {
		error(ILLMOD);	/* --R, no auto-decrement on 6801 */
		getindexnopost();
		return;
	}

	/* should have expression */

	wordflag = byteflag = FALSE;
	if (sym == LESSTHAN) {
		/* context-sensitive, LESSTHAN means byte-sized here */
		byteflag = TRUE;
		getsym();
	} else if (sym == GREATERTHAN) {
		/* context-sensitive, GREATERTHAN means word-sized here */
		wordflag = TRUE;
		getsym();
	}
	expres();
	if (sym == COMMA) {	/* offset from register */
		getsym();
		if ((reg = indreg(MAXINDREG)) == NOREG)
			return;
		if (wordflag || !is8bitadr(lastexp.offset))
			inderror(ILLMOD);	/* 8 bit unsigned offset only */
		fixupind();
	} else if (postb & INDIRECTBIT) {	/* extended indirect */
		postb = 0x9F;
		mcount += 0x2;
		fixupind();
	} else if (postb & INDEXBIT)
		inderror(ILLMOD);	/* e.g. LEAX     $10 */
	else {
		/* 6801 memory ops (NEG..CLR, JMP) have no direct mode, nor
		   has the MC6800's JSR ($8D in the table) */
		if (opcode < 0x80
		    || (opcode == (JSR_OPCODE & ~0x30) && cpu == CPU_6800)) {
			if (byteflag)
				error(ILLMOD);	/* forced direct is impossible */
			byteflag = FALSE;
			wordflag = TRUE;
		}
		/* direct addressing: forced, or an absolute address in
		   page zero, or a page-zero address declared with DPAGE;
		   a forward reference's is known from the second pass, and
		   the passes go on until the labels stop moving */
		if (byteflag
		    || (!wordflag
			&& ((!(lastexp.data & (FORBIT | RELBIT))
			     && (lastexp.offset >> 0x8) == dirpag)
			    || dpagerel()))) {
			if (opcode >= 0x80)
				opcode |= 0x10;
			/* the address is written in one byte: an absolute
			   address, or an offset in one of this module's
			   counters, must fit (ld01 checks imported ones) */
			if (pass2 && !(lastexp.data & (IMPBIT | UNDBIT))
			    && !is8bitadr(lastexp.offset))
				error(ABOUNDS);
		} else {	/* extended addressing */

			if (opcode < 0x80)
				opcode |= 0x70;
			else
				opcode |= 0x30;
			++mcount;
			/* JSR or JMP could be done with BSR or BRA: the target
			   is known, in the same section as this instruction, and
			   within reach of a 2-byte branch from here */
			if (pass2
			    && (opcode == JSR_OPCODE || opcode == JMP_OPCODE)
			    && !(lastexp.data & (IMPBIT | UNDBIT))
			    && !((lastexp.data ^ lcdata) & (RELBIT | SEGM))
			    && is8bitsignedoffset(lastexp.offset - (lc + 0x2)))
				warning(SHORTB);
		}
	}
}

PRIVATE void fixupind(void)
{
	if ((opcode & 0x30) == 0x0) {	/* change all but LEA opcodes */
		if (opcode < 0x80)
			opcode |= 0x60;
		else
			opcode |= 0x20;
	}
}

PRIVATE void getindexnopost(void)
{
	getsym();
	if (indreg(MAXINDREG) != NOREG)
		fixupind();
}

PRIVATE void inderror(char *err_str)
{
	error(err_str);
	if (postb & INDIRECTBIT)
		sym = RBRACKET;	/* fake right bracket to kill further errors */
	fixupind();
}

/* check current symbol is an index register (possibly excepting PC) */
/* if so, modify postbyte RR and INDEXBIT for it, get next sym, return TRUE */
/* otherwise generate error, return FALSE */

PRIVATE reg_pt indreg(reg_pt maxindex)
{
	reg_pt reg;

	if ((reg = regchk()) == NOREG)
		inderror(IREGEXP);
	else if (reg > maxindex) {
		inderror(ILLREG);
		reg = NOREG;
	} else {
		postb |= rrindex[reg];
		getsym();
	}
	return reg;
}

/* all-mode ops */

PUBLIC void mall(void)
{
	if (sym == IMMEDIATE)
		mimmed();
	else
		malter();
}

/* alterable mode ops */

PUBLIC void malter(void)
{
	postb = 0x0;		/* not yet indexed or indirect */
	doaltind();
}

/* HD6301 bit operations (AIM, OIM, EIM, TIM): #mask,addr in page zero
   or #mask,offset,X; three bytes, the mask in the postbyte */

PUBLIC void mbitop(void)
{
	opcode_t mask;
	bool_t byteflag;	/* direct forced by '<' */

	mcount += 0x3;
	haspostb = TRUE;	/* a mask of 0 is written too */
	if (sym != IMMEDIATE)
		error(ILLMOD);	/* (then taken as the mask) */
	else
		getsym();
	expres();		/* the mask: an absolute byte */
	chkabs();
	checkdatabounds();
	mask = (opcode_t) lastexp.offset;
	getcomma();
	if (sym == COMMA) {	/* ",X": offset 0 */
		getsym();
		lastexp.offset = 0;
		lastexp.data = 0;
		indreg(MAXINDREG);
	} else {
		byteflag = FALSE;
		if (sym == LESSTHAN) {
			byteflag = TRUE;
			getsym();
		} else if (sym == GREATERTHAN) {
			error(ILLMOD);	/* no extended addressing */
			getsym();
		}
		expres();
		if (sym == COMMA) {	/* indexed: offset 0-255 */
			getsym();
			if (indreg(MAXINDREG) != NOREG
			    && !is8bitadr(lastexp.offset))
				error(ILLMOD);
		} else {
			/* direct, the only other mode: an absolute address
			   in page zero, a page-zero (DPAGE) label, an import
			   or any address forced by '<' (ld01 checks the
			   relocated ones) */
			opcode |= 0x10;
			if (pass2 && !(lastexp.data & (IMPBIT | UNDBIT))) {
				if (lastexp.data & RELBIT && !byteflag
				    && !dpagerel())
					error(PAGE0REQ);
				else if (!is8bitadr(lastexp.offset))
					error(ABOUNDS);
			}
		}
	}
	postb = mask;
}

/* immediate ops */

PUBLIC void mimmed(void)
{
	opcode_t nybble;

	mcount += 0x2;
	if (sym != IMMEDIATE)
		error(ILLMOD);
	else {
		if (opcode >= 0x80 && ((nybble = opcode & 0xF) == 0x3 ||
				       nybble == 0xC || nybble >= 0xE))
			++mcount;	/* magic for long immediate */
		symexpres();
		if (pass2 && mcount <= 0x2)
			checkbyte();	/* or a page-zero address */
	}
}

/* routines common to all processors */

PUBLIC void getcomma(void)
{
	if (sym != COMMA)
		error(COMEXP);
	else
		getsym();
}

/* inherent ops */

PUBLIC void minher(void)
{
	++mcount;
}

/* short branches */

PUBLIC void mshort(void)
{
	nonimpexpres();
	mshort2();
}

PRIVATE void mshort2(void)
{
	mcount += 0x2;
	if (pass2) {
		reldata();
		if (lastexp.data & RELBIT)
			showrelbad();
		else if (!(lastexp.data & UNDBIT)) {
			lastexp.offset = lastexp.offset - lc - mcount;
			if (!is8bitsignedoffset(lastexp.offset))
				error(ABOUNDS);
		}
	}
}

/* long branches: LBRA, LBSR and LBcc, made BRA, BSR or Bcc when the
   target is in reach, otherwise JMP, JSR or the opposite branch over a
   JMP. An instruction starts short and, once long in a pass, stays long
   in the later ones (lbfar, by its number in the pass), so sizes only
   grow and the passes, repeated while labels move, come to an end */

PRIVATE unsigned char *lbfar;	/* 1 for each long branch made long */
PRIVATE unsigned lbfarsize;	/* entries allocated in lbfar */

PUBLIC void mlong(void)
{
	unsigned n;
	bool_t far;

	expres();
	if ((n = lbranches++) >= lbfarsize) {
		lbfar = asrealloc(lbfar, lbfarsize = n + 64);
		memset(lbfar + n, 0, lbfarsize - n);
	}
	if (!(far = lbfar[n])) {
		if (lastexp.data & UNDBIT) {
			/* not yet defined: a forward reference in the
			   first pass is taken to be near, and so is an
			   EQU of a later label in the second (one more
			   pass follows, to find it); after that, it is
			   imported (-u) or an error */
			if (pass == 1)
				dirty_pass = TRUE;
			far = pass > 1;
		} else if (lastexp.data & IMPBIT)
			far = TRUE;
		else if (lastexp.data & RELBIT
			 ? (lastexp.data ^ lcdata) & (RELBIT | SEGM)
			 : lcdata & RELBIT)
			/* in another counter, or absolute while this code
			   is relocatable: the distance is not known */
			far = TRUE;
		else
			far = !is8bitsignedoffset(lastexp.offset - (lc + 0x2));
		lbfar[n] = far;
	}
	if (!far) {		/* BRA, BSR or Bcc */
		mcount += 0x2;
		lastexp.offset -= lc + 0x2;
		lastexp.data &= ~(RELBIT | SEGM);
	} else if (opcode == BRA_OPCODE || opcode == BSR_OPCODE) {
		/* JMP or JSR extended */
		opcode = opcode == BRA_OPCODE ? JMP_OPCODE : JSR_OPCODE;
		mcount += 0x3;
	} else {		/* the opposite branch over a JMP */
		page = opcode ^ 0x1;
		opcode = 0x3;	/* to the next instruction */
		postb = JMP_OPCODE;
		mcount += 0x5;
	}
}

/* check if current symbol is a register, return register number or NOREG */

PRIVATE reg_pt regchk(void)
{
	register struct sym_s *symptr;

	if (sym == IDENT) {
		if ((symptr = gsymptr)->type & MNREGBIT) {
			if (symptr->data & REGBIT) {
				int regno = symptr->value_reg_or_op.reg;
				return regno;
			}
		} else if (last_pass == 1)
			if (!(symptr->type & (LABIT | MACBIT | VARBIT)))
				symptr->data |= FORBIT;	/* show seen in advance */
	}
	return NOREG;
}

/* convert lastexp.data for PC relative */

PRIVATE void reldata(void)
{
	if ((lastexp.data ^ lcdata) & (IMPBIT | RELBIT | SEGM)) {
		if ((lastexp.data ^ lcdata) & RELBIT)
			showrelbad();	/* rel - abs is weird, abs - rel is bad */
		else {
			pcrflag = OBJ_R_MASK;
			lastexp.data = (lcdata & ~SEGM) | lastexp.data | RELBIT;
			/* segment is that of lastexp.data */
		}
	} else			/* same file, segment and relocation */
		lastexp.data = (lastexp.data | lcdata) & ~(RELBIT | SEGM);
}
