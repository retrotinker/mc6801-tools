; haltio.s - with --io, a branch to itself (with no interrupt to come)
; still stops the run with exit status 0, and the report goes to stderr
; SIMARGS: --io 0xFF00 -e 0x1000
	ORG	$1000
	ldaa	#'x
	staa	$FF00
	bra	*
