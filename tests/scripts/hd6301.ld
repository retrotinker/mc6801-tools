/* hd6301.ld - hd6301.s with location counter 5 in page zero (and
   __btext, where objdump01 -d starts) */
ENTRY(hdstart)
SECTIONS
{
    .text 0xE000 : { __btext = .; *(LOC0 LOC1) }
    .zpage 0x0080 : { *(LOC5) }
}
