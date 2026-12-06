; count.s - a loop for the MC6800, and the warning about CPX
        CPU     6800
        IMPORT  putc
        ENTRY   start
start   ldx     #0
loop    inx
        cpx     #1000
        bne     loop            ; Z is right after CPX
        cpx     limit
        blo     loop            ; C isn't: a warning
        ldaa    #'*'
        lbsr    putc            ; imported: JSR extended
        rts
limit   fdb     2000
