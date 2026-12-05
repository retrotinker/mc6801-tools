; hdfcb.s - the HD6301's opcodes in an MC6801 module: objdump01 -d shows
; them as data, since the MC6801 doesn't have them
	ENTRY	start
start	fcb	$18,$1A,$71,$FE,$20,$61,$FE,$04
	rts
