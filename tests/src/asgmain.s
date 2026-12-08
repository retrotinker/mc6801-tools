; asgmain.s - imports a symbol that asg.ld (or -A) assigns, which
; asgdef.s also defines
	ENTRY	start
	.TEXT
	EXPORT	start
	IMPORT	value
start	LDX	#value
	RTS
