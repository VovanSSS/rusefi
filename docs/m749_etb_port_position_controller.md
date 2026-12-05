# M74.9 STOCK ETB — Position Controller (`FUN_08021920`) — Port-Ready Calibration

Extracted from `Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin` (flash base
`0x08000000`, little-endian). This is the "ready to port" form of the throttle
position regulator tables, with every **DATA** value decoded to Q13 and every
**X-AXIS** bin decoded to engineering units.

Scope: the tables of the position regulator `FUN_08021920` (`@ 0x08021920`) and
the two output-stage tables read by `FUN_08020ed0` (`@ 0x08020ED0`).

---

## 0. Decode conventions

- **Calibration group table** at `0x0803C004`:
  `group[id] = *(u32)(0x0803C004 + id*4)` = descriptor address.
- **Descriptor layout** (offsets from descriptor base):
  - `+1` = type: `0` scalar / `1` curve / `2` map
  - `+2` = metadata (observed `0x04` vs `0x0C`; **not** the Q)
  - `+4` = N (curve) / X-dim (map); also the **row stride** for indexed curve reads
  - `+6` = Y (map) / row count (indexed curve)
  - `+8` = scalar **data** ptr / curve **axis-desc** ptr
  - `+0xC` = curve **data** ptr
  - `+0x14` = map data ptr
