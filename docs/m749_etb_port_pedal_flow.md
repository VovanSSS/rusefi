# M74.9 ETB — pedal→torque, throttle-position modes, throttle flow model (STOCK, port-ready)

> Extracted from the decoded `.clb` export (`docs/clb/`) and cross-checked against
> `Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin` (calibration group `0x0803C004`).
> All values below are already decoded to engineering units (Q-format applied).

**Units:** relative torque = % (0..100), throttle/pedal position = %, relative flow = % (0..100), mass flow = kg/h.

---

## 1. Pedal → driver torque

- Stock name: `Запрашиваемый водителем относительный момент (индекс=0)`
- **Stock ID `0x6a9`** · Q7 (`raw/128`) · map **12×16** · desc `0x0804A254`
- **rpm axis (X, 12):** `500, 750, 1000, 1250, 1500, 1750, 2000, 2500, 3000, 4000, 5000, 6000`
- **pedal axis (Y, 16):** `0, 2, 4, 6, 8, 10, 14, 18, 24, 30, 36, 46, 56, 66, 80, 100`
- Data = relative torque **%** (rows = pedal %, cols = rpm).

| pedal \% | 500 | 750 | 1000 | 1250 | 1500 | 1750 | 2000 | 2500 | 3000 | 4000 | 5000 | 6000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **0** | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| **2** | 5.84 | 4.67 | 4.45 | 4.35 | 4.2 | 4.09 | 3.94 | 3.65 | 3.41 | 2.9 | 2.38 | 1.87 |
| **4** | 11.84 | 9.8 | 9.23 | 9.02 | 8.69 | 8.47 | 8.13 | 7.54 | 7.04 | 5.94 | 4.84 | 3.74 |
| **6** | 18.32 | 15.26 | 13.82 | 13.49 | 13 | 12.68 | 12.18 | 11.28 | 10.54 | 8.9 | 7.26 | 5.62 |
| **8** | 25.11 | 20.74 | 18.56 | 18.13 | 17.45 | 17.02 | 16.35 | 15.13 | 14.14 | 11.93 | 9.72 | 7.5 |
| **10** | 31.89 | 26.84 | 24.27 | 23.68 | 22.78 | 22.2 | 21.3 | 19.68 | 18.34 | 15.38 | 12.42 | 9.45 |
| **14** | 45.46 | 39.02 | 35.68 | 34.78 | 33.45 | 32.55 | 31.21 | 28.77 | 26.75 | 22.28 | 17.82 | 13.36 |
| **18** | 59.04 | 51.43 | 48.06 | 46.85 | 45.04 | 43.83 | 42.01 | 38.69 | 35.95 | 29.9 | 23.84 | 17.79 |
| **24** | 76 | 70.3 | 67.09 | 65.4 | 62.85 | 61.14 | 58.59 | 53.91 | 50.09 | 41.58 | 33.07 | 24.56 |
| **30** | 92 | 85.45 | 81.8 | 79.91 | 77.08 | 75.18 | 72.34 | 67.13 | 62.87 | 53.41 | 43.94 | 34.48 |
| **36** | 100 | 93.59 | 90.19 | 88.52 | 86.02 | 84.36 | 81.85 | 77.27 | 73.52 | 65.18 | 56.84 | 48.52 |
| **46** | 100 | 96.04 | 94.17 | 93.09 | 91.47 | 90.39 | 88.77 | 85.8 | 83.37 | 77.97 | 72.57 | 67.17 |
| **56** | 100 | 97.91 | 97.2 | 96.9 | 96.46 | 96.17 | 95.73 | 94.92 | 94.27 | 92.8 | 91.34 | 89.87 |
| **66** | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |
| **80** | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |
| **100** | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 | 100 |

> `индекс=0/1/2` export identical data (all bind to `0x6a9`). The `трогание` (launch/creep)
> variant is a separate table **`0x6aa`** (Q7, same 12×16 + axes) and is not ported here.

## 2. Throttle-position modes

### 2.1 Max target throttle position  (`Максимальное заданное положение дроссельной заслонки`)

