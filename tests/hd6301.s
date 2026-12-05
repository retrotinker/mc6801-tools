; hd6301.s - the HD6301's own instructions and their condition codes
; SIMARGS: -c 6301 -e 0x1000 -d 0x0080-0x00B7
; ASARGS: -c 6301
;
; Assembled with -c 6301 and run on sim6801 -c 6301.  Each case sets
; the condition codes (TAP), does one AIM, OIM, EIM or TIM, and stores
; the memory operand and then the condition codes in RAM from $80 on,
; two bytes per case.  The "expect" comments give the values worked
; out from the HD6301 data sheet: AIM, OIM and EIM write the AND, OR or
; exclusive-OR of the mask and the byte; TIM only tests the AND; all
; four set N and Z from the result, clear V and leave C (and H and I)
; alone.  XGDX exchanges D and X and changes no flag; SLP ends the run.
; CC bits: 20 H, 10 I, 08 N, 04 Z, 02 V, 01 C (C0 always set).

RES     equ     $80
WORK    equ     $60             ; the direct operand

        CPU     6301
        ORG     $1000
start   lds     #$00FF
        ldx     #RES

; AIM #$3C,$F0 direct: C kept                  expect 30 C1
        ldaa    #$F0
        staa    WORK
        ldaa    #$C1
        tap
        aim     #$3C,WORK
        jsr     saved
; AIM #$F0,$0F direct: zero, V cleared         expect 00 C4
        ldaa    #$0F
        staa    WORK
        ldaa    #$C2
        tap
        aim     #$F0,WORK
        jsr     saved
; OIM #$80,$01 direct: negative                expect 81 C8
        ldaa    #$01
        staa    WORK
        ldaa    #$C0
        tap
        oim     #$80,WORK
        jsr     saved
; EIM #$FF,$FF direct: zero, V cleared, C kept expect 00 C5
        ldaa    #$FF
        staa    WORK
        ldaa    #$C3
        tap
        eim     #$FF,WORK
        jsr     saved
; TIM #$C0,$80 direct: negative, not stored    expect 80 C8
        ldaa    #$80
        staa    WORK
        ldaa    #$C2
        tap
        tim     #$C0,WORK
        jsr     saved
; TIM #$AA,$55 direct: zero, C kept            expect 55 C5
        ldaa    #$55
        staa    WORK
        ldaa    #$C1
        tap
        tim     #$AA,WORK
        jsr     saved
; AIM #$0F,,X on $AA                           expect 0A C0
        ldaa    #$AA
        staa    0,x
        ldaa    #$C0
        tap
        aim     #$0F,,x
        jsr     savei
; OIM #$00,0,X on $00: a mask of 0, zero       expect 00 C4
        clr     0,x
        ldaa    #$C0
        tap
        oim     #$00,0,x
        jsr     savei
; EIM #$FF,3,X on $5A: negative, C kept        expect A5 C9
        ldaa    #$5A
        staa    0,x
        dex
        dex
        dex
        ldaa    #$C1
        tap
        eim     #$FF,3,x
        jsr     savei3
; TIM #$40,0,X on $7F: V cleared, not stored   expect 7F C0
        ldaa    #$7F
        staa    0,x
        ldaa    #$C2
        tap
        tim     #$40,0,x
        jsr     savei
; AIM #$FF,$00 direct: H and I kept, zero      expect 00 F4
        clr     WORK
        ldaa    #$F0
        tap
        aim     #$FF,WORK
        jsr     saved

; XGDX: D=$1234, X=$ABCD, all flags set; at $B0 D, X and the flags,
; unchanged                                    expect AB CD 12 34 FF
        ldd     #$1234
        ldx     #$ABCD
        psha
        ldaa    #$FF
        tap
        pula
        xgdx
        pshb
        psha
        tpa
        staa    $B4
        pula
        pulb
        std     $B0
        stx     $B2
        slp                     ; the end: the simulator stops here

; store WORK and then the condition codes at X, and advance X
saved   tpa
        staa    1,x
        ldaa    WORK
        staa    0,x
        inx
        inx
        rts

; the condition codes after the operand at 0,X, and advance X
savei   tpa
        staa    1,x
        inx
        inx
        rts

; the same, X having been moved back 3 for an offset of 3
savei3  tpa
        inx
        inx
        inx
        staa    1,x
        inx
        inx
        rts
