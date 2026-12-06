#!/usr/bin/env python3
"""Generate the instruction set table for the user's manual.

Reads the mnemonic list from as/keywords.c, assembles each instruction in
every addressing mode with as01, and takes the opcodes from the listing, so
the table always matches what the assembler really emits.  The HD6301's
own instructions (routines BITOP and HINHER in the table) are assembled
with -c 6301, the mask instructions with a mask before the address; the
MC6801's additions (marked M01 in the table) are marked as not on the
MC6800.

usage: gen-opcodes.py <keywords.c> <as01> > opcodes.md
"""

import os
import re
import subprocess
import sys
import tempfile

DESCRIPTIONS = {
    "ABA": "Add B to A",
    "ABX": "Add B to X (unsigned)",
    "ADCA": "Add with carry to A",
    "ADCB": "Add with carry to B",
    "ADDA": "Add to A",
    "ADDB": "Add to B",
    "ADDD": "Add to D",
    "AIM": "AND mask into memory (HD6301)",
    "ANDA": "AND into A",
    "ANDB": "AND into B",
    "ASL": "Arithmetic shift left memory",
    "ASLA": "Arithmetic shift left A",
    "ASLB": "Arithmetic shift left B",
    "ASLD": "Arithmetic shift left D",
    "ASR": "Arithmetic shift right memory",
    "ASRA": "Arithmetic shift right A",
    "ASRB": "Arithmetic shift right B",
    "BCC": "Branch if carry clear",
    "BCS": "Branch if carry set",
    "BEQ": "Branch if equal",
    "BGE": "Branch if greater or equal (signed)",
    "BGT": "Branch if greater (signed)",
    "BHI": "Branch if higher (unsigned)",
    "BHS": "Branch if higher or same (= BCC)",
    "BITA": "Bit test A",
    "BITB": "Bit test B",
    "BLE": "Branch if less or equal (signed)",
    "BLO": "Branch if lower (= BCS)",
    "BLS": "Branch if lower or same (unsigned)",
    "BLT": "Branch if less (signed)",
    "BMI": "Branch if minus",
    "BNE": "Branch if not equal",
    "BPL": "Branch if plus",
    "BRA": "Branch always",
    "BRN": "Branch never",
    "BSR": "Branch to subroutine",
    "BVC": "Branch if overflow clear",
    "BVS": "Branch if overflow set",
    "CBA": "Compare B with A",
    "CLC": "Clear carry",
    "CLI": "Clear interrupt mask",
    "CLR": "Clear memory",
    "CLRA": "Clear A",
    "CLRB": "Clear B",
    "CLV": "Clear overflow",
    "CMPA": "Compare A",
    "CMPB": "Compare B",
    "CMPX": "Compare X (= CPX)",
    "COM": "Complement memory",
    "COMA": "Complement A",
    "COMB": "Complement B",
    "CPX": "Compare X",
    "DAA": "Decimal adjust A",
    "DEC": "Decrement memory",
    "DECA": "Decrement A",
    "DECB": "Decrement B",
    "DES": "Decrement stack pointer",
    "DEX": "Decrement X",
    "EIM": "Exclusive OR mask into memory (HD6301)",
    "EORA": "Exclusive OR into A",
    "EORB": "Exclusive OR into B",
    "INC": "Increment memory",
    "INCA": "Increment A",
    "INCB": "Increment B",
    "INS": "Increment stack pointer",
    "INX": "Increment X",
    "JMP": "Jump",
    "JSR": "Jump to subroutine",
    "LDAA": "Load A",
    "LDAB": "Load B",
    "LDD": "Load D",
    "LDS": "Load stack pointer",
    "LDX": "Load X",
    "LSL": "Logical shift left memory (= ASL)",
    "LSLA": "Logical shift left A (= ASLA)",
    "LSLB": "Logical shift left B (= ASLB)",
    "LSLD": "Logical shift left D (= ASLD)",
    "LSR": "Logical shift right memory",
    "LSRA": "Logical shift right A",
    "LSRB": "Logical shift right B",
    "LSRD": "Logical shift right D",
    "MUL": "Multiply A by B into D (unsigned)",
    "NEG": "Negate memory",
    "NEGA": "Negate A",
    "NEGB": "Negate B",
    "NOP": "No operation",
    "OIM": "OR mask into memory (HD6301)",
    "ORAA": "OR into A",
    "ORAB": "OR into B",
    "PSHA": "Push A",
    "PSHB": "Push B",
    "PSHX": "Push X",
    "PULA": "Pull A",
    "PULB": "Pull B",
    "PULX": "Pull X",
    "ROL": "Rotate left memory",
    "ROLA": "Rotate left A",
    "ROLB": "Rotate left B",
    "ROR": "Rotate right memory",
    "RORA": "Rotate right A",
    "RORB": "Rotate right B",
    "RTI": "Return from interrupt",
    "RTS": "Return from subroutine",
    "SBA": "Subtract B from A",
    "SBCA": "Subtract with carry from A",
    "SBCB": "Subtract with carry from B",
    "SEC": "Set carry",
    "SEI": "Set interrupt mask",
    "SEV": "Set overflow",
    "SLP": "Sleep until an interrupt (HD6301)",
    "STAA": "Store A",
    "STAB": "Store B",
    "STD": "Store D",
    "STS": "Store stack pointer",
    "STX": "Store X",
    "SUBA": "Subtract from A",
    "SUBB": "Subtract from B",
    "SUBD": "Subtract from D",
    "SWI": "Software interrupt",
    "TAB": "Transfer A to B",
    "TAP": "Transfer A to condition codes",
    "TBA": "Transfer B to A",
    "TIM": "Test memory with a mask (HD6301)",
    "TPA": "Transfer condition codes to A",
    "TST": "Test memory",
    "TSTA": "Test A",
    "TSTB": "Test B",
    "TSX": "Transfer stack pointer + 1 to X",
    "TXS": "Transfer X - 1 to stack pointer",
    "WAI": "Wait for interrupt",
    "XGDX": "Exchange D and X (HD6301)",
}

