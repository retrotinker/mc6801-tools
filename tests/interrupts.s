; interrupts.s - IRQ and NMI from the I/O block's lines and timer, SWI,
; WAI, and RTI.  Expected values worked out from the MC6801 data sheet:
; every interrupt stacks the whole state, 7 bytes (from the top: PCL,
; PCH, XL, XH, A, B, CC, so CC ends up lowest), sets I and goes through
; its vector (IRQ $FFF8, SWI $FFFA, NMI $FFFC); RTI pulls it all back.
; SIMARGS: --io 0xFF00 -e 0x1000
	INCLUDE	harness.inc

MAIN	ldx	#IRQH
	stx	$FFF8
	ldx	#SWIH
	stx	$FFFA
	ldx	#NMIH
	stx	$FFFC

	ldx	#N_IRQ
	jsr	TBEGIN
	clr	NIRQ
	sei
	ldaa	#1
	staa	IO_INTSET	; IRQ asserted, but masked
	nop
	ldaa	NIRQ
	C	0
	ldaa	IO_INTSET	; reads the asserted lines
	C	1
	ldaa	#$5A
	ldab	#$A5
	ldx	#$1234
	sts	SMAIN
	cli			; unmasked: taken before the next instruction
RET1	nop
	C	$5A		; A, B and X restored by RTI
	tba
	C	$A5
	stx	TMP
	ldd	TMP
	CD	$1234
	ldaa	NIRQ
	C	1
	ldd	SMAIN		; 7 bytes stacked
	subd	HSP
	CD	7
	ldaa	FRAME		; the stacked CC: I clear
	anda	#$10
	C	0
	ldaa	FRAME+1		; B
	C	$A5
	ldaa	FRAME+2		; A
	C	$5A
	ldd	FRAME+3		; X
	CD	$1234
	ldd	FRAME+5		; PC: the next instruction's
	CD	RET1
	ldaa	HCC		; CC inside the handler: I set
	anda	#$10
	C	$10
	ldaa	IO_INTSET	; the handler released the line
	C	0
	jsr	TEND

	ldx	#N_NMI
	jsr	TBEGIN
	clr	NNMI
	sei			; NMI ignores the mask
	ldaa	#4
	staa	IO_INTSET
	nop
	nop
	ldaa	NNMI		; taken once: it is an edge
	C	1
	ldaa	IO_INTSET	; and not a line that stays asserted
	C	0
	ldaa	HCC		; I set inside
	anda	#$10
	C	$10
	ldaa	FRAME		; the stacked CC had I set too
	anda	#$10
	C	$10
	jsr	TEND

	ldx	#N_PRIO
	jsr	TBEGIN
	ldx	#ORDER
	stx	ORDERP
	cli
	ldaa	#5		; IRQ and NMI together
	staa	IO_INTSET
	nop
	sei
	ldaa	ORDER		; NMI first, then IRQ (once NMI's RTI clears I)
	C	'N
	ldaa	ORDER+1
	C	'I
	ldx	ORDERP
	stx	TMP
	ldd	TMP
	CD	ORDER+2
	clr	ORDERP		; stop recording
	clr	ORDERP+1
	jsr	TEND

	ldx	#N_SWI
	jsr	TBEGIN
	clr	NSWI
	cli
	ldaa	#$11
	ldab	#$22
	ldx	#$3344
	sts	SMAIN
	swi
RET2	C	$11
	tba
	C	$22
	ldaa	NSWI
	C	1
	ldd	SMAIN
	subd	HSP
	CD	7
	ldd	FRAME+5		; the stacked PC: after the SWI
	CD	RET2
	ldd	FRAME+3
	CD	$3344
	ldaa	FRAME		; I clear when stacked, set inside
	anda	#$10
	C	0
	ldaa	HCC
	anda	#$10
	C	$10
	tpa			; and clear again after RTI
	anda	#$10
	C	0
	jsr	TEND

	ldx	#N_TIMER
	jsr	TBEGIN
	ldx	#IRQT		; a short handler, 4 instructions
	stx	$FFF8
	clr	NIRQ
	sei
	ldd	#100
	staa	IO_TIMHI
	stab	IO_TIMLO	; an IRQ every 100 instructions
	ldx	#0
	cli
TLOOP	inx
	ldaa	NIRQ
	cmpa	#3
	bne	TLOOP
	sei
	clra
	staa	IO_TIMLO	; stopped
	stx	TMP
	ldd	TMP		; loop passes
	CD	74
	jsr	TEND
; The timer counts every instruction from the one after the write to +9,
; and fires (asserts IRQ) at the start of the 100th, which still runs;
; the IRQ is taken before the next one.  Here the 100th is the LDAA of
; the 25th pass (2 instructions, then 24 passes of 4 and 2 more), which
; reads NIRQ = 0; then each 100 instructions are the handler's 4 and 96
; of the loop, 24 passes, so the third IRQ comes after the LDAA of pass
; 73 (reading 2), and pass 74 sees 3: X = 74.

	ldx	#N_TNMI
	jsr	TBEGIN
	ldx	#NMIT		; a short handler: NMI can't be masked
	stx	$FFFC
	clr	NNMI
	sei			; NMI from the timer, with I set
	ldaa	#4
	staa	IO_TIMLINE
	ldd	#50
	staa	IO_TIMHI
	stab	IO_TIMLO
TNLOOP	ldaa	NNMI
	cmpa	#2
	bne	TNLOOP
	clra
	staa	IO_TIMLO
	ldaa	#1
	staa	IO_TIMLINE	; back to IRQ
	ldaa	NNMI		; no more, once stopped
	C	2
	jsr	TEND

	ldx	#N_WAI
	jsr	TBEGIN
	ldx	#IRQW		; 8 instructions, well inside the period
	stx	$FFF8
	clr	NIRQ
	sei
	ldd	#20
	staa	IO_TIMHI
	stab	IO_TIMLO
	ldaa	#$66
	sts	SMAIN
	cli
	wai			; stacks the state, then waits for the IRQ
RET3	sei
	clrb
	stab	IO_TIMLO
	C	$66
	ldaa	NIRQ
	C	1
	ldd	SMAIN		; stacked once: 7 bytes
	subd	HSP
	CD	7
	ldd	WPC		; the stacked PC: after the WAI
	CD	RET3
	jsr	TEND

	ldx	#N_WNMI
	jsr	TBEGIN
	ldx	#NMIW
	stx	$FFFC
	clr	NNMI
	ldaa	#4		; with I set, only an NMI ends WAI
	staa	IO_TIMLINE
	ldd	#10
	staa	IO_TIMHI
	stab	IO_TIMLO
	sei
	wai
RET4	clrb
	stab	IO_TIMLO
	ldaa	#1
	staa	IO_TIMLINE
	ldaa	NNMI
	C	1
	ldd	WPC
	CD	RET4
	jsr	TEND

	ldx	#N_LOOP
	jsr	TBEGIN
	ldx	#IRQSKIP	; this handler returns past the loop
	stx	$FFF8
	ldd	#20
	staa	IO_TIMHI
	stab	IO_TIMLO
	cli
	bra	*		; with the timer running, waits for it
RET5	sei
	clrb
	stab	IO_TIMLO
	ldaa	#'L
	C	'L
	jsr	TEND
	jmp	DONE

; the handlers: each keeps SP (HSP), the stacked state (FRAME) and its
; own CC (HCC), and counts itself; IRQH releases the line.  ORDERP, if
; not zero, points where they record themselves ('I', 'N').
IRQH	sts	HSP
	tpa
	staa	HCC
	bsr	COPY
	inc	NIRQ
	ldaa	#1
	staa	IO_INTCLR
	ldaa	#'I
	bsr	RECORD
	rti

NMIH	sts	HSP
	tpa
	staa	HCC
	bsr	COPY
	inc	NNMI
	ldaa	#'N
	bsr	RECORD
	rti

SWIH	sts	HSP
	tpa
	staa	HCC
	bsr	COPY
	inc	NSWI
	rti

; short handlers, for the timer
IRQT	inc	NIRQ
	ldaa	#1
	staa	IO_INTCLR
	rti

NMIT	inc	NNMI
	rti

; and for WAI: keep SP and the stacked PC
IRQW	sts	HSP
	tsx
	ldd	5,x
	std	WPC
	inc	NIRQ
	ldaa	#1
	staa	IO_INTCLR
	rti

NMIW	sts	HSP
	tsx
	ldd	5,x
	std	WPC
	inc	NNMI
	rti

IRQSKIP	tsx
	ldd	#RET5		; the stacked PC: returns to RET5
	std	5,x
	ldaa	#1
	staa	IO_INTCLR
	rti

; copy the 7 stacked bytes (above COPY's own return address) to FRAME
COPY	tsx
	ldab	#7
	stx	TMP
COPY1	ldx	TMP
	ldaa	2,x
	inx
	stx	TMP
	ldx	DST
	staa	0,x
	inx
	stx	DST
	decb
	bne	COPY1
	ldx	#FRAME
	stx	DST
	rts

RECORD	ldx	ORDERP
	beq	RECORD1
	staa	0,x
	inx
	stx	ORDERP
RECORD1	rts

SMAIN	fdb	0
HSP	fdb	0
HCC	fcb	0
NIRQ	fcb	0
NNMI	fcb	0
NSWI	fcb	0
TMP	fdb	0
WPC	fdb	0
DST	fdb	FRAME
FRAME	rmb	7
ORDERP	fdb	0
ORDER	rmb	4

N_IRQ	fcc	"irq"
	fcb	0
N_NMI	fcc	"nmi"
	fcb	0
N_PRIO	fcc	"nmi before irq"
	fcb	0
N_SWI	fcc	"swi"
	fcb	0
N_TIMER	fcc	"timer"
	fcb	0
N_TNMI	fcc	"timer nmi"
	fcb	0
N_WAI	fcc	"wai"
	fcb	0
N_WNMI	fcc	"wai with i set: nmi"
	fcb	0
N_LOOP	fcc	"branch to itself with the timer running"
	fcb	0
