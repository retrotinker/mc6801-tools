; plain.s - code that refers to its data by address
	LOC	0
	ENTRY	start
start	ldx	#dat
	rts
	LOC	3
dat	fcb	1,2,3
