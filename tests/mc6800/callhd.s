; callhd.s - an MC6800 module (-c 6800) calling hdsub, in an HD6301
; module (hddef.s, -c 6301)
	IMPORT	hdsub
	ENTRY	start
start	jsr	hdsub
	bra	*