- **Stock ID `0x6d6`** · Q7 · curve 17 pts · desc `0x08049E0C`
- **rpm axis (17):** `500, 750, 1000, 1250, 1500, 1750, 2000, 2250, 2500, 3000, 3500, 4000, 4500, 5000, 5500, 6000, 6250`
- Data = throttle position **%**.

| rpm | 500 | 750 | 1000 | 1250 | 1500 | 1750 | 2000 | 2250 | 2500 | 3000 | 3500 | 4000 | 4500 | 5000 | 5500 | 6000 | 6250 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **pos %** | 30 | 30 | 35 | 40 | 45 | 47 | 50 | 55 | 60 | 65 | 70 | 73 | 77 | 81 | 85 | 85 | 85 |

### 2.2 Throttle position, acceleration mode  (`Положение д.заслонки в режиме ускорения`)

- **Stock ID `0x1e5`** · Q7 · curve 17 pts · desc `0x080464F4`
- **rpm axis (17):** `500, 750, 1000, 1250, 1500, 1750, 2000, 2250, 2500, 3000, 3500, 4000, 4500, 5000, 5500, 6000, 6250`
- Data = throttle position **%**.

| rpm | 500 | 750 | 1000 | 1250 | 1500 | 1750 | 2000 | 2250 | 2500 | 3000 | 3500 | 4000 | 4500 | 5000 | 5500 | 6000 | 6250 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **pos %** | 50 | 50 | 53.66 | 57.34 | 61 | 65 | 70 | 74 | 78 | 82 | 86 | 89 | 92 | 94 | 94.5 | 95 | 95 |

### 2.3 Throttle position, cranking  (`Положение д.заслонки на пуске`)

- **Stock ID `0x1e6`** · Q7 · map **3×16** · desc `0x08046520`
- **mode axis (X, 3):** `0.6, 0.8, 1.0001`  (pedal-detect scale factor)
- **CLT axis (Y, 16):** `-40, -30, -20, -10, 0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110` (°C)
- Data = throttle position **%** (rows = CLT, cols = mode).

| CLT | mode 0.6 | mode 0.8 | mode 1.0001 |
|---|---|---|---|
| **-40** | 18.52 | 17.98 | 17.05 |
| **-30** | 15.02 | 14.55 | 14.16 |
| **-20** | 12.64 | 12.28 | 12 |
| **-10** | 11.17 | 10.73 | 10.31 |
| **0** | 10.01 | 9.51 | 9.1 |
| **10** | 10.05 | 9.48 | 8.88 |
| **20** | 9.69 | 9.14 | 8.6 |
| **30** | 8.84 | 8.15 | 7.5 |
| **40** | 8.23 | 7.25 | 6.55 |
| **50** | 7.68 | 6.62 | 5.8 |
| **60** | 7.27 | 6.35 | 5.59 |
| **70** | 6.77 | 5.88 | 5.26 |
| **80** | 6.14 | 5.29 | 4.68 |
| **90** | 5.82 | 5.15 | 4.58 |
| **100** | 5.72 | 5.15 | 4.43 |
| **110** | 5.98 | 5.41 | 4.87 |

### 2.4 Purge-mode throttle position  (`Положение д.заслонки в режиме продувки`)

- **Stock ID `0x1e4`** · Q7 · scalar · desc `0x080464E8`
- Value: **95 %**

### 2.5 Dashpot (throttle closing damper)

- **Stock ID `0x3fc`** · Q7 (`raw 384 / 128`) · scalar · desc `0x080461EC`
- Value: **3.0 %**

## 3. Throttle flow model

### 3.1 Max / min throttle mass flow

- Max: **`0x1dd`** = **1350 kg/h** (scalar, desc `0x08049B38`).
- Min: **4 kg/h** (scalar `Минимальный расход воздуха через д.заслонку`).

### 3.2 Direct flow curve  (`Относительная характеристика расхода воздуха д.заслонки`)

