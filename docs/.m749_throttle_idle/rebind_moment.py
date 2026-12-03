#!/usr/bin/env python3
"""
Rebind calibration IDs -> .clb names by full data/dims matching over a range of
Q values (0..16), instead of trusting desc[2].

Structural facts (verified 2026-12-04, from decompiled accessors + flash):
  * group table: 0x0803C004, group[id] = &descriptor
  * descriptor byte[1] = type (0 scalar, 1 curve, 2 map); byte[2] = metadata Q
  * runtime accessors FUN_0800456a/457c/460a return RAW values (no desc[2] use),
    so desc[2] is tooling metadata and does NOT always equal the .clb decode Q.
  * data dims:
      - scalar: 1
      - curve : N = desc[4] & 0xff            (axis desc +0xa has N-1 pts)
      - map   : (desc[4]&0xff, desc[6]&0xff)  (axes have n-1 / m-1 pts)
  * curve data ptr = desc[0xc]; axis desc = desc[8]; axis data = axis_desc[0x10]
  * map   data ptr = desc[0x14]; X axis = desc[0xc]; Y axis = desc[0x10]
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
    vals, axis = [], []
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


def match(dec, ref, tol):
    if len(dec) != len(ref): return 0.0
    good = sum(1 for a, b in zip(dec, ref) if abs(a - b) <= tol)
    return good / len(dec)


def best_q_matches(fe, clb, qmax=17):
    """For each Q, decode and find .clb entries with exact (score==1.0) data match."""
    results = []
    for q in range(qmax):
        dec = [v / (1 << q) for v in fe["raw"]]
        tol = 1e-3
        for ce in clb:
            if ce["type"] != fe["type"] or ce["dims"] != fe["dims"]:
                continue
            sc = match(dec, ce["data"], tol)
            if sc == 1.0:
                results.append((q, ce["name"]))
    return results


def main():
    clb = load_clb()
    ids = [int(x, 0) for x in sys.argv[1:]] if len(sys.argv) > 1 else [
        0x9cb, 0x6e1, 0x6e2, 0x6e3, 0x6e4, 0x6e5, 0x6dc, 0x6dd, 0x6de, 0x685,
        0x6ad, 0x732, 0x733, 0x1dc, 0x1dd, 0x331, 0x502, 0x734, 0x735, 0x736,
        0x737, 0x720, 0x721, 0x722, 0x723, 0x724, 0x725, 0x1e4, 0x1e5, 0x1e6,
        0x1e7, 0x1e8, 0x1e9, 0x3fb, 0x3fc, 0x726, 0x8ea]
    for id_ in ids:
        fe = flash_entry(id_)
        if not fe:
            print(f"0x{id_:03x}: (no entry)")
            continue
        dec4 = [v / (1 << fe['metaq']) for v in fe["raw"]]
        print(f"\n=== 0x{id_:03x}  {fe['type']}  dims={fe['dims']}  desc[2]={fe['metaq']}")
        print(f"    raw[:6]={fe['raw'][:6]}")
        hits = best_q_matches(fe, clb)
        if hits:
            for q, nm in hits:
                print(f"    MATCH q={q}  {nm}")
        else:
            print("    (no exact .clb match at any Q 0..16)")


if __name__ == "__main__":
    main()
