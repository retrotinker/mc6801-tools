; cpx.s - a conditional branch straight after CPX: with -c 6800 every
; one but BEQ and BNE (and LBEQ and LBNE) gets a warning, since the
; MC6800's CPX sets N and V from the high bytes and leaves C; with
; -c 6801 (or 6301) none does
	IMPORT	ext
	cpx	#1
	bhi	*		; warned
	cpx	#1
	bls	*		; warned
	cpx	#1
	bcc	*		; warned
	cpx	#1
	bhs	*		; warned
	cpx	#1
	bcs	*		; warned
	cpx	#1
	blo	*		; warned
	cpx	#1
	bne	*		; not warned
	cpx	#1
	beq	*		; not warned
	cpx	#1
	bvc	*		; warned
	cpx	#1
	bvs	*		; warned
	cpx	#1
	bpl	*		; warned
	cpx	#1
	bmi	*		; warned
	cpx	#1
	bge	*		; warned
	cpx	#1
	blt	*		; warned
	cpx	#1
	bgt	*		; warned
	cpx	#1
	ble	*		; warned
	cpx	#1
	bra	*		; not warned: not conditional
	cpx	#1
	bsr	*		; not warned
; the long branches, short and long
	cpx	#1
	lbhi	*		; warned
	cpx	#1
	lbls	*		; warned
	cpx	#1
	lbcc	*		; warned
	cpx	#1
	lbhs	*		; warned
	cpx	#1
	lbcs	*		; warned
	cpx	#1
	lblo	*		; warned
	cpx	#1
	lbne	*		; not warned
	cpx	#1
	lbeq	*		; not warned
	cpx	#1
	lbvc	*		; warned
	cpx	#1
	lbvs	*		; warned
	cpx	#1
	lbpl	*		; warned
	cpx	#1
	lbmi	*		; warned
	cpx	#1
	lbge	*		; warned
	cpx	#1
	lblt	*		; warned
	cpx	#1
	lbgt	*		; warned
	cpx	#1
	lble	*		; warned
	cpx	#1
	lbra	*		; not warned
	cpx	#1
	lbsr	*		; not warned
	cpx	#1
	lbcs	ext		; warned: the long form
	cpx	#1
	lbne	ext		; not warned
; every form of CPX, and CMPX
	cpx	$20
	bcs	*		; warned
	cpx	4,x
	bcs	*		; warned
	cpx	$1234
	bcs	*		; warned
	cmpx	#1
	bcs	*		; warned
; a label in between: the branch still follows the CPX
	cpx	#1
here	bcs	*		; warned
	cpx	#1
there
	bcs	*		; warned
; a comment or an EQU in between is neither an instruction nor data
	cpx	#1
; a comment
	bcs	*		; warned
	cpx	#1
SOME	EQU	1
	bcs	*		; warned
; another instruction or a data directive in between
	cpx	#1
	tsta
	bcs	*		; not warned
	cpx	#1
	fcb	0
	bcs	*		; not warned
	cpx	#1
	rmb	1
	bcs	*		; not warned
; a branch in another location counter doesn't follow the CPX; one
; after a change of counter and back does
	cpx	#1
	LOC	3
	bcs	*		; not warned
	LOC	0
	cpx	#1
	LOC	3
	LOC	0
	bcs	*		; warned
