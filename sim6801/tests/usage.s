; usage.s - with --io, a usage error gives exit status 2 (without it, 1)
; SIMARGS: --io 0xFF00 --no-such-option
	ORG	$1000
	nop
