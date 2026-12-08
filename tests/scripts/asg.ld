ENTRY(start)
SECTIONS {
    .text 0x1000 : { *(LOC0) *(LOC1) }
    .data : { *(LOC2) *(LOC3) }
    value = 0x4000;
}
