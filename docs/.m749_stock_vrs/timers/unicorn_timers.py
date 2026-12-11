#!/opt/homebrew/bin/python3.14
import json
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_ARM, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_MODE_LITTLE_ENDIAN, UC_MODE_THUMB
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_SP

ROOT = Path(__file__).resolve().parents[3]
IMAGE = ROOT / "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
FLASH = 0x08000000
STOP = 0x08000000
TIM2 = 0x40000000
TIM3 = 0x40000400
TIM5 = 0x40000C00
TIM8 = 0x40010400
TIM10 = 0x40014400
TIM13 = 0x40001C00
GPIOB = 0x40020400
GPIO_IDR = 0x10
CR1 = 0x00
CR2 = 0x04
SMCR = 0x08
DIER = 0x0C
SR = 0x10
CCMR1 = 0x18
CCMR2 = 0x1C
CCER = 0x20
CNT = 0x24
PSC = 0x28
ARR = 0x2C
CCR1 = 0x34
EGR = 0x14
CCR2 = 0x38
PC = UC_ARM_REG_PC
MODE = 0x2000FE74
SOURCE = 0x2000FEBA
CALLBACK = 0x2000FEDC
CALLBACK_INDEX = 0x20001952
STATS = 0x2000FEBC


class Stock:
    def __init__(self, callback_mode="count"):
        self.uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_LITTLE_ENDIAN)
        self.uc.mem_map(FLASH, 0x400000)
        self.uc.mem_write(FLASH, IMAGE.read_bytes())
        self.uc.mem_map(0x20000000, 0x200000)
        self.uc.mem_map(0x40000000, 0x01000000)
        self.uc.mem_map(0xE0000000, 0x00100000)
        self.callback_mode = callback_mode
        self.callbacks = []
        self.decoder_calls = []
        self.accesses = []
        self.mmio_active = False
        self.in_mmio_write = False
        self.sr_model = {}
        self.uc.hook_add(UC_HOOK_MEM_READ, self.on_read)
        self.uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write)
        self.uc.hook_add(UC_HOOK_CODE, self.on_code)

    def read(self, address, size=4):
        if address in self.sr_model:
            return self.sr_model[address]
        return int.from_bytes(self.uc.mem_read(address, size), "little")

    def write(self, address, value, size=4):
        value = int(value & ((1 << (size * 8)) - 1))
        self.uc.mem_write(address, value.to_bytes(size, "little"))
        if not self.mmio_active and address in (TIM2 + SR, TIM5 + SR, TIM8 + SR, TIM13 + SR):
            self.sr_model[address] = value

    def reg(self, timer, offset):
        return self.read(timer + offset)

    def on_read(self, uc, access, address, size, value, user):
        if address in (TIM2 + SR, TIM5 + SR, TIM8 + SR, TIM13 + SR):
            self.sr_model.setdefault(address, self.read(address, size))
            self.in_mmio_write = True
            self.uc.mem_write(address, self.sr_model[address].to_bytes(size, "little"))
            self.in_mmio_write = False
        if self.mmio_active and 0x40000000 <= address < 0x50000000:
            self.accesses.append({"op": "R", "pc": self.read_reg(PC), "address": address, "size": size})

    def on_write(self, uc, access, address, size, value, user):
        if not self.mmio_active or self.in_mmio_write or not (0x40000000 <= address < 0x50000000):
            return
        pc = self.read_reg(PC)
        self.accesses.append({"op": "W", "pc": pc, "address": address, "size": size, "value": value})
        if address in (TIM2 + SR, TIM5 + SR, TIM8 + SR, TIM13 + SR):
            self.sr_model.setdefault(address, self.read(address, size))
            self.sr_model[address] &= value

    def on_code(self, uc, address, size, user):
        if address == 0x08019964 and self.callback_mode == "count":
            self.callbacks.append({"state": self.read(0x2000FEB0, 2), "source_latch": self.read(SOURCE, 1), "capture": self.read(0x2000FE9C), "timeout_cnt": self.read(0x2000FEB4)})
            uc.reg_write(PC, uc.reg_read(UC_ARM_REG_LR))
        elif address == 0x0801C2C4 and self.callback_mode == "dispatch":
            sp = uc.reg_read(UC_ARM_REG_SP)
            self.decoder_calls.append({
                "r0": uc.reg_read(UC_ARM_REG_R0), "r1": uc.reg_read(UC_ARM_REG_R1),
                "r2": uc.reg_read(UC_ARM_REG_R2), "r3": uc.reg_read(UC_ARM_REG_R3),
                "arg5": self.read(sp),
            })
            uc.reg_write(PC, uc.reg_read(UC_ARM_REG_LR))
        elif address == 0x08012C70:
            uc.reg_write(PC, uc.reg_read(UC_ARM_REG_LR))

    def read_reg(self, reg):
        if reg == PC:
            return self.uc.reg_read(UC_ARM_REG_PC)
        raise ValueError(reg)

    def invoke(self, address, args=(), count=1000000):
        self.uc.reg_write(UC_ARM_REG_SP, 0x20010000)
        self.uc.reg_write(UC_ARM_REG_LR, STOP | 1)
        for index, value in enumerate(args):
            self.uc.reg_write((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)[index], value)
        self.mmio_active = True
        try:
            self.uc.emu_start(address | 1, STOP, count=count)
        except Exception:
            pc = self.uc.reg_read(UC_ARM_REG_PC)
            raise RuntimeError(f"execution from {address:08x} failed at {pc:08x}: {self.uc.mem_read(pc, 8).hex()}") from None
        finally:
            self.mmio_active = False
        pc = self.uc.reg_read(UC_ARM_REG_PC)
        if pc != STOP:
            raise RuntimeError(f"execution from {address:08x} stopped at {pc:08x}")

    def initialize_capture(self):
        self.invoke(0x080109C4)
        self.invoke(0x08005B08)
        self.invoke(0x08005C00)
        self.write(CALLBACK, 0x08019965)
        self.write(0x2000FE92, 122, 2)
        self.accesses.clear()

    def prepare_filter(self, delta=122, threshold=122, mode=3, state=0, previous=1000,
                       current13=None, previous13=None, source_gate=0, noise=0, busy=0,
                       pin_high=False, callback=True):
        current = (previous + delta) & 0xFFFF
        if current13 is None:
            current13 = current
        if previous13 is None:
            previous13 = previous
        self.write(MODE, mode, 1)
        self.write(0x2000FEBB, busy, 1)
        self.write(0x2000FEB0, state, 2)
        self.write(0x2000FE92, threshold, 2)
        self.write(0x2000FE9C, previous)
        self.write(0x2000FEA8, previous13)
        self.write(0x2000FEA1, source_gate, 1)
        self.write(0x2000FE96, noise, 1)
        self.write(0x2000FE8C, current)
        self.write(0x2000FE88, current)
        self.write(0x2000FE78, current13)
        self.write(TIM2 + CCR1, current)
        self.write(TIM13 + CCR1, current13)
        self.write(TIM2 + CNT, 0x2000)
        self.write(TIM5 + CNT, 0x3000)
        self.write(GPIOB + GPIO_IDR, 0x100 if pin_high else 0)
        self.write(TIM2 + SR, 0)
        self.write(TIM8 + SR, 0)
        self.write(TIM8 + DIER, 2)
        self.write(TIM8 + SR, 0xFFFFFFFF)
        self.write(TIM8 + SR, 2)
        self.write(CALLBACK, 0x08019965 if callback else 0)
        self.callbacks.clear()
        self.accesses.clear()
        return current

    def filter_result(self, name, **kwargs):
        current = self.prepare_filter(**kwargs)
        self.invoke(0x08006490)
        return {
            "scenario": name,
            "delta": kwargs.get("delta", 122),
            "current16": current,
            "callbacks": len(self.callbacks),
            "accepted_count": self.read(STATS + 12, 2),
            "reject_short_count": self.read(STATS + 26, 2),
            "reject_mode_count": self.read(STATS + 28, 2),
            "previous2": self.read(0x2000FE9C),
            "delta13": self.read(0x2000FEAA, 2),
            "delta2": self.read(0x2000FEB8, 2),
            "delta2_accumulator": self.read(0x2000FE98),
            "noise": self.read(0x2000FE96, 1),
            "pin_level_latch": self.read(0x2000FEA0, 1),
            "busy": self.read(0x2000FEBB, 1),
            "state": self.read(0x2000FEB0, 2),
            "tim3_psc": self.reg(TIM3, PSC),
            "tim10_psc": self.reg(TIM10, PSC),
            "tim3_cnt16": self.reg(TIM3, CNT) & 0xFFFF,
            "tim10_cnt16": self.reg(TIM10, CNT) & 0xFFFF,
            "tim3_egr": self.reg(TIM3, EGR),
            "tim10_egr": self.reg(TIM10, EGR),
            "tim3_dier": self.reg(TIM3, DIER),
            "tim10_dier": self.reg(TIM10, DIER),
            "tim2_psc": self.reg(TIM2, PSC),
            "tim5_psc": self.reg(TIM5, PSC),
            "tim2_ccr2": self.reg(TIM2, CCR2),
            "tim5_ccr2": self.reg(TIM5, CCR2),
            "tim8_dier": self.reg(TIM8, DIER),
            "tim2_dier": self.reg(TIM2, DIER),
            "tim2_ccer": self.reg(TIM2, CCER),
            "tim13_ccr1_reads": sum(a["op"] == "R" and a["address"] == TIM13 + CCR1 for a in self.accesses),
        }

    def timer_snapshot(self):
        result = {}
        for name, timer in (("TIM2", TIM2), ("TIM5", TIM5), ("TIM8", TIM8), ("TIM13", TIM13)):
            result[name] = {key: self.reg(timer, offset) for key, offset in (
                ("CR1", CR1), ("CR2", CR2), ("SMCR", SMCR), ("DIER", DIER), ("SR", SR),
                ("CCMR1", CCMR1), ("CCMR2", CCMR2), ("CCER", CCER), ("CNT", CNT),
                ("PSC", PSC), ("ARR", ARR), ("CCR1", CCR1), ("CCR2", CCR2))}
        return result