- **Axis descriptor** (a curve's `desc+8`):
  - `+0` = data type (`1` = int8, `2` = int16)
  - `+4` = RAM input pointer (8.8 fixed "index.fraction" is written here)
  - `+8` = step (search/coarse-binning hint, **not** the data scale)
  - `+0xA` = point count `n-1`
  - `+0x10` = axis **data** (bins) ptr
- **DATA** for these regulator curves is **Q13**: `value = raw / 8192`.
- **AXIS** bins are stored in the raw *input* unit of each curve, not Q13.

### Axis engineering scale

The position / error / Δ quantities share one integer scale:

> **full scale = 25600 counts = 100 %**, i.e. **`% = raw / 256`**.

This is pinned by the two explicit feed-forward ranges:

| curve | declared range | raw endpoints | ⇒ 100 % |
|---|---|---|---|
| FF1 (`0x13b`) | error ±10 % | `±2560` | `25600` |
| FF2 (`0x13d`) | error ±1 % | `±256` | `25600` |

Battery voltage uses its own ADC scale: **`V ≈ raw / 820`** (see `0x145`).

---

## 1. Table dump

Each entry lists the decoded **DATA** (Q13) and the decoded **X-AXIS** bins.
`desc` / `data` / `axis-data` are flash addresses for traceability.

### 1.1 P (damping) — `0x141`

- type **curve**, N = **12**, Q = **13**, axis = **Δerror** (RAM input `0x20000D2C`)
- `desc=0x080463B8`, `data=0x08065584`, `axis-data=0x08060338` (axis type int16)

| # | X raw | X = Δerror (%) | DATA raw | DATA (Q13) |
|---|---|---|---|---|
| 0 | −912 | −3.5625 | 4480 | +0.546875 |
| 1 | −400 | −1.5625 | 3456 | +0.421875 |
| 2 | −208 | −0.8125 | 2176 | +0.265625 |
| 3 | −144 | −0.5625 | 1280 | +0.15625 |
| 4 | −80 | −0.3125 | 512 | +0.0625 |
| 5 | −16 | −0.0625 | 0 | 0.0 |
| 6 | +16 | +0.0625 | 0 | 0.0 |
| 7 | +80 | +0.3125 | −512 | −0.0625 |
| 8 | +144 | +0.5625 | −1280 | −0.15625 |
| 9 | +208 | +0.8125 | −2176 | −0.265625 |
| 10 | +400 | +1.5625 | −3456 | −0.421875 |
| 11 | +912 | +3.5625 | −4480 | −0.546875 |

---

### 1.2 I-input — `0x139`

- type **curve**, N = **16**, Q = **13**, axis = **target − reference (position)** (RAM input `0x20000D24`)
- `desc=0x0804643C`, `data=0x08065628`, `axis-data=0x08060310` (axis type int16)

| # | X raw | X = position (%) | DATA raw | DATA (Q13) |
|---|---|---|---|---|
| 0 | −1216 | −4.75 | 3072 | +0.375 |
| 1 | −960 | −3.75 | 2944 | +0.359375 |
| 2 | −608 | −2.375 | 2560 | +0.3125 |
| 3 | −384 | −1.5 | 2432 | +0.296875 |
| 4 | −224 | −0.875 | 2304 | +0.28125 |
| 5 | −96 | −0.375 | 2176 | +0.265625 |
| 6 | −32 | −0.125 | 1536 | +0.1875 |
| 7 | 0 | 0.0 | −256 | −0.03125 |
| 8 | +32 | +0.125 | −1280 | −0.15625 |
| 9 | +96 | +0.375 | −2560 | −0.3125 |
| 10 | +224 | +0.875 | −2432 | −0.296875 |
| 11 | +480 | +1.875 | −2688 | −0.328125 |
| 12 | +928 | +3.625 | −2688 | −0.328125 |
| 13 | +1536 | +6.0 | −2816 | −0.34375 |
| 14 | +2784 | +10.875 | −2944 | −0.359375 |
| 15 | +5088 | +19.875 | −2944 | −0.359375 |

---

### 1.3 I-filter (low-pass) — `0x13a`

- type **scalar**, dims = **1×1**, Q = **13**
- `desc=0x08046430`, `data=0x08065624`

| DATA raw | DATA (Q13) |
|---|---|
| 4915 | 0.599976 ≈ **0.60** |

---

### 1.4 FF1 (coarse feed-forward) — `0x13b`

- type **curve**, N = **10**, Q = **13**, axis = **error ±10 %** (RAM input `0x20000D30`)
- `desc=0x0804646C`, `data=0x08065690`, `axis-data=0x08060350` (axis type int16)

| # | X raw | X = error (%) | DATA raw | DATA (Q13) |
|---|---|---|---|---|
| 0 | −2560 | −10.0 | 8320 | +1.015625 |
| 1 | −1920 | −7.5 | 4800 | +0.5859375 |
| 2 | −1280 | −5.0 | 3840 | +0.46875 |
| 3 | −640 | −2.5 | 1920 | +0.234375 |
| 4 | −320 | −1.25 | 960 | +0.1171875 |
| 5 | +320 | +1.25 | −960 | −0.1171875 |
| 6 | +640 | +2.5 | −1920 | −0.234375 |
| 7 | +1280 | +5.0 | −3840 | −0.46875 |
| 8 | +1920 | +7.5 | −4800 | −0.5859375 |
| 9 | +2560 | +10.0 | −7680 | −0.9375 |

---

### 1.5 FF2 (fine feed-forward) — `0x13d`

- type **curve**, N = **4**, Q = **13**, axis = **error ±1 %** (RAM input `0x20000D28`)
- `desc=0x0804644C`, `data=0x08065648`, `axis-data=0x08060330` (axis type int16)

| # | X raw | X = error (%) | DATA raw | DATA (Q13) |
|---|---|---|---|---|
| 0 | −256 | −1.0 | 1280 | +0.15625 |
| 1 | −16 | −0.0625 | 192 | +0.0234375 |
| 2 | +16 | +0.0625 | −192 | −0.0234375 |
| 3 | +256 | +1.0 | −1280 | −0.15625 |

---

### 1.6 FF-scale — `0x13c` (2-row table: sign-of-error × error)

⚠️ **Not a plain 16-point curve.** `FUN_08021920` reads it via the *indexed* accessor
`FUN_08004978(ctx, 0x13c, sign)` where `sign = (~error >> 31) & 1` is **0 for negative
error, 1 for positive error**. The `+6` field (`=2`) is the row count and `+4` (`=16`)
is the per-row stride, so it is effectively a **2×16** table:

- row index = **sign of error** (`0` = error<0, `1` = error≥0)
- column axis = **target − reference (error)** (shares the I-input axis `0x08040060`, bins §1.2)

| # | position X raw | X (%) | row 0 (err<0) raw | row 0 (Q13) | row 1 (err≥0) raw | row 1 (Q13) |
|---|---|---|---|---|---|---|
| 0 | −1216 | −4.75 | 9830 | 1.19995 | 9830 | 1.19995 |
| 1 | −960 | −3.75 | 9830 | 1.19995 | 9830 | 1.19995 |
| 2 | −608 | −2.375 | 9830 | 1.19995 | 9830 | 1.19995 |
| 3 | −384 | −1.5 | 9830 | 1.19995 | 9830 | 1.19995 |
| 4 | −224 | −0.875 | 8192 | 1.0 | 9011 | 1.09998 |
| 5 | −96 | −0.375 | 8192 | 1.0 | 8602 | 1.05005 |
| 6 | −32 | −0.125 | 8192 | 1.0 | 8192 | 1.0 |
| 7 | 0 | 0.0 | 8192 | 1.0 | 8192 | 1.0 |
| 8 | +32 | +0.125 | 8192 | 1.0 | 8192 | 1.0 |
| 9 | +96 | +0.375 | 8192 | 1.0 | 8192 | 1.0 |
| 10 | +224 | +0.875 | 8192 | 1.0 | 8192 | 1.0 |
| 11 | +480 | +1.875 | 8192 | 1.0 | 8192 | 1.0 |
| 12 | +928 | +3.625 | 8192 | 1.0 | 8192 | 1.0 |
| 13 | +1536 | +6.0 | 7782 | 0.94995 | 7782 | 0.94995 |
| 14 | +2784 | +10.875 | 7351 | 0.89734 | 7351 | 0.89734 |
| 15 | +5088 | +19.875 | 6554 | 0.80005 | 6554 | 0.80005 |

`desc=0x0804645C`, `data=0x08065650` (row 1 begins at `0x08065670`), `axis-data=0x08060310`.

The feed-forward term is `(FF1 + FF2) * FF-scale`; the two rows differ only in the
near-zero error band (cols 4–5), i.e. the gain is shaped slightly differently on
each side of zero error.

---

### 1.7 I2 (second integral) — `0x13e`

- type **curve**, N = **12**, Q = **13**, axis = **previous target − actual** (`ref2 − actual`; RAM input `0x20000D14`, ref2 `0x20001CBC`)
- `desc=0x080463E4`, `data=0x080655BC`, `axis-data=0x080602E0` (axis type int16)

| # | X raw | X (%) | DATA raw | DATA (Q13) |
|---|---|---|---|---|
| 0 | −768 | −3.0 | 4 | +0.000488 |
| 1 | −512 | −2.0 | 22 | +0.002686 |
| 2 | −256 | −1.0 | 22 | +0.002686 |
| 3 | −112 | −0.4375 | 26 | +0.003174 |
| 4 | −32 | −0.125 | 11 | +0.001343 |
| 5 | −16 | −0.0625 | 5 | +0.000610 |
| 6 | +16 | +0.0625 | −5 | −0.000610 |
| 7 | +32 | +0.125 | −11 | −0.001343 |
| 8 | +112 | +0.4375 | −26 | −0.003174 |
| 9 | +256 | +1.0 | −22 | −0.002686 |
| 10 | +512 | +2.0 | −22 | −0.002686 |
| 11 | +768 | +3.0 | −4 | −0.000488 |

---

### 1.8 I2-clamp — `0x13f`

- type **curve**, N = **12**, Q = **13**, axis = **fact − reference** (RAM input `0x20000D20`)
- `desc=0x080463C8`, `data=0x0806559C`, `axis-data=0x080602F8` (axis type int16)

| # | X raw | X (%) | DATA raw | DATA (Q13) |
|---|---|---|---|---|
| 0 | −384 | −1.5 | 8192 | 1.0 |
| 1 | −256 | −1.0 | 8192 | 1.0 |
| 2 | −128 | −0.5 | 8192 | 1.0 |
| 3 | −64 | −0.25 | 8192 | 1.0 |
| 4 | −32 | −0.125 | 8192 | 1.0 |
| 5 | −16 | −0.0625 | 8192 | 1.0 |
| 6 | +16 | +0.0625 | 8192 | 1.0 |
| 7 | +32 | +0.125 | 8192 | 1.0 |
| 8 | +64 | +0.25 | 8192 | 1.0 |
| 9 | +128 | +0.5 | 8192 | 1.0 |
| 10 | +256 | +1.0 | 8192 | 1.0 |
| 11 | +384 | +1.5 | 8192 | 1.0 |

All DATA = `8192` (= **1.0**); the clamp is effectively disabled by calibration.

---

### 1.9 I2-limit — `0x140` (2-element array)

- type **scalar** (indexed), N = **2**, Q = **13** (values stored as 32-bit)
- `desc=0x080463D8`, `data=0x080655B4`

| index | DATA raw (32-bit) | contribution (Q13) |
|---|---|---|
| 0 | −1280 << 16 | −0.3125 |
| 1 | +1280 << 16 | +0.3125 |

Read as `FUN_080049a6(ctx, 0x140, 0)` and `(…, 0x140, 1)` — the I2 accumulator
limits, **symmetric ±0.3125** (contribution `I2acc >> 15` = ±2560 Q13).

---

### 1.10 D (derivative) — `0x142`

- type **curve**, N = **12**, Q = **13**, axis = **previous target − actual** (`ref2 − actual`) — **shared with I2 (`0x13e`)**, not P.
  (axis-desc `0x0803FF98`, RAM input `0x20000D14`, ref2 `0x20001CBC`; corrects the “same axis as P?” guess.)
- `desc=0x08046410`, `data=0x080655F0`, `axis-data=0x080602E0`

| # | X raw | X (%) | DATA raw | DATA (Q13) |
|---|---|---|---|---|
| 0…11 | −768…+768 | −3.0…+3.0 | 0 | 0.0 |

All DATA = `0` (derivative term disabled by calibration).

---

### 1.11 D-scale — `0x143`

- type **curve**, N = **12**, Q = **13**, axis = **fact − reference** — **shared with I2-clamp (`0x13f`)**
  (axis-desc `0x08040014`, RAM input `0x20000D20`)
- `desc=0x080463F4`, `data=0x080655D4`, `axis-data=0x080602F8`

| # | X raw | X (%) | DATA raw | DATA (Q13) |
|---|---|---|---|---|
| 0 | −384 | −1.5 | 4096 | 0.5 |
| 1 | −256 | −1.0 | 5734 | 0.69995 |
| 2 | −128 | −0.5 | 5734 | 0.69995 |
| 3 | −64 | −0.25 | 5734 | 0.69995 |
| 4 | −32 | −0.125 | 5734 | 0.69995 |
| 5 | −16 | −0.0625 | 5734 | 0.69995 |
| 6 | +16 | +0.0625 | 5734 | 0.69995 |
| 7 | +32 | +0.125 | 5734 | 0.69995 |
| 8 | +64 | +0.25 | 5734 | 0.69995 |
| 9 | +128 | +0.5 | 5734 | 0.69995 |
| 10 | +256 | +1.0 | 5734 | 0.69995 |
| 11 | +384 | +1.5 | 4096 | 0.5 |

Effective D term = `D(0x142) * D-scale(0x143)`.

---

### 1.12 out-gain (Ubat compensation) — `0x145`

- type **curve**, N = **14**, Q = **13**, axis = **battery voltage** (RAM input `0x20000F70`)
- `desc=0x08046420`, `data=0x08065608`, `axis-data=0x0806110C` (axis type int16, step `820`)

Axis decode: **`V = raw / 820`** (ADC ≈ 820 counts/V; bins sit at `6.0…19.0 V`
in 1 V steps with a −12-count ADC offset: `raw = 820·V − 12`).

| # | X raw | X (V) | DATA raw | DATA (Q13) |
|---|---|---|---|---|
| 0 | 4908 | ≈5.99 | 9830 | 1.19995 |
| 1 | 5728 | ≈6.99 | 9830 | 1.19995 |
| 2 | 6548 | ≈7.99 | 9830 | 1.19995 |
| 3 | 7368 | ≈8.99 | 9421 | 1.15002 |
| 4 | 8188 | ≈9.99 | 9421 | 1.15002 |
| 5 | 9008 | ≈10.99 | 9175 | 1.11999 |
| 6 | 9828 | ≈11.99 | 8929 | 1.08997 |
| 7 | 10648 | ≈12.99 | 8684 | 1.06006 |
| 8 | 11468 | ≈13.99 | 8531 | 1.04138 |
| 9 | 12288 | ≈14.99 | 7782 | 0.94995 |
| 10 | 13108 | ≈15.99 | 7782 | 0.94995 |
| 11 | 13928 | ≈16.99 | 7782 | 0.94995 |
| 12 | 14748 | ≈17.99 | 7782 | 0.94995 |
| 13 | 15568 | ≈18.99 | 7782 | 0.94995 |

This is the battery-voltage compensation applied to the final duty
(`iVar12 = outGain(0x145) * rawPid` in `FUN_08021920`).

---

### 1.13 duty max — `0x49e` (2-element array)

- type **scalar** (indexed), N = **2**, Q = **13**
- `desc=0x08046488`, `data=0x080656A8`

| index | DATA raw | DATA (Q13) | meaning |
|---|---|---|---|
| 0 | −10240 | −1.25 | negative-direction max |
| 1 | +10240 | +1.25 | positive-direction max |

---

### 1.14 duty min — `0x49f` (2-element array)

- type **scalar** (indexed), N = **2**, Q = **13**
- `desc=0x08046494`, `data=0x080656AC`

| index | DATA raw | DATA (Q13) | meaning |
|---|---|---|---|
| 0 | −384 | −0.046875 | negative-direction min magnitude |
| 1 | +384 | +0.046875 | positive-direction min magnitude |

Together `0x49e`/`0x49f` implement a signed deadzone clamp: `|duty| ∈ [0.046875, 1.25]`
with the sign preserved.

---

### 1.15 direction — `0x146` (output stage, from `FUN_08020ed0`)

- type **scalar** (indexed), N = **2**, element width = **int8** (read byte-wise by `FUN_0800494a`)
- `desc=0x0804647C`, `data=0x080656A4` (raw bytes `01 00 FF FF`)

| index | value (int8) | selected when |
|---|---|---|
| 0 | 1 | duty < 0 |
| 1 | 0 | duty ≥ 0 |

Role: **H-bridge direction select flag** (`~duty >> 31` picks the index). Not Q13.

---

### 1.16 magnitude gain — `0x147` (output stage, from `FUN_08020ed0`)

- type **scalar**, dims = **1×1** (plain integer gain, **not** Q13)
- `desc=0x080464A0`, `data=0x080656B0`

| DATA raw | value |
|---|---|
| 1332 | 1332 |

Role: converts the controller duty into PWM magnitude:
`mag = round(1332 · |duty| / 12800)` (fixed-point `×0x51EB851F >> 46`, then `<< 2`).

---

### 1.17 slew step — `0x149` (target reference generator, from `FUN_08021920`)

- type **scalar** (indexed), N = **2**, Q = **13**
- `desc=0x080464D0`, `data=0x080656BC`

| index | DATA raw | X (%) = raw/256 | meaning |
|---|---|---|---|
| 0 | 640 | 2.5 | coarse slew step (mid-range / away from stop) |
| 1 | 32 | 0.125 | fine slew step (toward the stop) |

Per-cycle target slew limit, selected by the band thresholds `0x14a` (§1.18).

### 1.18 slew threshold — `0x14a` (target reference generator, from `FUN_08021920`)

- type **scalar** (indexed), N = **2**, Q = **13**
- `desc=0x080464DC`, `data=0x080656C0`

| index | DATA raw | X (%) = raw/256 | meaning |
|---|---|---|---|
| 0 | 512 | 2.0 | closed-stop band threshold |
| 1 | 11520 | 45.0 | open-stop band threshold |

These pick which `0x149` step applies: near the stops (≤2% or ≥45%) the target moves at
the fine `0.125%/cycle`, otherwise at the coarse `2.5%/cycle`. A band-edge crossing clamps
the target to `[1.875%, 45.125%]` (`0x14a ∓ 0x149[1]`). See
`m749_etb_port_controller_structure.md` §1.4 for the full A/B/ref2 state machine.

---

## 2. Verification against known raw list

Every DATA value matches the provided known-raw list (Q13, `÷8192`).

| Table | ID | known raw (task) | extracted raw | ✓ |
|---|---|---|---|---|
| P | 0x141 | 4480,3456,2176,1280,512,0,0,−512,−1280,−2176,−3456,−4480 | identical | ✅ |
| I-input | 0x139 | 3072,2944,2560,2432,2304,2176,1536,−256,−1280,−2560,−2432,−2688,−2688,−2816,−2944,−2944 | identical | ✅ |
| I-filter | 0x13a | 4915 (=0.60) | 4915 | ✅ |
| I2 | 0x13e | 4,22,22,26,11,5,−5,−11,−26,−22,−22,−4 | identical | ✅ |
| I2-clamp | 0x13f | all 8192 (=1.0) | identical | ✅ |
| I2-limit | 0x140 | [−1280<<16, +1280<<16] (32-bit) | [−1280<<16, +1280<<16] → ±0.3125 | ✅ |
| D | 0x142 | all 0 | identical | ✅ |
| D-scale | 0x143 | 4096,5734,…,4096 | identical | ✅ |
| FF1 | 0x13b | 8320,4800,3840,1920,960,−960,−1920,−3840,−4800,−7680 | identical | ✅ |
| FF2 | 0x13d | 1280,192,−192,−1280 | identical | ✅ |
| FF-scale | 0x13c | 9830,9830,9830,9830,8192,8192,8192,8192,8192,8192,8192,8192,8192,7782,7351,6554 | identical (row 0); row 1 differs only at cols 4–5 (9011, 8602) | ✅ |
| out-gain | 0x145 | 9830,9830,9830,9421,9421,9175,8929,8684,8531,7782,7782,7782,7782,7782 | identical | ✅ |
| duty max | 0x49e | −10240 (=−1.25) | [−10240, +10240] | ✅ |
| duty min | 0x49f | −384 (=−0.046875) | [−384, +384] | ✅ |

Notes:
- `0x140`, `0x49e`, `0x49f`, `0x146` are indexed arrays (N=2); the task lists
  only one element for `0x49e`/`0x49f` (the index-0 / negative-direction value).
- `0x146` is an **int8** table (firmware reads bytes), so `[1, 0]` — the int16
  view `[1, −1]` is **not** what the firmware consumes.

---

## 3. rusEFI mapping

rusEFI ETB primitives (see `firmware/controllers/actuators/electronic_throttle.cpp`):

- `config->etbBiasBins[]` / `config->etbBiasValues[]` — open-loop bias curve,
  `interpolate2d(target, bins, values)` in `EtbController::getOpenLoop()`.
- `pid_s etb = { pFactor, iFactor, dFactor, offset, periodMs, minValue, maxValue }`
  (`setEtbPID(p, i, d)` in `default_base_engine.cpp`).
- `etb_iTermMin` / `etb_iTermMax` — integrator wind-up limits.

| M74.9 table | rusEFI destination | notes |
|---|---|---|
| FF1 (`0x13b`) + FF2 (`0x13d`) | **`etbBiasValues`** (+ `etbBiasBins`) | M74.9 FF is indexed by **error** (`±10 %` coarse + `±1 %` fine) and scaled by FF-scale; rusEFI bias is indexed by **target** (`0…100 %`). Re-bin/merge onto the target axis. |
| FF-scale (`0x13c`) | fold into the bias table (sign/shape term) | rusEFI has no separate sign-of-error gain; bake its effect into the bias values or add a small table if the asymmetry is required. |
| P (`0x141`) | `etb.pFactor` | Q13 → rusEFI gain units. |
| I-input (`0x139`) + I-filter (`0x13a`) | `etb.iFactor` | `0x13a` (0.60) is a 1st-order integrator input filter; rusEFI may need a separate LPF or folded gain. |
| I2 (`0x13e`) | second integrator — **no direct rusEFI equivalent** | `0x13e`/`0x13f`/`0x140` form a double-integral path; rusEFI `pid_s` has a single integrator — extend or fold into `etb.iFactor`. |
| I2-clamp (`0x13f`) / I2-limit (`0x140`) | `etb_iTermMin` / `etb_iTermMax` (analog) | `0x13f` = 1.0 (disabled); `0x140` = symmetric ±0.3125 (32-bit `[−1280<<16, +1280<<16]`). |
| D (`0x142`) × D-scale (`0x143`) | `etb.dFactor` | D data is all-zero (disabled) in this calibration. |
| out-gain (`0x145`) | **NEW Ubat-gain table** | new `etbUbatGainBins`/`etbUbatGainValues` (bins in V, 6…19 V) multiplying the PID output before the duty clamp. |
| duty max (`0x49e`) | `etb.maxValue` | ±1.25 → ±125 % (or clamp 100 %). |
| duty min (`0x49f`) | `etb.minValue` (deadzone) | ±0.046875 → ±4.6875 % minimum magnitude. |
| direction (`0x146`) / magnitude gain (`0x147`) | motor-driver layer (H-bridge) | handled by the DC-motor driver, not the PID; magnitude scaling = `1332·|duty|/12800`. |

---

## 4. Key structural findings (vs. the task sketch)

1. **FF-scale (`0x13c`) is 2×16, not a 16-point curve** — the “sign of error”
   is the **row index** (`FUN_08004978(ctx, 0x13c, sign)`), and the 16 columns are
   the **target − reference (error)** axis (shared with `0x139`). Row 0 = negative error,
   row 1 = positive error; they differ only in the near-zero band.
2. **D (`0x142`) shares the I2 axis (`0x0803FF98`), not the P axis.**
   D-scale (`0x143`) shares the I2-clamp axis (`0x08040014`).
   ⚠️ Corrected (2026-12-04): that shared axis is **`ref2 − actual`** — the previous
   target `ref2` (RAM `0x20001CBC`) minus `actual` — **not** `reference − actual`
   (consensus). I2 and D are indexed by the *previous target*, not by the consensus.
3. **`0x49e`/`0x49f`/`0x140`/`0x146` are 2-element indexed arrays** (scalar type
   with N=2), not single scalars. `0x146` is read **byte-wise**.
4. **Axis `step` field is a search hint, not the data scale.** The physical scale
   is derived from the declared FF ranges (25600 = 100 %) and the battery ADC
   (820 counts/V).
5. **Target slew-rate limiter `0x149`/`0x14a`** (separate pre-stage, now ported):
   `B = clamp(rawTarget, B−L, B+L)` with `L = ±2.5%/cycle` for `2% < pos < 45%`, else
   `±0.125%/cycle`; `0x149 = {640, 32} = {2.5%, 0.125%}`, `0x14a = {512, 11520} =
   {2%, 45%}`. `ref2` (prev target) is the limiter output feeding the I2/D axis.
