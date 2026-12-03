import struct

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
GROUP = 0x0803C004
data = open(BIN, "rb").read()

def rd32(a): return struct.unpack("<I", data[a-BASE:a-BASE+4])[0]
def rd16(a): return struct.unpack("<H", data[a-BASE:a-BASE+2])[0]
def rds16(a): return struct.unpack("<h", data[a-BASE:a-BASE+2])[0]

def axis_info(axd):
    # axis descriptor: [8]=step u16, [0xa]=count u16, [0x10]=axis data ptr
    step = rd16(axd + 8)
    cnt = rd16(axd + 0xa)
    axp = rd32(axd + 0x10)
    return step, cnt, axp

def map_dims(desc):
    xd = rd32(desc + 0xc)
    yd = rd32(desc + 0x10)
    dp = rd32(desc + 0x14)
    xs, xn, xp = axis_info(xd)
    ys, yn, yp = axis_info(yd)
    return xn, yn, dp

def dump_map(id_):
    desc = rd32(GROUP + id_*4)
    xn, yn, dp = map_dims(desc)
    vals = [rds16(dp + i*2) for i in range(xn*yn)]
    return xn, yn, vals

for id_ in (0x9cb, 0x6e1, 0x6e2, 0x6e3, 0x6e4):
    xn, yn, vals = dump_map(id_)
    # Q13 -> engineering
    q13 = [v/8192 for v in vals]
    print(f"id 0x{id_:x}: dims={xn}x{yn}  Q13 first8={[round(v,3) for v in q13[:8]]}  last3={[round(v,3) for v in q13[-3:]]}")

# reference from .clb
print()
print("Резерв момента на ХХ.clb  first8 = [4.0, 4.0, 4.0, 4.0, 4.0, 4.0, 3.703, 3.297]  last3=[6.25,6.25,6.25]")
print("Резерв момента на ХХ 2.clb first8 = [5.25,5.25,5.25,5.25,5.25,4.0,3.703,3.297] last3=[6.25,6.25,6.25]")
