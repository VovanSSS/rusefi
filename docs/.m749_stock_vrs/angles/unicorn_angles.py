import struct
from pathlib import Path

from unicorn import UC_ARCH_ARM, UC_HOOK_CODE, UC_MODE_LITTLE_ENDIAN, UC_MODE_THUMB, Uc
from unicorn.arm_const import (
    UC_ARM_REG_LR,
    UC_ARM_REG_R0,
    UC_ARM_REG_R1,
    UC_ARM_REG_R2,
    UC_ARM_REG_R3,
    UC_ARM_REG_R6,
    UC_ARM_REG_SP,
)

ROOT = Path(__file__).resolve().parents[3]
BINARY = ROOT / "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
SP = 0x2001F000


class StockEmu:
    def __init__(self):
        self.uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_LITTLE_ENDIAN)
        self.uc.mem_map(BASE, 0x400000)
        self.uc.mem_write(BASE, BINARY.read_bytes())
        self.uc.mem_map(0x20000000, 0x20000)
        self.uc.mem_map(0x40000000, 0x30000)
        self.uc.mem_write(0x2000E00C, b"\0")
        self.uc.reg_write(UC_ARM_REG_SP, SP)
        self.uc.reg_write(UC_ARM_REG_LR, 0xFFFFFFFF)

    def write16(self, address, value):
        self.uc.mem_write(address, struct.pack("<H", value & 0xFFFF))

    def write32(self, address, value):
        self.uc.mem_write(address, struct.pack("<I", value & 0xFFFFFFFF))

    def u8(self, address):
        return self.uc.mem_read(address, 1)[0]

    def s8(self, address):
        return struct.unpack("<b", self.uc.mem_read(address, 1))[0]

    def u16(self, address):
        return struct.unpack("<H", self.uc.mem_read(address, 2))[0]

    def s16(self, address):
        return struct.unpack("<h", self.uc.mem_read(address, 2))[0]

    def run(self, start, stop, registers=(0, 0, 0, 0), stack=(), count=500000):
        self.uc.reg_write(UC_ARM_REG_SP, SP)
        self.uc.reg_write(UC_ARM_REG_LR, 0xFFFFFFFF)
        for register, value in zip((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3), registers):
            self.uc.reg_write(register, value & 0xFFFFFFFF)
        self.uc.mem_write(SP, b"\0" * 256)
        for index, (value, kind) in enumerate(stack):
            address = SP + index * 4
            if kind == "u8":
                self.uc.mem_write(address, bytes([value & 0xFF]))
            elif kind == "s16":
                self.write16(address, value)
            elif kind == "u16":
                self.write16(address, value)
            elif kind == "u32":
                self.write32(address, value)
            else:
                raise ValueError(kind)
        self.uc.emu_start(start | 1, stop, count=count)


def ignition_case(cylinder, advance, frequency=0, phase_offset=0):
    emu = StockEmu()
    emu.write16(0x20002070 + cylinder * 2, advance)
    emu.write16(0x20002080, 0)
    emu.write16(0x200020E8, phase_offset)
    emu.write32(0x40000024, 1000)
    stack = [(0, "s16"), (0, "u8")]
    emu.run(
        0x08023A94,
        0x08023D86,
        registers=(cylinder, frequency, 0, 0),
        stack=stack,
    )
    return {
        "cylinder": cylinder,
        "advance": advance,
        "frequency": frequency,
        "phase_offset": phase_offset,
        "mode": emu.u8(0x20002014),
        "position_dynamic": emu.u8(0x20002018 + cylinder),
        "position_base": emu.u8(0x2000201C + cylinder),
        "spark_angle": emu.s16(0x20001FCC + cylinder * 2),
        "base_angle": emu.s16(0x20001FD4 + cylinder * 2),
    }


def injection_stack():
    stack = [(0, "u32")] * 13
    stack[2] = (2, "u8")
    stack[3] = (1, "u32")
    stack[8] = (4, "u8")
    stack[9] = (1, "u8")
    return stack


