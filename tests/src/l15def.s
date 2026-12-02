; l15def.s - a definition in counter 15, after 4 bytes there
	LOC	0
	EXPORT	f
f	rts
	LOC	15
	EXPORT	last
	fcb	0,0,0,0
last	fcb	$77
