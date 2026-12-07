; load.s - several files: this program (a raw binary at $1000) and then
; lib/fakerom.s's S-records, whose S9 entry point is used (the last one
; given wins) and whose data byte replaces this program's at $1100 (later
; files are loaded over earlier ones).  With --rom $F000, writes from
; $F000 to $FFFF are ignored, even to the vectors.
; SIMARGS: --rom $F000 -d 0x0080-0x0083 -d 0x1100-0x1101 -d 0xF000-0xF001 -d 0xFFFE-0xFFFF
; LINK: lib/fakerom.s -T 0xF000 -D 0x1100
	ORG	$1000
	ldaa	#$11
	staa	$81		; the program ran, after the ROM's code ($80)
	ldaa	#$22
	staa	$F000		; ROM: ignored
	ldx	#$3344
	stx	$FFFE		; ignored too
	ldaa	$1100		; $77 from the ROM file, not this file's $99
	staa	$82
	bra	*

	ORG	$1100
	fcb	$99,$98
