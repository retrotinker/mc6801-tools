; asgmain2.s - also imports another symbol of asgdef.s, which links it:
; its definition of value, beside the script's, is then an error
	ENTRY	start
	.TEXT
	EXPORT	start
	IMPORT	value, other
start	LDX	#value
	LDX	#other
	RTS
