; getch.s - +1 reads standard input (getch.in, three characters), then 0
; at its end; reading +0, +2 and the unused offsets gives 0
; SIMARGS: --io 0xFF00 -e 0x1000
	INCLUDE	harness.inc

MAIN	ldx	#N_GETCH
	jsr	TBEGIN
	ldaa	IO_GETCH
	C	'a
	ldaa	IO_GETCH
	C	'b
	ldd	IO_GETCH	; 'c', then the end: 0
	CD	$6300
	ldaa	IO_GETCH	; still 0
	C	0
	jsr	TEND

	ldx	#N_READ
	jsr	TBEGIN
	ldaa	IO_PUTCH
	C	0
	ldaa	IO_EXIT
	C	0
	ldaa	IO+3
	C	0
	ldaa	IO_DEC
	C	0
	jsr	TEND
	jmp	DONE

N_GETCH	fcc	"getch"
	fcb	0
N_READ	fcc	"write-only and unused registers"
	fcb	0
