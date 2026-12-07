/* assemble.c - main loop for assembler */

#include "syshead.h"
#include "const.h"
#include "type.h"
#include "address.h"
#include "globvar.h"
#include "opcode.h"
#include "scan.h"

PRIVATE bool_t nocolonlabel;	/* set for labels not followed by ':' */
PRIVATE void (*routine) P((void));
PRIVATE unsigned rout;		/* its number */

FORWARD bool_pt isdataop P((unsigned rout));
FORWARD bool_pt iscondbranch P((unsigned rout));
PRIVATE pfv rout_table[] = {
	pelse,
	pelseif,
	pelsifc,
	pendif,
	pif,
	pifc,

	/* start of non-conditionals */
	palign,
	pasciz,
	pblkw,
	pblock,
	pbss,
	pcomm,
	pcomm1,
	pcpu,
	pdata,
	pdpage,
	pendb,
	penter,
	pentry,
	pequ,
	peven,
	pexport,
	pfail,
	pfcb,
	pfcc,
	pfdb,
#if SIZEOF_OFFSET_T > 2
	pfqb,
#endif
	pget,
	pglobl,
	pident,
	pimport,
	plcomm,
	plcomm1,
	plist,
	ploc,
	pmaclist,
	pmacro,
	pmap,
	porg,
	pproceof,
	prmb,
	psect,
	pset,
	ptext,
	pwarn,
	/* end of pseudo-ops */

	mall,			/* all address modes allowed, like LDA */
	malter,			/* all but immediate, like STA */
	mbitop,			/* HD6301 mask and memory: AIM, OIM, EIM, TIM */
	minher,			/* HD6301 inherent: XGDX, SLP */
	mimmed,			/* immediate only (ANDCC, ORCC) */
	minher,			/* inherent, like CLC or CLRA */
	mshort,			/* short branches */
	mlong,			/* long branches: LBRA, LBSR, LBcc */
};

FORWARD void asline P((void));

/*
  This uses registers as follows: A is for work and is not preserved by
  the subroutines.B holds the last symbol code, X usually points to data
  about the last symbol, U usually holds the value of last expression
  or symbol, and Y points to the current char. The value in Y is needed
  by READCH and GETSYM.  EXPRES needs B and Y, and returns a value in U.
  If the expression starts with an identifier, X must point to its string.
  LOOKUP needs a string pointer in X and length in A. It returns a table
  pointer in X (unless not assembling and not found), symbol type in A
  and overflow in CC.
*/

PUBLIC void assemble(void)
{
	while (TRUE) {
		asline();
		if (label != NUL_PTR) {	/* must be confirmed if still set *//* it is nulled by EQU, COMM and SET */
			if (pass && label->value_reg_or_op.value != oldlabel) {
				dirty_pass = TRUE;
				if (pass == last_pass)
					error(UNSTABLE_LABEL);
			}

			label->type |= LABIT;	/* confirm, perhaps redundant */
			if (label->type & REDBIT) {
				/* REDBIT meant 'GLOBLBIT' while LABIT was not set. */
				label->type |= EXPBIT;
				label->type &= ~REDBIT;
			}
			if ((mcount | popflags) == 0)
				/* unaccompanied label, display adr like EQU and SET */
				showlabel();
			label = NUL_PTR;	/* reset for next line */
		}
		skipline();
		listline();
		genbin();
		genobj();
		binmbuf = lc += lcjump;
	}
}

