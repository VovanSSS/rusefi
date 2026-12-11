import struct
from collections import defaultdict
from pathlib import Path

from capstone import CS_ARCH_ARM, CS_MODE_LITTLE_ENDIAN, CS_MODE_THUMB, Cs
from capstone.arm import ARM_OP_MEM, ARM_REG_PC

ROOT = Path(__file__).resolve().parents[3]
IMAGE = (ROOT / "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin").read_bytes()
BASE = 0x08000000

CALLS = [
    0x080058E4,
    0x08010628,
    0x0801C2C4,
    0x08019964,
    0x08019974,
    0x0802777C,
]
RAM = [
    0x200016F5,
    0x200016F6,
    0x200016FC,
    0x20001736,
    0x20001746,
    0x2000178C,
    0x2000185E,
    0x2000185F,
    0x20001860,
    0x20001864,
    0x2000199D,
    0x200019B0,
    0x200019B1,
    0x200019CD,
]


def raw_calls():
    hits = defaultdict(list)
    for offset in range(0, len(IMAGE) - 4, 2):
        first, second = struct.unpack_from("<HH", IMAGE, offset)
        if first & 0xF800 != 0xF000 or second & 0xD000 != 0xD000:
            continue
        sign = (first >> 10) & 1
        i1 = 1 ^ ((second >> 13) & 1) ^ sign
        i2 = 1 ^ ((second >> 11) & 1) ^ sign
        immediate = ((sign << 24) | (i1 << 23) | (i2 << 22) |
                     ((first & 0x3FF) << 12) | ((second & 0x7FF) << 1))
        if sign:
            immediate -= 1 << 25
        target = BASE + offset + 4 + immediate
        if target in CALLS:
            hits[target].append(BASE + offset)
    return hits


def pointer_hits(targets):
    hits = defaultdict(list)
    for target in targets:
        needle = struct.pack("<I", target)
        offset = IMAGE.find(needle)
        while offset >= 0:
            hits[target].append(BASE + offset)
            offset = IMAGE.find(needle, offset + 1)
    return hits


def literal_loads():
    hits = defaultdict(list)
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB + CS_MODE_LITTLE_ENDIAN)
    md.detail = True
    md.skipdata = True
    for start, end in ((0x08000000, 0x08040000), (0x08080000, 0x080C0000)):
        for instruction in md.disasm(IMAGE[start - BASE:end - BASE], start):
            if not instruction.mnemonic.startswith("ldr"):
                continue
            for operand in instruction.operands:
                if operand.type != ARM_OP_MEM or operand.mem.base != ARM_REG_PC:
                    continue
                address = ((instruction.address + 4) & ~3) + operand.mem.disp
                offset = address - BASE
                if 0 <= offset <= len(IMAGE) - 4:
                    value = struct.unpack_from("<I", IMAGE, offset)[0]
                    if value in RAM:
                        hits[value].append((instruction.address, instruction.op_str))
    return hits


def main():
    calls = raw_calls()
    for target in CALLS:
        print(f"BL {target:08x}: " + " ".join(f"{x:08x}" for x in calls[target]))
        pointers = pointer_hits([target | 1])
        print(f"PTR {target | 1:08x}: " + " ".join(f"{x:08x}" for x in pointers[target | 1]))
    pointers = pointer_hits(RAM)
    loads = literal_loads()
    for target in RAM:
        print(f"RAM {target:08x} pools: " + " ".join(f"{x:08x}" for x in pointers[target]))
        print("  literal loads: " + "; ".join(f"{a:08x} {ops}" for a, ops in loads[target]))


if __name__ == "__main__":
    main()
