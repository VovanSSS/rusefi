# M74.9 → rusEFI: Faithful port of the stock ETB position controller `FUN_08021920` (design)

**Status:** implemented and corrected (2026-12-04). The stock `FUN_08021920` port is
wired into `EtbController` and matches the disassembly-verified behavior; the target
slew-rate limiter `0x149`/`0x14a` remains TODO (see §3.3 and §5.3).
**Supersedes:** `docs/m749_etb_port_ff_design.md` (piecemeal error-indexed FF) and
`docs/m749_etb_port_i2_design.md` (piecemeal I2). This document reproduces the
**whole** stock regulator structure in one place.

**Authoritative sources:**

- `docs/m749_throttle_idle_blockdiagrams.md` §1 (`FUN_08021920` signal flow) and §1.1 (output stage).
- `docs/m749_etb_port_position_controller.md` §1 (decoded Q13 tables + axes) and §4 (structural findings).

---

## 1. Stock signal flow — precise equations

Conventions below (from `m749_etb_port_position_controller.md` §0):

- **Position/error axis:** `25600 counts = 100 %`, so `% = raw / 256`.
- **Curve DATA** is **Q13**: `value = raw / 8192` (dimensionless).
- **Battery-voltage axis:** `V ≈ raw / 820`.
- The controller runs at **500 Hz / 2 ms** (`ETB_LOOP_FREQUENCY`), same as rusEFI.
- All curve reads are **linear interpolation** over the listed bins, except the indexed
  arrays (`0x13c`, `0x140`, `0x49e`, `0x49f`, `0x146`) which are direct index selects.

Notation:

| symbol | meaning | unit |
|---|---|---|
| `t` | target position | % |
| `a` | actual position = redundant consensus `0.5·(ch1+ch2)` (RAM `0x20003CEA`) | % |
| `r` | **опора** — reference position = the SAME consensus, separate writer (RAM `0x20001C90`) | % |
| `ref2` | previous-cycle target `B` (RAM `0x20001CBC`) | % |
| `e = t − a` | error | % |
| `prev_e` | previous-cycle error (state, RAM `0x20000D30` predecessor) | % |
| `Δe = e − prev_e` | change of error | % |
| `ub` | battery voltage | V |

### 1.1 Per-term equations

All term outputs are **dimensionless Q13 values** in the **stock sign convention**
(**positive = close**). `C_id(x)` denotes the linear interpolation of curve `id` at `x`;
`S_id(row, col)` denotes the indexed (2×16) table `id`.

```
P    = C_0x141(Δe)                                  # "damping"; axis Δe (12 pts)
Iin  = C_0x139(t − r)                               # axis (t − r) (16 pts)
I    = i_prev + K_0x13a · (Iin − i_prev)            # 1st-order LPF, K = 0x13a = 0.60
I2in = C_0x13e(ref2 − a)                            # axis (ref2 − a) = previous-target error (12 pts)
I2cl = C_0x13f(a − r)                               # axis (a − r) (12 pts, all 1.0)
I2   = clamp( i2_prev + I2in · I2cl ,  min=0x140[0], max=0x140[1] )
     = clamp( i2_prev + I2in · I2cl ,  min=−0.3125,  max=+0.3125 )   # symmetric
D    = C_0x142(ref2 − a) · C_0x143(a − r)             # positional term, NOT a derivative; all-zero → disabled
FF   = ( C_0x13b(e) + C_0x13d(e) ) · S_0x13c(sign(e), t − r)
                                                   # FF1 error ±10%, FF2 error ±1%, FF-scale 2×16 (sign × (target−consensus))

Σ       = P + I + I2 + D + FF
Σ_clamp = clamp( Σ , −0x3200/8192 , +0x3200/8192 )   # = ±1.5625
out     = Σ_clamp · G_0x145(ub)                       # Ubat output gain, G ∈ [0.95, 1.20]
out     = sign(out) · clamp( |out| , 0x49f_mag , 0x49e_mag )   # magnitude clamp [0.047, 1.25]
```

Then the **boundary to rusEFI**:

```
rusEFI_duty_percent = −out · 100                        # negate (positive=close → positive=open), scale to % duty
```

### 1.2 Key structural points

1. **"P" is a damping term, not proportional.** Its input is `Δe = (t−a) − prev_e`,
   i.e. the *change* of error. It is an odd function (±0.547 at ±3.56 %) with a dead
   band at |Δe| ≤ 0.0625 %.
2. **"I" is a first-order LPF, not a pure integrator.** `y = y_prev + 0.60·(x − y_prev)`.
   It is *bounded by its own input curve* `0x139` (output range ±0.375), so it cannot
   wind up arbitrarily — there is no explicit I clamp.
