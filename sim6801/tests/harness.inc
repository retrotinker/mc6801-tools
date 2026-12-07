; harness.inc - shared by sim6801's self-tests that use the I/O block
; (run with --io 0xFF00).
;
; A test file INCLUDEs this, defines MAIN, and ends with "END".  The
; harness starts at $1000 (the runner loads the binary there; give
; -e 0x1000); MAIN runs with SP=$7FFF and finishes with JMP DONE, which
; exits with status = the number of failed checks.
;
; Check groups:  LDX #name / JSR TBEGIN ... checks ... JSR TEND
;   prints "OK name" if every check in the group passed, otherwise one
;   "FAIL name #nn got xx" line per failed check (nn = check number, hex,
;   counting from 00 within the group).
; Checks:  JSR CHKA / FCB expected  (the macro C expected), and
;          JSR CHKD / FDB expected  (CD expected); both preserve every
;          register but CC.
IO	equ	$FF00
IO_PUTCH equ	IO
IO_GETCH equ	IO+1
IO_EXIT	equ	IO+2
IO_DEC	equ	IO+4
IO_INTSET equ	IO+6
IO_INTCLR equ	IO+7
IO_TIMHI equ	IO+8
IO_TIMLO equ	IO+9
IO_TIMLINE equ	IO+10
IO_TIMMODE equ	IO+11
IO_CYCLES equ	IO+12

	MACRO	C
	jsr	CHKA
	fcb	?1
	MEND
	MACRO	CD
	jsr	CHKD
	fdb	?1
	MEND

	ORG	$1000
H_START	lds	#$7FFF
	clr	H_FAILS
	jmp	MAIN

H_FAILS	fcb	0		; failures in the whole file
T_NAME	fdb	0		; the current group's name
T_NUM	fcb	0		; check number within the group
T_BAD	fcb	0		; failures within the group
H_RET	fdb	0
H_EXP	fdb	0
H_GOT	fdb	0

; ---------------------------------------------------------------- output
; All output routines preserve every register except CC.

; print the zero-terminated string at X
PUTS	pshx
	psha
PUTS1	ldaa	0,x
	beq	PUTS2
	staa	IO_PUTCH
	inx
	bra	PUTS1
PUTS2	pula
	pulx
	rts

PUTNL	psha
	ldaa	#10
	staa	IO_PUTCH
	pula
	rts

; print A as two hex digits
PUTHEX	psha
	lsra
	lsra
	lsra
	lsra
	bsr	PUTNIB
	pula
	psha
	bsr	PUTNIB
	pula
	rts
PUTNIB	anda	#$0F
	adda	#'0
	cmpa	#'9
	bls	PUTNIB1
	adda	#7
PUTNIB1	staa	IO_PUTCH
	rts

; print D as four hex digits
PUTHEX16 psha
	pshb
	bsr	PUTHEX
	tba
	bsr	PUTHEX
	pulb
	pula
	rts

; ---------------------------------------------------------------- groups

; begin a check group named by the string at X
TBEGIN	stx	T_NAME
	clr	T_NUM
	clr	T_BAD
	rts

; end a check group: print OK if nothing failed
TEND	pshx
	tst	T_BAD
	bne	TEND1
	ldx	#S_OK
	jsr	PUTS
	ldx	T_NAME
	jsr	PUTS
	jsr	PUTNL
TEND1	pulx
	rts

; count a failure of check T_NUM and print "FAIL name #nn" (no newline)
REPORT	pshx
	psha
	inc	T_BAD
	inc	H_FAILS
	ldx	#S_FAIL
	jsr	PUTS
	ldx	T_NAME
	jsr	PUTS
	ldx	#S_NUM
	jsr	PUTS
	ldaa	T_NUM
	jsr	PUTHEX
	pula
	pulx
	rts

; CHKA, CHKD: the expected value follows the JSR; step the return
; address over it and compare (H_EXP holds the expected value, H_RET
; the new return address).
CHKA	pshb
	pshx
	tsx
	ldx	3,x		; the expected byte
	ldab	0,x
	stab	H_EXP
	inx
	stx	H_RET
	tsx
	ldab	H_RET		; return past it
	stab	3,x
	ldab	H_RET+1
	stab	4,x
	cmpa	H_EXP
	beq	CHKA1
	jsr	REPORT
	ldx	#S_GOT
	jsr	PUTS
	jsr	PUTHEX
	jsr	PUTNL
CHKA1	inc	T_NUM
	pulx
	pulb
	rts

CHKD	pshx
	pshb
	psha
	tsx			; 0 A, 1 B, 2..3 X, 4..5 the return address
	ldx	4,x		; the expected word
	ldd	0,x
	std	H_EXP
	inx
	inx
	stx	H_RET
	tsx
	ldd	H_RET		; return past it
	std	4,x
	pula
	pulb
	std	H_GOT
	ldx	H_GOT
	cpx	H_EXP
	beq	CHKD1
	jsr	REPORT
	ldx	#S_GOT
	jsr	PUTS
	jsr	PUTHEX16
	jsr	PUTNL
CHKD1	inc	T_NUM
	pulx
	rts

DONE	ldaa	H_FAILS
	staa	IO_EXIT
	bra	*

S_OK	fcc	"OK "
	fcb	0
S_FAIL	fcc	"FAIL "
	fcb	0
S_NUM	fcc	" #"
	fcb	0
S_GOT	fcc	" got "
	fcb	0
