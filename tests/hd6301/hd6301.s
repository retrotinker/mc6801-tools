; hd6301.s - the HD6301's own instructions, in every form as01 takes
;
; Assembled with -c 6301 (the object's revision byte is 2), and without
; it, when each instruction is an error.  The comments give the bytes.
	DPAGE	5
	LOC	5
zp	RMB	2		; a page-zero variable (hd6301.ld: $80)
	LOC	0
	IMPORT	ext		; another module's page-zero address
	EXPORT	hdstart
	ENTRY	hdstart
FIELD	EQU	4
hdstart	xgdx			; 18
	slp			; 1A
	aim	#$FE,$20	; 71 FE 20: direct, an absolute address
	oim	#$01,zp		; 72 01 zp: direct, a DPAGE label
	eim	#$80,zp+1	; 75 80 zp+1
	tim	#$0F,ext	; 7B 0F ext: direct, an import
	aim	#$7F,<zp	; 71 7F zp: direct, forced
	aim	#$FE,4,x	; 61 FE 04: indexed
	oim	#0,,x		; 62 00 00: indexed, offset 0; a mask of 0
	eim	#$55,FIELD,x	; 65 55 04: an EQU offset
	tim	#-1,255,x	; 6B FF FF: the largest offset; -1 is $FF
	tim	#1,fwd		; 7B 01 40: a forward reference
	ldaa	,x		; A6 00: the MC6801's instructions are the same
	bra	*
later	fcb	0
fwd	EQU	$40