def capture_event(stock, current, previous, delta13=None):
    stock.prepare_filter(delta=(current - previous) & 0xFFFF, previous=previous, current13=current + 1000,
                         previous13=previous + 1000 if delta13 is None else current + 1000 - delta13)
    stock.write(TIM2 + DIER, 2)
    stock.write(TIM2 + SR, 2)
    stock.write(TIM2 + CCR1, current)
    stock.write(TIM2 + CNT, 0x3000)
    stock.write(TIM5 + CNT, 0x12345678)
    stock.write(TIM13 + CCR1, current + 1000)
    stock.invoke(0x08010F0A)
    after_tim2 = {
        "tim2_ccr1_shadow": stock.read(0x2000FE8C),
        "tim3_cnt_shadow16": stock.read(0x2000FE88, 2),
        "tim13_ccr1_shadow16": stock.read(0x2000FE78, 2),
        "tim5_cnt_shadow": stock.read(0x2000FEA4),
        "tim8_cnt": stock.reg(TIM8, CNT),
        "tim8_ccr1": stock.reg(TIM8, CCR1),
        "tim8_dier": stock.reg(TIM8, DIER),
        "tim13_ccr1_reads": sum(a["op"] == "R" and a["address"] == TIM13 + CCR1 for a in stock.accesses),
        "callbacks": len(stock.callbacks),
    }
    stock.write(TIM8 + SR, 2)
    stock.invoke(0x08006490)
    return after_tim2, len(stock.callbacks)


