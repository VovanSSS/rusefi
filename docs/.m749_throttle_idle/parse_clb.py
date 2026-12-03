import os, re, sys

D = "/Users/vladimir/rusefi/docs/clb"

def parse(path):
    """Parse a .clb file: header (rows, cols), data values, axis X1..Xn / Z1..Zn."""
    txt = open(path, encoding="utf-8").read()
    lines = [l.strip() for l in txt.splitlines() if l.strip()]
    assert lines[0] == "MEproCalibFormat", path
    rows = int(lines[1])
    # header: rows, cols, then 'rows' data lines, then axis lines
    # heuristics: 2nd and 3rd lines are metadata (cols, type)
    # find data block: numeric lines before X/Z lines
    data = []
    axis = []
    i = 2
    # skip metadata until first numeric or X/Z
    # Actually structure: MEproCalibFormat, nData, nCols, then data..., then X/Z...
    ncols = int(lines[2]) if lines[2].isdigit() else 1
    # data lines start at index 3
    k = 3
    while k < len(lines) and not (lines[k].startswith("X") or lines[k].startswith("Z")):
        if re.match(r"^-?\d+([.,]\d+)?$", lines[k]):
            data.append(float(lines[k].replace(",", ".")))
        k += 1
    while k < len(lines):
        if lines[k].startswith("X") or lines[k].startswith("Z"):
            axis.append(lines[k])
        k += 1
    return rows, ncols, data, axis

def main(keywords):
    files = sorted(os.listdir(D))
    for kw in keywords:
        for f in files:
            if not f.endswith(".clb"):
                continue
            if kw.lower() in f.lower():
                p = os.path.join(D, f)
                try:
                    rows, ncols, data, axis = parse(p)
                except Exception as e:
                    print(f"ERR {f}: {e}")
                    continue
                print(f"### {f}")
                print(f"    rows={rows} cols={ncols} |data|={len(data)} |axis|={len(axis)}")
                print(f"    data[:8] = {data[:8]}")
                print(f"    data[-3:] = {data[-3:]}")
                print(f"    axis[:4] = {axis[:4]}  axis[-2:] = {axis[-2:]}")
                print()

if __name__ == "__main__":
    main(sys.argv[1:])