# addressing mode -> operand used to try it
MODES = [
    ("INH", ""),
    ("IMM", "#1"),
    ("DIR", "<$80"),
    ("IDX", "0,x"),
    ("EXT", ">$1234"),
    ("REL", "*"),
]

# the HD6301's mask instructions: the mask, then a direct address or an
# indexed offset
BITOP_OPERANDS = {"DIR": "#1,$80", "IDX": "#1,0,x"}

# the keywords.c routines of the HD6301's own instructions
HD6301_ROUTINES = ("BITOP", "HINHER")

# (an HD6301 mask follows the opcode as a postbyte)
LISTING_LINE = re.compile(r"^\d{5} [0-9A-F]{4}\s+([0-9A-F]{2})(?:[0-9A-F]{2})?\s")


def mnemonics(keywords_c):
    """Return the hardware mnemonics from the ops[] table, with their
    routines and whether the MC6801 added them (M01)."""
    text = open(keywords_c).read()
    text = text[text.index("/* hardware ops."):]
    for m in re.finditer(
            r"\d+,((?:\s*'[A-Z0-9]',)+)\s*(M01\s*\|\s*)?([A-Z]+),", text):
        yield ("".join(re.findall(r"'(.)'", m.group(1))), m.group(3),
               m.group(2) is not None)


def opcode(as01, workdir, mnemonic, operand, options):
    """Assemble one instruction; return its opcode, or None if illegal."""
    src = os.path.join(workdir, "t.s")
    lst = os.path.join(workdir, "t.lst")
    with open(src, "w") as f:
        f.write("\t%s\t%s\n" % (mnemonic.lower(), operand))
    subprocess.run([as01] + options + [src, "-l", lst],
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    lines = open(lst).read().splitlines()
    if any(line.startswith("*****") for line in lines):
        return None
    for line in lines:
        m = LISTING_LINE.match(line)
        if m:
            return m.group(1)
    return None


def main():
    keywords_c, as01 = sys.argv[1], os.path.abspath(sys.argv[2])
    # the long branches (LONG) are not instructions of their own: each
    # is assembled as a branch, a jump or both
    routines = {}
    added = set()
    for name, routine, m01 in mnemonics(keywords_c):
        if routine != "LONG":
            routines[name] = routine
            if m01:
                added.add(name)
    names = sorted(routines)
    rows = []
    with tempfile.TemporaryDirectory() as workdir:
        for name in names:
            options = []
            if routines[name] in HD6301_ROUTINES:
                options = ["-c", "6301"]
            codes = []
            for mode, operand in MODES:
                if routines[name] == "BITOP":
                    operand = BITOP_OPERANDS.get(mode)
                    if operand is None:
                        codes.append(None)
                        continue
                code = opcode(as01, workdir, name, operand, options)
                codes.append(code)
            # "*" is also a valid extended address, so it only means
            # relative for instructions with no memory modes
            if any(codes[1:5]):
                codes[5] = None
            rows.append((name, codes))

    print("| Mnemonic | INH | IMM | DIR | IDX | EXT | REL | Operation |")
    print("|:---------|:---:|:---:|:---:|:---:|:---:|:---:|:----------|")
    for name, codes in rows:
        cells = ["%s" % c if c else "" for c in codes]
        description = DESCRIPTIONS.get(name, "")
        if name in added:
            description += " (not MC6800)"
        elif name == "JSR":
            cells[2] += "*"     # direct: not on the MC6800
        print("| **%s** | %s | %s |" % (name, " | ".join(cells),
                                         description))


if __name__ == "__main__":
    main()
