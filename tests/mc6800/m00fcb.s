; m00fcb.s - opcodes the MC6800 lacks, in an MC6800 module (-c 6800):
; objdump01 -d shows them as data, as the MC6800 doesn't have them (each
; is followed by NOPs, $01, where its operand would be)
	ENTRY	start
start	ldx	#$1234		; CE 1234: the MC6800's own
	fcb	$CC,$01,$01	; LDD #
	fcb	$DC,$01		; LDD direct
	fcb	$ED,$01		; STD indexed
	fcb	$F3,$01,$01	; ADDD extended
	fcb	$83,$01,$01	; SUBD #
	fcb	$9D,$01		; JSR direct
	fcb	$04,$05,$3D,$3A	; LSRD, ASLD, MUL, ABX
	fcb	$3C,$38		; PSHX, PULX
	fcb	$21,$01		; BRN
	fcb	$18,$1A		; XGDX, SLP (the HD6301's)
	fcb	$71,$01,$01	; AIM direct
	jsr	$20		; BD 0020
	rts
