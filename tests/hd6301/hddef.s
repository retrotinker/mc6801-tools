; hddef.s - ext for hd6301.s: assembled for the MC6801 (a mixed link)
; and with -c 6301 (an HD6301-only one)
	EXPORT	ext
ext	EQU	$42
	EXPORT	hdsub
hdsub	rts
