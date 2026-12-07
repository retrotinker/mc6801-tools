; allops6301.s - every HD6301-only instruction in every addressing mode
; ASARGS: -c 6301
;
; As for allops.s, assembled with -c 6301: the simulator (sim6801
; -c 6301 -L) and objdump01 -d must decode the same instruction at every
; address as the assembler's listing shows.  (The MC6801's own
; instructions are the same on the HD6301: allops.s checks them.)
	xgdx
	slp
	aim	#$12,$34
	aim	#$12,$34,x
	oim	#$12,$34
	oim	#$12,$34,x
	eim	#$12,$34
	eim	#$12,$34,x
	tim	#$12,$34
	tim	#$12,$34,x
