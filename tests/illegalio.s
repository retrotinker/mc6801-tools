; illegalio.s - with --io, an illegal opcode gives exit status 125
; SIMARGS: --io 0xFF00 -e 0x1000
	ORG	$1000
	ldaa	#'x
	staa	$FF00
	fcb	$02
