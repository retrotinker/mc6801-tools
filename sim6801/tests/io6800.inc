; io6800.inc - for the self-tests in MC6800 code (run with --io 0xFF00
; -e 0x1000; harness.inc needs the MC6801's instructions).  A test file
; INCLUDEs this, defines MAIN (run with SP=$7FFF) and ends with JMP DONE,
; which exits with status 0.  Nothing here uses an MC6801 instruction,
; or a page-zero JSR (which as01 would make the MC6801's JSR direct).
;
; PUTS prints the zero-terminated string at X; PUTHEX prints A as two hex
; digits and a newline; PUTDEC prints A:B in decimal and a newline (the
; I/O block's +4/+5).  MARK and ELAPSED read the cycle counter: ELAPSED
; prints the cycles run from MARK to ELAPSED, less MARK's own 22 (LDAA,
; LDAA, LDAB, STAA, STAB, all extended: 4 + 4 + 4 + 5 + 5 on the MC6800).
IO	equ	$FF00
IO_PUTCH equ	IO
IO_EXIT	equ	IO+2
IO_DEC	equ	IO+4
IO_INTSET equ	IO+6
IO_INTCLR equ	IO+7
IO_TIMHI equ	IO+8
IO_TIMLO equ	IO+9
IO_TIMMODE equ	IO+11
IO_CYCLES equ	IO+12

	MACRO	MARK
	ldaa	IO_CYCLES	; latches all four bytes
	ldaa	IO_CYCLES+2
	ldab	IO_CYCLES+3
	staa	T0
	stab	T0+1
	MEND
	MACRO	ELAPSED
	ldaa	IO_CYCLES
	ldaa	IO_CYCLES+2
	ldab	IO_CYCLES+3
	subb	T0+1
	sbca	T0
	subb	#22
	sbca	#0
	jsr	PUTDEC
	MEND

	ORG	$1000
H_START	lds	#$7FFF
	jmp	MAIN

T0	fdb	0

PUTS	ldaa	0,x
	beq	PUTS1
	staa	IO_PUTCH
	inx
	bra	PUTS
PUTS1	rts

PUTHEX	psha
	lsra
	lsra
	lsra
	lsra
	bsr	PUTNIB
	pula
	bsr	PUTNIB
	ldaa	#10
	staa	IO_PUTCH
	rts
PUTNIB	anda	#$0F
	adda	#'0
	cmpa	#'9
	bls	PUTNIB1
	adda	#7
PUTNIB1	staa	IO_PUTCH
	rts

PUTDEC	staa	IO_DEC
	stab	IO_DEC+1
	rts

DONE	clra
	staa	IO_EXIT
	bra	*
