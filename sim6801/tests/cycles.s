; cycles.s - the cycles cycles.tab can't give, measured with the I/O
; block's cycle counter (MC6801): the interrupt responses (12 cycles,
; stacking the state and fetching the vector; 4 out of WAI, which
; stacked it already), steps spent waiting (1 cycle each), and the timer
; counting cycles (+11); and the counter's latch.  MARK and ELAPSED read
; the counter; ELAPSED leaves the cycles from MARK to ELAPSED in D,
; less MARK's own 14 (LDAA, LDD and STD extended: 4 + 5 + 5).
; SIMARGS: --io 0xFF00 -e 0x1000
	INCLUDE	harness.inc

	MACRO	MARK
	ldaa	IO_CYCLES
	ldd	IO_CYCLES+2
	std	T0
	MEND
	MACRO	ELAPSED
	ldaa	IO_CYCLES
	ldd	IO_CYCLES+2
	subd	T0
	subd	#14
	MEND
	MACRO	NOP10
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	nop
	MEND

MAIN	ldx	#IRQH
	stx	$FFF8
	ldx	#SWIH
	stx	$FFFA
	ldx	#NMIH
	stx	$FFFC

	ldx	#N_COUNT
	jsr	TBEGIN
	MARK
	ELAPSED
	CD	0
	MARK
	nop
	ELAPSED
	CD	2
	ldaa	IO_CYCLES	; latches all four bytes
	ldab	IO_CYCLES+3
	nop
	ldaa	IO_CYCLES+3	; the same byte: not latched again
	sba
	C	0
	jsr	TEND

	ldx	#N_IRQ
	jsr	TBEGIN
	cli
	MARK
	ldaa	#1		; 2
	staa	IO_INTSET	; 4, then the IRQ: 12
	ELAPSED			; the handler: 2 + 4 + 10 (RTI)
	CD	34
	jsr	TEND

	ldx	#N_NMI
	jsr	TBEGIN
	MARK
	ldaa	#4		; 2
	staa	IO_INTSET	; 4, then the NMI: 12
	ELAPSED			; the handler: RTI, 10
	CD	28
	jsr	TEND

	ldx	#N_SWI
	jsr	TBEGIN
	MARK
	swi			; 12
	ELAPSED			; the handler: RTI, 10
	CD	22
	jsr	TEND

	ldx	#N_WAI
	jsr	TBEGIN
	ldx	#IRQT		; this handler stops the timer
	stx	$FFF8
	ldaa	#1
	staa	IO_TIMMODE	; the timer counts cycles
	clr	NIRQ
	MARK
	ldd	#100		; 3
	staa	IO_TIMHI	; 4
	stab	IO_TIMLO	; 4; the 100 cycles start after it
	wai			; 9, then 91 steps waiting, 1 cycle each
	ELAPSED			; IRQ out of WAI: 4; the handler: 28
	CD	143
	ldaa	NIRQ
	C	1
	jsr	TEND

	ldx	#N_TIMER
	jsr	TBEGIN
	clr	NIRQ
	MARK
	ldd	#50		; 3
	staa	IO_TIMHI	; 4
	stab	IO_TIMLO	; 4, then 50 cycles: 25 NOPs
	NOP10
	NOP10
	NOP10			; after 25 the IRQ (12) and the handler (28)
	ELAPSED
	CD	111
	ldaa	NIRQ
	C	1
	jsr	TEND
	jmp	DONE

IRQH	ldaa	#1
	staa	IO_INTCLR
	rti

; 28 cycles: 6 + 2 + 4 + 6 + 10
IRQT	clr	IO_TIMLO	; stop the timer
	ldaa	#1
	staa	IO_INTCLR
	inc	NIRQ
	rti

NMIH	rti

SWIH	rti

T0	fdb	0
NIRQ	fcb	0

N_COUNT	fcc	"counter"
	fcb	0
N_IRQ	fcc	"irq response"
	fcb	0
N_NMI	fcc	"nmi response"
	fcb	0
N_SWI	fcc	"swi and rti"
	fcb	0
N_WAI	fcc	"wai and the cycle timer"
	fcb	0
N_TIMER	fcc	"cycle timer"
	fcb	0