3. **"I2" is a weak second integrator of error.** Its input axis is `ref2 − actual`
   (previous-cycle target − actual), and its accumulator is clamped symmetrically to
   `±0.3125` (`0x140` raw 32-bit `[−1280<<16, +1280<<16]`, contribution `>>15` = ±2560 Q13).
   The per-step input is `C_0x13e(ref2−a) · C_0x13f(a−r)`; the clamp `0x13f` is all 1.0
   in this calibration (effectively disabled).
4. **"D" is a positional term, not a derivative.** Despite the label, it is
   `C_0x142(ref2−a) · C_0x143(a−r)` — two position-indexed curves multiplied. All `0x142`
   data is zero in this calibration, so it is disabled; the structure is kept.
5. **FF is error-indexed and sign-scaled.** `FF = (FF1 + FF2) · FF-scale`. `FF1` covers
   `error ±10 %`, `FF2` covers `error ±1 %` (fine part). `FF-scale` (`0x13c`) is a
   **2×16 table**: row = sign of error, column = `t − r` (target − consensus, the I-input
   axis `0x139`). The two rows differ only at cols 4–5.
6. **Ubat compensation is a nonlinear output gain** (`0x145`), applied *after* the sum
   clamp, before the duty magnitude clamp.
7. **Duty magnitude clamp** `[0x49f, 0x49e] = [0.047, 1.25]` preserves sign and enforces
   both a minimum magnitude (anti-stiction pulse) and a saturation (1.25 = 125 % overdrive).

### 1.3 The "опора" state

`r` (RAM `0x20001C90`, "reference/opora") is a **memoryless redundant-position
consensus**, NOT a filtered state. Two terms are measured relative to it:

- I-input axis: `t − r`
- I2-clamp / D-scale axis: `a − r`  (= `−(r − a)`)

(The I2/D *curves* `0x13e`/`0x142` are indexed by `ref2 − actual`, not `r − actual` — §1.1.)

> ✅ **Resolved 2026-12-04 (disasm).** `FUN_08021920` only READS `r`; it is WRITTEN by
> `FUN_0808a1b0` (init) and `FUN_0808a5a4` / `FUN_08020420` (runtime). The law is a
> per-cycle recompute (no LPF, no rate limiter, no time constant):
>
>     ch1 = clamp((g135 × (raw1 − rest1)) >> 7, 0, 0x3200)
>     ch2 = clamp((g136 × (raw2 − rest2)) >> 7, 0, 0x3200)
>     r   = clamp((ch1 + ch2) / 2, 0, 0x3200)
>
> i.e. the average of the two redundant position channels (gain `0x135`/`0x136`, rest
> offsets). Init = the same law fed with calibration centers `0x1d3…0x1d8`. `0x3200 =
> 12800` = full scale in controller units. In rusEFI this maps to the redundant TPS
> consensus `0.5·(tps1 + tps2)` (already available), recomputed each cycle.

> ✅ **Note (2026-12-04, disasm).** `actual` is ALSO the redundant consensus
> `0.5·(ch1 + ch2)` (RAM `0x20003CEA`, written by `FUN_08021004`), **not** the primary
> sensor — so `r` and `a` are the same value to stock resolution; in rusEFI both map to
> `Sensor::get(Tps1)`. The "slowly-moving learned hold" mentioned elsewhere is a
> *different* one-shot autozero latch (RAM `0x20001C16`/`0x20001C18`), not the опора.

---

## 2. Map to rusEFI concepts + what is MISSING

rusEFI's current ETB regulator is:

- `EtbController::getClosedLoop` → `m_pid.getOutput(target, observation, dt)` (classic
  parallel PID `Pid`, see `firmware/util/math/efi_pid.cpp`).
- `EtbController::getOpenLoop` → `interpolate2d(target, etbBiasBins, etbBiasValues)`
  (a **target-indexed** open-loop bias).
- `ClosedLoopController::getOutput()` sums `openLoop + closedLoop` and calls `setOutput`.
- `setOutput` scales via `ETB_PERCENT_TO_DUTY(x) = clampF(±0.9, 0.01·x)` and drives
  `TwoPinDcMotor::set()`.

