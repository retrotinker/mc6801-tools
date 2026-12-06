; need.s - an MC6800 program (-c 6800) calling mul8, an MC6801 routine
	IMPORT	mul8
	EXPORT	start
	ENTRY	start
start	jsr	mul8
	bra	*
