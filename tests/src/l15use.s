; l15use.s - refers to l15def.s's symbols
	LOC	0
	ENTRY	start
	IMPORT	last,f
start	ldx	#last
	jsr	f
	rts
