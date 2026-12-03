import struct

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
GROUP = 0x0803C004
data = open(BIN, "rb").read()

def rd32(a): return struct.unpack("<I", data[a-BASE:a-BASE+4])[0]
def rd16(a): return struct.unpack("<H", data[a-BASE:a-BASE+2])[0]
def rds16(a): return struct.unpack("<h", data[a-BASE:a-BASE+2])[0]
def rd8(a): return data[a-BASE]

def axis_info(axd):
    step = rd16(axd+8); cnt = rd16(axd+0xa); axp = rd32(axd+0x10)
    return cnt, axp

def dump(id_):
    desc = rd32(GROUP + id_*4)
    t = rd8(desc+1)      # type
    q = rd8(desc+2)      # Q-format
    typ = {0:"scalar",1:"curve",2:"map"}.get(t, f"t{t}")
    if t == 0:
        bp = rd32(desc+8)
        raw = rds16(bp)
        dec = raw / (1<<q) if q < 16 else raw
        print(f"0x{id_:03x}  {typ:6s}  q={q}  raw={raw}  dec={dec:.6g}")
    elif t == 1:
        axd = rd32(desc+8); dp = rd32(desc+0xc)
        n, axp = axis_info(axd)
        vals = [rds16(dp+i*2) for i in range(min(n, 6))]
        decs = [v/(1<<q) for v in vals]
        print(f"0x{id_:03x}  {typ:6s}  q={q}  n={n}  raw[:6]={vals}  dec[:6]={[round(d,4) for d in decs]}")
    elif t == 2:
        xd = rd32(desc+0xc); yd = rd32(desc+0x10); dp = rd32(desc+0x14)
        xn, xp = axis_info(xd); yn, yp = axis_info(yd)
        vals = [rds16(dp+i*2) for i in range(min(xn*yn, 6))]
        decs = [v/(1<<q) for v in vals]
        print(f"0x{id_:03x}  {typ:6s}  q={q}  {xn}x{yn}  raw[:6]={vals}  dec[:6]={[round(d,4) for d in decs]}")

ids = [0x736,0x6dd,0x6de,0x685,0x6ad,0x720,0x722,0x726,0x8ea,0x1dd,0x1e4,0x1e8,
       0x6dc,0x6e5,0x1dc,0x331,0x502,0x734,0x735,0x737,0x721,0x723,0x724,0x725,0x1e5,0x1e7,0x1e9,
       0x9cb,0x6e1,0x6e2,0x6e3,0x6e4,0x732,0x733,0x1e6]
for i in ids:
    dump(i)
