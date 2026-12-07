; trace.s - the -t trace: each instruction with the registers and the
; cycles run before it (CYC=), and an interrupt taken ("---- IRQ"); the
; IRQ's 12 cycles show between the STAA that asserts it and the
; handler's first instruction
; SIMARGS: --io 0xFF00 -e 0x1000 -t
	ORG	$1000
	lds	#$7FFF
	ldx	#irq
	stx	$FFF8
	cli
	ldaa	#1
	staa	$FF06		; IRQ
	ldab	#0
	stab	$FF02
irq	ldaa	#1
	staa	$FF07
	rti
