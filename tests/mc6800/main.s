; main.s - an MC6800 program (-c 6800) calling sub, from libm00.a
	IMPORT	sub
	EXPORT	start
	ENTRY	start
start	ldaa	#1
	jsr	sub
	bra	*
