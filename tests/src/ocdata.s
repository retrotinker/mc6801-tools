; ocdata.s - for objcopy01's tests: code that refers to 3 bytes of
; data, which ld01 -D can put just after the code (where ld01's padding
; of the code to 16 bytes would be)
	LOC	0
	ENTRY	ocstart
ocstart	ldaa	#1
	ldx	#ocdat
	rts
	fcb	1,2,3,4,5,6
	LOC	3
ocdat	fcb	$aa,$bb,$cc
