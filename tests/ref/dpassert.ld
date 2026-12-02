/* dpassert.ld - an ASSERT in a ONEPAGE that moves to the next page is
   checked where it ends up */
SECTIONS {
 .text 0x10F0 : { *(LOC0 LOC1) }
 .data : {
   ONEPAGE { dps = .; *(LOC2) ASSERT((dps & 0xFF) == 0, "the direct page isn't at a page's start"); }
   *(LOC3)
 }
}
