; bits.s - set, clear and test bits with the HD6301's instructions
        CPU     6301
PORT1   equ     $02
        DPAGE   5
        LOC     5
flags   RMB     1               ; page-zero variables
        LOC     0
        ENTRY   start
start   oim     #$80,PORT1      ; set bit 7 of port 1
        aim     #$FE,flags      ; clear bit 0
        tim     #$01,4,x        ; test bit 0 of the byte at 4,X
        bne     start
        xgdx                    ; exchange D and X
        rts
