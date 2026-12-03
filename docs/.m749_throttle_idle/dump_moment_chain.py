#!/usr/bin/env python3
"""
Dump the m74_9 torque-model calibration chain with axes, decoded using the
Q-formats established by data-matching against docs/clb (see rebind_moment.py),
NOT desc[2].

Covers: driver torque request, idle torque reserves, indicated torque,
torque->fill coefficient (0x336), base fill maps (0x17a/0x546), p/T maps
(0x732/0x733), flow model (0x1dc/0x331/0x1dd/0x502) and the FUN_0801a7a4
coefficients (0x4a0/0x547/0x12f/0x4ff).
"""
import struct

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
GROUP = 0x0803C004
data = open(BIN, "rb").read()

def rd32(a): return struct.unpack("<I", data[a-BASE:a-BASE+4])[0]
def rd16(a): return struct.unpack("<H", data[a-BASE:a-BASE+2])[0]
def rds16(a): return struct.unpack("<h", data[a-BASE:a-BASE+2])[0]
def rd8(a): return data[a-BASE]

def axis_data(axd):
    """axis descriptor -> (npoints, [values]) ; axis values stored as int16 at desc[0x10]."""
    cnt = rd16(axd + 0xa)
    axp = rd32(axd + 0x10)
    return cnt, [rds16(axp + i*2) for i in range(cnt)]

def entry(id_):
    desc = rd32(GROUP + id_*4)
    t = rd8(desc + 1)
    metaq = rd8(desc + 2)
    if t == 0:
        bp = rd32(desc + 8)
        return {"type": "scalar", "dims": (1, 1), "raw": [rds16(bp)], "metaq": metaq, "desc": desc}
    if t == 1:
        axd = rd32(desc + 8); dp = rd32(desc + 0xc)
        n = rd32(desc + 4) & 0xff
        raw = [rds16(dp + i*2) for i in range(n)]
        cnt, ax = axis_data(axd)
        return {"type": "curve", "dims": (n, 1), "raw": raw, "metaq": metaq, "desc": desc,
                "x": ax, "x_cnt": cnt}
    if t == 2:
        xd = rd32(desc + 0xc); yd = rd32(desc + 0x10); dp = rd32(desc + 0x14)
        n = rd32(desc + 4) & 0xff
        m = rd32(desc + 6) & 0xff
        raw = [rds16(dp + i*2) for i in range(n * m)]
        xn, x = axis_data(xd)
        yn, y = axis_data(yd)
        return {"type": "map", "dims": (n, m), "raw": raw, "metaq": metaq, "desc": desc,
                "x": x, "x_cnt": xn, "y": y, "y_cnt": yn}
    return None

def fmt(vals, q, scale=1.0):
    return [round(v * scale / (1 << q), 4) for v in vals]

def show_axis(name, ax, q=8, scale=1.0):
    # NB: axis Q-format is axis-dependent (rpm=Q1 i.e. rpm*2, temperature=Q8, position=Q8).
    #     Print raw values too so the caller can pick the right Q.
    dec = fmt(ax, q, scale)
    print(f"    {name} axis ({len(ax)} pts) raw={ax}")
    print(f"    {name} axis (Q{q}): {dec}")

def main():
    # (id, Q, label, axis_scales)
    tables = [
        (0x336, 13, "torque->fill coefficient"),
        (0x1dd, 4, "max throttle flow kg/h"),
        (0x1dc, 8, "direct characteristic (pos% -> rel flow%)"),
        (0x331, 7, "inverse characteristic (rel flow% -> pos%)"),
        (0x502, 4, "max-flow corrector (ПХХ)"),
        (0x4a0, 14, "FUN_0801a7a4 coef"),
        (0x547, 14, "FUN_0801a7a4 IM=0 coef"),
        (0x12f, 14, "FUN_0801a7a4 IM=1 coef"),
        (0x4ff, 0, "FUN_0801a7a4 switch"),
        (0x17a, 4, "base fill map IM=0"),
        (0x546, 4, "base fill map IM=1"),
        (0x732, 12, "p/T map IM=0"),
        (0x733, 12, "p/T map IM=1"),
        (0x684, 6, "indicated torque map"),
        (0x682, 6, "indicated torque limit"),
        (0x1be, 6, "indicated torque (predicted fill)"),
        (0x6a9, 7, "driver torque request"),
        (0x6e1, 6, "idle torque reserve"),
        (0x6e2, 6, "idle torque reserve 2"),
        (0x9cb, 6, "idle torque reserve (трогание)"),
        (0x6e4, 6, "idle torque reserve (управляемость)"),
        (0x33a, 6, "min fill (idle)"),
        (0x338, 6, "idle fill curve"),
        (0x337, 6, "idle fill curve"),
        (0x339, 6, "idle fill scalar"),
        (0x364, 6, "idle fill scalar alt"),
    ]
    for id_, q, label in tables:
        e = entry(id_)
        if not e:
            print(f"0x{id_:03x}: (no entry)")
            continue
        print(f"\n=== 0x{id_:03x}  {label}  [{e['type']} {e['dims'][0]}x{e['dims'][1]}]  Q={q}  desc[2]={e['metaq']}")
        if e["type"] == "scalar":
            print(f"    raw={e['raw']}  value={fmt(e['raw'], q)}")
        elif e["type"] == "curve":
            print(f"    raw[:8]={e['raw'][:8]}")
            print(f"    values[:8]={fmt(e['raw'], q)[:8]}")
            show_axis("X", e["x"])
        else:
            print(f"    raw[:8]={e['raw'][:8]}")
            print(f"    values[:8]={fmt(e['raw'], q)[:8]}")
            show_axis("X", e["x"])
            show_axis("Y", e["y"])
            # min/max
            dec = fmt(e["raw"], q)
            print(f"    value min={min(dec)} max={max(dec)}")

if __name__ == "__main__":
    main()
