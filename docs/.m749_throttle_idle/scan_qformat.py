import struct, os, re

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
GROUP = 0x0803C004
D = "/Users/vladimir/rusefi/docs/clb"
data = open(BIN, "rb").read()

def rd32(a): return struct.unpack("<I", data[a-BASE:a-BASE+4])[0]
def rd16(a): return struct.unpack("<H", data[a-BASE:a-BASE+2])[0]
def rds16(a): return struct.unpack("<h", data[a-BASE:a-BASE+2])[0]

# 1) scan all IDs in group; collect scalars with (id, q=desc[2], raw value)
scalars = []
for id_ in range(0, 0x1000):
    desc = rd32(GROUP + id_*4)
    if not (0x08000000 <= desc <= 0x083FFFFF):
        continue
    t = data[desc+1-BASE]  # desc[1] = type
    if t == 0:  # scalar
        q = data[desc+2-BASE]  # desc[2] = Q-format
        base_ptr = rd32(desc + 8)
        if not (0x08000000 <= base_ptr <= 0x083FFFFF):
            continue
        raw = rds16(base_ptr)
        scalars.append((id_, q, raw, base_ptr))
print(f"total scalar IDs: {len(scalars)}")

# 2) load .clb scalar values (name -> value)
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

clb_scalars = []
for f in sorted(os.listdir(D)):
    if not f.endswith(".clb"): continue
    try:
        r, c, vals = parse_clb(os.path.join(D, f))
    except Exception:
        continue
    if len(vals) == 1 and r == 1:
        clb_scalars.append((f[:-4], vals[0]))
print(f"total .clb scalars: {len(clb_scalars)}")

# 3) match: decoded = raw / 2^q ; find clb with same value
print("\n=== definitive scalar matches (q from descriptor) ===")
matched = 0
for id_, q, raw, bp in scalars:
    dec = raw / (1 << q) if q < 16 else None
    if dec is None: continue
    for name, val in clb_scalars:
        if val != 0 and abs(dec - val) <= abs(val)*0.002 + 0.001:
            print(f"  0x{id_:03x}  q={q}  raw={raw}  -> {dec:.6g}  == {val}  <- {name}")
            matched += 1
            break
print(f"matched: {matched}")
