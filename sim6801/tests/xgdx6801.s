; xgdx6801.s - the HD6301's XGDX ($18) is an illegal opcode on the
; MC6801 (without -c 6301); see xgdx6301.s
; SIMARGS: -e 0x1000
	ORG	$1000
	nop
	fcb	$18
	nop
	wai
