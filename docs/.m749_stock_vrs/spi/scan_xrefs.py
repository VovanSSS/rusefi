from pathlib import Path
import struct
from collections import defaultdict

from capstone import Cs, CS_ARCH_ARM, CS_MODE_LITTLE_ENDIAN, CS_MODE_THUMB
from capstone.arm import ARM_OP_IMM, ARM_OP_MEM, ARM_REG_PC

ROOT = Path(__file__).resolve().parents[3]
IMAGE = (ROOT / "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin").read_bytes()
BASE = 0x08000000

TARGETS = [
    0x08001420, 0x08001468, 0x080014e6, 0x080016c0, 0x080016fc,
    0x080019d0, 0x08001a9c, 0x08001f5c, 0x08002758, 0x080028fc,
    0x08002c14, 0x08002c34, 0x08002c60, 0x08002cdc,
    0x08003440, 0x080034d8, 0x0800350c, 0x080124f0, 0x080125b4,
]
LITERALS = [0x20011fb8, 0x20011f84, 0x20011f60, 0x40013000,
            0x0804ef8c, 0x0804ef94, 0x0804ef9c]


def raw_bl_scan():
    hits = defaultdict(list)
    for offset in range(0, len(IMAGE) - 4, 2):
        first, second = struct.unpack_from("<HH", IMAGE, offset)
        if first & 0xf800 != 0xf000 or second & 0xd000 != 0xd000:
            continue
        sign = (first >> 10) & 1
        i1 = 1 ^ ((second >> 13) & 1) ^ sign
        i2 = 1 ^ ((second >> 11) & 1) ^ sign
        immediate = ((sign << 24) | (i1 << 23) | (i2 << 22) |
                     ((first & 0x3ff) << 12) | ((second & 0x7ff) << 1))
        if sign:
            immediate -= 1 << 25
        target = BASE + offset + 4 + immediate
        if target in TARGETS:
            hits[target].append(BASE + offset)
    return hits


def pointer_scan():
    hits = defaultdict(list)
    for target in TARGETS + LITERALS:
        for value in ({target, target | 1} if target in TARGETS else {target}):
            needle = struct.pack("<I", value)
            offset = IMAGE.find(needle)
            while offset >= 0:
                hits[value].append(BASE + offset)
                offset = IMAGE.find(needle, offset + 1)
    return hits


def literal_load_scan():
    hits = defaultdict(list)
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB + CS_MODE_LITTLE_ENDIAN)
    md.detail = True
    md.skipdata = True
    for instruction in md.disasm(IMAGE[:0x40000], BASE):
        if not instruction.mnemonic.startswith("ldr"):
            continue
        for operand in instruction.operands:
            if operand.type != ARM_OP_MEM or operand.mem.base != ARM_REG_PC:
                continue
            address = ((instruction.address + 4) & ~3) + operand.mem.disp
            offset = address - BASE
            if 0 <= offset <= len(IMAGE) - 4:
                value = struct.unpack_from("<I", IMAGE, offset)[0]
                if value in LITERALS:
                    hits[value].append(instruction.address)
    return hits


def main():
    raw = raw_bl_scan()
    pointers = pointer_scan()
    loads = literal_load_scan()
    for target in TARGETS:
        print("BL %08x:" % target,
              " ".join("%08x" % value for value in raw[target]))
        print("PTR %08x:" % (target | 1),
              " ".join("%08x" % value for value in pointers[target | 1]))
    for target in LITERALS:
        print("LDR_LITERAL %08x:" % target,
              " ".join("%08x" % value for value in loads[target]))
        print("DATA_PTR %08x:" % target,
              " ".join("%08x" % value for value in pointers[target]))


if __name__ == "__main__":
    main()
