# m74_9 STOCK idle calibration — ready-to-port

Extracted from `Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin` (flash base
`0x08000000`, little-endian) and cross-checked against the decoded `.clb` export
in `docs/clb/`.

Calibration layer (verified against decompiled accessors + flash):

- group table `0x0803C004`: `group[id] = *(u32)(0x0803C004 + id*4)` = descriptor address.
- descriptor: `+1` = type (0 scalar / 1 curve / 2 map), `+2` = metadata (NOT the decode Q),
  `+4` = N (curve) or X (map), `+6` = Y (map), `+8` = scalar data ptr / curve axis-desc ptr,
  `+0xC` = curve data ptr / map X-axis-desc ptr, `+0x10` = map Y-axis-desc ptr,
  `+0x14` = map data ptr.
- axis desc: `+0` = data type (1 = int8, 2 = int16), `+4` = RAM input, `+8` = step,
  `+0xA` = point count **n−1**, `+0x10` = axis data ptr (so the axis holds `cnt+1` points).

Units convention used throughout this stock firmware: **rpm = Q1 (×2)**, load % = Q6 (×64),
CLT = Q7 (°C ×128), torque Nm = Q6 (×64).

---

## rusEFI mapping (summary)

| rusEFI field | stock ID | dims / value |
|---|---|---|
| `idleTargetRpmTable` | 0x30e (КПП выкл.), 0x30f (КПП вкл.) | 3 modes × 16 CLT bins (rpm, Q1) |
| `idleTorqueReserve1` | 0x6e1 | 8×8 (rpm × load %, Nm) |
| `idleTorqueReserve2` | 0x6e2 | 8×8 (rpm × load %, Nm) |
| `idleTorqueReserveLaunch` | 0x6e3 | 8×8 (rpm × load %, Nm) |
| `idleTorqueReserveDrivability` | 0x6e4 | 9×8 (rpm × index, Nm) |
| `idleTimingPid` | 0x6b2/0x6b3/0x6b4/0x6b5 | P = 0.4004 °/rpm, I = 0.0519 °/rpm/s, clamp −15…+20 ° |
| `idleRpmPid` (air) | 0x478/0x479/0x480/0x481/0x482/0x484/0x486 | see §3 (Q13) |
| reserve ramp rates | 0x6de/0x6dd/0x6ad/0x685 | see §5 |

---

## 1. Target idle RPM (BASE) — `idleTargetRpmTable`

Both are type-1 "curve" descriptors whose data pointer addresses **three stacked
16-point curves** (3 modes). Q1 (÷2) → rpm. CLT axis is shared, Q7 (°C ×128).

- **0x30f** = `Базовые обороты ХХ (КПП вкл.)` — gear engaged.
- **0x30e** = `Базовые обороты ХХ (КПП выкл.)` — gear disengaged.

CLT axis (16 bins, °C): −40, −30, −20, −10, 0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110.

Modes (from the `.clb` Z labels): `0:ХХ` = idle, `1:ХХвход` = idle entry, `2:ХХвыход` = idle exit.

### 0x30f — КПП вкл. (rpm)

| CLT °C | −40 | −30 | −20 | −10 | 0 | 10 | 20 | 30 | 40 | 50 | 60 | 70 | 80 | 90 | 100 | 110 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0:ХХ | 1400 | 1300 | 1200 | 1150 | 1125 | 1100 | 1075 | 1050 | 1025 | 980 | 930 | 900 | 900 | 900 | 900 | 900 |
| 1:ХХвход | 2400 | 2375 | 2350 | 2300 | 2100 | 1850 | 1550 | 1400 | 1300 | 1300 | 1300 | 1300 | 1300 | 1300 | 1300 | 1300 |
| 2:ХХвыход | 2500 | 2475 | 2450 | 2400 | 2200 | 1950 | 1750 | 1650 | 1600 | 1600 | 1600 | 1600 | 1600 | 1600 | 1600 | 1600 |

### 0x30e — КПП выкл. (rpm)

| CLT °C | −40 | −30 | −20 | −10 | 0 | 10 | 20 | 30 | 40 | 50 | 60 | 70 | 80 | 90 | 100 | 110 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0:ХХ | 1400 | 1300 | 1200 | 1150 | 1125 | 1100 | 1075 | 1050 | 1025 | 980 | 930 | 840 | 840 | 840 | 840 | 840 |
| 1:ХХвход | 2400 | 2375 | 2350 | 2300 | 2100 | 1850 | 1650 | 1450 | 1325 | 1250 | 1250 | 1250 | 1250 | 1250 | 1250 | 1250 |
| 2:ХХвыход | 2500 | 2475 | 2450 | 2400 | 2200 | 1950 | 1750 | 1550 | 1425 | 1350 | 1350 | 1350 | 1350 | 1350 | 1350 | 1350 |

