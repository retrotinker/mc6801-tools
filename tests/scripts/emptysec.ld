/* emptysec.ld - an empty section in a region far above (no input matches
   it) mustn't stretch the a.out's text to it */
MEMORY { VEC : ORIGIN = 0xFFF0, LENGTH = 16
         RAM : ORIGIN = 0x2000, LENGTH = 0x1000 }
SECTIONS {
 .text 0x1000 : { *(LOC0 LOC1) }
 .vectors : { KEEP(nothere.o(LOC0)) } > VEC
 .data : { *(LOC2 LOC3 LOC5 LOC6 LOC7 LOC8 LOC9 LOC1?) } > RAM
 .bss : { *(LOC4) *(COMMON) } > RAM
}
