from pathlib import Path
import struct

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_HOOK_CODE
from unicorn.arm_const import *

ROOT = Path(__file__).resolve().parents[3]
IMAGE = (ROOT / "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin").read_bytes()
BASE = 0x08000000
RAM = 0x20000000
RAM_SIZE = 0x40000
SHADOW = 0x20011fb8
DIRTY = 0x20011f60
STOP = BASE
ENTRY_SETUP = 0x08001f5c
ENTRY_SHADOW_INIT = 0x08001a9c
ENTRY_PACK = 0x08001468
ENTRY_PARITY = 0x08001420
ENTRY_OUTPUT = 0x080019d0
ENTRY_GLOBAL_OUTPUT = 0x0800350c
ENTRY_TX_FLUSH = 0x080028fc
ENTRY_DIAG_TX = 0x08002cdc
ENTRY_SPI_SELECT = 0x080122e0
SPI_WRITE = 0x080124f0
LOGGER_1 = 0x080ba640
LOGGER_2 = 0x080ba6c0


class Machine:
    def __init__(self):
        self.uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
        self.uc.mem_map(BASE, 0x400000)
        self.uc.mem_write(BASE, IMAGE)
        self.uc.mem_map(RAM, RAM_SIZE)
        self.uc.mem_map(0x40000000, 0x20000)
        self.stubs = {}
        self.uc.hook_add(UC_HOOK_CODE, self.on_code)
        self.calls = 0

    def stub(self, address, callback=None, result=0):
        self.stubs[address] = (callback, result)

    def on_code(self, uc, address, size, user):
        item = self.stubs.get(address)
        if item is None:
            return
        callback, result = item
        if callback is not None:
            callback(uc)
        uc.reg_write(UC_ARM_REG_R0, result & 0xffffffff)
        uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))

    def call(self, address, *args, count=2000000):
        self.calls += 1
        self.uc.reg_write(UC_ARM_REG_SP, 0x2003fff0)
        self.uc.reg_write(UC_ARM_REG_LR, STOP | 1)
        for register, value in zip((UC_ARM_REG_R0, UC_ARM_REG_R1,
                                    UC_ARM_REG_R2, UC_ARM_REG_R3), args):
            self.uc.reg_write(register, value & 0xffffffff)
        self.uc.emu_start(address | 1, STOP, count=count)
        pc = self.uc.reg_read(UC_ARM_REG_PC)
        if pc != STOP:
            raise RuntimeError("call %08x stopped at %08x" % (address, pc))
        return self.uc.reg_read(UC_ARM_REG_R0)

    def read_u8(self, address):
        return self.uc.mem_read(address, 1)[0]

    def read_u16(self, address):
        return struct.unpack("<H", self.uc.mem_read(address, 2))[0]

    def write_u8(self, address, value):
        self.uc.mem_write(address, bytes([value & 0xff]))

    def write_u16(self, address, value):
        self.uc.mem_write(address, struct.pack("<H", value & 0xffff))

    def write_u32(self, address, value):
        self.uc.mem_write(address, struct.pack("<I", value & 0xffffffff))

    def shadow_word(self, index):
        return self.read_u16(SHADOW + 2 * index)

    def pack(self, index):
        scratch = 0x20030000
        self.write_u16(scratch, 0)
        self.call(ENTRY_PACK, scratch, index)
        return self.read_u16(scratch)


def setup_machine():
    machine = Machine()
    setup_calls = []
    machine.stub(LOGGER_1)
    machine.stub(LOGGER_2)
    machine.stub(0x08010680)  # parallel GPIO write for non-SPI outputs

    def record(name):
        def callback(uc):
            setup_calls.append((name, tuple(uc.reg_read(reg) for reg in
                                            (UC_ARM_REG_R0, UC_ARM_REG_R1,
                                             UC_ARM_REG_R2, UC_ARM_REG_R3))))
        return callback

    machine.stub(0x080126a0, record("set_callback"))
    machine.stub(0x08012644, record("configure"))
    machine.stub(0x08012638, record("set_clock"))
    assert machine.call(ENTRY_SETUP) == 0
    assert machine.call(ENTRY_SETUP) == 1
    return machine, setup_calls


def parity_of_15(value):
    return (value & 0xfffe).bit_count() & 1


