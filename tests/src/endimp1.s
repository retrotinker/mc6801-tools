; endimp1.s - a library member that imports __end (which the default
; script defines), and that nothing refers to
	LOC	0
	EXPORT	unused
	IMPORT	__end
unused	ldx	#__end
	rts
