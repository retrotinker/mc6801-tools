; entry.s - --entry (as -e) overrides the start address lib/fakerom.s's
; S9 record gives, and takes a $ hex number
; SIMARGS: --entry $1002 -d 0x0080-0x0081
; LINK: lib/fakerom.s -T 0xF000 -D 0x1100
	ORG	$1000
	ldaa	#$11		; skipped
	ldab	#$22
	stab	$81
	bra	*
