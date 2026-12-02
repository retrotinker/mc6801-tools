; dpmain.s - refers to dpdata.s's 32 bytes in the direct page
	LOC	0
	ENTRY	start
	IMPORT	dpv
start	ldx	#dpv
	rts
