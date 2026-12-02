/* fillend.ld - fill at the end of the data is data (written, and
   counted in the a.out's data) */
SECTIONS {
 .text 0x1000 : { *(LOC0 LOC1) }
 .data : { *(LOC3) . = . + 8; } = 0xEE
 .bss : { *(LOC4) *(COMMON) }
}