---

## 2. Idle torque reserve maps (Q6, Nm)

All maps are row-major: each load row is a contiguous block of rpm values (rpm varies
fastest). X = rpm (Q1 ÷2), Y = load % (Q6 ÷64) — except 0x6e4 whose Y is an int8 index 0..7.

### 0x6e1 — `Резерв момента на ХХ` (8×8) → `idleTorqueReserve1`

X (rpm): 600, 750, 900, 1050, 1200, 1350, 1500, 1800.
Y (load %): 15, 20, 40, 60, 80, 100, 120, 140.

| load % \ rpm | 600 | 750 | 900 | 1050 | 1200 | 1350 | 1500 | 1800 |
|---|---|---|---|---|---|---|---|---|
| 15 | 4.0 | 4.0 | 4.0 | 4.0 | 4.0 | 4.0 | 3.703 | 3.297 |
| 20 | 5.0 | 4.0 | 4.0 | 4.0 | 4.0 | 4.0 | 3.703 | 3.297 |
| 40 | 6.0 | 4.5 | 4.5 | 4.5 | 4.0 | 4.0 | 3.703 | 3.297 |
| 60 | 7.0 | 6.5 | 6.0 | 5.0 | 4.406 | 4.0 | 3.703 | 3.297 |
| 80 | 7.688 | 7.078 | 6.203 | 5.578 | 4.875 | 4.5 | 4.203 | 3.797 |
| 100 | 8.5 | 7.719 | 6.891 | 6.172 | 5.375 | 5.0 | 5.0 | 5.0 |
| 120 | 9.25 | 8.313 | 7.375 | 6.438 | 6.0 | 6.0 | 6.0 | 6.0 |
| 140 | 10.0 | 8.75 | 7.5 | 6.609 | 6.25 | 6.25 | 6.25 | 6.25 |

### 0x6e2 — `Резерв момента на ХХ 2` (8×8) → `idleTorqueReserve2`

Same axes as 0x6e1.

| load % \ rpm | 600 | 750 | 900 | 1050 | 1200 | 1350 | 1500 | 1800 |
|---|---|---|---|---|---|---|---|---|
| 15 | 5.25 | 5.25 | 5.25 | 5.25 | 5.25 | 4.0 | 3.703 | 3.297 |
| 20 | 5.25 | 5.25 | 5.25 | 5.25 | 5.25 | 4.0 | 3.703 | 3.297 |
| 40 | 6.0 | 5.25 | 5.25 | 5.25 | 5.25 | 4.0 | 3.703 | 3.297 |
| 60 | 8.0 | 8.0 | 8.0 | 6.0 | 5.25 | 4.0 | 3.703 | 3.297 |
| 80 | 10.0 | 10.0 | 10.0 | 6.656 | 5.25 | 4.5 | 4.203 | 3.797 |
| 100 | 10.0 | 10.0 | 10.0 | 7.141 | 5.719 | 5.0 | 5.0 | 5.0 |
| 120 | 10.0 | 10.0 | 10.0 | 7.406 | 6.344 | 6.0 | 6.0 | 6.0 |
| 140 | 10.0 | 10.0 | 10.0 | 7.578 | 6.594 | 6.25 | 6.25 | 6.25 |

### 0x6e3 — `Резерв момента для трогания` (8×8) → `idleTorqueReserveLaunch`

Same axes as 0x6e1. Note: `0x9cb` is a second descriptor with byte-identical data
(also `Резерв момента для трогания 2`).

| load % \ rpm | 600 | 750 | 900 | 1050 | 1200 | 1350 | 1500 | 1800 |
|---|---|---|---|---|---|---|---|---|
| 15 | 5.25 | 5.25 | 5.25 | 5.25 | 4.0 | 2.5 | 0.5 | 0.5 |
| 20 | 5.25 | 5.25 | 5.25 | 5.25 | 4.0 | 2.5 | 0.5 | 0.5 |
| 40 | 5.25 | 5.25 | 5.25 | 5.25 | 4.0 | 2.5 | 0.5 | 0.5 |
| 60 | 8.0 | 8.0 | 8.0 | 6.0 | 4.0 | 2.5 | 0.5 | 0.5 |
| 80 | 10.0 | 10.0 | 10.0 | 6.656 | 4.0 | 2.0 | 0.5 | 0.5 |
| 100 | 10.0 | 10.0 | 10.0 | 7.141 | 4.0 | 1.594 | 0.5 | 0.5 |
| 120 | 10.0 | 10.0 | 10.0 | 7.406 | 4.0 | 0.5 | 0.5 | 0.5 |
| 140 | 10.0 | 10.0 | 10.0 | 7.578 | 3.5 | 0.5 | 0.5 | 0.5 |

