; bitrange.s - the HD6301's mask and address checks (with -c 6301)
	DPAGE	5
	IMPORT	ext
	aim	#1,$100		; not in page zero (no extended mode)
	aim	#1,data		; a label that isn't in page zero
	aim	#1,>$20		; extended forced
	aim	#1,256,x	; an offset over 255
	aim	#$100,$20	; a mask that doesn't fit in a byte
	aim	#data,$20	; a relocatable mask
	aim	#ext,$20	; an imported mask
	aim	$1,$20		; no #
	LOC	3
data	fcb	0
