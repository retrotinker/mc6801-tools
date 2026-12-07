; iobase.s - the I/O block elsewhere (--io 0xC010): the old place, $FF00,
; is plain memory, and -d dumps go to stderr after an exit with --io
; SIMARGS: --io 0xC010 -e 0x1000 -d 0xFF00-0xFF02
IO	equ	$C010
	ORG	$1000
	ldaa	#'*
	staa	IO
	staa	$FF00		; memory, not output
	ldaa	#10
	staa	IO
	ldd	#65535
	std	IO+4
	clrb
	std	IO+4		; 65280: A from this STD
	ldab	#$7F
	stab	IO+5		; only +5: the high byte from the last +4
	ldd	#$0509
	std	IO+2		; exits with 5 (+3 is unused)
	ldab	#6
	stab	IO+2		; not reached: the exit takes effect after the STD
