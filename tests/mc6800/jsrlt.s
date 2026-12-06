; jsrlt.s - JSR with a forced direct address: for the MC6800 (-c 6800)
; an error, as it is for JMP on both; for the MC6801, 9D 20
	jsr	<$20
	jmp	<$20