- **Stock ID `0x1dc`** · Q8 (`raw/256`) · curve 30 pts · desc `0x08049C00`
- Input = throttle **position %** → output = **relative flow %** (0..100).
- **position axis (30):** `0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 16, 18, 20, 24, 28, 32, 36, 40, 44, 48, 52, 56, 60, 70, 80, 90, 100`
- **rel-flow data (30):** `0, 0.191, 0.371, 0.57, 0.789, 1.039, 1.301, 1.59, 1.922, 2.289, 2.699, 3.59, 4.602, 5.711, 6.84, 8.07, 11.051, 14.59, 18.148, 21.852, 25.781, 29.852, 34.219, 38.891, 44.07, 49.262, 65.191, 79.629, 90.738, 100`

### 3.3 Inverse flow curve  (`Обратная относительная характеристика расхода воздуха д.заслонки`)

- **Stock ID `0x331`** · Q7 (`raw/128`) · curve 31 pts · desc `0x08049BF0`
- Input = **relative flow %** → output = throttle **position %**.
- **rel-flow axis (31):** `0, 0.25, 0.5, 0.75, 1, 1.25, 1.5, 1.75, 2, 2.5, 3, 3.5, 4, 5, 6, 8, 10, 12, 16, 20, 25, 30, 35, 40, 45, 50, 60, 70, 80, 90, 100`
- **position data (31):** `0, 1.35, 2.65, 3.8, 4.85, 5.8, 6.7, 7.5, 8.2, 9.5, 10.65, 11.75, 12.8, 14.75, 16.5, 19.9, 22.6, 25.05, 29.6, 34, 39.2, 44.15, 48.65, 52.85, 56.7, 60.5, 66.75, 73.3, 80.3, 89.3, 100`

### 3.4 Max-flow corrector  (`Корректор максимального расхода воздуха через д.заслонку (ПХХ)`)

- **Stock ID `0x502`** · Q4 (`raw/16`) · curve 10 pts · desc `0x08049C10`
- Input = **rpm** → output = corrector multiplier (1.0..3.0).
- **rpm axis (10):** `550, 750, 950, 1150, 1550, 1950, 2550, 3350, 4150, 5550`
- **corrector data (10):** `1, 1, 1, 1, 2.375, 2.5, 2.6875, 3, 3, 3`

---

## rusEFI mapping

| rusEFI field | stock source | dims | Q |
|---|---|---|---|
| `pedalToTorqueTable` | `0x6a9` | 12×16 | Q7 (÷128) |
| `throttleFlowDirect` | `0x1dc` | 30 | Q8 (÷256) |
| `throttleFlowInverse` | `0x331` | 31 | Q7 (÷128) |
| `maxThrottleFlow` | `0x1dd` | scalar | 1350 kg/h |
| `minThrottleFlow` | — | scalar | 4 kg/h |
| `maxFlowCorrector` | `0x502` | 10 | Q4 (÷16) |
| `maxTargetThrottle` | `0x6d6` | 17 | Q7 (÷128) |
| `throttlePositionAccelMode` | `0x1e5` | 17 | Q7 (÷128) |
| `throttlePositionCranking` | `0x1e6` | 3×16 | Q7 (÷128) |

## Current pedal map in `21129-1.msq`

The existing 32×19 `pedalToTpsTable` carries the normal-mode RPM limit from `0x6d6` without changing its axes:

```
TPS[pedal, rpm] = min(pedal, interpolate(maxTargetThrottle, rpm))
```

Values are rounded to the table's integer percent format. At 100% pedal, the 700…7000 RPM columns request `30, 31, 33, 35, 37, 39, 41, 43, 45, 46, 47, 48, 49, 50, 65, 73, 81, 85, 85%`.

This is the stock RPM ceiling, not a replacement for the complete torque → fill → pressure/temperature → flow → position model. The stock `0x6d6` value also feeds the direct flow function `0x080332A4`, followed by the pressure/temperature calculation `0x0802C568`; those instantaneous pressure/fill dependencies cannot be represented by a pedal×RPM table alone.

rusEFI subsequently compresses the table range upward by the idle adder in `EtbController::getSetpointEtb()`. Therefore the final target can be slightly above the table's RPM ceiling while idle air is nonzero; the table itself contains the unmodified stock ceiling.

