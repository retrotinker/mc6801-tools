; m6800.s - an MC6800 program: CPX's condition codes, and the forms of
; JSR and the long branches as01 gives the MC6800
;
; Assembled with -c 6800 and run on sim6801 -c 6800.  Each CPX case sets
; the condition codes (TAP), loads X, does one CPX and stores the
; condition codes in RAM from $80 on; then a BCS and a BNE after the
; last one store $01 (taken) or $00 (as01 warns about the BCS: the
; MC6800 takes it by the C flag from before the CPX).  The "expect"
; comments give the values worked out from the MC6800 data sheet: CPX
; sets Z from the whole 16-bit comparison, but N and V from the
; subtraction of the high bytes alone, and leaves C as it was (the
; MC6801 would set all four from the 16-bit subtraction: the values in
; brackets).  Then a JSR to a subroutine (extended), an LBSR (a BSR) and
; an LBNE too far for a BNE (a BEQ over a JMP) count in B.
; CC bits: 20 H, 10 I, 08 N, 04 Z, 02 V, 01 C (C0 always set).

RES     equ     $80

        ORG     $1000
start   lds     #$00FF
; X=$1234, CPX #$1234: equal, C kept           expect C5 [C4]
        ldaa    #$C1
        tap
        ldx     #$1234
        cpx     #$1234
        tpa
        staa    RES
; X=$1200, CPX #$12FF: high bytes equal        expect C0 [C9]
        ldaa    #$C0
        tap
        ldx     #$1200
        cpx     #$12FF
        tpa
        staa    RES+1
; X=$8000, CPX #$0001: $80-$00 negative        expect C9 [C2]
        ldaa    #$C1
        tap
        ldx     #$8000
        cpx     #$0001
        tpa
        staa    RES+2
; X=$7F00, CPX #$8000: $7F-$80 overflows       expect CA [CB]
        ldaa    #$C0
        tap
        ldx     #$7F00
        cpx     #$8000
        tpa
        staa    RES+3
; X=$0001, CPX $0002 from memory, C clear      expect C0 [C9]
        ldaa    #$C0
        tap
        ldx     #$0001
        cpx     two
        tpa
        staa    RES+4
; BCS after it: not taken, though X < M       expect 00 [01]
        tap
        ldab    #1
        bcs     cs
        clrb
cs      stab    RES+5
; BNE after it (Z is reliable: taken)          expect 01
        tap
        ldab    #1
        bne     ne
        clrb
ne      stab    RES+6
; JSR, LBSR and a long LBNE: B counts to 3     expect 03
        clrb
        jsr     count
        lbsr    count
        tstb
        lbne    far
        clrb
far2    stab    RES+7
        bra     *
two     fdb     $0002
count   incb
        rts
        rmb     200
far     incb
        jmp     far2