def main():
    results = {"init": {}, "scenarios": [], "dispatch": [], "cc2": {}, "combined": {}}
    stock = Stock()
    stock.initialize_capture()
    results["init"]["timers"] = stock.timer_snapshot()
    results["init"]["mode"] = stock.read(MODE, 1)
    results["init"]["delay"] = stock.read(0x2000FE94, 2)
    results["init"]["state"] = stock.read(0x2000FEB0, 2)

    cases = [
        ("delta121_reject", dict(delta=121)),
        ("delta122_accept", dict(delta=122)),
        ("delta123_accept", dict(delta=123)),
        ("delta0_reject", dict(delta=0)),
        ("delta0_threshold0_accept_no_psc_update", dict(delta=0, threshold=0)),
        ("wrap128_accept", dict(delta=128, previous=0xFFFE)),
        ("state_bit2_bypass_delta1", dict(delta=1, state=4)),
        ("state_bit5_wait", dict(delta=500, state=0x20)),
        ("noise_latch_skips_delta13_psc", dict(delta=200, noise=1)),
        ("source_gate1_rearm_and_callback", dict(delta=122, source_gate=1)),
        ("source_gate1_mode2_rising_and_callback", dict(delta=122, source_gate=1, mode=2)),
        ("accepted_null_callback", dict(delta=122, callback=False)),
        ("mode0_reject", dict(delta=500, mode=0)),
        ("mode1_pb8_low_reject", dict(delta=500, mode=1)),
        ("mode1_pb8_high_filter_accept", dict(delta=500, mode=1, pin_high=True)),
        ("mode2_pb8_high_reject", dict(delta=500, mode=2, pin_high=True)),
        ("mode2_pb8_low_accept", dict(delta=500, mode=2)),
        ("mode3_ignores_pb8", dict(delta=500, mode=3, pin_high=True)),
        ("busy1_mode3_no_callback", dict(delta=500, busy=1)),
    ]
    for name, kwargs in cases:
        case_stock = Stock()
        case_stock.initialize_capture()
        results["scenarios"].append(case_stock.filter_result(name, **kwargs))

    stock = Stock()
    stock.initialize_capture()
    after_tim2, callback_count = capture_event(stock, 1122, 1000, 1122)
    results["end_to_end"] = {"after_tim2_irq": after_tim2, "callbacks_after_tim8_cc1": callback_count,
                             "source_after_decoder_snapshot": None}
    stock.invoke(0x08005E64)
    results["end_to_end"]["source_after_decoder_snapshot"] = stock.read(SOURCE, 1)
    results["end_to_end"]["snapshot16"] = stock.read(0x2000FE7C, 2)
    results["end_to_end"]["snapshot32"] = stock.read(0x2000FE80)

    stock = Stock()
    stock.initialize_capture()
    stock.write(MODE, 3, 1)
    stock.write(0x2000FEB0, 0, 2)
    stock.write(0x2000FEA4, 0x89ABCDEF)
    stock.write(TIM2 + CNT, 0x12345678)
    stock.write(TIM8 + DIER, 4)
    stock.write(TIM8 + SR, 4)
    stock.invoke(0x08006490)
    results["cc2"] = {"callbacks": len(stock.callbacks), "state": stock.read(0x2000FEB0, 2),
                      "tim2_cnt_shadow": stock.read(0x2000FEB4), "tim5_cnt_copy": stock.read(0x2000FE84)}
    stock.invoke(0x08005E64)
    results["cc2"]["source_after_decoder_snapshot"] = stock.read(SOURCE, 1)
    results["cc2"]["snapshot32"] = stock.read(0x2000FE80)

    stock = Stock()
    stock.initialize_capture()
    stock.write(MODE, 3, 1)
    stock.write(0x2000FEB0, 0x20, 2)
    stock.write(0x2000FEAE, 1, 2)
    wait_steps = []
    for _ in range(3):
        stock.write(TIM8 + DIER, 4)
        stock.write(TIM8 + SR, 4)
        stock.invoke(0x08006490)
        wait_steps.append({"callbacks": len(stock.callbacks), "countdown": stock.read(0x2000FEAE, 2),
                           "state": stock.read(0x2000FEB0, 2), "tim2_dier": stock.reg(TIM2, DIER),
                           "tim2_ccer": stock.reg(TIM2, CCER)})
    results["cc2_wait"] = wait_steps

    stock = Stock()
    stock.initialize_capture()
    stock.prepare_filter(delta=121)
    stock.write(TIM8 + DIER, 6)
    stock.write(TIM8 + SR, 6)
    stock.invoke(0x08006490)
    results["combined"] = {"scenario": "CC1 reject clears pending CC2 before its dispatch", "callbacks": stock.callbacks,
                           "reject_short_count": stock.read(STATS + 26, 2), "state": stock.read(0x2000FEB0, 2)}

    for index in (0, 2):
        stock = Stock(callback_mode="dispatch")
        if index == 2:
            stock.invoke(0x0808857C, (2,))
            results["stock_init2"] = {"callback_index": stock.read(CALLBACK_INDEX, 1),
                                      "callback": stock.read(CALLBACK), "mode": stock.read(MODE, 1),
                                      "threshold": stock.read(0x2000FE92, 2),
                                      "timeout": stock.read(0x2000FEB2, 2)}
        else:
            stock.write(CALLBACK_INDEX, index, 1)
        stock.invoke(0x08019964)
        results["dispatch"].append({"callback_index": index, "decoder_calls": stock.decoder_calls})

    by_name = {s["scenario"]: s for s in results["scenarios"]}
    assert by_name["delta121_reject"]["callbacks"] == 0
    assert by_name["delta121_reject"]["noise"] == 1
    assert by_name["delta121_reject"]["previous2"] == 1000
    assert by_name["delta122_accept"]["callbacks"] == 1
    assert by_name["delta122_accept"]["delta13"] == 122
    assert by_name["delta122_accept"]["delta2"] == 122
    assert by_name["delta122_accept"]["tim3_psc"] == 119
    assert by_name["delta122_accept"]["tim10_psc"] == 119
    assert by_name["delta122_accept"]["tim3_egr"] == 1
    assert by_name["delta122_accept"]["tim10_egr"] == 1
    assert by_name["wrap128_accept"]["delta2"] == 128
    assert by_name["mode1_pb8_low_reject"]["callbacks"] == 0
    assert by_name["mode1_pb8_high_filter_accept"]["callbacks"] == 1
    assert by_name["mode2_pb8_high_reject"]["callbacks"] == 0
    assert by_name["mode2_pb8_low_accept"]["callbacks"] == 1
    assert by_name["source_gate1_rearm_and_callback"]["callbacks"] == 1
    assert by_name["source_gate1_mode2_rising_and_callback"]["callbacks"] == 1
    assert by_name["source_gate1_mode2_rising_and_callback"]["busy"] == 1
    assert by_name["source_gate1_mode2_rising_and_callback"]["tim2_dier"] == 2
    assert by_name["source_gate1_mode2_rising_and_callback"]["tim2_ccer"] == 0x21
    assert results["init"]["timers"]["TIM2"]["ARR"] == 0xFFFFFFFF
    assert results["init"]["timers"]["TIM2"]["CR1"] == 0x401
    assert results["init"]["timers"]["TIM5"]["ARR"] == 0xFFFF
    assert results["init"]["timers"]["TIM13"]["PSC"] == 15
    assert results["end_to_end"]["after_tim2_irq"]["tim13_ccr1_reads"] == 1
    assert results["end_to_end"]["source_after_decoder_snapshot"] == 0
    assert results["cc2"]["source_after_decoder_snapshot"] == 1
    assert [s["callbacks"] for s in results["cc2_wait"]] == [0, 1, 2]
    assert results["combined"]["callbacks"] == []
    assert results["dispatch"][0]["decoder_calls"] == []
    assert results["dispatch"][1]["decoder_calls"] == [{"r0": 11, "r1": 8, "r2": 6, "r3": 7, "arg5": 12}]
    assert results["stock_init2"]["callback_index"] == 2
    assert results["stock_init2"]["callback"] == 0x08019965

    output = Path(__file__).with_name("unicorn_results.json")
    output.write_text(json.dumps(results, indent=2) + "\n")
    print(json.dumps(results, indent=2))


if __name__ == "__main__":
    main()
