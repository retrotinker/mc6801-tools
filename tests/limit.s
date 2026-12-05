; limit.s - with --io, the instruction limit (-n) gives exit status 124
; and the report on stderr
; SIMARGS: --io 0xFF00 -e 0x1000 -n 50
	ORG	$1000
	ldaa	#'x
	staa	$FF00
loop	inx
	bra	loop
