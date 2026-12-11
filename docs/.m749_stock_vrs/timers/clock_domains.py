#!/opt/homebrew/bin/python3.14
import json
from pathlib import Path

from unicorn import UC_HOOK_MEM_READ
from unicorn.arm_const import UC_ARM_REG_PC, UC_ARM_REG_R0

from unicorn_timers import ARR, CR1, PSC, STOP, Stock, TIM2, TIM5, TIM8, TIM13
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_SP

RCC = 0x40023800
TIM8_CONTROL_WRITES = (TIM8 + CR1, TIM8 + PSC, TIM8 + ARR)


class ClockStock(Stock):
    def on_code(self, uc, address, size, user):
        if address == 0x08012C70:
            return
        super().on_code(uc, address, size, user)


def install_rcc_model(stock, hse_ready, pll_ready):
    def on_read(uc, access, address, size, value, user):
        if address == RCC:
            current = int.from_bytes(uc.mem_read(address, 4), "little")
            updated = current
            if hse_ready and current & (1 << 16):
                updated |= 1 << 17
            if pll_ready and current & (1 << 24):
                updated |= 1 << 25
            uc.mem_write(address, updated.to_bytes(4, "little"))
        elif address == RCC + 8:
            current = int.from_bytes(uc.mem_read(address, 4), "little")
            uc.mem_write(address, ((current & ~0xC) | ((current & 3) << 2)).to_bytes(4, "little"))

    stock.uc.hook_add(UC_HOOK_MEM_READ, on_read)


def run_clock(hse_ready, pll_ready):
    stock = ClockStock()
    install_rcc_model(stock, hse_ready, pll_ready)
    stock.invoke(0x080BB6B4)
    selectors = []
    for selector in range(9):
        stock.invoke(0x080BB7B4, (selector,))
        selectors.append(stock.uc.reg_read(UC_ARM_REG_R0))
    dividers = []
    for selector in range(3):
        stock.invoke(0x080BBA4C, (selector,))
        dividers.append(stock.uc.reg_read(UC_ARM_REG_R0))
    stock.invoke(0x080BBAB0)
    sysclk = stock.uc.reg_read(UC_ARM_REG_R0)
    return {
        "hse_ready": hse_ready,
        "pll_ready": pll_ready,
        "rcc_cr": stock.read(RCC),
        "rcc_pllcfg": stock.read(RCC + 4),
        "rcc_cfgr": stock.read(RCC + 8),
        "sysclk": sysclk,
        "dividers_ahb_apb1_apb2": dividers,
        "clock_selectors_0_to_8": selectors,
    }


def run_capture_and_descriptor_init():
    stock = ClockStock()
    stock.invoke(0x080109C4)
    capture = {
        "TIM2": {"PSC": stock.reg(TIM2, PSC), "ARR": stock.reg(TIM2, ARR)},
        "TIM5": {"PSC": stock.reg(TIM5, PSC), "ARR": stock.reg(TIM5, ARR)},
        "TIM13": {"PSC": stock.reg(TIM13, PSC), "ARR": stock.reg(TIM13, ARR)},
        "TIM8": {"CR1": stock.reg(TIM8, CR1), "PSC": stock.reg(TIM8, PSC), "ARR": stock.reg(TIM8, ARR)},
    }

    stock.write(0x2000FEB0, 0, 2)
    stock.write(0x2000FEBB, 0, 1)
    stock.write(TIM2 + 0x24, 1000)
    stock.accesses.clear()
    stock.invoke(0x08005EEC)
    capture["tim8_capture_isr_control_writes"] = [
        a for a in stock.accesses if a["op"] == "W" and a["address"] in TIM8_CONTROL_WRITES
    ]
    stock.invoke(0x08008FA8, (6, 4))
    capture["generic_selector_6"] = {
        "TIM7_PSC": stock.read(0x40001400 + PSC),
        "TIM8_PSC": stock.reg(TIM8, PSC),
    }

    stock = ClockStock()
    stock.uc.reg_write(UC_ARM_REG_SP, 0x20010000)
    stock.uc.reg_write(UC_ARM_REG_LR, STOP | 1)
    stock.mmio_active = True
    try:
        stock.uc.emu_start(0x080AFD3D, 0x080AFD86, count=10000000)
    finally:
        stock.mmio_active = False
    if stock.uc.reg_read(UC_ARM_REG_PC) != 0x080AFD86:
        raise RuntimeError("descriptor loop did not reach 0x080afd86")
    descriptor = {
        "start": "0x080afd3c",
        "stop": "0x080afd86",
        "TIM8": {"CR1": stock.reg(TIM8, CR1), "PSC": stock.reg(TIM8, PSC), "ARR": stock.reg(TIM8, ARR)},
        "control_writes": [
            a for a in stock.accesses if a["op"] == "W" and a["address"] in TIM8_CONTROL_WRITES
        ],
    }
    return capture, descriptor


def main():
    clock_branches = [run_clock(False, True), run_clock(True, True), run_clock(False, False)]
    capture, descriptor = run_capture_and_descriptor_init()
    for branch in clock_branches[:2]:
        assert branch["sysclk"] == 240000000
        assert branch["dividers_ahb_apb1_apb2"] == [1, 16, 16]
        assert branch["clock_selectors_0_to_8"] == [8000000, 8000000, 0, 240000000, 30000000, 15000000, 30000000, 15000000, 30000000]
    assert clock_branches[2]["sysclk"] == 8000000
    assert clock_branches[2]["clock_selectors_0_to_8"][6] == 1000000
    assert clock_branches[2]["clock_selectors_0_to_8"][8] == 1000000
    assert clock_branches[0]["rcc_pllcfg"] & (1 << 22) == 0
    assert clock_branches[1]["rcc_pllcfg"] & (1 << 22) != 0
    assert capture["TIM2"] == {"PSC": 29, "ARR": 0xFFFFFFFF}
    assert capture["TIM5"] == {"PSC": 119, "ARR": 0xFFFF}
    assert capture["TIM13"] == {"PSC": 15, "ARR": 0xFFFF}
    assert capture["tim8_capture_isr_control_writes"] == []
    assert capture["generic_selector_6"] == {"TIM7_PSC": 23, "TIM8_PSC": 0}
    assert descriptor["TIM8"] == {"CR1": 0x81, "PSC": 29, "ARR": 0xFFFF}

    frequencies = {
        "TIM2": 30000000 // (capture["TIM2"]["PSC"] + 1),
        "TIM5": 30000000 // (capture["TIM5"]["PSC"] + 1),
        "TIM8": 30000000 // (descriptor["TIM8"]["PSC"] + 1),
        "TIM13": 30000000 / (capture["TIM13"]["PSC"] + 1),
    }
    result = {
        "clock_branches": clock_branches,
        "capture_init": capture,
        "descriptor_init": descriptor,
        "frequencies_hz": frequencies,
        "conversions": {
            "tim2_threshold_122_us": 122 * 1000000 / frequencies["TIM2"],
            "tim2_threshold_122_nt": 122 * 4000000 / frequencies["TIM2"],
            "tim8_delay_30_us": 30 * 1000000 / frequencies["TIM8"],
            "tim8_delay_30_nt": 30 * 4000000 / frequencies["TIM8"],
            "tim13_tick_ns": 1000000000 / frequencies["TIM13"],
            "tim5_tick_us": 1000000 / frequencies["TIM5"],
        },
    }
    assert result["conversions"]["tim2_threshold_122_nt"] == 488
    assert result["conversions"]["tim8_delay_30_nt"] == 120
    output = Path(__file__).with_name("clock_domains_results.json")
    output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
