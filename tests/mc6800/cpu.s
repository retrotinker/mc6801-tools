; cpu.s - a CPU directive at the top chooses the MC6800 without -c (and
; with -c 6800 too; with -c 6801 or 6301 it is an error): the JSR is
; extended
	CPU	6800
	jsr	$20
