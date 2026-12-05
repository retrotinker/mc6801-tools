; longbr.s - the long branches (LBRA, LBSR, LBcc), run in both forms
; SIMARGS: -e 0x1000 -d 0x0080-0x00C3
;
; Each LBcc is tried four times, with the condition codes set by TAP:
; with a near target (assembled as Bcc) taken and not taken, then with
; a far one (assembled as the opposite branch over a JMP) taken and not
; taken. The far targets are past a 256-byte gap and come back with
; LBRA, which is a JMP there. $01 (taken) or $00 (not taken) is stored
; from $80 on, one byte per try; then LBRA and LBSR, near and far, each
; store $01 if they got there. The listing (as01 -l) shows which form
; each instruction took.

        ORG     $1000
start   lds     #$00FF
        ldx     #$80
;
; LBHI: CC=$00 takes it, CC=$01 doesn't
;   expect 0080: 01 00 01 00
        clrb
        ldaa    #$00
        tap
        lbhi    t1
        bra     s1
t1      incb
s1      stab    0,x
        inx
        clrb
        ldaa    #$01
        tap
        lbhi    t2
        bra     s2
t2      incb
s2      stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbhi    f3
s3      stab    0,x
        inx
        clrb
        ldaa    #$01
        tap
        lbhi    f4
s4      stab    0,x
        inx
;
; LBLS: CC=$04 takes it, CC=$00 doesn't
;   expect 0084: 01 00 01 00
        clrb
        ldaa    #$04
        tap
        lbls    t5
        bra     s5
t5      incb
s5      stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbls    t6
        bra     s6
t6      incb
s6      stab    0,x
        inx
        clrb
        ldaa    #$04
        tap
        lbls    f7
s7      stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbls    f8
s8      stab    0,x
        inx
;
; LBCC: CC=$00 takes it, CC=$01 doesn't
;   expect 0088: 01 00 01 00
        clrb
        ldaa    #$00
        tap
        lbcc    t9
        bra     s9
t9      incb
s9      stab    0,x
        inx
        clrb
        ldaa    #$01
        tap
        lbcc    t10
        bra     s10
t10     incb
s10     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbcc    f11
s11     stab    0,x
        inx
        clrb
        ldaa    #$01
        tap
        lbcc    f12
s12     stab    0,x
        inx
;
; LBHS: CC=$00 takes it, CC=$01 doesn't
;   expect 008C: 01 00 01 00
        clrb
        ldaa    #$00
        tap
        lbhs    t13
        bra     s13
t13     incb
s13     stab    0,x
        inx
        clrb
        ldaa    #$01
        tap
        lbhs    t14
        bra     s14
t14     incb
s14     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbhs    f15
s15     stab    0,x
        inx
        clrb
        ldaa    #$01
        tap
        lbhs    f16
s16     stab    0,x
        inx
;
; LBCS: CC=$01 takes it, CC=$00 doesn't
;   expect 0090: 01 00 01 00
        clrb
        ldaa    #$01
        tap
        lbcs    t17
        bra     s17
t17     incb
s17     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbcs    t18
        bra     s18
t18     incb
s18     stab    0,x
        inx
        clrb
        ldaa    #$01
        tap
        lbcs    f19
s19     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbcs    f20
s20     stab    0,x
        inx
;
; LBLO: CC=$01 takes it, CC=$00 doesn't
;   expect 0094: 01 00 01 00
        clrb
        ldaa    #$01
        tap
        lblo    t21
        bra     s21
t21     incb
s21     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lblo    t22
        bra     s22
t22     incb
s22     stab    0,x
        inx
        clrb
        ldaa    #$01
        tap
        lblo    f23
s23     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lblo    f24
s24     stab    0,x
        inx
;
; LBNE: CC=$00 takes it, CC=$04 doesn't
;   expect 0098: 01 00 01 00
        clrb
        ldaa    #$00
        tap
        lbne    t25
        bra     s25
t25     incb
s25     stab    0,x
        inx
        clrb
        ldaa    #$04
        tap
        lbne    t26
        bra     s26
t26     incb
s26     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbne    f27
s27     stab    0,x
        inx
        clrb
        ldaa    #$04
        tap
        lbne    f28
s28     stab    0,x
        inx
;
; LBEQ: CC=$04 takes it, CC=$00 doesn't
;   expect 009C: 01 00 01 00
        clrb
        ldaa    #$04
        tap
        lbeq    t29
        bra     s29
t29     incb
s29     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbeq    t30
        bra     s30
t30     incb
s30     stab    0,x
        inx
        clrb
        ldaa    #$04
        tap
        lbeq    f31
s31     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbeq    f32
s32     stab    0,x
        inx
;
; LBVC: CC=$00 takes it, CC=$02 doesn't
;   expect 00A0: 01 00 01 00
        clrb
        ldaa    #$00
        tap
        lbvc    t33
        bra     s33
t33     incb
s33     stab    0,x
        inx
        clrb
        ldaa    #$02
        tap
        lbvc    t34
        bra     s34
t34     incb
s34     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbvc    f35
s35     stab    0,x
        inx
        clrb
        ldaa    #$02
        tap
        lbvc    f36
s36     stab    0,x
        inx
;
; LBVS: CC=$02 takes it, CC=$00 doesn't
;   expect 00A4: 01 00 01 00
        clrb
        ldaa    #$02
        tap
        lbvs    t37
        bra     s37
