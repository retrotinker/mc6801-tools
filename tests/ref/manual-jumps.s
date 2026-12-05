; jumps.s - long branches, each as short as the distance allows
        IMPORT  putc
        ENTRY   start
start   ldaa    #'A'
loop    lbsr    putc            ; imported: JSR
        inca
        cmpa    #'Z'
        lbls    loop            ; near: BLS
        lbne    done            ; far: BEQ over a JMP
        lbra    start           ; near: BRA
table   RMB     200
done    rts
