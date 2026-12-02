/* keepcom.ld - KEEP(*(COMMON)) keeps the modules with common blocks,
   not every module */
SECTIONS {
 .text 0x1000 : { *(LOC0 LOC1) }
 .data : { *(LOC2 LOC3 LOC5 LOC6 LOC7 LOC8 LOC9 LOC1?) }
 .bss : { *(LOC4) KEEP(*(COMMON)) __end = .; }
}
