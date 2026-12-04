#!/usr/bin/env python3
"""
Reverse rebind: given a .clb table (by name substring), find every flash ID whose
decoded data matches (dims + all points, exact) at some Q 0..16.

Also supports a raw "address dump" mode to inspect what sits at a flash address.

Usage:
  python3 reverse_rebind.py "Базовые обороты ХХ (КПП вкл.)"
  python3 reverse_rebind.py --addr 0x08061C68 --n 64
"""
import struct, os, re, sys

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
GROUP = 0x0803C004
CLB = "/Users/vladimir/rusefi/docs/clb"

data = open(BIN, "rb").read()

def rd32(a): return struct.unpack("<I", data[a-BASE:a-BASE+4])[0]
def rds16(a): return struct.unpack("<h", data[a-BASE:a-BASE+2])[0]
def rds32(a): return struct.unpack("<i", data[a-BASE:a-BASE+4])[0]
def rd8(a): return data[a-BASE]

def in_flash(a): return 0x08000000 <= a <= 0x083FFFFF

def flash_entry(id_):
    desc = rd32(GROUP + id_*4)
    if not in_flash(desc): return None
    t = rd8(desc + 1)
    metaq = rd8(desc + 2)
    if t == 0:
        bp = rd32(desc + 8)
        if not in_flash(bp): return None
        return {"id": id_, "type": "scalar", "dims": (1, 1), "raw16": [rds16(bp)],
                "raw32": [rds32(bp)], "metaq": metaq, "desc": desc, "datap": bp}
    if t == 1:
        n = rd32(desc + 4) & 0xff
        dp = rd32(desc + 0xc)
        if not in_flash(dp): return None
        raw = [rds16(dp + i*2) for i in range(n)]
        return {"id": id_, "type": "curve", "dims": (n, 1), "raw16": raw, "raw32": raw,
                "metaq": metaq, "desc": desc, "datap": dp}
    if t == 2:
        n = rd32(desc + 4) & 0xff
        m = (rd32(desc + 6)) & 0xff
        dp = rd32(desc + 0x14)
        if not in_flash(dp): return None
        raw = [rds16(dp + i*2) for i in range(n * m)]
        return {"id": id_, "type": "map", "dims": (n, m), "raw16": raw, "raw32": raw,
                "metaq": metaq, "desc": desc, "datap": dp}
    return None


def parse_clb(path):
    txt = open(path, encoding="utf-8", errors="replace").read()
    lines = [l.strip() for l in txt.splitlines() if l.strip()]
    rows = int(lines[1])
    cols = int(lines[2]) if lines[2].lstrip("-").isdigit() else 1
    vals = []
    k = 3
    while k < len(lines) and not (lines[k].startswith("X") or lines[k].startswith("Z")):
        m = re.match(r"^-?\d+([.,]\d+)?$", lines[k])
        if m: vals.append(float(lines[k].replace(",", ".")))
        k += 1
    return rows, cols, vals


def find_clb(substr):
    for f in sorted(os.listdir(CLB)):
        if not f.endswith(".clb"): continue
        if substr.lower() in f.lower():
            rows, cols, vals = parse_clb(os.path.join(CLB, f))
            return f, rows, cols, vals
    return None, None, None, None


def reverse(substr):
    f, rows, cols, vals = find_clb(substr)
    if f is None:
        print(f"no .clb for '{substr}'")
        return
    print(f"### target .clb: {f}  dims=({rows},{cols})  |vals|={len(vals)}")
    print(f"    vals[:8]={vals[:8]}")
    ttype = "scalar" if (rows == 1 and cols == 1 and len(vals) == 1) else ("curve" if cols == 1 else "map")
    for id_ in range(0, 0x1200):
        fe = flash_entry(id_)
        if not fe or fe["type"] != ttype or fe["dims"] != (rows, cols):
            continue
        for q in range(17):
            dec = [v / (1 << q) for v in fe["raw16"]]
            if len(dec) == len(vals) and all(abs(a - b) <= 1e-3 for a, b in zip(dec, vals)):
                print(f"    MATCH id 0x{id_:03x} q={q} desc=0x{fe['desc']:08X} datap=0x{fe['datap']:08X}")


def addr_dump(addr, n):
    print(f"### raw int16 @ 0x{addr:08X} (n={n})")
    for i in range(n):
        print(f"    +{i*2:04X}: {rds16(addr + i*2)}")
    print("### raw int32 @ same")
    for i in range(n // 2):
        print(f"    +{i*4:04X}: {rds32(addr + i*4)}")


if __name__ == "__main__":
    if sys.argv[1] == "--addr":
        addr_dump(int(sys.argv[2], 0), int(sys.argv[3]))
    else:
        reverse(sys.argv[1])
