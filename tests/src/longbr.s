; longbr.s - long branches: LBRA, LBSR and LBcc are assembled as BRA, BSR
; and Bcc when the target is in this counter and in reach (-128 to +127
; from the next instruction), otherwise as JMP, JSR, or the opposite
; branch over a JMP (B!cc *+5, JMP target)
	IMPORT	ext
	.TEXT
; the limits: -128 and +127 are short, -129 and +128 long
b128	RMB	126
	lbra	b128		; 20 80
b129	RMB	127
	lbra	b129		; 7E: offset -129
	lbeq	f127		; 27 7F
	RMB	127
f127	lbne	f128		; 27 03 7E (BEQ over JMP): offset +128
	RMB	128
f128	lbsr	f128		; 8D FE
;
; every LBcc, near (Bcc) and far (the opposite Bcc, 03, 7E, address)
	lbhi	near		; HI
	lbls	near		; LS
	lbcc	near		; CC
	lbhs	near		; HS
	lbcs	near		; CS
	lblo	near		; LO
	lbne	near		; NE
	lbeq	near		; EQ
	lbvc	near		; VC
	lbvs	near		; VS
	lbpl	near		; PL
	lbmi	near		; MI
	lbge	near		; GE
	lblt	near		; LT
	lbgt	near		; GT
	lble	near		; LE
near
	lbhi	far
	lbls	far
	lbcc	far
	lbhs	far
	lbcs	far
	lblo	far
	lbne	far
	lbeq	far
	lbvc	far
	lbvs	far
	lbpl	far
	lbmi	far
	lbge	far
	lblt	far
	lbgt	far
	lble	far
;
; LBRA and LBSR, near and far, forward and backward
back	lbra	back		; 20 FE
	lbsr	back		; 8D FC
	lbra	nearf		; 20 02
	lbsr	nearf		; 8D 00
nearf	lbra	far		; 7E
	lbsr	far		; BD
	RMB	200
far	lbra	near		; 7E: backward
	lbsr	near		; BD
	lbcs	back		; 24 03 7E
;
; an imported target, one imported only later in the source, one in
; another counter and an absolute one: long, with relocation (except
; the absolute one)
	lbra	ext
	lbsr	ext
	lbne	ext
	lbeq	later
	lbra	data
	lbsr	$1234
;
; a cascade: lbeq cfar grows (pass 1), pushing cendb out of lbra's
; reach (pass 2), which pushes cendc out of lbne's (pass 3)
	lbne	cendc		; 27 03 7E: offset +128 once lbra is long
	lbra	cendb		; 7E: offset +130 once lbeq is long
	RMB	125
cendc	lbeq	cfar		; 26 03 7E
cendb	RMB	128
cfar	rts
;
; a target given by an EQU of a later label, known only from the second
; pass: near (the third pass waits for it); and with a chain of EQUs,
; known later still: far
	lbra	alias		; 20 01
alias	equ	there
	nop
there	lbra	alias2		; 7E
alias2	equ	alias3
alias3	equ	last
last	rts
;
	.DATA
data	FCB	1
	IMPORT	later
