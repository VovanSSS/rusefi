import sys
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_SP

from unicorn_angles import SP, StockEmu, cam_match_case, sync_assignment_cases

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "decoder"))
from decoder_scenarios import Stream


def pb9_case(high):
    emu = StockEmu()
    emu.write32(0x40020410, 0x200 if high else 0)
    emu.write32(0x2000E245, 1)
    emu.uc.mem_write(0x200002C4, b"\1")
    calls = []

    def hook(uc, address, size, user_data):
        if address == 0x08010628:
            calls.append((uc.reg_read(UC_ARM_REG_R0), uc.reg_read(UC_ARM_REG_R1)))

    emu.uc.hook_add(UC_HOOK_CODE, hook)
    emu.uc.reg_write(UC_ARM_REG_R0, 0)
    emu.uc.reg_write(UC_ARM_REG_SP, SP)
    emu.uc.emu_start(0x080058E5, 0x08005906, count=10000)
    sample = emu.u8(SP - 9)
    return {"gpio_high": high, "reader_args": calls, "sample": sample}


def full_decoder_sync_sample(high):
    stream = Stream()
    machine = stream.machine
    machine.uc.mem_write(0x2000E245, b"\1")
    machine.uc.mem_write(0x200002C4, b"\1")
    machine.write_watch = {0x20001860, 0x20001864, 0x200019B0, 0x200019CD}
    writes = []
    for index in range(61):
        machine.uc.mem_write(0x40020410, (0x200 if high and index == 60 else 0).to_bytes(4, "little"))
        event = stream.emit(source=(index % 60) >= 58)
        writes.extend(
            write for write in event["writes"]
            if write["address"] in (0x20001860, 0x20001864)
            or index == 60 and write["address"] in (0x200019B0, 0x200019CD)
        )
    return {
        "high_at_sync": high,
        "sample": machine.uc.mem_read(0x20001864, 1)[0],
        "pattern_valid": machine.uc.mem_read(0x20001860, 1)[0],
        "half": machine.uc.mem_read(0x200019B0, 1)[0],
        "position": machine.uc.mem_read(0x200019CD, 1)[0],
        "writes": writes,
    }


def main():
    for high in (False, True):
        print("PB9", pb9_case(high))
    print("SYNC", sync_assignment_cases())
    for position in (11, 21, 22, 61, 71, 81, 82):
        print("CAM", cam_match_case(position))
    for high in (False, True):
        print("FULL_DECODER", full_decoder_sync_sample(high))


if __name__ == "__main__":
    main()
