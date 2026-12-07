; reset.s - --reset starts at the reset vector ($FFFE, here set by -w,
; which applies after loading) even though lib/fakerom.s's S9 record gives
; a start address: the ROM's code doesn't run, so $80 stays 0
; SIMARGS: --reset -w 0xFFFE=0x1004 -d 0x0080-0x0081
; LINK: lib/fakerom.s -T 0xF000 -D 0x1100
	ORG	$1000
	ldaa	#$11		; skipped
	staa	$81
	ldab	#$33		; the reset vector points here
	stab	$81
	bra	*
