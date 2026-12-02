; endmain.s - calls endimp2.s's function
	LOC	0
	ENTRY	start
	IMPORT	used
start	jsr	used
	rts
