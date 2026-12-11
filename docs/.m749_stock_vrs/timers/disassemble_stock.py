#!/opt/homebrew/bin/python3.14
import struct
from pathlib import Path

from capstone import CS_ARCH_ARM, CS_MODE_LITTLE_ENDIAN, CS_MODE_THUMB, CS_OP_MEM, Cs
from capstone.arm_const import ARM_REG_PC

ROOT = Path(__file__).resolve().parents[3]
IMAGE = ROOT / "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
RANGES = [
    (0x08005AA8, 0x08005B08, "capture mode / polarity / TIM2 CC1 disable"),
    (0x08005B08, 0x08005C00, "capture state reset"),
    (0x08005C00, 0x08005CB4, "capture start"),
    (0x08005CB4, 0x08005E54, "capture getters and setters"),
    (0x08005E58, 0x08005E64, "callback registration"),
    (0x08005E64, 0x08005EEC, "decoder input snapshot and source selection"),
    (0x08005EEC, 0x08005FEE, "TIM2 CC1 capture handler"),
    (0x08006028, 0x0800634C, "TIM8 CC1 filter"),
    (0x0800634C, 0x08006430, "TIM8 CC2 handler"),
    (0x08006468, 0x0800648E, "TIM2 CC1 IRQ gate"),
    (0x08006490, 0x080064C4, "TIM8 CC IRQ dispatcher"),
    (0x080107BC, 0x08010834, "GPIO AF setup"),
    (0x0801093C, 0x080109C4, "generic timer base setup"),
    (0x080109C4, 0x08010B2C, "timer and input-capture setup"),
    (0x08010C3C, 0x08010D60, "capture channel enable"),
    (0x08010D60, 0x08010E08, "capture channel disable"),
    (0x08010E08, 0x08010E80, "capture polarity and IRQ selection"),
    (0x08010F0A, 0x08010F16, "IRQ28 wrapper"),
    (0x08019964, 0x08019974, "capture callback"),
    (0x08019974, 0x08019A2E, "alternate capture init"),
    (0x0802777C, 0x08027796, "callback table entry 2 decoder wrapper"),
    (0x0801C2C4, 0x0801C550, "decoder entry and filter threshold calculation"),
    (0x0801D65C, 0x0801D688, "decoder capture mode and timeout setup"),
    (0x0808857C, 0x0808863E, "stock capture init with callback index"),
    (0x080954DE, 0x080954E4, "stock callback index 2 call site"),
]


def main():
    image = IMAGE.read_bytes()
    md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_LITTLE_ENDIAN)
    md.detail = True
    lines = []
    for start, end, name in RANGES:
        lines.append(f"\n=== {start:08x}..{end:08x} {name} ===")
        for instruction in md.disasm(image[start - BASE:end - BASE], start):
            comment = ""
            operands = instruction.operands
            if instruction.mnemonic == "ldr" and len(operands) == 2:
                memory = operands[1]
                if memory.type == CS_OP_MEM and memory.mem.base == ARM_REG_PC:
                    address = ((instruction.address + 4) & ~3) + memory.mem.disp
                    value = struct.unpack_from("<I", image, address - BASE)[0]
                    comment = f" ; literal [{address:08x}]={value:08x}"
            lines.append(f"{instruction.address:08x}: {instruction.mnemonic:8} {instruction.op_str}{comment}".rstrip())
    output = Path(__file__).with_name("disassembly.txt")
    output.write_text("\n".join(lines) + "\n")
    print(f"wrote {len(lines)} lines to {output}")


if __name__ == "__main__":
    main()
