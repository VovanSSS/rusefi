#!/usr/bin/env python3
"""Execute the stock I865 Thumb-2 decoder in Unicorn with synthetic events."""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
from collections import Counter
from pathlib import Path

from unicorn import (
    Uc,
    UcError,
    UC_ARCH_ARM,
    UC_HOOK_CODE,
    UC_HOOK_MEM_INVALID,
    UC_HOOK_MEM_WRITE,
    UC_MODE_LITTLE_ENDIAN,
    UC_MODE_THUMB,
    UC_PROT_ALL,
)
from unicorn.arm_const import (
    UC_ARM_REG_LR,
    UC_ARM_REG_PC,
    UC_ARM_REG_R0,
    UC_ARM_REG_R1,
    UC_ARM_REG_R2,
    UC_ARM_REG_R3,
    UC_ARM_REG_SP,
)

FLASH_BASE = 0x08000000
FLASH_SIZE = 0x00400000
RAM_BASE = 0x20000000
RAM_SIZE = 0x00040000
STACK_TOP = 0x20020000
RESET = 0x08080000
INIT_LOOP = 0x08001418
DECODER = 0x0801C2C4
POSITION = 0x200019CD
RETURN_SENTINEL = 0x2003F000
ROOT = Path(__file__).resolve().parents[3]
IMAGE = ROOT / "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"


def u8(uc: Uc, address: int) -> int:
    return uc.mem_read(address, 1)[0]


def u16(uc: Uc, address: int) -> int:
    return struct.unpack("<H", uc.mem_read(address, 2))[0]


def u32(uc: Uc, address: int) -> int:
    return struct.unpack("<I", uc.mem_read(address, 4))[0]


