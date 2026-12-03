import os, re, struct

D = "/Users/vladimir/rusefi/docs/clb"
BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
GROUP = 0x0803C004

def parse_clb(path):
    txt = open(path, encoding="utf-8").read()
    lines = [l.strip() for l in txt.splitlines() if l.strip()]
    rows = int(lines[1])
    cols = int(lines[2]) if lines[2].lstrip("-").isdigit() else 1
    data = []
    axis = []
    k = 3
    while k < len(lines) and not (lines[k].startswith("X") or lines[k].startswith("Z")):
        m = re.match(r"^-?\d+([.,]\d+)?$", lines[k])
        if m:
            data.append(float(lines[k].replace(",", ".")))
        k += 1
    while k < len(lines):
        if lines[k].startswith("X") or lines[k].startswith("Z"):
            axis.append(lines[k])
        k += 1
    return rows, cols, data, axis

def load_all_scalars():
    out = []
    for f in sorted(os.listdir(D)):
        if not f.endswith(".clb"):
            continue
        try:
            rows, cols, data, axis = parse_clb(os.path.join(D, f))
        except Exception:
            continue
        if len(data) == 1 and len(axis) == 0:
            out.append((f[:-4], data[0]))
    return out

def match_scalar(raw, scalars, tol_frac=0.005):
    matches = []
    for name, val in scalars:
        if val == 0:
            continue
        for q in range(0, 17):
            scale = 1 << q
            pred = raw / scale
            if abs(pred - val) <= abs(val) * tol_frac + 0.02:
                matches.append((name, val, q, pred))
    return matches

def main():
    scalars = load_all_scalars()
    print(f"loaded {len(scalars)} scalar .clb tables\n")

    ids = {
        0x736: 5735, 0x6dd: 52, 0x6de: 512, 0x685: 640, 0x6ad: 2,
        0x720: 3277, 0x722: 320, 0x1dd: 21600, 0x1e4: 12160, 0x1e8: -77,
        0x726: 9, 0x8ea: 3,
    }
    for id_, raw in ids.items():
        print(f"== id 0x{id_:x} raw={raw}")
        ms = match_scalar(raw, scalars)
        for name, val, q, pred in ms[:8]:
            print(f"    Q{q}: {raw}/{1<<q} = {pred:.4f}  ~  {val}   <- {name}")
        if not ms:
            print("    (no match)")
        print()

if __name__ == "__main__":
    main()
