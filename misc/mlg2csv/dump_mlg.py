#!/usr/bin/env python3
"""Dump MLG v2 field names + min/max/mean of temperature-ish channels."""
import struct, sys

TYPE_SIZE = {0: 1, 1: 1, 2: 2, 3: 2, 4: 4, 5: 4, 6: 8, 7: 4}

def cstr(b, off, length):
    end = off
    while end < off + length and b[end] != 0:
        end += 1
    return b[off:end].decode("ascii", "replace")

def parse(path):
    b = open(path, "rb").read()
    if b[:5] != b"MLVLG":
        raise ValueError("not MLVLG")
    data_begin = struct.unpack_from(">I", b, 16)[0]
    record_len = struct.unpack_from(">H", b, 20)[0]
    field_count = struct.unpack_from(">H", b, 22)[0]
    fields = []
    off = 24
    for _ in range(field_count):
        ftype = b[off]
        name = cstr(b, off + 1, 34)
        scale, transform = struct.unpack_from(">ff", b, off + 46)
        fields.append((name, ftype, TYPE_SIZE.get(ftype, 0), scale, transform))
        off += 89
    vals = {name: [] for name, *_ in fields}
    pos = data_begin
    while pos + 4 + record_len + 1 <= len(b):
        block_type = b[pos]
        if block_type != 0:
            pos += 4 + record_len + 1
            continue
        payload = pos + 4
        foff = payload
        for name, ftype, size, scale, transform in fields:
            if ftype == 0:
                raw = b[foff]
            elif ftype == 1:
                raw = struct.unpack_from("b", b, foff)[0]
            elif ftype == 2:
                raw = struct.unpack_from(">H", b, foff)[0]
            elif ftype == 3:
                raw = struct.unpack_from(">h", b, foff)[0]
            elif ftype == 4:
                raw = struct.unpack_from(">I", b, foff)[0]
            elif ftype == 5:
                raw = struct.unpack_from(">i", b, foff)[0]
            elif ftype == 6:
                raw = struct.unpack_from(">q", b, foff)[0]
            elif ftype == 7:
                raw = struct.unpack_from(">f", b, foff)[0]
            else:
                raw = 0
            vals[name].append((raw + transform) * scale)
            foff += size
        pos += 4 + record_len + 1
    return vals

def summary(v):
    if not v:
        return "n/a"
    return f"min={min(v):.2f} max={max(v):.2f} mean={sum(v)/len(v):.2f}"

if __name__ == "__main__":
    for path in sys.argv[1:]:
        print("=" * 80)
        print(path)
        vals = parse(path)
        # print all channel names that look temperature-ish
        for name in sorted(vals):
            ln = name.lower()
            if any(k in ln for k in ("clt", "iat", "cool", "temp", "therm", "raw", "adc", "vref", "volt", "bias")):
                print(f"  {name:35s} {summary(vals[name])}")
