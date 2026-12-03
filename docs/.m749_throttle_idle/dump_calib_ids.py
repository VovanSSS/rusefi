import struct, sys

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000
data = open(BIN, "rb").read()

def rd32(a): return struct.unpack("<I", data[a-BASE:a-BASE+4])[0]
def rd16(a): return struct.unpack("<H", data[a-BASE:a-BASE+2])[0]
def rds16(a): return struct.unpack("<h", data[a-BASE:a-BASE+2])[0]
def rd8(a): return data[a-BASE]

GROUP = 0x0803C004

def dump_scalar(desc, idx=0):
    base = rd32(desc + 8)
    return [rds16(base + i*2) for i in range(idx+1)]

def dump_curve(desc):
    # desc[8]=axis descr, desc[0xc]=data; axis descr[4]=input ptr
    axisd = rd32(desc + 8)
    datap = rd32(desc + 0xc)
    # axis descr layout: [0]=flags/type,[4]=RAM in ptr; axis data via [0x10]? use heuristic
    return datap, axisd

def main(ids):
    for id_ in ids:
        desc = rd32(GROUP + id_*4)
        t = rd8(desc + 1)
        tag = {0:"scalar",1:"curve",2:"map"}.get(t, f"type{t}")
        line = f"id 0x{id_:x} ({id_})  desc=0x{desc:08X}  type={tag}"
        if t == 0:
            vals = dump_scalar(desc)
            line += f"  scalar[0]={vals[0]}"
        elif t == 1:
            datap, axisd = dump_curve(desc)
            # count/stride unknown; try reading a few 16-bit values from data
            vals = [rds16(datap + i*2) for i in range(6)]
            line += f"  data@0x{datap:08X} first6={vals}"
        elif t == 2:
            xd = rd32(desc + 0xc); yd = rd32(desc + 0x10); dp = rd32(desc + 0x14)
            line += f"  Xaxis_d=0x{xd:08X} Yaxis_d=0x{yd:08X} data=0x{dp:08X}"
        print(line)

if __name__ == "__main__":
    ids = [int(x,0) for x in sys.argv[1:]]
    main(ids)
