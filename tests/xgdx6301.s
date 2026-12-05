; xgdx6301.s - with -c 6301, XGDX ($18) runs, and the program stops at
; WAI (no interrupt can come), just past it
; SIMARGS: -c 6301 -e 0x1000
	ORG	$1000
	nop
	fcb	$18
	nop
	wai