| Stock term | rusEFI equivalent today | MISSING in rusEFI |
|---|---|---|
| P by Δe (`0x141`) | `etb.pFactor · error` (proportional, not damping) | **P-by-Δe** (damping curve) — the entire input axis is different |
| I as LPF (`0x139`+`0x13a`) | `iTerm += iFactor·dt·error` (pure integrator) | **I-as-LPF** with a *curve* input `C_0x139(t−r)`, not error |
| I2 (`0x13e`/`0x13f`/`0x140`) | none (single integrator) | **second integrator on `ref2−a`, symmetric clamp ±0.3125** |
| D (`0x142`×`0x143`) | `etb.dFactor·(error−prev)/dt` (real derivative) | stock "D" is positional & disabled — replace semantics |
| FF (`0x13b`+`0x13d`, `0x13c`) | `etbBiasValues` (target-indexed) | **error-indexed FF** + **sign×(target−consensus) scale** |
| Ubat out-gain (`0x145`) | crude `14/V` ratio in `TwoPinDcMotor::set` (linear) | **nonlinear Ubat gain curve** at the regulator output |
| опора (`r`) + `ref2` | none (bias is a curve, not a state) | **`ref2` = previous-target state** (`r` is memoryless consensus — no field) |
| duty clamps (`0x49e`/`0x49f`) | `etb.maxValue/minValue` + `ETB_DUTY_LIMIT 0.9` | **magnitude clamp [0.047, 1.25]** with overdrive to 125 % |

Also missing: the **sign convention** is opposite. Stock signed duty is *positive = close*;
rusEFI is *positive = open* (`DcMotor::set` `+1 = forward`, `isOpenDirection()` = `m_value ≥ 0`).

---

## 3. New rusEFI ETB controller — concrete design

### 3.1 Entry point and structure

- **Keep** `EtbController::getClosedLoop(percent_t target, percent_t observation)` as the
  entry point (`electronic_throttle.cpp:518`). Replace its **internals** with a branch on
  the new flag `engineConfiguration->etbUseStockRegulator`.
- Add a new self-contained class **`EtbStockRegulator`** in new files
  `firmware/controllers/actuators/electronic_throttle_stock.h/.cpp`, holding all stock
  state. It is independent of `Pid` and unit-testable in isolation.
- `EtbController` gains one member `EtbStockRegulator m_stock;`.
- `EtbController::getOpenLoop` returns **0** in stock mode (the FF is error-indexed and
  therefore lives in `getClosedLoop`, which already receives both target and observation).
  `ClosedLoopController::getOutput()` then yields `0 + closedLoop = closedLoop`.

```cpp
// EtbStockRegulator (new) — computes the whole Σ and returns rusEFI percent duty (positive = OPEN).
class EtbStockRegulator {
public:
    void reset(const char* reason);

    // target, actual: percent. batteryVoltageV: volts.
    // returns percent duty, positive = OPEN, already sign-negated and duty-clamped.
    float getOutput(percent_t target, percent_t actual, float batteryVoltageV);

private:
    // state (stock RAM analogues)
    float m_ref2       = 0;    // ref2 = previous-cycle target B (0x20001CBC), %
    float m_prevError  = 0;    // previous error (for Δe), %
    float m_iState     = 0;    // I first-order LPF state
    float m_i2Accum    = 0;    // I2 accumulator, ∈ [-0.3125, +0.3125]
};
```

### 3.2 How to represent "опора" (RESOLVED)

The stock `r` is a **memoryless redundant-position consensus**, not a filtered state:
each cycle `r = clamp((ch1 + ch2)/2, 0, 0x3200)`, each channel a gain-corrected sensor
(gain `0x135`/`0x136`, rest offsets). No LPF, no time constant, no rate limiter.

rusEFI mapping:
- `actual = Sensor::get(Tps1)` — the redundant TPS consensus (NOT `Tps1Primary`).
- `r = Sensor::get(Tps1)` — the SAME consensus, recomputed each cycle (NOT stored/filtered).
  The stock's per-channel gain/rest-offset (`0x135`/`0x136`, live rest) is what rusEFI's
  existing TPS autozero/linearization already provides, so **no new config fields are needed**.
- `ref2 = m_ref2` — previous-cycle target `B` (RAM `0x20001CBC`); the I2/D axis input
  (`ref2 − actual`). The slew-rate limiter (`0x149`/`0x14a`) is NOT yet ported, so
  `ref2` is the raw previous target.
- Drop the earlier `etbStockReferenceInit` / `etbStockReferenceTau` LPF proposal.

### 3.3 Tables vs scalars — exact config field names, sizes, units, defaults

Axis data (position/error) is stored in **%** (`raw/256`); battery axis in **V**
(`raw/820`). Curve DATA is stored **as Q13 floats** (`raw/8192`, dimensionless).
rusEFI idiom: paired `bins[]` + `values[]` arrays, interpolated with the existing
`interpolate2d(x, bins, values)`.

