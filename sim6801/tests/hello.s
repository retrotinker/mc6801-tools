; hello.s - the I/O block's character output, decimal output and exit
; port: prints HELLO and 1234, and exits with status 3
; SIMARGS: --io 0xFF00 -e 0x1000
IO	equ	$FF00
	ORG	$1000
start	lds	#$7FFF
	ldx	#msg
loop	ldaa	0,x
	beq	done
	staa	IO		; character output
	inx
	bra	loop
done	ldd	#1234
	std	IO+4		; decimal output
	ldab	#3
	stab	IO+2		; exit with status 3
msg	fcc	"HELLO"
	fcb	10,0
