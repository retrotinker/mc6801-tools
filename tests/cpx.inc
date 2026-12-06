; cpx.inc - CPX's flags, shared by cpx6800.s (-c 6800) and cpx6801.s: on
; the MC6801 N, Z, V and C follow the 16-bit subtraction X - M; on the
; MC6800 (its data sheet's Table 3 and notes) Z is that of the whole
; compare, N and V those of the high bytes' subtraction alone, and C
; isn't changed.  Each case sets CC with TAP, runs CPX (each addressing
; mode in turn) and prints CC.  The expected values, worked out by hand
; (CC = 11HINZVC; the cases where the two differ are marked *):
;
;   X      M      CC before  mode  MC6801            MC6800
;   $0000  $0001  $C0        imm   $FFFF: N C   C9   $00: -       C0  *
;   $8000  $0001  $C0        dir   $7FFF: V     C2   $80: N       C8  *
;   $7F00  $8000  $C0        idx   $FF00: N V C CB   $FF: N V     CA  *
;   $1234  $1234  $CF        ext   Z            C4   Z, C kept    C5  *
;   $0080  $0100  $C0        imm   $FF80: N C   C9   $FF: N       C8  *
;   $1200  $12FF  $C3        imm   $FF01: N C   C9   $00: C kept  C1  *
;   $FFFF  $0000  $C2        imm   $FFFF: N     C8   $FF: N       C8
;   $4000  $4000  $C0        imm   Z            C4   Z            C4
	INCLUDE	io6800.inc

MAIN	ldx	#$0000
	ldaa	#$C0
	tap
	cpx	#$0001
	tpa
	jsr	PUTHEX

	ldx	#$0001
	stx	<$80
	ldx	#$8000
	ldaa	#$C0
	tap
	cpx	<$80
	tpa
	jsr	PUTHEX

	ldx	#$8000
	stx	$7F00
	ldx	#$7F00
	ldaa	#$C0
	tap
	cpx	0,x
	tpa
	jsr	PUTHEX

	ldx	#$1234
	stx	$2000
	ldaa	#$CF
	tap
	cpx	$2000
	tpa
	jsr	PUTHEX

	ldx	#$0080
	ldaa	#$C0
	tap
	cpx	#$0100
	tpa
	jsr	PUTHEX

	ldx	#$1200
	ldaa	#$C3
	tap
	cpx	#$12FF
	tpa
	jsr	PUTHEX

	ldx	#$FFFF
	ldaa	#$C2
	tap
	cpx	#$0000
	tpa
	jsr	PUTHEX

	ldx	#$4000
	ldaa	#$C0
	tap
	cpx	#$4000
	tpa
	jsr	PUTHEX
	jmp	DONE
