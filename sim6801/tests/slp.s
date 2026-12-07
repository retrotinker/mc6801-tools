; slp.s - the HD6301's SLP: an interrupt ends the sleep (nothing is
; stacked until the interrupt is taken); with I set, an asserted IRQ ends
; it too, and execution goes on after the SLP without the interrupt
; (HD6301V1 data sheet, sleep mode).  With no interrupt to come, the run
; stops at the SLP.
; SIMARGS: --io 0xFF00 -e 0x1000 -c 6301
; ASARGS: -c 6301
	INCLUDE	harness.inc

MAIN	ldx	#IRQH
	stx	$FFF8
	ldx	#NMIH
	stx	$FFFC

	ldx	#N_IRQ
	jsr	TBEGIN
	clr	NIRQ
	ldd	#20
	staa	IO_TIMHI
	stab	IO_TIMLO
	sts	SMAIN
	cli
	slp			; until the timer's IRQ
RET1	sei
	clrb
	stab	IO_TIMLO
	ldaa	NIRQ
	C	1
	ldd	SMAIN		; the IRQ stacked 7 bytes
	subd	HSP
	CD	7
	ldd	HPC		; and returns after the SLP
	CD	RET1
	jsr	TEND

	ldx	#N_MASKED
	jsr	TBEGIN
	clr	NIRQ
	ldd	#20
	staa	IO_TIMHI
	stab	IO_TIMLO
	sei
	slp			; the IRQ ends the sleep, but is masked
	clrb
	stab	IO_TIMLO
	ldaa	NIRQ
	C	0
	ldaa	IO_INTSET	; still asserted
	C	1
	ldaa	#1
	staa	IO_INTCLR
	jsr	TEND

	ldx	#N_NMI
	jsr	TBEGIN
	ldaa	#4		; NMI ends it, with I set too
	staa	IO_TIMLINE
	ldd	#20
	staa	IO_TIMHI
	stab	IO_TIMLO
	sei
	slp
RET3	clrb
	stab	IO_TIMLO
	ldaa	NNMI
	C	1
	ldd	HPC
	CD	RET3
	jsr	TEND

	ldx	#N_STOP
	jsr	TBEGIN
	ldaa	H_FAILS		; no source: the run stops here, with
	staa	SAVEF		; status 0 (checked by slp.err)
	jsr	TEND
	slp

IRQH	sts	HSP
	tsx
	ldd	5,x
	std	HPC
	inc	NIRQ
	ldaa	#1
	staa	IO_INTCLR
	rti

NMIH	sts	HSP
	tsx
	ldd	5,x
	std	HPC
	inc	NNMI
	rti

SMAIN	fdb	0
HSP	fdb	0
HPC	fdb	0
NIRQ	fcb	0
NNMI	fcb	0
SAVEF	fcb	0

N_IRQ	fcc	"slp until irq"
	fcb	0
N_MASKED fcc	"slp with irq masked"
	fcb	0
N_NMI	fcc	"slp until nmi"
	fcb	0
N_STOP	fcc	"slp with nothing to come"
	fcb	0