Shared axes (matches the stock's shared axis descriptors, `m749_etb_port_position_controller.md` §1.6/§1.10/§1.11):

- `etbStockIBins` (16, axis `t−r`) is also the **column axis** of the FF-scale table.
- `etbStockI2Bins` (12, axis `ref2−a`) is also the axis of the D curve `0x142`.
- `etbStockI2ClampBins` (12, axis `a−r`) is also the axis of the D-scale `0x143`.

| rusEFI field (in `engine_configuration_s`) | size | unit (bins / data) | stock source | stock default |
|---|---|---|---|---|
| `bit etbUseStockRegulator` | 1 bit | — | — | **0 (off)** |
| `etbStockPBins` | 12 | % | `0x141` axis (Δe) | −3.5625, −1.5625, −0.8125, −0.5625, −0.3125, −0.0625, +0.0625, +0.3125, +0.5625, +0.8125, +1.5625, +3.5625 |
| `etbStockPValues` | 12 | dimensionless Q13 | `0x141` data | +0.546875, +0.421875, +0.265625, +0.15625, +0.0625, 0, 0, −0.0625, −0.15625, −0.265625, −0.421875, −0.546875 |
| `etbStockIBins` | 16 | % | `0x139` axis (t−r) | −4.75, −3.75, −2.375, −1.5, −0.875, −0.375, −0.125, 0, +0.125, +0.375, +0.875, +1.875, +3.625, +6.0, +10.875, +19.875 |
| `etbStockIValues` | 16 | dimensionless Q13 | `0x139` data | +0.375, +0.359375, +0.3125, +0.296875, +0.28125, +0.265625, +0.1875, −0.03125, −0.15625, −0.3125, −0.296875, −0.328125, −0.328125, −0.34375, −0.359375, −0.359375 |
| `etbStockIFilterGain` | scalar | dimensionless | `0x13a` | 0.60 |
| `etbStockFf1Bins` | 10 | % | `0x13b` axis (e ±10 %) | −10, −7.5, −5, −2.5, −1.25, +1.25, +2.5, +5, +7.5, +10 |
| `etbStockFf1Values` | 10 | dimensionless Q13 | `0x13b` data | +1.015625, +0.5859375, +0.46875, +0.234375, +0.1171875, −0.1171875, −0.234375, −0.46875, −0.5859375, −0.9375 |
| `etbStockFf2Bins` | 4 | % | `0x13d` axis (e ±1 %) | −1.0, −0.0625, +0.0625, +1.0 |
| `etbStockFf2Values` | 4 | dimensionless Q13 | `0x13d` data | +0.15625, +0.0234375, −0.0234375, −0.15625 |
| `etbStockFfScaleNeg` | 16 | dimensionless Q13 | `0x13c` row 0 (e<0) | 1.19995×4, 1.0×9, 0.94995, 0.89734, 0.80005 (see note) |
| `etbStockFfScalePos` | 16 | dimensionless Q13 | `0x13c` row 1 (e≥0) | 1.19995×4, 1.09998, 1.05005, 1.0×7, 0.94995, 0.89734, 0.80005 |
| `etbStockI2Bins` | 12 | % | `0x13e` axis (ref2−a) | −3.0, −2.0, −1.0, −0.4375, −0.125, −0.0625, +0.0625, +0.125, +0.4375, +1.0, +2.0, +3.0 |
| `etbStockI2Values` | 12 | dimensionless Q13 | `0x13e` data | +0.000488, +0.002686, +0.002686, +0.003174, +0.001343, +0.000610, −0.000610, −0.001343, −0.003174, −0.002686, −0.002686, −0.000488 |
| `etbStockI2ClampBins` | 12 | % | `0x13f` axis (a−r) | −1.5, −1.0, −0.5, −0.25, −0.125, −0.0625, +0.0625, +0.125, +0.25, +0.5, +1.0, +1.5 |
| `etbStockI2ClampValues` | 12 | dimensionless Q13 | `0x13f` data | all 1.0 |
| `etbStockI2LimitMin` | scalar | dimensionless | `0x140[0]` | −0.3125 |
| `etbStockI2LimitMax` | scalar | dimensionless | `0x140[1]` | +0.3125 |
| `etbStockDBins` | 12 | % | `0x142` axis (ref2−a) | shares `etbStockI2Bins` |
| `etbStockDValues` | 12 | dimensionless Q13 | `0x142` data | all 0.0 |
| `etbStockDScaleBins` | 12 | % | `0x143` axis (a−r) | shares `etbStockI2ClampBins` |
| `etbStockDScaleValues` | 12 | dimensionless Q13 | `0x143` data | 0.5, 0.69995×10, 0.5 |
| `etbStockUbatGainBins` | 14 | V | `0x145` axis (ub) | 5.99, 6.99, 7.99, 8.99, 9.99, 10.99, 11.99, 12.99, 13.99, 14.99, 15.99, 16.99, 17.99, 18.99 |
| `etbStockUbatGainValues` | 14 | dimensionless Q13 | `0x145` data | 1.19995, 1.19995, 1.19995, 1.15002, 1.15002, 1.11999, 1.08997, 1.06006, 1.04138, 0.94995×5 |
| `etbStockDutyMax` | scalar | dimensionless | `0x49e` magnitude | 1.25 |
| `etbStockDutyMin` | scalar | dimensionless | `0x49f` magnitude | 0.046875 |
| *(none)* | — | — | опора = live TPS consensus, memoryless (§3.2) | — |

**FF-scale note:** `0x13c` row 0 (err<0) = `[9830, 9830, 9830, 9830, 8192, 8192, 8192,
8192, 8192, 8192, 8192, 8192, 8192, 7782, 7351, 6554]` → Q13 `[1.19995, 1.19995, 1.19995,
1.19995, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 0.94995, 0.89734, 0.80005]`.
Row 1 (err≥0) differs only at cols 4–5 (`9011=1.09998`, `8602=1.05005`). Use these exact
values.

> Because the two `0x49e`/`0x49f` array elements are symmetric in this calibration
> (`±1.25`, `±0.047`), they are collapsed to single magnitude scalars. If a future
> calibration is asymmetric, widen to 2-element arrays.

### 3.4 Output gain (0x145) and duty clamps → rusEFI

- **`0x145` Ubat gain** is applied inside `EtbStockRegulator::getOutput`, after the
  `±1.5625` sum clamp, as `out = Σ_clamp · interpolate2d(ub, etbStockUbatGainBins,
  etbStockUbatGainValues)`.
  - ✅ **Resolved 2026-12-04 (code review).** The motor-layer term is
    `firmware/controllers/system/dc_motor.cpp:61`: `duty *= 14 / BatteryVoltage`
    (reciprocal, referenced to 14 V). It is the ONLY battery term in the ETB path.
    Applying `0x145` on top = double compensation (net `0x145 × 14/V`; +133 % error at
    6 V, −22 % at 18 V). **Recommendation (a): keep `0x145` as the SOLE ETB compensation,
    disable the `14/V` term for the ETB motor only** via a per-motor flag
    `m_disableVoltageComp` in `TwoPinDcMotor`, set when `etbUseStockRegulator`. Keep
    `14/V` for wastegate / idle-valve / stepper paths.
- **Duty clamps `[0x49f, 0x49e]`** (RESOLVED, disasm): two independent SIGNED min/max
  clamps, one per direction, with the two elements of each array selected by the sign of
  `duty` (index 1 = positive, index 0 = negative):
  - `duty > 0 → clamp(duty, +0.047, +1.25)`
  - `duty < 0 → clamp(duty, −1.25, −0.047)`
  - `duty = 0 → 0` (explicit branch)
  So `0x49f` is a **minimum-magnitude anti-stiction floor** (`0 < |duty| < 0.047 → forced
  to ±0.047`), NOT a disable-to-zero deadzone. In this calibration the two elements are
  symmetric (`±1.25`, `±0.047`), so collapse to magnitude scalars `etbStockDutyMin/Max`.
- **Output stage `0x146`/`0x147`** (see `docs/m749_etb_port_pwm_stage.md`): `0x147=1332`
  is the PWM `ARR+1`; `m = (1332·|duty|)/12800`, `CCR = min(1332, m)`; direction `0x146`
  = LUT `{1,0}` → `duty<0` ⇒ PB15 high. **Scale factor: stock duty `1.0 ⇔ 64 %` rusEFI
  duty** (`8192/12800`), so all ported Q13 values scale by ×0.64 to rusEFI duty %. These
  are **not ported as config** — rusEFI's `TwoPinDcMotor::set` handles direction (sign) +
  magnitude; only the sign convention (single negation below) and the ×0.64 scale matter.

### 3.5 Sign convention — exactly where to negate

Stock: signed duty **positive = close** (confirmed: `FF > 0` when `target < actual`,
i.e. when closing — block-diagram §1). rusEFI: **positive = open**.

Negate **once**, at the boundary between `EtbStockRegulator::getOutput` (which computes
everything in stock convention) and `EtbController::getClosedLoop` (which must return a
rusEFI percent duty):

```cpp
// inside EtbStockRegulator::getOutput, after Σ clamp, Ubat gain, duty magnitude clamp:
return -out * 100.0f;   // positive=close → positive=open; dimensionless → % duty
```

All internal curves/axes keep the stock sign (`e = t − a`, `ref2 − a`, `a − r`, `t − r`)
untouched, so no curve or axis is re-binned or flipped. Only this single `−` converts convention.

### 3.6 `getClosedLoop` / `getOpenLoop` / `setOutput` changes

`getClosedLoop` (stock branch):

```cpp
expected<percent_t> EtbController::getClosedLoop(percent_t target, percent_t observation) {
    // ... existing m_shouldResetPid / autotune / jam logic stays ...

    if (engineConfiguration->etbUseStockRegulator) {
        if (m_shouldResetPid) { m_stock.reset("etb"); m_shouldResetPid = false; }
        float ub = Sensor::get(SensorType::BatteryVoltage).value_or(14); // V (match dc_motor.cpp:61)
        float dt = m_cycleTimer.getElapsedSecondsAndReset(getTimeNowNt());
        m_lastPidDtMs = dt * 1000.0f;
        return m_stock.getOutput(target, observation, ub);           // percent, + = open
    }

    // ... existing classic-PID path unchanged ...
}
```

`getOpenLoop`: add `if (etbUseStockRegulator) return 0;` at the top (FF is inside
`getClosedLoop`).

`setOutput`: in stock mode the controller already clamped to `[−125 %, +125 %]`, so the
hardcoded `ETB_DUTY_LIMIT 0.9` (90 %) must not re-clamp it. Add a stock branch:

```cpp
// stock mode: value already sign-corrected and magnitude-clamped to ±etbStockDutyMax
m_motor->set(0.01f * outputValue.Value);        // dimensionless, ±1.25 max
```

instead of `ETB_PERCENT_TO_DUTY(outputValue.Value)`. (Alternatively set
`ETB_DUTY_LIMIT` to `etbStockDutyMax` dynamically; a branch is clearer.)

### 3.7 `EtbStockRegulator::getOutput` pseudocode

```cpp
float EtbStockRegulator::getOutput(percent_t t, percent_t a, float ub) {
    // reference = redundant TPS consensus (memoryless, recomputed each cycle)
    float r = 0.5f * (tps1 + tps2);

    float e  = t - a;
    float de = e - m_prevError;
    m_prevError = e;

    // ref2 = previous-cycle target (slew-limiter 0x149/0x14a NOT yet ported → raw target)
    float ref2 = m_ref2;

    // P (damping) by Δe
    float P = interpolate2d(de, cfg->etbStockPBins, cfg->etbStockPValues);

    // I: first-order LPF of curve(t − r)
    float iIn = interpolate2d(t - r, cfg->etbStockIBins, cfg->etbStockIValues);
    m_iState += cfg->etbStockIFilterGain * (iIn - m_iState);
    float I = m_iState;

    // I2: symmetric second integrator over previous-target error
    float i2in = interpolate2d(ref2 - a, cfg->etbStockI2Bins, cfg->etbStockI2Values);
    float i2cl = interpolate2d(a - r, cfg->etbStockI2ClampBins, cfg->etbStockI2ClampValues);
    m_i2Accum = clampF(cfg->etbStockI2LimitMin, m_i2Accum + i2in * i2cl, cfg->etbStockI2LimitMax);
    float I2 = m_i2Accum;

    // D (positional, disabled in this calib)
    float D = interpolate2d(ref2 - a, cfg->etbStockDBins, cfg->etbStockDValues)
            * interpolate2d(a - r, cfg->etbStockDScaleBins, cfg->etbStockDScaleValues);

    // FF: (FF1(e) + FF2(e)) * FF-scale(sign(e), t − r)
    float ff = interpolate2d(e, cfg->etbStockFf1Bins, cfg->etbStockFf1Values)
             + interpolate2d(e, cfg->etbStockFf2Bins, cfg->etbStockFf2Values);
    const float* scaleRow = (e >= 0) ? cfg->etbStockFfScalePos : cfg->etbStockFfScaleNeg;
    ff *= interpolate2d(t - r, cfg->etbStockIBins, scaleRow);
    float FF = ff;

    m_ref2 = t;   // latch current target as next cycle's ref2

    // sum + clamps + Ubat gain + sign flip + % scale
    float sum = clampF(-1.5625f, P + I + I2 + D + FF, 1.5625f);
    float out = sum * interpolate2d(ub, cfg->etbStockUbatGainBins, cfg->etbStockUbatGainValues);
    out = copysignf(clampF(cfg->etbStockDutyMin, fabsf(out), cfg->etbStockDutyMax), out);
    return -out * 100.0f;   // positive = OPEN
}

void EtbStockRegulator::reset(const char* /*reason*/) {
    // reference (r) is memoryless (recomputed from tps1/tps2) — no state to reset.
    m_prevError = 0;
    m_iState    = 0;
    m_i2Accum   = 0;
    m_ref2      = 0;
}
```

---

## 4. Phasing / flag

- New build-independent **runtime** bit `etbUseStockRegulator` (default `0`):
  - `0` → existing classic `Pid` + `etbBiasValues` path, byte-for-byte unchanged.
  - `1` → `getClosedLoop` routes to `EtbStockRegulator`; `getOpenLoop` returns 0;
    `setOutput` uses the stock clamp branch.
- This keeps every other rusEFI consumer (EWG, idle valve, VVT, autotune, unit tests,
  TS screens) working during the transition. A build-time `#define` is **not** needed;
  the runtime bit is sufficient and matches the existing `pid_s`-per-function pattern.
- The flag is read live from `engineConfiguration` (same as `etb` fields), so it can be
  toggled in TunerStudio without recompile. `onConfigurationChange` already re-inits; add
  a `m_stock.reset("cfg")` when the flag or the stock tables change.

---

## 5. Config fields + code-change outline, effort, risk

### 5.1 New config fields (full list)

In `firmware/integration/rusefi_config.txt`, add size macros + fields near the existing
ETB block (around `etb` / `etb_iTermMin` / `etbBias*`):

```
#define ETB_STOCK_P_CURVE_SIZE    12
#define ETB_STOCK_I_CURVE_SIZE    16
#define ETB_STOCK_FF1_CURVE_SIZE  10
#define ETB_STOCK_FF2_CURVE_SIZE   4
#define ETB_STOCK_I2_CURVE_SIZE   12
#define ETB_STOCK_UBAT_GAIN_CURVE_SIZE 14

bit etbUseStockRegulator;"Use stock M74.9 ETB regulator instead of classic PID","yes","no"

float[ETB_STOCK_P_CURVE_SIZE] etbStockPBins; ...
float[ETB_STOCK_P_CURVE_SIZE] etbStockPValues; ...
float[ETB_STOCK_I_CURVE_SIZE] etbStockIBins; ...
float[ETB_STOCK_I_CURVE_SIZE] etbStockIValues; ...
float etbStockIFilterGain; ...
float[ETB_STOCK_FF1_CURVE_SIZE] etbStockFf1Bins; ...
float[ETB_STOCK_FF1_CURVE_SIZE] etbStockFf1Values; ...
float[ETB_STOCK_FF2_CURVE_SIZE] etbStockFf2Bins; ...
float[ETB_STOCK_FF2_CURVE_SIZE] etbStockFf2Values; ...
float[ETB_STOCK_I_CURVE_SIZE] etbStockFfScaleNeg; ...
float[ETB_STOCK_I_CURVE_SIZE] etbStockFfScalePos; ...
float[ETB_STOCK_I2_CURVE_SIZE] etbStockI2Bins; ...
float[ETB_STOCK_I2_CURVE_SIZE] etbStockI2Values; ...
float[ETB_STOCK_I2_CURVE_SIZE] etbStockI2ClampBins; ...
float[ETB_STOCK_I2_CURVE_SIZE] etbStockI2ClampValues; ...
// I2 accumulator clamp: symmetric ±0.3125 (Q13)
float etbStockI2LimitMin; ...
float etbStockI2LimitMax; ...
float[ETB_STOCK_I2_CURVE_SIZE] etbStockDBins; ...
float[ETB_STOCK_I2_CURVE_SIZE] etbStockDValues; ...
float[ETB_STOCK_I2_CURVE_SIZE] etbStockDScaleBins; ...
float[ETB_STOCK_I2_CURVE_SIZE] etbStockDScaleValues; ...
float[ETB_STOCK_UBAT_GAIN_CURVE_SIZE] etbStockUbatGainBins; ...
float[ETB_STOCK_UBAT_GAIN_CURVE_SIZE] etbStockUbatGainValues; ...
float etbStockDutyMax; ...
float etbStockDutyMin; ...
```

Defaults are populated by a new `setDefaultEtbStockParameters()` (called from
`setDefaultEtbParameters()` at `electronic_throttle.cpp:881`), using the numeric values in
§3.3. Q13 data stored as floats, axis in %/V, with sensible TS min/max/decimals.

### 5.2 Code-change outline (files / functions / approximate lines)

| File | Change |
|---|---|
| `firmware/integration/rusefi_config.txt` | add `#define`s + fields + bit flag (§5.1) |
| *(generated)* `engine_configuration_generated.h` | regenerated by `gen_config.sh` |
| `firmware/controllers/actuators/electronic_throttle_stock.h` | **new** — `EtbStockRegulator` class |
| `firmware/controllers/actuators/electronic_throttle_stock.cpp` | **new** — `getOutput`/`reset` + default-population helper |
| `firmware/controllers/actuators/electronic_throttle_impl.h` | add `EtbStockRegulator m_stock;` (+ include), ~L98 near `Pid m_pid` |
| `firmware/controllers/actuators/electronic_throttle.cpp` | `getClosedLoop` (~L518) branch; `getOpenLoop` (~L412) early-return 0; `setOutput` (~L557) stock clamp branch; `init` (~L170) seed `m_stock`; `reset` (~L223) reset `m_stock`; `setDefaultEtbParameters` (~L881) call default-populator |
| `firmware/controllers/actuators/electronic_throttle.cpp` (unit-test hooks) | `resetElectronicThrottleForUnitTest` / `etbPidReset` reset `m_stock` |

Approximate new code: ~120–160 lines (class + default table population), ~15–25 lines
touched in `electronic_throttle.cpp`/`.h`.

### 5.3 Effort and risk

- **Effort:** small–medium. One new class, one config block, four guarded edits in the
  existing controller. Table population is the bulk of the new code but is mechanical.
- **Risk (medium):**
  1. **Sign inversion** — a wrong negation drives the plate the wrong way. Mitigate with
     the direction bench check (§6) and a unit test asserting `getOutput` is negative when
     `t > a` (open command).
  2. ~~опора update law unknown~~ ✅ resolved (memoryless TPS consensus, §1.3/§3.2).
  3. ~~Double Ubat compensation~~ ✅ resolved (disable `14/V` for ETB, keep `0x145`, §3.4).
  4. ~~Duty deadzone semantics~~ ✅ resolved (two signed min/max clamps, anti-stiction floor, §3.4).
  5. **`etbDutyMax` 125 % overdrive** interacts with `ETB_DUTY_LIMIT 0.9`; ensure the
     stock branch bypasses the 90 % clamp.

---

## 6. Validation plan

**Unit tests (no hardware, new test file `test_etb_stock.cpp` or in `test_etb.cpp`):**

1. **Direction:** with `a` fixed and `t = a + 5 %` (open command), assert
   `getOutput > 0` (positive = open). With `t = a − 5 %`, assert `getOutput < 0`.
2. **FF sign & magnitude:** feed a pure-error case with I/I2/P forced to zero by
   construction; assert `FF = (FF1+FF2)·scale` matches hand-computed values at ±2.5 %,
   ±10 %, ±1 %.
3. **I LPF:** step `t−r`, assert `I` converges to `C_0x139(x)` with the expected
   `0.60` exponential rate and does not overshoot.
4. **I2 symmetric:** assert the accumulator saturates at `+0.3125` under sustained
   opening and `−0.3125` under sustained closing; assert it returns toward 0 when the
   error `ref2 − a` reverses.
5. **Clamps:** assert `Σ` is clamped to `±1.5625`; assert output magnitude ∈
   `[0.047, 1.25]` after Ubat gain; assert Ubat gain moves the output per `0x145`.
6. **Reset:** `reset()` zeroes I/I2/P-history and `m_ref2` (the reference `r` itself is
   memoryless — recomputed each cycle from tps1/tps2).

**Bench (hardware / simulator):**

1. **Step response** across several targets (0→25→50→75→100 % and back). Requirements:
   no sustained oscillation, bounded overshoot, steady-state error within the stock
   curve's resolution.
2. **Direction check:** a positive step must *open* the plate (TPS increases); a negative
   step must *close* it.
3. **Ubat sweep:** at fixed target, sweep battery 9→16 V; confirm plate holds position
   (i.e. `0x145` compensates), and that the motor-layer `14/V` ratio is not double-applying.
4. **Idle/stiction:** hold a small target error and confirm the `0x049f` minimum-pulse
   does not cause audible jitter or an offset (this validates the deadzone reading).
5. **Regression:** set `etbUseStockRegulator = 0` and confirm the classic PID + bias
   path is byte-for-byte unchanged (existing ETB tests pass).

**Open items (all three previously-open items are now RESOLVED 2026-12-04):**

- ✅ опора law = memoryless redundant TPS consensus (§1.3, §3.2).
- ✅ `0x49f` = two signed min/max clamps, anti-stiction floor, not disable-to-zero (§3.4).
- ✅ `0x146`/`0x147`/PWM stage + the `×0.64` scale — `docs/m749_etb_port_pwm_stage.md`.