def expected_frame(subaddress, payload):
    frame = (subaddress << 10) | (payload << 1)
    return frame | (parity_of_15(frame) ^ 1)


def test_parity_and_packing():
    machine = Machine()
    mismatches = []
    for value in range(0x10000):
        machine.write_u16(SHADOW, 0)
        machine.call(ENTRY_PARITY, 0, value, count=10000)
        actual = (machine.read_u16(SHADOW) >> 15) & 1
        expected = parity_of_15(value) ^ 1
        if actual != expected:
            mismatches.append((value, actual, expected))
            break
    print("PARITY exhaustive=65536 mismatches=%d" % len(mismatches))
    assert not mismatches

    packing_mismatches = []
    for index in range(34):
        subaddress = index if index < 16 else 16
        for payload in range(256):
            raw = (subaddress << 1) | (payload << 7)
            machine.write_u16(SHADOW + 2 * index, raw)
            actual = machine.pack(index)
            expected = expected_frame(subaddress, payload)
            if actual != expected:
                packing_mismatches.append((index, payload, actual, expected))
                break
    print("PACKING indices=34 payloads=256 mismatches=%d" % len(packing_mismatches))
    assert not packing_mismatches


def test_setup_and_flush():
    machine, setup_calls = setup_machine()
    print("SETUP calls:", setup_calls)
    print("SETUP second_call_rejected=1")
    print("SPI literal at 0x08001fe0 =", struct.unpack_from("<I", IMAGE, 0x1fe0)[0])

    initial = [machine.shadow_word(i) for i in range(34)]
    print("SHADOW initial:")
    for i, raw in enumerate(initial):
        print("  index=%02d raw=%04x subaddr=%02d payload=%02x dirty=%d frame=%04x" %
              (i, raw, (raw >> 1) & 0x1f, (raw >> 7) & 0xff,
               machine.read_u8(DIRTY + i), machine.pack(i)))
    assert ((initial[0] >> 7) & 0xff) == 0x02
    assert ((initial[2] >> 7) & 0xff) == 0x00
    assert ((initial[4] >> 7) & 0xff) == 0x1a
    assert machine.pack(0) == 0x0405
    assert machine.pack(2) == 0x0c01
    assert machine.pack(4) == 0x1434

    writes = []

    def capture(uc):
        address = uc.reg_read(UC_ARM_REG_R1)
        count = uc.reg_read(UC_ARM_REG_R2)
        words = struct.unpack("<%dH" % count, uc.mem_read(address, count * 2))
        writes.append(words)

    machine.stub(SPI_WRITE, capture)
    for iteration in range(100):
        machine.call(ENTRY_TX_FLUSH, 0, 0)
        if not any(machine.read_u8(DIRTY + i) for i in range(16)):
            break
    flattened = [word for batch in writes for word in batch]
    print("FLUSH iterations=%d calls=%d frames=%d" %
          (iteration + 1, len(writes), len(flattened)))
    print("FLUSH first_frames:", " ".join("%04x" % word for word in flattened[:40]))
    print("FLUSH VR frames present:",
          [("%04x" % word) for word in flattened if word & 0x7c00 in (0x0400, 0x0c00, 0x1400)])
    writes.clear()
    for _ in range(100):
        machine.call(ENTRY_TX_FLUSH, 0, 0)
    later = [word for batch in writes for word in batch]
    later_vr = [word for word in later if ((word >> 10) & 0x1f) in (1, 3, 5)]
    print("FLUSH additional=100 frames=%d VR_frames=%d" % (len(later), len(later_vr)))
    assert not later_vr

    output_changes = []
    gpio_calls = []
    for channel in list(range(1, 27)) + [30]:
        for value in (0, 1):
            machine, _ = setup_machine()
            before = [machine.shadow_word(i) for i in (0, 2, 4)]

            def gpio(uc):
                gpio_calls.append((channel, value,
                                   uc.reg_read(UC_ARM_REG_R0),
                                   uc.reg_read(UC_ARM_REG_R1),
                                   uc.reg_read(UC_ARM_REG_R2)))

            machine.stub(0x08010680, gpio)
            machine.call(ENTRY_OUTPUT, 0, channel, value)
            after = [machine.shadow_word(i) for i in (0, 2, 4)]
            if before != after:
                output_changes.append((channel, value, before, after))
    print("OUTPUT channels=1..26,30 values=0,1 VR_changes=%d" % len(output_changes))
    print("OUTPUT GPIOE evidence:",
          [call for call in gpio_calls if call[0] in (19, 20, 21, 22)])
    assert not output_changes
    assert [(call[2], call[3], call[4]) for call in gpio_calls
            if call[0] == 20 and call[1] == 1] == [(5, 13, 1)]

    global_gpio = []
    for global_output in (89, 90, 91, 92):
        machine, _ = setup_machine()
        def global_gpio_capture(uc):
            global_gpio.append((global_output,
                                uc.reg_read(UC_ARM_REG_R0),
                                uc.reg_read(UC_ARM_REG_R1),
                                uc.reg_read(UC_ARM_REG_R2)))
        machine.stub(0x08010680, global_gpio_capture)
        assert machine.call(ENTRY_GLOBAL_OUTPUT, global_output, 1) == 0
        assert ((machine.shadow_word(4) >> 7) & 0xff) == 0x1a
    print("GLOBAL_OUTPUT 89..92:", global_gpio)
    assert global_gpio == [(89, 5, 12, 1), (90, 5, 13, 1),
                           (91, 5, 14, 1), (92, 5, 15, 1)]
    return machine


