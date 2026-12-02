/* fwdref.ld - a symbol used before it is assigned (the layout is
   repeated until it settles) */
SECTIONS {
 .text 0x1000 : { *(LOC0 LOC1) . = codeend; }
 .data : { *(LOC2 LOC3 LOC5 LOC6 LOC7 LOC8 LOC9 LOC1?) }
 codeend = 0x1100;
}
