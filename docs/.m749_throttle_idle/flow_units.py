"""
Determines the units of the inverse throttle-flow characteristic and the
reference (normalizing) mass flow, by emulating the calibration layer with
Unicorn and cross-checking against physical anchors.

Key objects:
  inverse characteristic (flow -> position): desc 0x080407C8, axis 0x08060508, data 0x080407E0
  direct   characteristic (position -> flow): desc 0x08040604, axis 0x08060424, data 0x08040620
"""
import struct
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_LITTLE_ENDIAN
from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_SP, UC_ARM_REG_LR

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
FLASH_BASE = 0x08000000
RAM_BASE = 0x20000000
REMAP_FLAG_ADDR = 0x2000E00C

INV_AXIS = 0x08060508   # flow axis (44..972)
INV_DATA = 0x080407E0   # position data (Q16)
DIR_AXIS = 0x08060424   # position axis (Q16)
DIR_DATA = 0x08040620   # flow data (Q16)
N = 17


def rdu16(data, a):
    off = a - FLASH_BASE
    return struct.unpack("<H", data[off:off+2])[0]


def rds16(data, a):
    off = a - FLASH_BASE
    return struct.unpack("<h", data[off:off+2])[0]


class Emu:
    def __init__(self):
        self.data = open(BIN, "rb").read()
        self.uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_LITTLE_ENDIAN)
        self.uc.mem_map(FLASH_BASE, 0x400000)
        self.uc.mem_write(FLASH_BASE, self.data)
        self.uc.mem_map(RAM_BASE, 0x20000)
        self.uc.mem_write(REMAP_FLAG_ADDR, b"\x00")  # identity remap

    def call(self, addr, r0=0, r1=0, r2=0, r3=0, max_insns=20000):
        uc = self.uc
        uc.reg_write(UC_ARM_REG_R0, r0 & 0xffffffff)
        uc.reg_write(UC_ARM_REG_R1, r1 & 0xffffffff)
        uc.reg_write(UC_ARM_REG_R2, r2 & 0xffffffff)
        uc.reg_write(UC_ARM_REG_R3, r3 & 0xffffffff)
        uc.reg_write(UC_ARM_REG_SP, 0x2001F000)
        uc.reg_write(UC_ARM_REG_LR, 0xFFFFFFFE)
        uc.emu_start(addr | 1, 0xFFFFFFFE, count=max_insns)
        return uc.reg_read(UC_ARM_REG_R0)


def interp_axis(axis, data, x, signed_data=True):
    """1-D piecewise-linear interpolation; axis is strictly increasing."""
    if x <= axis[0]:
        return data[0]
    if x >= axis[-1]:
        return data[-1]
    for i in range(len(axis) - 1):
        if axis[i] <= x <= axis[i + 1]:
            t = (x - axis[i]) / (axis[i + 1] - axis[i])
            return data[i] + t * (data[i + 1] - data[i])
    return data[-1]


def main():
    e = Emu()

    # 1) prove the calibration layer executes: identity remap via FUN_08005338
    r = e.call(0x08005338, 0x08040620)
    print("FUN_08005338(0x08040620) -> 0x%08X (expect identity 0x08040620)" % r)
    assert r == 0x08040620

    # 2) scalar accessor FUN_0800456a on a real scalar: we just sanity-check it
    #    returns something finite (the remap is identity so it reads flash).
    #    (inverse characteristic is type 5, NOT a curve -> handled below by raw read)

    inv_axis = [rdu16(e.data, INV_AXIS + 2 * i) for i in range(N)]
    inv_data = [rds16(e.data, INV_DATA + 2 * i) for i in range(N)]
    dir_axis = [rds16(e.data, DIR_AXIS + 2 * i) for i in range(N)]
    dir_data = [rdu16(e.data, DIR_DATA + 2 * i) for i in range(10)]  # 8 linear + 2 saturation

    print("\n=== inverse (flow -> position) ===")
    print("flow axis :", inv_axis)
    print("pos  data :", inv_data)
    print("\n=== direct (position -> flow) ===")
    print("pos  axis :", dir_axis)
    print("flow data :", dir_data[:8], "+ saturation", dir_data[8:10])

    # 3) cross-check: at the warm-idle anchor (11-13 kg/h), what position?
    #    hypothesis A: inverse axis is kg/h * 10  (deci-kg/h)
    print("\n=== idle anchor cross-check (warm idle ~11-13 kg/h, pos ~1.5-5%) ===")
    for kgph in (10, 11, 12, 13):
        for scale, name in ((10, "kg/h*10"), (1, "kg/h"), (0.1, "kg/h*0.1")):
            raw = kgph * scale
            # invert: find position for this flow via inverse data
            if raw < inv_axis[0] or raw > inv_axis[-2]:  # skip sentinel at -1
                continue
            pos_q16 = interp_axis(inv_axis, inv_data, raw)
            print(f"  {kgph:2d} kg/h  ({name:8s} raw={raw:7.1f}) -> position {pos_q16/65536*100:.2f} %")

    # 4) reference flow for the DIRECT curve: direct gives normalized flow %;
    #    find the multiplier R so that R * flow% == kg/h at the idle anchor.
    print("\n=== direct curve slope & reference flow ===")
    # flow step / position step (both Q16)
    dpos = dir_axis[5] - dir_axis[4]          # 1280
    dflow = dir_data[5] - dir_data[4]         # 514
    slope_norm = dflow / dpos                  # dimensionless (fraction of ref per fraction of pos)
    print(f"position step = {dpos} Q16 ({dpos/65536*100:.3f}%)")
    print(f"flow step     = {dflow} Q16 ({dflow/65536*100:.3f}% of reference)")
    print(f"normalized slope = {slope_norm:.6f} (flow-frac per pos-frac)")
    print(f"flow @ 0% position = {dir_data[4]} Q16 = {dir_data[4]/65536*100:.3f}% of reference")

    # If inverse axis is kg/h*10, the position where idle happens (~2%) gives kg/h.
    # Solve reference R such that direct(2%)*R == inverse(2%) flow in kg/h.
    for pos_pct in (1.5, 2.0, 2.5, 3.0):
        pos_q16 = pos_pct / 100 * 65536
        # direct: position -> normalized flow (fraction of reference)
        norm = interp_axis(dir_axis[:8], dir_data[:8], pos_q16) / 65536.0
        # inverse: what kg/h corresponds to this position (axis in kg/h*10)
        kgph = None
        for i in range(len(inv_data) - 1):
            if inv_data[i] <= pos_q16 <= inv_data[i + 1]:
                t = (pos_q16 - inv_data[i]) / (inv_data[i + 1] - inv_data[i])
                kgph = (inv_axis[i] + t * (inv_axis[i + 1] - inv_axis[i])) / 10.0
                break
        if kgph is None:
            continue
        ref = kgph / norm if norm else float("inf")
        print(f"  pos {pos_pct:.1f}% : direct norm={norm*100:.3f}% , inverse={kgph:.2f} kg/h"
              f"  -> implied reference R={ref:.1f} kg/h")


if __name__ == "__main__":
    main()