### 0x6e4 — `Резерв момента для фильтра управляемости` (9×8) → `idleTorqueReserveDrivability`

X (rpm): 500, 750, 1000, 1500, 2000, 3000, 4000, 5000, 6000.
Y (index): 0, 1, 2, 3, 4, 5, 6, 7.

Constant **10.0 Nm** at every cell (raw 640). Matrix is 72 × 10.0 Nm.

---

## 3. Idle air loop (Q13, ÷8192) → `idleRpmPid` gains

| ID | raw | engineering | value |
|---|---|---|---|
| 0x478 | 2661 | 2661/8192 | **0.3248** (~0.325) |
| 0x479 | 5322 | 5322/8192 | **0.6497** (~0.650) |
| 0x480 | 39 | 39/8192 | **0.00476** (~0.0048) |
| 0x484 | 384 | 384/8192 | **0.0469** (~0.047) |
| 0x486 | 10 | 10/8192 | **0.00122** (~0.0012) |
| 0x481 | 58 | 58/8192 | **0.00708** (~0.0071) |
| 0x482 | 32 | 32/8192 | **0.00391** (~0.0039) |

`desc[2]` (metadata Q) is 4 for 0x478/0x479/0x480/0x484/0x486 and 12 for 0x481/0x482 —
it does **not** equal the decode Q (÷8192), confirming metadata Q is not authoritative.

---

## 4. Idle ignition loop (`FUN_080a41cc`) → `idleTimingPid`

| param | ID | raw | engineering |
|---|---|---|---|
| P gain | 0x6b2 | 205 | **0.4004 °/rpm** (÷512, Q9) |
| I gain | 0x6b3 | 17 | **0.001038 °/rpm/tick** (÷16384, Q14) = **0.0519 °/rpm/s** @ 50 Hz |
| I clamp | 0x6b4 / 0x6b5 | [−960, 1280] | **−15 … +20 °** (÷64, Q6) |
| RPM window | 0x6b6 | [9216, 13440] | **576 … 840 rpm** (÷16, runtime rpm×16) |

Notes:

- 0x6b2 / 0x6b3 are single scalars; 0x6b4 / 0x6b5 are 2-element arrays `[lower, upper]`,
  both `[−960, 1280]` in this tune (used in two mode branches of the loop).
- 0x6b6 is a 2-element `[lower, upper]` engine-speed window gating the loop, in the **runtime
  rpm×16** fixed-point (NOT calibration Q1): 9216/16=576, 13440/16=840 → **576…840 rpm** (upper =
  warm idle target 840). Confirmed by the full scale chain `rpm×2 → ×5 → ×2/5 → ×8` (see
  `m749_idle_ignition_analysis.md` §7/§8).
- I is reported both per-tick (20 ms) and per-second (×50), matching the task's `0.052 °/rpm/s`.

---

## 5. Reserve ramp (20 ms task)

| param | ID | raw | engineering |
|---|---|---|---|
| ramp up | 0x6de | 512 | **+1.0 Nm/loop = +50 Nm/s** (÷512, Q9) |
| ramp down | 0x6dd | 52 | **−0.1016 Nm/loop = −5.08 Nm/s** (÷512, Q9) |
| filter τ | 0x6ad | 2 | **τ ≈ 28.9 ms** (1st-order lag, coef 0.5 @ 20 ms) |
| hysteresis | 0x685 | [640, 768] | hysteresis band (÷64 → **10 … 12 Nm**) |

---

## Verification

- Target-RPM curves 0x30f / 0x30e decode at Q1 to the exact `.clb` values of
  `Базовые обороты ХХ (КПП вкл./выкл.).clb` (3×16, CLT axis −40…110 °C).
- Reserve maps 0x6e1 / 0x6e2 / 0x6e3 / 0x6e4 decode at Q6 to the exact `.clb` matrices of
  `Резерв момента на ХХ.clb`, `Резерв момента на ХХ 2.clb`,
  `Резерв момента для трогания.clb`, `Резерв момента для фильтра управляемости.clb`.
- Air-loop scalars and ignition/ramp scalars match the raw values in the task statement.
