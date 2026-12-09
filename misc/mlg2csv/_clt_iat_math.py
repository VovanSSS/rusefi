#!/usr/bin/env python3
"""Numerical analysis of m74_9 stock CLT/IAT residual error.

Reproduces rusEFI's Steinhart-Hart (thermistor_func.cpp) and linear table
interpolation (interpolate2d), then inverts R_pullup_stock from the logs.
"""
import math

# ---- rusEFI thermistor (exact port of ThermistorFunc::configure/convert) ----
class Thermistor:
    def __init__(self, r1, t1, r2, t2, r3, t3):
        l1, l2, l3 = math.log(r1), math.log(r2), math.log(r3)
        y1 = 1/(t1+273.15); y2 = 1/(t2+273.15); y3 = 1/(t3+273.15)
        u2 = (y2-y1)/(l2-l1); u3 = (y3-y1)/(l3-l1)
        self.c = ((u3-u2)/(l3-l2))/(l1+l2+l3)
        self.b = u2 - self.c*(l1*l1+l1*l2+l2*l2)
        self.a = y1 - (self.b + l1*l1*self.c)*l1
    def tempC(self, ohms):
        l = math.log(ohms); l3 = l*l*l
        return 1.0/(self.a + self.b*l + self.c*l3) - 273.15

# CLT from 21129-1.msq: (-40,100700),(25,2796),(100,177)
CLT = Thermistor(100700, -40, 2796, 25, 177, 100)
# IAT from board/msq: (-20,15458),(40,1174),(110,144.2)
IAT = Thermistor(15458, -20, 1174, 40, 144.2, 110)

# ---- stock tables (bins = X/1023, values = degC) ----
clt_bins = [0.041056,0.056696,0.072336,0.103617,0.134897,0.166178,0.228739,
            0.291300,0.416422,0.541544,0.666667,0.791789,0.854350,0.916911,
            0.948192,0.963832,0.979472]
clt_vals = [123.68,107.85,100.38,87.98,79.23,72.08,60.69,52.27,38.37,
            27.35,15.21,2.80,-5.88,-17.13,-26.70,-31.17,-41.52]
iat_bins = [0.043011,0.074291,0.105572,0.136852,0.168133,0.199413,0.230694,
            0.293255,0.355816,0.480938,0.606061,0.731183,0.793744,0.856305,
            0.887585,0.918866,0.950146]
iat_vals = [121.38,101.61,86.80,77.98,69.97,62.52,57.09,47.14,38.67,
            25.30,11.59,-1.29,-8.77,-17.83,-24.63,-31.05,-41.44]

def interp(x, bins, vals):
    if x <= bins[0]: return vals[0]
    if x >= bins[-1]: return vals[-1]
    for i in range(len(bins)-1):
        if bins[i] <= x <= bins[i+1]:
            f = (x-bins[i])/(bins[i+1]-bins[i])
            return vals[i] + f*(vals[i+1]-vals[i])
    return vals[-1]

def inv_table(T, bins, vals):
    """Find ratio so interp(ratio)=T (clamped)."""
    if T >= vals[0]: return bins[0]
    if T <= vals[-1]: return bins[-1]
    for i in range(len(vals)-1):
        if vals[i] >= T >= vals[i+1]:
            f = (T-vals[i])/(vals[i+1]-vals[i])
            return bins[i] + f*(bins[i+1]-bins[i])
    return bins[-1]

V_SUPPLY = 5.0
R_CLONE  = 1500.0   # hardware bias pullup on the clone board (from logs)

def r_from_vnode(v, rp=R_CLONE):
    return rp*v/(V_SUPPLY-v)

print("=== NTC curve sanity: does bias=1500 reproduce reference logs? ===")
# thermistor hot log 13_24
for name,th,rn,vnode,logged_T in [
    ("CLT hot ", CLT, 271.36, 0.766, 86.267),
    ("CLT cold", CLT, 13427.0, 4.4976, -6.74),
    ("IAT hot ", IAT, 1869.4, 2.774, 27.48),
    ("IAT cold", IAT, 9964.1, 4.346, -11.20),
]:
    print(f"  {name}: logged R={rn:8.1f}  SH(R)={th.tempC(rn):7.2f}C  logged T={logged_T:7.2f}C")

