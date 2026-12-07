; waistop.s - WAI with I set, and the timer asserting only IRQ: no
; interrupt can end the wait, so the run stops at the WAI (just past it,
; as without --io), with nothing stacked
; SIMARGS: --io 0xFF00 -e 0x1000
	ORG	$1000
	lds	#$7FFF
	ldd	#10
	staa	$FF08
	stab	$FF09		; the timer runs, asserting IRQ
	sei
	wai
