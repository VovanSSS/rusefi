"""
M74.9 calibration-layer emulation with Unicorn.

Loads the stock flash at 0x08000000 + RAM at 0x20000000, disables the
flash->RAM remap (identity), and emulates the calibration lookup functions:

  FUN_08005338  address remap (identity when flag == 0)
  FUN_0800456a  scalar/array read (descriptor, index) -> 16-bit
  FUN_0800457c  1D curve interpolation (descriptor, x) -> 16-bit
  FUN_08004fe0  read 32-bit from table (group, id, index)
  FUN_0800501c  read 8-bit from table (group, id, index)
"""
import struct
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_LITTLE_ENDIAN
from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_SP, UC_ARM_REG_LR

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
FLASH_BASE = 0x08000000
RAM_BASE = 0x20000000
RAM_SIZE = 0x20000
CCM_BASE = 0x10000000
CCM_SIZE = 0x10000

REMAP_FLAG_ADDR = 0x2000E00C  # *DAT_08005374

class CalibEmu:
    def __init__(self):
        self.data = open(BIN, "rb").read()
        self.uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_LITTLE_ENDIAN)
        # map flash (4 MB -> but file is ~3.94 MB)
        self.uc.mem_map(FLASH_BASE, 0x400000)
        self.uc.mem_write(FLASH_BASE, self.data)
        self.uc.mem_map(RAM_BASE, RAM_SIZE)
        self.uc.mem_map(CCM_BASE, CCM_SIZE)
        # disable remap: write 0 to the flag byte
        self.uc.mem_write(REMAP_FLAG_ADDR, b"\x00")

    def emu(self, addr, r0=0, r1=0, r2=0, r3=0, max_insns=5000, sp=0x2001F000):
        """Emulate a Thumb function at `addr`, returning r0."""
        uc = self.uc
        uc.reg_write(UC_ARM_REG_R0, r0 & 0xffffffff)
        uc.reg_write(UC_ARM_REG_R1, r1 & 0xffffffff)
        uc.reg_write(UC_ARM_REG_R2, r2 & 0xffffffff)
        uc.reg_write(UC_ARM_REG_R3, r3 & 0xffffffff)
        uc.reg_write(UC_ARM_REG_SP, sp)
        uc.reg_write(UC_ARM_REG_LR, 0xFFFFFFFE)  # sentinel; stop on branch to this
        uc.emu_start(addr | 1, 0xFFFFFFFE, count=max_insns)  # Thumb bit
        return uc.reg_read(UC_ARM_REG_R0)

    # ---- static helpers (no emulation needed, validated against the above) ----
    def rd32(self, a):
        off = a - FLASH_BASE
        return struct.unpack("<I", self.data[off:off+4])[0]

    def rd16(self, a):
        off = a - FLASH_BASE
        return struct.unpack("<H", self.data[off:off+2])[0]

    def rd8(self, a):
        off = a - FLASH_BASE
        return self.data[off]

    def lookup_scalar(self, group, tid, idx):
        """FUN_0800456a path: descriptor=group[tid]; return 16-bit at descriptor[8]+idx*2."""
        desc = self.rd32(group + tid * 4)
        base = self.rd32(desc + 8)
        return self.rd16(base + idx * 2)

    def lookup_curve(self, group, tid, x):
        """Emulate FUN_08004978 -> FUN_0800457c for a 1D curve."""
        desc = self.rd32(group + tid * 4)
        return self.emu(0x0800457c, desc, x)


def main():
    e = CalibEmu()
    print("remap flag:", e.uc.mem_read(REMAP_FLAG_ADDR, 1).hex())
    # sanity: FUN_08005338 identity (input == output)
    r = e.emu(0x08005338, 0x08040620)
    print("FUN_08005338(0x08040620) ->", hex(r), "(expect 0x08040620)")
    r = e.emu(0x08005338, 0x08060000)
    print("FUN_08005338(0x08060000) ->", hex(r), "(expect 0x08060000)")


if __name__ == "__main__":
    main()
