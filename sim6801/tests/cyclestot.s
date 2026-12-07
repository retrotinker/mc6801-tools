; cyclestot.s - --cycles prints the totals at the end, on stderr: NOP,
; NOP, LDAB immediate and STAB extended (the exit) are 2 + 2 + 2 + 4
; cycles on the MC6801
; SIMARGS: --io 0xFF00 -e 0x1000 --cycles
	ORG	$1000
	nop
	nop
	ldab	#7
	stab	$FF02
