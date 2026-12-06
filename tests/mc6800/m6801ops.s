; m6801ops.s - the instructions the MC6800 lacks, in every form as01
; takes, assembled with -c 6800: the MC6801's additions and the
; HD6301's, each an error ("not an MC6800 instruction")
	DPAGE	5
	LOC	5
zp	RMB	2
	LOC	0
	ldd	#$1234		; CC
	ldd	zp		; DC
	ldd	4,x		; EC
	ldd	$1234		; FC
	std	zp		; DD
	std	4,x		; ED
	std	$1234		; FD
	addd	#$1234		; C3
	addd	zp		; D3
	addd	4,x		; E3
	addd	$1234		; F3
	subd	#$1234		; 83
	subd	zp		; 93
	subd	4,x		; A3
	subd	$1234		; B3
	asld			; 05
	lsld			; 05
	lsrd			; 04
	mul			; 3D
	abx			; 3A
	pshx			; 3C
	pulx			; 38
	brn	*		; 21
	xgdx			; 18
	slp			; 1A
	aim	#1,zp		; 71
	aim	#1,4,x		; 61
	oim	#1,zp		; 72
	oim	#1,4,x		; 62
	eim	#1,zp		; 75
	eim	#1,4,x		; 65
	tim	#1,zp		; 7B
	tim	#1,4,x		; 6B
	ldx	zp		; DE: the MC6800's own instructions are fine
	stx	4,x		; EF