t37     incb
s37     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbvs    t38
        bra     s38
t38     incb
s38     stab    0,x
        inx
        clrb
        ldaa    #$02
        tap
        lbvs    f39
s39     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbvs    f40
s40     stab    0,x
        inx
;
; LBPL: CC=$00 takes it, CC=$08 doesn't
;   expect 00A8: 01 00 01 00
        clrb
        ldaa    #$00
        tap
        lbpl    t41
        bra     s41
t41     incb
s41     stab    0,x
        inx
        clrb
        ldaa    #$08
        tap
        lbpl    t42
        bra     s42
t42     incb
s42     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbpl    f43
s43     stab    0,x
        inx
        clrb
        ldaa    #$08
        tap
        lbpl    f44
s44     stab    0,x
        inx
;
; LBMI: CC=$08 takes it, CC=$00 doesn't
;   expect 00AC: 01 00 01 00
        clrb
        ldaa    #$08
        tap
        lbmi    t45
        bra     s45
t45     incb
s45     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbmi    t46
        bra     s46
t46     incb
s46     stab    0,x
        inx
        clrb
        ldaa    #$08
        tap
        lbmi    f47
s47     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lbmi    f48
s48     stab    0,x
        inx
;
; LBGE: CC=$0A takes it, CC=$08 doesn't
;   expect 00B0: 01 00 01 00
        clrb
        ldaa    #$0A
        tap
        lbge    t49
        bra     s49
t49     incb
s49     stab    0,x
        inx
        clrb
        ldaa    #$08
        tap
        lbge    t50
        bra     s50
t50     incb
s50     stab    0,x
        inx
        clrb
        ldaa    #$0A
        tap
        lbge    f51
s51     stab    0,x
        inx
        clrb
        ldaa    #$08
        tap
        lbge    f52
s52     stab    0,x
        inx
;
; LBLT: CC=$02 takes it, CC=$00 doesn't
;   expect 00B4: 01 00 01 00
        clrb
        ldaa    #$02
        tap
        lblt    t53
        bra     s53
t53     incb
s53     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lblt    t54
        bra     s54
t54     incb
s54     stab    0,x
        inx
        clrb
        ldaa    #$02
        tap
        lblt    f55
s55     stab    0,x
        inx
        clrb
        ldaa    #$00
        tap
        lblt    f56
s56     stab    0,x
        inx
;
; LBGT: CC=$0A takes it, CC=$0E doesn't
;   expect 00B8: 01 00 01 00
        clrb
        ldaa    #$0A
        tap
        lbgt    t57
        bra     s57
t57     incb
s57     stab    0,x
        inx
        clrb
        ldaa    #$0E
        tap
        lbgt    t58
        bra     s58
t58     incb
s58     stab    0,x
        inx
        clrb
        ldaa    #$0A
        tap
        lbgt    f59
s59     stab    0,x
        inx
        clrb
        ldaa    #$0E
        tap
        lbgt    f60
s60     stab    0,x
        inx
;
; LBLE: CC=$08 takes it, CC=$0A doesn't
;   expect 00BC: 01 00 01 00
        clrb
        ldaa    #$08
        tap
        lble    t61
        bra     s61
t61     incb
s61     stab    0,x
        inx
        clrb
        ldaa    #$0A
        tap
        lble    t62
        bra     s62
t62     incb
s62     stab    0,x
        inx
        clrb
        ldaa    #$08
        tap
        lble    f63
s63     stab    0,x
        inx
        clrb
        ldaa    #$0A
        tap
        lble    f64
s64     stab    0,x
        inx
;
; LBRA and LBSR, near (BRA, BSR) and far (JMP, JSR)
;   expect 00C0: 01 01 01 01
        clrb
        lbra    nbra
        bra     sbra
nbra    incb
sbra    stab    0,x
        inx
        clrb
        lbra    fbra
rbra    stab    0,x
        inx
        clrb
        lbsr    nsub
        stab    0,x
        inx
        clrb
        lbsr    fsub
        stab    0,x
        inx
done    bra     done
nsub    incb
        rts
;
; the far targets
        RMB     256
f3      incb
        lbra    s3
f4      incb
        lbra    s4
f7      incb
        lbra    s7
f8      incb
        lbra    s8
f11     incb
        lbra    s11
f12     incb
        lbra    s12
f15     incb
        lbra    s15
f16     incb
        lbra    s16
f19     incb
        lbra    s19
f20     incb
        lbra    s20
f23     incb
        lbra    s23
f24     incb
        lbra    s24
f27     incb
        lbra    s27
f28     incb
        lbra    s28
f31     incb
        lbra    s31
f32     incb
        lbra    s32
f35     incb
        lbra    s35
f36     incb
        lbra    s36
f39     incb
        lbra    s39
f40     incb
        lbra    s40
f43     incb
        lbra    s43
f44     incb
        lbra    s44
f47     incb
        lbra    s47
f48     incb
        lbra    s48
f51     incb
        lbra    s51
f52     incb
        lbra    s52
f55     incb
        lbra    s55
f56     incb
        lbra    s56
f59     incb
        lbra    s59
f60     incb
        lbra    s60
f63     incb
        lbra    s63
f64     incb
        lbra    s64
fbra    incb
        lbra    rbra
fsub    incb
        rts
