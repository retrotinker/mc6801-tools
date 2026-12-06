; jsr.s - JSR and the long branches, assembled with -c 6800 (and
; without, to compare): for the MC6800, JSR to a page-zero address is
; extended, as JMP is on both processors; the long branches become
; BRA, BSR, Bcc, JMP or JSR (extended) as for the MC6801
	DPAGE	5
	LOC	5
zp	RMB	2		; a page-zero variable
	LOC	0
	IMPORT	ext
ZERO	EQU	$20
start	jsr	ZERO		; BD 0020 (MC6801: 9D 20)
	jsr	zp		; BD zp (MC6801: 9D zp)
	jsr	fwd		; BD 0030, a forward reference (MC6801: 9D 30)
	jsr	4,x		; AD 04
	jsr	>ZERO		; BD 0020
	jsr	$1234		; BD 1234
	jsr	ext		; BD ext
	jmp	ZERO		; 7E 0020
	lbsr	near		; 8D: BSR
	lbsr	ext		; BD ext: JSR extended
	lbsr	ZERO		; BD 0020: JSR extended, never direct
	lbra	ext		; 7E ext: JMP
	lbhi	ext		; 23 03 7E ext: BLS over a JMP
	lbne	near		; 26: BNE
near	rts
fwd	EQU	$30