PRIVATE void asline(void)
{
	register struct sym_s *symptr;
	bool_t indented;	/* set if line starts with blank or tab */

	page = postb = popflags = pcrflag = immcount = lastexp.data = lcjump = 0;
	haspostb = FALSE;
#if SIZEOF_OFFSET_T > 2
	fqflag =
#endif
	    fdflag = fcflag = fbflag = FALSE;
	readline();
	indented = (*lineptr == ' ' || *lineptr == '\t');
	getsym();
	if (sym != IDENT) {	/* expect label, mnemonic or macro */
		/* Warn if not a comment marker (; and !, or * in the first
		   column) or a hash (for /lib/cpp) */
		if (sym != EOLSYM && sym != IMMEDIATE &&
		    !(sym == STAR && !indented))
			list_force = TRUE;
		return;		/* anything else is a comment */
	}
	symptr = gsymptr;
	if (!ifflag)
		/* not assembling, just test for IF/ELSE/ELSEIF/ENDIF */
	{
		if (symptr == NUL_PTR || !(symptr->type & MNREGBIT) ||
		    symptr->data & REGBIT ||
		    symptr->value_reg_or_op.op.routine >= MIN_NONCOND)
			return;
	} else if (!(symptr->type & (MACBIT | MNREGBIT)))
		/* not macro, op, pseudo-op or register, expect label */
	{
		oldlabel = symptr->value_reg_or_op.value;

		if ((nocolonlabel = (*lineptr - ':')) == 0) {	/* exported label? */
			sym = COLON;
			++lineptr;
		} else if (indented) {
			/* labels without ':' start in column 1, so unknown op */
			error(OPEXP);
			return;
		}
		if (symptr->type & (LABIT | VARBIT)) {
			if (symptr->type & REDBIT)
				labelerror(RELAB);
			label = symptr;

			if (pass
			    && !(symptr->type & VARBIT) /*&& last_pass>1 */ ) {
				label->data = (label->data & FORBIT) | lcdata;
				label->value_reg_or_op.value = lc;
			}
		} else if (checksegrel(symptr)) {
			symptr->type &= ~COMMBIT;	/* ignore COMM, PCOMM gives warning */
#if 0
			if (sym == COLON)
				symptr->type |= EXPBIT;
#endif
			/* remember if forward referenced */
			symptr->data = (symptr->data & FORBIT) | lcdata;
			symptr->value_reg_or_op.value = lc;
			/* unless changed by EQU,COMM or SET */
			label = symptr;
		}

		getsym();
		if (sym != IDENT) {
			if (sym == EQOP) {
				getsym();
				pequ();
			} else if (sym != EOLSYM)
				error(OPEXP);	/* e.g. unknown op in column 1 */
			return;
		}
		symptr = gsymptr;
	}
	if (symptr->type & MACBIT) {
		entermac(symptr);
		return;
	}
	if (!(symptr->type & MNREGBIT)) {
		error(OPEXP);
		return;
	}
	if (symptr->data & REGBIT) {
		error(REGUID);
		return;
	}
	mnsize = 0;
	opcode = symptr->value_reg_or_op.op.opcode;
	rout = symptr->value_reg_or_op.op.routine;
	routine = rout_table[rout];
	if (rout < ALL) {
		/* data, between a CPX and a branch: the branch isn't next */
		if (isdataop(rout))
			cpx_before = FALSE;
		getsym();
		(*routine) ();
		if (sym != EOLSYM)
			error(JUNK_AFTER_OPERANDS);
		return;
	}
	instr_seen = TRUE;	/* a CPU directive must come first */
	/* (errors and warnings at the mnemonic) */
	if (rout == BITOP || rout == HINHER) {
		if (cpu == CPU_6800)
			error(CPUCLASH00);
		else if (cpu != CPU_6301)
			error(CPUCLASH);
	} else if (symptr->data & M6801BIT && cpu == CPU_6800)
		error(CPUCLASH00);
	/* the MC6800's CPX sets N and V from the high bytes alone and
	   leaves C, so warn about a branch on them straight after it (a
	   label between doesn't matter: the branch still follows the CPX) */
	if (cpu == CPU_6800 && pass == last_pass && cpx_before
	    && lc == cpx_end && lcdata == cpx_lcdata && iscondbranch(rout))
		warning(CPXFLAGS);
	cpx_before = rout == ALL && opcode == CPX_OPCODE;
	getsym();
	(*routine) ();
	if (sym != EOLSYM)
		error(JUNK_AFTER_OPERANDS);
	cpx_end = lc + mcount;
	cpx_lcdata = lcdata;
}

/* a directive that writes or reserves data */

PRIVATE bool_pt isdataop(unsigned rout)
{
	switch (rout) {
	case ASCIZOP:
	case BLKWOP:
	case FCBOP:
	case FCCOP:
	case FDBOP:
#if SIZEOF_OFFSET_T > 2
	case FQBOP:
#endif
	case RMBOP:
		return TRUE;
	}
	return FALSE;
}

/* a conditional branch, short or long, whose condition needs more than
   CPX's Z on the MC6800: not BRA, BRN, BSR, BEQ or BNE */

PRIVATE bool_pt iscondbranch(unsigned rout)
{
	return (rout == SHORT || rout == LONG)
	    && opcode >= 0x22 && opcode <= 0x2F
	    && opcode != BNE_OPCODE && opcode != BEQ_OPCODE;
}
