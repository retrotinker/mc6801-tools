; cycles6800.s - the MC6800's cycles (-c 6800), measured with the I/O
; block's cycle counter, for every addressing mode of a representative set
; of instructions, and the cycles cycles.tab can't give: the interrupt
; responses (12 cycles, the MC6800 data sheet's Figure 9: stacking the
; state and fetching the vector; 4 out of WAI, which stacked it already,
; Figure 11) and steps spent waiting (1 cycle each).  Each section prints
; its name and the cycles it took, MARK's own excepted; the expected
; totals are worked out by hand from the data sheet's Tables 2-5, beside
; each instruction.
; SIMARGS: -c 6800 --io 0xFF00 -e 0x1000
	INCLUDE	io6800.inc

MAIN	ldx	#IRQH
	stx	$FFF8
	ldx	#SWIH
	stx	$FFFA
	ldx	#NMIH
	stx	$FFFC
	ldx	#$2100		; the operands: $2100 holds $2100, and so
	stx	$2100		; do $2000 and <$82
	stx	$2000
	stx	<$82

	ldx	#N_NONE
	jsr	PUTS
	MARK
	ELAPSED			; 0

	ldx	#N_ACC
	jsr	PUTS
	ldx	#$2100
	MARK
	ldaa	#1		; 2
	ldaa	<$80		; 3
	ldaa	0,x		; 5
	ldaa	$2000		; 4
	staa	<$80		; 4
	staa	2,x		; 6
	staa	$2002		; 5
	adda	#1		; 2
	adda	<$80		; 3
	adda	0,x		; 5
	adda	$2000		; 4
	aba			; 2
	ELAPSED			; 45

	ldx	#N_INDEX
	jsr	PUTS
	MARK
	ldx	#$2100		; 3
	ldx	<$82		; 4
	ldx	0,x		; 6
	ldx	$2000		; 5
	stx	<$82		; 5
	stx	0,x		; 7
	stx	$2000		; 6
	cpx	#0		; 3
	cpx	<$82		; 4
	cpx	0,x		; 6
	cpx	$2000		; 5
	inx			; 4
	dex			; 4
	ELAPSED			; 62

	ldx	#N_STACK
	jsr	PUTS
	ldx	#$2100
	MARK
	sts	<$84		; 5
	lds	<$84		; 4
	sts	4,x		; 7
	lds	4,x		; 6
	sts	$2004		; 6
	lds	$2004		; 5
	tsx			; 4
	txs			; 4
	ins			; 4
	des			; 4
	psha			; 4
	pula			; 4
	pshb			; 4
	pulb			; 4
	ELAPSED			; 65

	ldx	#N_RMW
	jsr	PUTS
	ldx	#$2100
	MARK
	inc	6,x		; 7
	inc	$2006		; 6
	inca			; 2
	tst	6,x		; 7
	tst	$2006		; 6
	tstb			; 2
	clr	6,x		; 7
	clr	$2006		; 6
	coma			; 2
	ELAPSED			; 45

	ldx	#N_FLOW
	jsr	PUTS
	bra	FLOW
RTSUB	rts
FLOW	MARK
	bra	F1		; 4
F1	beq	F2		; 4, taken or not
F2	bne	F3		; 4
F3	jmp	F4		; 3
F4	ldx	#F5		; 3
	jmp	0,x		; 4
F5	bsr	RTSUB		; 8, and RTS 5
	jsr	RTSUB		; 9, and RTS 5
	ldx	#RTSUB		; 3
	jsr	0,x		; 8, and RTS 5
	nop			; 2
	tpa			; 2
	tap			; 2
	ELAPSED			; 71

	ldx	#N_SWI
	jsr	PUTS
	MARK
	swi			; 12
	ELAPSED			; the handler: RTI, 10; 22

	ldx	#N_IRQ
	jsr	PUTS
	cli
	MARK
	ldaa	#1		; 2
	staa	IO_INTSET	; 5, then the IRQ: 12
	ELAPSED			; the handler: 2 + 5 + 10; 36
	sei

	ldx	#N_NMI
	jsr	PUTS
	MARK
	ldaa	#4		; 2
	staa	IO_INTSET	; 5, then the NMI: 12
	ELAPSED			; the handler: RTI, 10; 29

	ldx	#N_WAI
	jsr	PUTS
	ldx	#IRQT		; this handler stops the timer
	stx	$FFF8
	ldaa	#1
	staa	IO_TIMMODE	; the timer counts cycles
	cli
	MARK
	clra			; 2
	staa	IO_TIMHI	; 5
	ldaa	#100		; 2
	staa	IO_TIMLO	; 5; the 100 cycles start after it
	wai			; 9, then 91 steps waiting, 1 cycle each
	ELAPSED			; IRQ out of WAI: 4; the handler: 29; 147
	jmp	DONE

IRQH	ldaa	#1		; 2
	staa	IO_INTCLR	; 5
	rti			; 10

; 29 cycles: 6 + 2 + 5 + 6 + 10
IRQT	clr	IO_TIMLO	; stop the timer
	ldaa	#1
	staa	IO_INTCLR
	inc	NIRQ
	rti

NMIH	rti

SWIH	rti

NIRQ	fcb	0

N_NONE	fcc	"nothing: "
	fcb	0
N_ACC	fcc	"accumulator: "
	fcb	0
N_INDEX	fcc	"index register: "
	fcb	0
N_STACK	fcc	"stack pointer: "
	fcb	0
N_RMW	fcc	"read-modify-write: "
	fcb	0
N_FLOW	fcc	"branches, jumps, calls: "
	fcb	0
N_SWI	fcc	"swi and rti: "
	fcb	0
N_IRQ	fcc	"irq response: "
	fcb	0
N_NMI	fcc	"nmi response: "
	fcb	0
N_WAI	fcc	"wai and the cycle timer: "
	fcb	0
