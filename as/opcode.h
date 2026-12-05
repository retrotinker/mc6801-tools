/* opcode.h - routine numbers and special opcodes for assembler */

enum
{
/* Pseudo-op routine numbers.
 * Conditionals are first - this is used to test if op is a conditional.
 */
    ELSEOP,
    ELSEIFOP,
    ELSEIFCOP,
    ENDIFOP,
    IFOP,
    IFCOP,

#define MIN_NONCOND	ALIGNOP
    ALIGNOP,
    ASCIZOP,
    BLKWOP,
    BLOCKOP,
    BSSOP,
    COMMOP,
    COMMOP1,
    CPUOP,
    DATAOP,
    DPAGEOP,
    ENDBOP,
    ENTEROP,
    ENTRYOP,
    EQUOP,
    EVENOP,
    EXPORTOP,
    FAILOP,
    FCBOP,
    FCCOP,
    FDBOP,
#if SIZEOF_OFFSET_T > 2
    FQBOP,
#endif
    GETOP,
    GLOBLOP,
    IDENTOP,
    IMPORTOP,
    LCOMMOP,
    LCOMMOP1,
    LISTOP,
    LOCOP,
    MACLISTOP,
    MACROOP,
    MAPOP,
    ORGOP,
    PROCEOFOP,
    RMBOP,
    SECTOP,
    SETOP,
    TEXTOP,
    WARNOP,

/* Machine-op routine numbers. */

    ALL,			/* all address modes allowed, like LDA */
    ALTER,			/* all but immediate, like STA */
    BITOP,			/* HD6301 mask and memory: AIM, OIM, EIM, TIM */
    HINHER,			/* HD6301 inherent: XGDX, SLP */
    IMMED,			/* immediate only (ANDCC, ORCC) */
    INHER,			/* inherent, like CLC or CLRA */
    SHORT,			/* short branches */
    LONG,			/* long branches: LBRA, LBSR, LBcc */
};

/* Special opcodes. */

# define BRA_OPCODE		0x20
# define BSR_OPCODE		0x8D
# define JMP_OPCODE		0x7E
# define JSR_OPCODE		0xBD