print()
print("=== Hot stock log 13_25: reproduce error and invert R_pullup_stock ===")
def analyze(name, th, bins, vals, ratio, r_clone=R_CLONE):
    v = V_SUPPLY*ratio            # ratio = V_node/5
    print(f"  {name}: ratio={ratio:.4f} -> V_node={v:.4f}V", end="")
    if v >= V_SUPPLY:
        print(f"  >= supply -> OPEN CIRCUIT; table={interp(ratio,bins,vals):.2f}")
        return None
    r = r_from_vnode(v, r_clone)
    t_true = th.tempC(r)
    t_tab  = interp(ratio, bins, vals)
    print(f" -> R={r:.1f}ohm")
    print(f"     true(SH)={t_true:7.2f}C   table={t_tab:7.2f}C   err={t_tab-t_true:+.2f}C")
    # ratio the table *wants* for the true temperature
    tgt = inv_table(t_true, bins, vals)
    rp  = r*(1.0/tgt - 1.0)
    print(f"     want ratio={tgt:.5f} -> R_pullup_stock={rp:.1f} ohm")
    return rp

rp_clt_hot = analyze("CLT", CLT, clt_bins, clt_vals, 0.1645)
rp_iat_hot = analyze("IAT", IAT, iat_bins, iat_vals, 0.5587)

print()
print("=== Cold stock logs ===")
analyze("CLT 13_11 (open?)", CLT, clt_bins, clt_vals, 1.0260)
analyze("IAT 13_11", IAT, iat_bins, iat_vals, 0.9670)

print()
print("=== Constancy of R_pullup_stock across ALL 17 table nodes ===")
print("(using clone NTC curve R(T_i); if Rp constant -> same sensor + single pullup)")
def constancy(name, th, bins, vals, r_clone=R_CLONE):
    print(f"  {name}:")
    rps = []
    for X,T in zip(bins, vals):
        # resistance at temperature T on the clone curve
        R = None
        # invert SH numerically: bisection on log R
        lo, hi = math.log(0.1), math.log(2e6)
        for _ in range(200):
            mid = 0.5*(lo+hi)
            if th.tempC(math.exp(mid)) < T:  # higher R -> colder; too cold -> decrease R
                hi = mid
            else:
                lo = mid
        R = math.exp(0.5*(lo+hi))
        rp = R*(1.0/X - 1.0)
        rps.append(rp)
        print(f"     T={T:8.2f}C  X={X:.5f}  R_clone={R:10.1f}  Rp={rp:8.1f}")
    import statistics
    print(f"     mean Rp={statistics.mean(rps):.1f}  stdev={statistics.pstdev(rps):.1f}")
    return rps

constancy("CLT", CLT, clt_bins, clt_vals)
constancy("IAT", IAT, iat_bins, iat_vals)

print()
print("=== What error remains at several temps if ratio uses R+1500 vs R+2200? ===")
def residual(name, th, bins, vals):
    print(f"  {name}:")
    for T in [100, 86, 60, 25, 0, -20, -40]:
        # clone resistance at T
        lo, hi = math.log(0.1), math.log(2e6)
        for _ in range(200):
            mid = 0.5*(lo+hi)
            if th.tempC(math.exp(mid)) < T: hi = mid
            else: lo = mid
        R = math.exp(0.5*(lo+hi))
        tbl_wrong = interp(R/(R+1500.0), bins, vals)   # current behaviour
        tbl_right = interp(R/(R+2200.0), bins, vals)   # with stock pullup
        print(f"     T_true={T:5d}  R={R:9.1f}  cur(R+1500)={tbl_wrong:7.2f} (err {tbl_wrong-T:+.1f})"
              f"  fixed(R+2200)={tbl_right:7.2f} (err {tbl_right-T:+.1f})")
residual("CLT", CLT, clt_bins, clt_vals)
residual("IAT", IAT, iat_bins, iat_vals)
