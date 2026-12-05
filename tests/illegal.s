; illegal.s - an illegal opcode ($02, after a NOP) stops the simulator
; with exit status 1, and the message names the opcode
; SIMARGS: -e 0x1000
	ORG	$1000
	nop
	fcb	$02