def test_write_error():
    machine, _ = setup_machine()
    for i in range(34):
        machine.write_u8(DIRTY + i, 0)
    machine.write_u8(DIRTY, 1)
    machine.write_u8(0x200007ef, 0)
    machine.write_u16(0x2001202a, 0)
    calls = []

    def fail(uc):
        calls.append((uc.reg_read(UC_ARM_REG_R0), uc.reg_read(UC_ARM_REG_R1),
                      uc.reg_read(UC_ARM_REG_R2)))

    machine.stub(SPI_WRITE, fail, result=1)
    result = machine.call(ENTRY_TX_FLUSH, 0, 0)
    errors = machine.read_u16(0x2001202a)
    print("ERROR result=%d writer_calls=%d errors=%d dirty0=%d CONFIG1_payload=%02x" %
          (result, len(calls), errors, machine.read_u8(DIRTY),
           (machine.shadow_word(0) >> 7) & 0xff))
    assert result == 1
    assert len(calls) == 1 and calls[0][0] == 0
    assert errors == 1
    assert machine.read_u8(DIRTY) == 0
    assert ((machine.shadow_word(0) >> 7) & 0xff) == 2


def test_diagnostic_transaction():
    machine, _ = setup_machine()
    batches = []

    def capture(uc):
        address = uc.reg_read(UC_ARM_REG_R1)
        count = uc.reg_read(UC_ARM_REG_R2)
        batches.append(struct.unpack("<%dH" % count, uc.mem_read(address, count * 2)))

    machine.stub(SPI_WRITE, capture)
    assert machine.call(ENTRY_DIAG_TX, 0, 0) == 0
    print("DIAG batches:", [" ".join("%04x" % word for word in batch) for batch in batches])
    print("DIAG VR payloads after:",
          [(i, (machine.shadow_word(i) >> 7) & 0xff) for i in (0, 2, 4)])


def test_clock_selector():
    machine = Machine()
    machine.stub(0x080bb7b4, result=18000000)
    machine.call(ENTRY_SPI_SELECT, 0, 500000)
    cr1 = struct.unpack("<I", machine.uc.mem_read(0x40013000, 4))[0]
    requested = struct.unpack("<I", machine.uc.mem_read(0x200007f0 + 44, 4))[0]
    print("CLOCK PCLK2=18000000 requested=%d CR1=%08x BR=%d SCK=%d" %
          (requested, cr1, (cr1 >> 3) & 7, 18000000 // (2 << ((cr1 >> 3) & 7))))
    assert requested == 500000
    assert (cr1 >> 3) & 7 == 4


def main():
    test_parity_and_packing()
    test_setup_and_flush()
    test_write_error()
    test_diagnostic_transaction()
    test_clock_selector()
    print("ALL SYNTHETIC CHECKS PASSED")


if __name__ == "__main__":
    main()
