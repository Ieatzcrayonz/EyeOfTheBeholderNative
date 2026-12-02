"""Linear 68000 disassembly: python dis68k.py <file> <start> <len> [base]"""
import sys
from capstone import Cs, CS_ARCH_M68K, CS_MODE_BIG_ENDIAN, CS_MODE_M68K_000, CS_MODE_M68K_040
d = open(sys.argv[1], 'rb').read()
start = int(sys.argv[2], 0); ln = int(sys.argv[3], 0)
base = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0
code = d[start:start + ln]
md = Cs(CS_ARCH_M68K, CS_MODE_BIG_ENDIAN | (CS_MODE_M68K_040 if len(sys.argv)>5 else CS_MODE_M68K_000))
off = 0
while off < len(code):
    got = False
    for i in md.disasm(code[off:], base + off):
        print("%06x: %-20s %s %s" % (i.address, i.bytes.hex(), i.mnemonic, i.op_str))
        off = i.address - base + i.size; got = True
    if not got:
        print("%06x: dc.w %s" % (base + off, code[off:off + 2].hex())); off += 2
