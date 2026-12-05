; fakerom.s - a stand-in ROM, linked by ld01 (code at -T, data at -D) and
; loaded after a test's program: its S9 record makes it the entry point.
; It marks $80, then enters the program at $1000.  Its data byte lands on
; the program's own byte at $1100, which it replaces (loaded later).
	ENTRY	reset
reset	ldaa	#$5A
	staa	$80
	jmp	$1000

	.data
	fcb	$77