def injection_case(cylinder):
    emu = StockEmu()
    previous = (cylinder - 1) % 4
    emu.uc.mem_write(0x2000217C, bytes([previous]))
    emu.uc.mem_write(0x2000217D, bytes([previous]))
    emu.write16(0x20002170 + cylinder * 2, 84 * 32)
    emu.run(0x080250D0, 0x08025618, stack=injection_stack())
    return {
        "cylinder": cylinder,
        "previous_selector": previous,
        "position": emu.s8(0x20002184 + cylinder),
        "phase_x32": emu.s16(0x20002170 + cylinder * 2),
    }


def injection_ramp():
    emu = StockEmu()
    positions = []
    for _ in range(180):
        emu.uc.mem_write(0x2000217D, bytes(emu.uc.mem_read(0x2000217C, 1)))
        emu.run(0x080250D0, 0x08025618, stack=injection_stack())
        positions.append([emu.s8(0x20002184 + cylinder) for cylinder in range(4)])
    return positions[:8], positions[-4:]


def gap_case(previous, current):
    emu = StockEmu()
    emu.uc.mem_write(0x20001A7A, b"\0")
    emu.write16(0x20001A24, previous)
    emu.write16(0x200019C0, current)
    result = {}

    def hook(uc, address, size, user_data):
        if address == 0x0801CDCC:
            result["q_minus_32_u8"] = uc.reg_read(UC_ARM_REG_R3) & 0xFF
        if address in (0x0801CDD2, 0x0801CB04):
            result["accepted"] = address == 0x0801CDD2
            result["stop"] = address
            uc.emu_stop()

    emu.uc.hook_add(UC_HOOK_CODE, hook)
    emu.uc.reg_write(UC_ARM_REG_SP, SP)
    emu.uc.emu_start(0x0801CDB3, 0, count=1000)
    return previous, current, result


def sync_assignment_cases():
    emu = StockEmu()
    emu.uc.mem_write(0x200019B0, b"\1")
    output = []
    for _ in range(2):
        emu.uc.reg_write(UC_ARM_REG_R1, 1)
        emu.uc.reg_write(UC_ARM_REG_R6, 0)
        emu.uc.reg_write(UC_ARM_REG_SP, SP)
        emu.uc.emu_start(0x0801CB39, 0x0801CB6C, count=100)
        output.append((emu.u8(0x200019CD), emu.u8(0x200019B0)))
    return output


def cam_match_case(position):
    emu = StockEmu()
    emu.write32(SP + 32, position)
    emu.uc.mem_write(0x20001746, b"\0")
    emu.uc.mem_write(0x20001736, b"\0")
    emu.uc.mem_write(0x200016F6, b"\xff")
    emu.uc.reg_write(UC_ARM_REG_SP, SP)
    emu.uc.emu_start(0x0801DA43, 0x0801DD34, count=10000)
    return position, emu.u8(0x200016F6), emu.u8(0x20001736)


def main():
    print("GAP: 0x0801cdb2; previous/current, q=uint8(previous*128/current)")
    for previous, current in ((100, 300), (300, 100), (100, 400), (100, 401), (1000, 2510), (1000, 2500), (1000, 2450)):
        print(gap_case(previous, current))
    print("SYNC ASSIGNMENT: initial RAM[0x200019b0]=1, R6=0, R1=1; two calls")
    print(sync_assignment_cases())
    print("CAM MATCH: position, selected half RAM[0x200016f6], valid RAM[0x20001736]")
    for position in (11, 21, 22, 61, 71, 81, 82):
        print(cam_match_case(position))
    print("IGNITION: direct execution 0x08023a94..0x08023d86, stock CAL 0x7b2")
    for cylinder in range(4):
        print(ignition_case(cylinder, 0))
    for advance in (1, 8, 9, 80, 480, 600, 1919):
        print(ignition_case(0, advance))
    print(ignition_case(0, 0, frequency=30000, phase_offset=375))
    print("INJECTION: direct execution 0x080250d0..0x08025618, 0x4ac[0]=84")
    for cylinder in range(4):
        print(injection_case(cylinder))
    print("INJECTION RAMP: first eight calls, then calls 177..180")
    print(injection_ramp())


if __name__ == "__main__":
    main()
