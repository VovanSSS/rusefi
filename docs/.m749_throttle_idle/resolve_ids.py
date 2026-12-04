#!/usr/bin/env python3
"""
Reverse + forward rebind: build the authoritative ID <-> .clb name map for the
ETB / torque / idle tables. Two directions:

  * forward  : given a list of flash IDs, decode at each Q and find the .clb
                entries whose data+dims match exactly (score 1.0).
  * reverse  : given a .clb scalar value (or name), scan all flash IDs and find
                the one(s) that decode to it at some Q.

Usage:
  python3 resolve_ids.py            # forward: the built-in ID list
  python3 resolve_ids.py --reverse  # reverse: match the ignition idle P/D scalars
"""
import struct, os, re, sys

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
GROUP = 0x0803C004
CLB = "/Users/vladimir/rusefi/docs/clb"

data = open(BIN, "rb").read()

def rd32(a): return struct.unpack("<I", data[a-BASE:a-BASE+4])[0]
def rd16(a): return struct.unpack("<H", data[a-BASE:a-BASE+2])[0]
def rds16(a): return struct.unpack("<h", data[a-BASE:a-BASE+2])[0]
def rd8(a): return data[a-BASE]

def in_flash(a): return 0x08000000 <= a <= 0x083FFFFF

def flash_entry(id_):
    desc = rd32(GROUP + id_*4)
    t = rd8(desc + 1)
    metaq = rd8(desc + 2)
    if t == 0:
        bp = rd32(desc + 8)
        if not in_flash(bp): return None
        return {"id": id_, "type": "scalar", "dims": (1, 1), "raw": [rds16(bp)], "metaq": metaq}
    if t == 1:
        n = rd32(desc + 4) & 0xff
        dp = rd32(desc + 0xc)
        if not in_flash(dp): return None
        raw = [rds16(dp + i*2) for i in range(n)]
        return {"id": id_, "type": "curve", "dims": (n, 1), "raw": raw, "metaq": metaq}
    if t == 2:
        n = rd32(desc + 4) & 0xff
        m = (rd32(desc + 6)) & 0xff
        dp = rd32(desc + 0x14)
        if not in_flash(dp): return None
        raw = [rds16(dp + i*2) for i in range(n * m)]
        return {"id": id_, "type": "map", "dims": (n, m), "raw": raw, "metaq": metaq}
    return None


def parse_clb(path):
    txt = open(path, encoding="utf-8").read()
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


def clb_entry(path):
    rows, cols, vals = parse_clb(path)
    name = os.path.basename(path)[:-4]
    if rows == 1 and cols == 1 and len(vals) == 1:
        return {"name": name, "type": "scalar", "dims": (1, 1), "data": vals}
    if cols == 1:
        return {"name": name, "type": "curve", "dims": (rows, 1), "data": vals}
    return {"name": name, "type": "map", "dims": (rows, cols), "data": vals}


def load_clb():
    out = []
    for f in sorted(os.listdir(CLB)):
        if not f.endswith(".clb"): continue
        try: out.append(clb_entry(os.path.join(CLB, f)))
        except Exception: pass
    return out


def match(dec, ref, tol=1e-3):
    if len(dec) != len(ref): return 0.0
    return sum(1 for a, b in zip(dec, ref) if abs(a - b) <= tol) / len(dec)


def forward(clb, ids):
    for id_ in ids:
        fe = flash_entry(id_)
        if not fe:
            print(f"0x{id_:03x}: (no entry)")
            continue
        print(f"\n=== 0x{id_:03x}  {fe['type']}  dims={fe['dims']}  desc[2]={fe['metaq']}")
        print(f"    raw[:8]={fe['raw'][:8]}")
        hits = []
        for q in range(17):
            dec = [v / (1 << q) for v in fe["raw"]]
            for ce in clb:
                if ce["type"] != fe["type"] or ce["dims"] != fe["dims"]:
                    continue
                if match(dec, ce["data"]) == 1.0:
                    hits.append((q, ce["name"]))
        if hits:
            for q, nm in hits:
                print(f"    MATCH q={q}  {nm}")
        else:
            print("    (no exact .clb match)")


def reverse_scalar(clb, value, tol=0.05):
    """Find every flash scalar whose decode == value at some Q (and its .clb name)."""
    # index .clb scalars by exact value
    hits = []
    for id_ in range(0x900):  # scan a generous ID range
        fe = flash_entry(id_)
        if not fe or fe["type"] != "scalar":
            continue
        for q in range(17):
            dec = fe["raw"][0] / (1 << q)
            if abs(dec - value) <= tol:
                # find .clb name(s)
                names = [ce["name"] for ce in clb if ce["type"] == "scalar"
                         and abs(ce["data"][0] - dec) <= 1e-3]
                hits.append((id_, q, fe["raw"][0], dec, names))
    return hits


def main():
    clb = load_clb()
    if "--reverse" in sys.argv:
        for v in (-22.5, 2.25, -5.25, 0.69995, 1350.0, 4.0, 95.0, 3.0):
            print(f"\n########## reverse scalar {v}")
            for id_, q, raw, dec, names in reverse_scalar(clb, v):
                print(f"    0x{id_:03x}  q={q}  raw={raw}  dec={dec}  -> {names}")
        return

    ids = [
        0x141, 0x139, 0x13a, 0x13e, 0x13f, 0x140, 0x142, 0x143,
        0x13b, 0x13d, 0x13c, 0x145, 0x49e, 0x49f, 0x146, 0x147,
        0x336, 0x337, 0x338, 0x339, 0x33a, 0x364, 0x6b6,
        0x15c, 0x15d, 0x153, 0x152, 0x7b9, 0x154, 0x15a, 0x15b,
        0x600, 0x36b, 0x478, 0x479, 0x480, 0x481, 0x482, 0x483,
        0x484, 0x486, 0x473, 0x474,
        0x1e4, 0x1e5, 0x1e6, 0x1e7, 0x1e8, 0x1e9, 0x3fb, 0x3fc,
    ]
    forward(clb, ids)


if __name__ == "__main__":
    main()