class StockMachine:
    def __init__(self, verbose: bool = False):
        self.verbose = verbose
        self.uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_LITTLE_ENDIAN)
        image = IMAGE.read_bytes()
        assert hashlib.sha256(image).hexdigest() == "ac052cd5cacf0385b4c2de794f6b1ad476e3f9f1badab5b8c54619854e428b39"
        assert len(image) <= FLASH_SIZE
        self.uc.mem_map(FLASH_BASE, FLASH_SIZE, UC_PROT_ALL)
        self.uc.mem_write(FLASH_BASE, image)
        self.uc.mem_map(RAM_BASE, RAM_SIZE, UC_PROT_ALL)
        self.uc.mem_map(0x40000000, 0x20000000, UC_PROT_ALL)
        self.uc.mem_map(0xE0000000, 0x00100000, UC_PROT_ALL)
        self.uc.mem_map(0x00000000, 0x00001000, UC_PROT_ALL)
        self.uc.mem_write(0, image[:0x1000])
        self.uc.mem_write(RETURN_SENTINEL, b"\x70\x47\x00\xbf")  # bx lr; nop
        self.stop_address: int | None = None
        self.invalid = []
        self.hot_addresses = Counter()
        self.trace_addresses = set()
        self.trace_log = []
        self.write_watch = set()
        self.write_log = []
        self.uc.hook_add(UC_HOOK_CODE, self._code)
        self.uc.hook_add(UC_HOOK_MEM_INVALID, self._mem_invalid)
        self.uc.hook_add(UC_HOOK_MEM_WRITE, self._mem_write)

    def _code(self, uc: Uc, address: int, size: int, _user):
        if self.stop_address is not None and address == self.stop_address:
            uc.emu_stop()
            return
        if address in self.trace_addresses:
            self.trace_log.append({
                "pc": address,
                "r0": uc.reg_read(UC_ARM_REG_R0),
                "r1": uc.reg_read(UC_ARM_REG_R1),
                "r2": uc.reg_read(UC_ARM_REG_R2),
                "r3": uc.reg_read(UC_ARM_REG_R3),
            })
        if self.verbose:
            self.hot_addresses[address] += 1
            if self.hot_addresses[address] in (1000, 1000000):
                pc = address
                regs = [uc.reg_read(r) for r in (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3, UC_ARM_REG_LR)]
                print(f"HOT {pc:#010x} count={self.hot_addresses[address]} regs={list(map(hex, regs))}")

    def _mem_write(self, uc: Uc, access: int, address: int, size: int, value: int, _user):
        if address in self.write_watch:
            self.write_log.append({"pc": uc.reg_read(UC_ARM_REG_PC), "address": address, "size": size, "value": value})

    def _mem_invalid(self, uc: Uc, access: int, address: int, size: int, value: int, _user):
        pc = uc.reg_read(UC_ARM_REG_PC)
        self.invalid.append({"pc": pc, "access": access, "address": address, "size": size, "value": value})
        print(f"INVALID pc={pc:#010x} access={access} address={address:#010x} size={size} value={value:#x}")
        return False

    def reset_and_init(self, instruction_limit: int = 100_000_000):
        self.uc.reg_write(UC_ARM_REG_SP, STACK_TOP)
        self.stop_address = INIT_LOOP
        try:
            self.uc.emu_start(RESET | 1, STACK_TOP, count=instruction_limit)
        finally:
            self.stop_address = None
        pc = self.uc.reg_read(UC_ARM_REG_PC)
        if pc != INIT_LOOP:
            raise RuntimeError(f"init stopped at {pc:#x}, not {INIT_LOOP:#x}; invalid={self.invalid}")
        return {"pc": pc, "position": u8(self.uc, POSITION)}

    def call(self, address: int, args=(), stack_args=(), instruction_limit: int = 2_000_000):
        sp = STACK_TOP - 0x1000
        sp &= ~7
        for index, value in enumerate(stack_args):
            self.uc.mem_write(sp + 4 * index, struct.pack("<I", value & 0xFFFFFFFF))
        regs = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
        for reg, value in zip(regs, args):
            self.uc.reg_write(reg, value & 0xFFFFFFFF)
        self.uc.reg_write(UC_ARM_REG_SP, sp)
        self.uc.reg_write(UC_ARM_REG_LR, RETURN_SENTINEL | 1)
        self.stop_address = RETURN_SENTINEL
        try:
            self.uc.emu_start(address | 1, RETURN_SENTINEL + 4, count=instruction_limit)
        finally:
            self.stop_address = None
        pc = self.uc.reg_read(UC_ARM_REG_PC)
        if pc != RETURN_SENTINEL:
            raise RuntimeError(f"call {address:#x} stopped at {pc:#x}; invalid={self.invalid[-5:]}")
        return self.uc.reg_read(UC_ARM_REG_R0)

    def prepare_decoder(self):
        result = self.reset_and_init()
        self.uc.mem_write(0x20001953, b"\x01")
        result["init_return"] = self.call(0x08019974)
        result["post_init"] = self.snapshot([
            ("enabled_1950", 0x20001950, 1),
            ("mode_1951", 0x20001951, 1),
            ("state_19d1", 0x200019D1, 1),
            ("position", POSITION, 1),
            ("high_1998", 0x20001998, 2),
            ("low_1994", 0x20001994, 2),
        ])
        return result

    def decoder_event(self, timestamp: int, source: int, period: int | None = None):
        if period is None:
            period = timestamp & 0xFFFF
        self.uc.mem_write(0x2000FE7C, struct.pack("<H", timestamp & 0xFFFF))
        self.uc.mem_write(0x2000FEB8, struct.pack("<H", period & 0xFFFF))
        self.uc.mem_write(0x2000FEBA, bytes([source & 0xFF]))
        self.trace_log.clear()
        self.write_log.clear()
        self.call(DECODER, (11, 8, 6, 7), (12,), instruction_limit=500000)
        return {
            "timestamp": timestamp & 0xFFFF,
            "source": source,
            "period": period & 0xFFFF,
            "state": u8(self.uc, 0x200019D1),
            "position": u8(self.uc, POSITION),
            "sync_flag": u8(self.uc, 0x200019A1),
            "status": u8(self.uc, 0x200019AA),
            "gap_accept_count": u8(self.uc, 0x20001990),
            "noise_saturated_count": u8(self.uc, 0x20001991),
            "free_index": u8(self.uc, 0x20001986),
            "unexpected_count": u8(self.uc, 0x2000198A),
            "late_gap_count": u8(self.uc, 0x20001985),
            "noise_count": u8(self.uc, 0x2000198D),
            "decoder_error_count": u8(self.uc, 0x2000198F),
            "current_interval": u16(self.uc, 0x200019C0),
            "trace": list(self.trace_log),
            "writes": list(self.write_log),
        }

    def gap_predicate(self, previous: int, current: int, ring_index: int = 0):
        self.uc.mem_write(0x20001A7A, bytes([ring_index]))
        self.uc.mem_write(0x20001A24 + 2 * ring_index, struct.pack("<H", previous & 0xFFFF))
        self.uc.mem_write(0x200019C0, struct.pack("<H", current & 0xFFFF))
        self.uc.reg_write(UC_ARM_REG_SP, STACK_TOP - 0x1000)
        self.stop_address = None
        outcomes = {0x0801CDD2: "accepted", 0x0801CB04: "rejected"}
        trace = []
        def hook(uc: Uc, address: int, size: int, _user):
            if address in outcomes:
                trace.append({"pc": address, "result": outcomes[address], "r3": uc.reg_read(UC_ARM_REG_R3)})
                uc.emu_stop()
        handle = self.uc.hook_add(UC_HOOK_CODE, hook)
        try:
            self.uc.emu_start(0x0801CDB2 | 1, 0x0801CFAF, count=1000)
        finally:
            self.uc.hook_del(handle)
        if not trace:
            raise RuntimeError(f"gap predicate did not reach an outcome: pc={self.uc.reg_read(UC_ARM_REG_PC):#x}")
        raw = ((previous & 0xFFFF) << 7) // (current & 0xFFFF) if current else 0
        return {
            "previous": previous,
            "current": current,
            "raw_quotient": raw,
            "q_u8": raw & 0xFF,
            "predicate_u8": (raw - 32) & 0xFF,
            "result": trace[0]["result"],
            "outcome_pc": trace[0]["pc"],
        }

    def snapshot(self, addresses):
        result = {}
        for name, address, width in addresses:
            value = {1: u8, 2: u16, 4: u32}[width](self.uc, address)
            result[name] = {"address": f"{address:#010x}", "value": value}
        return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--init-only", action="store_true")
    parser.add_argument("--verbose", action="store_true")
    parser.add_argument("--limit", type=int, default=100_000_000)
    args = parser.parse_args()
    machine = StockMachine(verbose=args.verbose)
    try:
        result = machine.reset_and_init(args.limit)
        result.update(machine.snapshot([
            ("position", POSITION, 1),
            ("mode_1951", 0x20001951, 1),
            ("flags_19aa", 0x200019AA, 1),
            ("period_19c0", 0x200019C0, 2),
        ]))
        print(json.dumps(result, indent=2))
    except (UcError, RuntimeError) as error:
        print(json.dumps({"error": str(error), "pc": machine.uc.reg_read(UC_ARM_REG_PC), "invalid": machine.invalid}, indent=2))
        raise


if __name__ == "__main__":
    main()
