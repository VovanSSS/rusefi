#!/usr/bin/env python3
import sys
sys.path.insert(0, "misc/mlg2csv")
from dump_mlg import parse, summary

WANT = [
    "CLT", "Intake Air IAT",
    "RAW: CLT", "RAW: Intake Air IAT",
    "CLT: measured resistance", "IAT: measured resistance",
    "Error: CLT", "Error: IAT",
    "internalVref", "RAW: VBatt",
]

files = [
    "logs/rusEFI_2026-12-07_13_24_05_610.mlg",
    "logs/rusEFI_2026-12-07_13_25_11_000.mlg",
    "logs/rusEFI_2026-12-07_13_11_27_028.mlg",
    "logs/rusEFI_2026-12-07_13_12_19_252.mlg",
    "logs/rusEFI_2026-12-07_00_59_17_517.mlg",
    "logs/rusEFI_2026-12-07_01_00_39_251.mlg",
]

for path in files:
    vals = parse(path)
    n = len(next(iter(vals.values())))
    print("=" * 90)
    print(path, f" (records={n})")
    for w in WANT:
        if w in vals:
            v = vals[w]
            # median too
            s = sorted(v)
            med = s[len(s)//2]
            print(f"  {w:28s} n={len(v):5d} min={min(v):9.4f} med={med:9.4f} max={max(v):9.4f} mean={sum(v)/len(v):9.4f}")
        else:
            print(f"  {w:28s} MISSING")
