# M74.9 → rusEFI: Faithful port of the stock ETB position controller `FUN_08021920` (design)

The stock `FUN_08021920` port is wired into `EtbController`, including the target
slew-rate limiter `0x149`/`0x14a`. This document reproduces the **whole** stock
regulator structure in one place and supersedes the piecemeal FF/I2 design proposals.

**Authoritative sources:**

- `docs/m749_throttle_idle_blockdiagrams.md` §1 (`FUN_08021920` signal flow) and §1.1 (output stage).
- `docs/m749_etb_port_position_controller.md` §1 (decoded Q13 tables + axes) and §4 (structural findings).

---

## 1. Stock signal flow — precise equations

Conventions below (from `m749_etb_port_position_controller.md` §0):

- **Position/error axis:** `12800 counts (0x3200) = 100 %`, so `% = raw / 128` (**128 counts/%**).
- **Curve DATA** is **Q13**: `value = raw / 8192` (dimensionless).
- **Battery-voltage axis:** `V ≈ raw / 820`.
- The OEM controller runs at **200 Hz / 5 ms**, while both TPS filter rings advance at **1 kHz**. On m74_9 rusEFI reproduces those rates with a 1 kHz `DcThread` and a stock-control divider of 5; classic PID/autotune remain at 500 Hz and other boards keep the 500 Hz default. See `m749_etb_loop_frequency_analysis.md`.
- All curve reads are **linear interpolation** over the listed bins, except the indexed
  arrays (`0x13c`, `0x140`, `0x49e`, `0x49f`, `0x146`) which are direct index selects.

Notation:

| symbol | meaning | unit |
|---|---|---|
| `t` (rawTarget) | raw target position from the torque model (RAM `0x20003CF4`, function `param_2`) | % |
| `B` | **coarse** rate-limited target (RAM `0x20001CBA`) | % |
| `A` | **fine** rate-limited target (RAM `0x20001CB8`) | % |
| `ref2` | previous-cycle `B` (RAM `0x20001CBC`) | % |
| `a` | actual position = redundant consensus `0.5·(ch1+ch2)`, inputs **median-of-5** filtered (RAM `0x20003CEA`) | % |
| `r` | **опора** — reference position = the SAME consensus, inputs **2-sample moving-average** filtered (RAM `0x20001C90`) | % |
| `e = t − a` | raw error (FF input) | % |
| `prev_e` | previous-cycle fine error `(A − a)` (RAM `0x20001C8C`) | % |
| `Δe = (A − a) − prev_e` | change of fine error (P input) | % |
| `ub` | battery voltage | V |

### 1.1 Per-term equations

All term outputs are **dimensionless Q13 values** in the **stock sign convention**
(**positive = close**). `C_id(x)` denotes the linear interpolation of curve `id` at `x`;
`S_id(row, col)` denotes the indexed (2×16) table `id`.

```
P    = C_0x141( (A − a) − prev_e )                  # "damping"; axis Δe (12 pts), on the FINE target A
Iin  = C_0x139(B − r)                               # axis (B − r) (16 pts), on the COARSE target B
I    = i_prev + K_0x13a · (Iin − i_prev)            # 1st-order LPF, K = 0x13a = 0.60
I2in = C_0x13e(ref2 − a)                            # axis (ref2 − a) = previous-target error (12 pts)
I2cl = C_0x13f(a − r)                               # axis (a − r) (12 pts, all 1.0)
I2   = clamp( i2_prev + I2in · I2cl ,  min=0x140[0], max=0x140[1] )
     = clamp( i2_prev + I2in · I2cl ,  min=−0.3125,  max=+0.3125 )   # symmetric
D    = C_0x142(ref2 − a) · C_0x143(a − r)             # positional term, NOT a derivative; all-zero → disabled
FF   = ( C_0x13b(e) + C_0x13d(e) ) · S_0x13c(sign(B − a), B − r)
                                                   # FF1 error ±20%, FF2 error ±2%, FF-scale 2×16 (sign × (B−consensus));
                                                   # note: e = rawTarget − a (raw, unshaped), not A/B.

Σ       = P + I + I2 + D + FF
Σ_clamp = clamp( Σ , −0x3200/8192 , +0x3200/8192 )   # = ±1.5625
out     = Σ_clamp · G_0x145(ub)                       # Ubat output gain, G ∈ [0.95, 1.20]
out     = sign(out) · clamp( |out| , 0x49f_mag , 0x49e_mag )   # magnitude clamp [0.046875, 1.25]
```

Then the **boundary to rusEFI**:

```
rusEFI_duty_percent = −out · 64                         # negate (positive=close → positive=open); stock 1.0 → 64 %
```

### 1.2 Key structural points

1. **"P" is a damping term, not proportional.** Its input is `Δe = (A−a) − prev_e`,
   i.e. the *change* of the FINE error (against the rate-limited target `A`, §1.4). It is
   an odd function (±0.547 at ±7.125 %) with a dead band at |Δe| ≤ 0.125 %.
2. **"I" is a first-order LPF, not a pure integrator.** `y = y_prev + 0.60·(x − y_prev)`.
   It is *bounded by its own input curve* `0x139` (output range ±0.375), so it cannot
   wind up arbitrarily — there is no explicit I clamp.
3. **"I2" is a weak second integrator of error.** Its input axis is `ref2 − actual`
   (previous-cycle target − actual), and its accumulator is clamped symmetrically to
   `±0.3125` (`0x140` raw 32-bit `[−1280<<16, +1280<<16]`, contribution `>>15` = ±2560 Q13).
   The per-step input is `C_0x13e(ref2−a) · C_0x13f(a−r)`; the clamp `0x13f` is all 1.0
   in this calibration (effectively disabled).
   **I2 deadband reset** (anti-windup, ported 2026-12-05): after the clamp, if the reference
   consensus `r` lies between the one-cycle-delayed `ref2` and the current coarse `B`
   (`min(B,ref2) ≤ r ≤ max(B,ref2)`, i.e. the target swept across the consensus) **and** the
   per-cycle step `|B − ref2|` exceeds `0x25` = 37 raw position counts = `37/128 = 0.2890625 %`,
   the accumulator is zeroed. `0x25` is a hard-coded **literal immediate** in `FUN_08021920`
   (`cmp.w r9,#0x25` @ `0x08021C08`), not a calibration scalar; the gate `r` is read from
   `0x20003CCE` (a per-cycle copy of the опора `0x20001C90`). The reset runs after the `0x140`
   clamp and before the sum reads the accumulator (`@ 0x08021C12`).
4. **"D" is a positional term, not a derivative.** Despite the label, it is
   `C_0x142(ref2−a) · C_0x143(a−r)` — two position-indexed curves multiplied. All `0x142`
   data is zero in this calibration, so it is disabled; the structure is kept.
5. **FF is error-indexed and sign-scaled.** `FF = (FF1 + FF2) · FF-scale`. `FF1` covers
   `error ±20 %`, `FF2` covers `error ±2 %` (fine part). `FF-scale` (`0x13c`) is a
   **2×16 table**: row = sign of error, column = `t − r` (target − consensus, the I-input
   axis `0x139`). The two rows differ only at cols 4–5.
6. **Ubat compensation is a nonlinear output gain** (`0x145`), applied *after* the sum
   clamp, before the duty magnitude clamp.
7. **Duty magnitude clamp** `[0x49f, 0x49e] = [0.046875, 1.25]` preserves sign and enforces
   both a minimum magnitude (anti-stiction pulse) and a saturation (1.25 stock units = 80 % rusEFI duty).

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

> ✅ **Note (2026-12-05, disasm).** `actual` (RAM `0x20003CEA`, written by `FUN_08021004`) is
> the redundant consensus `0.5·(ch1 + ch2)` with per-channel **median-of-5** input filtering,
> **not** the primary sensor. `r` (опора) is the same consensus but with **2-sample
> moving-average** input filtering — so `actual ≠ r` (they differ by differently-filtered
> high-frequency content). In the stock calibration the `actual − r` term is effectively
> disabled (I2-clamp `0x13f` all 1.0, D `0x142` all 0). The "slowly-moving learned hold"
> mentioned elsewhere is a *different* one-shot autozero latch (RAM `0x20001C16`/`0x20001C18`),
> not the опора.

### 1.4 Target reference generator (slew-rate limiter, `A`/`B`/`ref2`)

Before any PID term is computed, `FUN_08021920` shapes the raw torque-model target
(`rawTarget`, `param_2`, RAM `0x20003CF4`) into a **family of differently-filtered
references**, each matched to the control action that consumes it. This is a two-stage
**slew-rate limiter** — not a filter and not a fixed min/max clamp.

**Why it exists.** This is a **position-setpoint** slew limiter, **not a pedal filter** —
the pedal signal is far upstream (pedal → torque model → airflow → position setpoint). The
*position setpoint* (`rawTarget`) can still step abruptly (fast torque demand), which would
make the error-indexed FF slam the plate and excite overshoot/jerk, especially near the
mechanical stops. The reference generator limits how fast the *commanded* target may move
per 5 ms control cycle, so the plate approaches its target smoothly; a separate one-cycle-delayed
copy (`ref2`) feeds the I2/D terms.

**States** (all s16, `% = raw/128`, full scale `12800 = 100 %`):

| state | RAM | meaning |
|---|---|---|
| `B` (coarse) | `0x20001CBA` | coarse rate-limited target |
| `A` (fine) | `0x20001CB8` | fine rate-limited target |
| `ref2` | `0x20001CBC` | one-cycle-delayed `B` |
| `C` | `0x20003CCC` | dynamic fine-slew scalar (runtime, §below) |
| `mode` | `0x20001C30` | mode byte; the limiter is active only when `mode == 2` |

**Calibration** (indexed scalar arrays, read by `FUN_08004978(group, id, idx)`):

| ID | data | decoded (`% = raw/128`) | role |
|---|---|---|---|
| `0x149` | `{640, 32}` | `{5.0%, 0.25%}` | slew step: idx 0 = coarse (5.0%), idx 1 = fine (0.25%) |
| `0x14a` | `{512, 11520}` | `{4.0%, 90.0%}` | band thresholds: idx 0 = closed (4%), idx 1 = open (90%) |

**Coarse stage — `B`.** Each cycle `B` moves toward `rawTarget` by no more than a per-cycle
step chosen by which band `B` currently sits in:

```
step_upper = 0x149[ B >= 0x14a[1] ]      # 0.25% when B >= 90%, else 5%
step_lower = 0x149[ B <= 0x14a[0] ]      # 0.25% when B <= 4%,  else 5%
cand       = clamp(rawTarget, B − step_lower, B + step_upper)
B          = cand                         # unless the band edge is crossed (below)
```

The fine step (`0.25%`) applies **toward the stop** (closing when near-closed, opening when
near-open); the coarse step (`5%`) applies in the mid-range and away from the stop. When
`cand` crosses one of the thresholds `4%`/`90%` (detected by `FUN_080216a0`), `B` is instead
clamped to the hard band-edge window `[3.75%, 90.25%]` (`0x14a ∓ 0x149[1]`), so a single
cycle cannot overshoot the band boundary by more than `0.25%`.

**Fine stage — `A`.** `A` tracks `B` with an even tighter, *velocity-matched* step:

```
A_upper = A + min( 0x149[ A >= 0x14a[1] ], C )
A_lower = A − min( 0x149[ A <= 0x14a[0] ], C )
A       = clamp(B, A_lower, A_upper)
```

`C` (RAM `0x20003CCC`) is computed every cycle by the torque/idle chain
(`FUN_0802a54e` @ `0x0802B7D8`) from the raw target's own per-cycle motion:
`C = max(3, floor(|ΔrawTarget|/2) + 3)`. So `C` grows with setpoint speed and collapses to a
floor of `3` counts (`3/128 = 0.0234375%`) when the target is stationary. `A`'s step is therefore
`min(0x149, C)`: tight (0.0234375%) when the setpoint is still, but loose enough (capped by
`0x149`) to track a fast-moving setpoint without a large fixed lag.

**Mode gate.** Both stages are bypassed when `mode != 2` (`B = rawTarget`, `A = B`). `mode`
(`0x20001C30`, written by `FUN_080216e8`) is `2` in normal ETB position control, so the
slew limiter is active only in normal running (not limp/emergency or other modes).

**Per-term reference split** (the point of having four references):

| term (curve) | input | source |
|---|---|---|
| FF1 `0x13b`, FF2 `0x13d` | `rawTarget − actual` | raw (instant feed-forward) |
| I-input `0x139` | `B − r` | coarse (integrates the real error) |
| P `0x141` | `(A − actual) − prev_e` | fine (damping on the smoothed trajectory, no derivative-kick) |
| I2 `0x13e`, D `0x142` | `ref2 − actual` | one-cycle-delayed `B` |
| I2-clamp `0x13f`, D-scale `0x143` | `actual − r` | consensus (not a target) |
| FF-scale `0x13c` | column `B − r`, row `sign(B − actual)` | coarse |

So FF responds instantly (raw), I integrates the real error (coarse), P damps the smoothed
trajectory (fine), and I2/D use the one-cycle-delayed reference. **This generator is now
implemented** in `EtbStockRegulator::getOutput` (`firmware/controllers/actuators/electronic_throttle_stock.cpp`):
coarse `B` and fine `A` are produced every cycle from `rawTarget`, `ref2` is the
one-cycle-delayed `B`, and the four calibration scalars are exposed in the TS dialog
(`etbStockSlewStepCoarse` / `etbStockSlewStepFine` / `etbStockSlewClosedThresh` /
`etbStockSlewOpenThresh`, defaults 5.0 / 0.25 / 4.0 / 90.0). `C` is computed inside the
regulator from `|ΔrawTarget|` — the stock computes it upstream in the torque/idle chain
(`FUN_0802a54e`), the port computes the position-controller-local equivalent. The stock
`mode == 2` gate is intentionally omitted: the regulator runs only in normal position
control, where the limiter is always active.

---

## 2. Map to rusEFI concepts + what is now ported

rusEFI's current ETB regulator is:

- `EtbController::getClosedLoop` → `m_pid.getOutput(target, observation, dt)` (classic
  parallel PID `Pid`, see `firmware/util/math/efi_pid.cpp`).
- `EtbController::getOpenLoop` → `interpolate2d(target, etbBiasBins, etbBiasValues)`
  (a **target-indexed** open-loop bias).
- `ClosedLoopController::getOutput()` sums `openLoop + closedLoop` and calls `setOutput`.
- `setOutput` scales via `ETB_PERCENT_TO_DUTY(x) = clampF(±0.9, 0.01·x)` and drives
  `TwoPinDcMotor::set()`.

| Stock term | `EtbStockRegulator` implementation (ported) |
|---|---|
| P by Δe (`0x141`) | `P = interpolate2d((A−actual)−prev_e, etbStockPBins/PValues)` — damping curve |
| I as LPF (`0x139`+`0x13a`) | `iIn = interpolate2d(B−r, etbStockIBins/IValues)`; `m_iState += etbStockIFilterGain·(iIn−m_iState)` |
| I2 (`0x13e`/`0x13f`/`0x140`) | `m_i2Accum += interpolate2d(ref2−actual, I2)·interpolate2d(actual−r, I2Clamp)`; clamp ±0.3125 |
| D (`0x142`×`0x143`) | `interpolate2d(ref2−actual, D)·interpolate2d(actual−r, DScale)` (data all-zero in this calib) |
| FF (`0x13b`+`0x13d`, `0x13c`) | `(FF1(e)+FF2(e))·FFscale(sign(B−actual), B−r)` |
| target reference generator (`0x149`/`0x14a`, `A`/`B`/`ref2`) | two-stage slew limiter (§1.4) — coarse `B`, fine `A`, `ref2` |
| Ubat out-gain (`0x145`) | `out = Σ·interpolate2d(ub, etbStockUbatGain…)`; motor `14/V` disabled for ETB (`setDisableVoltageCompensation`) |
| опора (`r`) + `ref2` | `r` = memoryless TPS consensus (passed in); `ref2 = m_ref2` (one-cycle-delayed `B`) |
| duty clamps (`0x49e`/`0x49f`) | signed magnitude clamp `[±0.046875, ±1.25]` (3…80 % rusEFI duty) |

Sign convention: stock signed duty is *positive = close*; rusEFI is *positive = open*.
`EtbStockRegulator::getOutput` negates once at the boundary (`return −out·64`).

The position controller `FUN_08021920` is therefore fully ported behind `etbUseStockRegulator`.
What remains upstream is the throttle flow model and the pedal→torque/idle chain — see the
phases in `m749_etb_tables_migration_plan.md`.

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
- `actual` — per-channel **median-of-5** then consensus, implemented in `EtbStockRegulator::filterPosition`
  (reads `Tps1Primary`/`Tps1Secondary`; falls back to `observation` = `Sensor::get(Tps1)` when a channel is unavailable).
- `r` — per-channel **2-sample moving average** then consensus (same `filterPosition`), so `actual ≠ r` as in stock.
  The stock's per-channel gain/rest-offset (`0x135`/`0x136`, live rest) is what rusEFI's
  existing TPS autozero/linearization already provides, so **no new config fields are needed**.
- `ref2 = m_ref2` — previous-cycle target `B` (RAM `0x20001CBC`); the I2/D axis input
  (`ref2 − actual`). The slew-rate limiter (`0x149`/`0x14a`) is implemented (§1.4), so
  `ref2` is the limiter's one-cycle-delayed coarse output `B`.
- Drop the earlier `etbStockReferenceInit` / `etbStockReferenceTau` LPF proposal.

### 3.3 Tables vs scalars — exact config field names, sizes, units, defaults

Axis data (position/error) is stored in **%** (`raw/128`); battery axis in **V**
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
| `etbStockPBins` | 12 | % | `0x141` axis (Δe) | −7.125, −3.125, −1.625, −1.125, −0.625, −0.125, +0.125, +0.625, +1.125, +1.625, +3.125, +7.125 |
| `etbStockPValues` | 12 | dimensionless Q13 | `0x141` data | +0.546875, +0.421875, +0.265625, +0.15625, +0.0625, 0, 0, −0.0625, −0.15625, −0.265625, −0.421875, −0.546875 |
| `etbStockIBins` | 16 | % | `0x139` axis (t−r) | −9.5, −7.5, −4.75, −3.0, −1.75, −0.75, −0.25, 0, +0.25, +0.75, +1.75, +3.75, +7.25, +12.0, +21.75, +39.75 |
| `etbStockIValues` | 16 | dimensionless Q13 | `0x139` data | +0.375, +0.359375, +0.3125, +0.296875, +0.28125, +0.265625, +0.1875, −0.03125, −0.15625, −0.3125, −0.296875, −0.328125, −0.328125, −0.34375, −0.359375, −0.359375 |
| `etbStockIFilterGain` | scalar | dimensionless | `0x13a` | 0.60 |
| `etbStockFf1Bins` | 10 | % | `0x13b` axis (e ±20 %) | −20, −15, −10, −5, −2.5, +2.5, +5, +10, +15, +20 |
| `etbStockFf1Values` | 10 | dimensionless Q13 | `0x13b` data | +1.015625, +0.5859375, +0.46875, +0.234375, +0.1171875, −0.1171875, −0.234375, −0.46875, −0.5859375, −0.9375 |
| `etbStockFf2Bins` | 4 | % | `0x13d` axis (e ±2 %) | −2.0, −0.125, +0.125, +2.0 |
| `etbStockFf2Values` | 4 | dimensionless Q13 | `0x13d` data | +0.15625, +0.0234375, −0.0234375, −0.15625 |
| `etbStockFfScaleNeg` | 16 | dimensionless Q13 | `0x13c` row 0 (e<0) | 1.19995×4, 1.0×9, 0.94995, 0.89734, 0.80005 (see note) |
| `etbStockFfScalePos` | 16 | dimensionless Q13 | `0x13c` row 1 (e≥0) | 1.19995×4, 1.09998, 1.05005, 1.0×7, 0.94995, 0.89734, 0.80005 |
| `etbStockI2Bins` | 12 | % | `0x13e` axis (ref2−a) | −6.0, −4.0, −2.0, −0.875, −0.25, −0.125, +0.125, +0.25, +0.875, +2.0, +4.0, +6.0 |
| `etbStockI2Values` | 12 | dimensionless Q13 | `0x13e` data | +0.000488, +0.002686, +0.002686, +0.003174, +0.001343, +0.000610, −0.000610, −0.001343, −0.003174, −0.002686, −0.002686, −0.000488 |
| `etbStockI2ClampBins` | 12 | % | `0x13f` axis (a−r) | −3.0, −2.0, −1.0, −0.5, −0.25, −0.125, +0.125, +0.25, +0.5, +1.0, +2.0, +3.0 |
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
| `etbStockI2Deadband` | scalar | % target step | literal `0x25` | 0.2890625 (37/128); target-crossing reset, not position tolerance |
| `etbStockSlewStepCoarse` | scalar | % per 5 ms | `0x149[0]` | 5.0 |
| `etbStockSlewStepFine` | scalar | % per 5 ms | `0x149[1]` | 0.25 |
| `etbStockSlewClosedThresh` | scalar | % | `0x14a[0]` | 4.0 |
| `etbStockSlewOpenThresh` | scalar | % | `0x14a[1]` | 90.0 |
| *(none)* | — | — | опора = live TPS consensus, memoryless (§3.2) | — |

**FF-scale note:** `0x13c` row 0 (err<0) = `[9830, 9830, 9830, 9830, 8192, 8192, 8192,
8192, 8192, 8192, 8192, 8192, 8192, 7782, 7351, 6554]` → Q13 `[1.19995, 1.19995, 1.19995,
1.19995, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 0.94995, 0.89734, 0.80005]`.
Row 1 (err≥0) differs only at cols 4–5 (`9011=1.09998`, `8602=1.05005`). Use these exact
values.

> Because the two `0x49e`/`0x49f` array elements are symmetric in this calibration
> (`±1.25`, `±0.046875`), they are collapsed to single magnitude scalars. If a future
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
  - `duty > 0 → clamp(duty, +0.046875, +1.25)`
  - `duty < 0 → clamp(duty, −1.25, −0.046875)`
  - `duty = 0 → 0` (explicit branch)
  So `0x49f` is a **minimum-magnitude anti-stiction floor** (`0 < |duty| < 0.046875 → forced
  to ±0.046875`), NOT a disable-to-zero deadzone. In this calibration the two elements are
  symmetric (`±1.25`, `±0.046875`), so collapse to magnitude scalars `etbStockDutyMin/Max`.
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
return -out * 64.0f;    // positive=close → positive=open; stock 1.0 → 64 % duty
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

`setOutput` uses the common `ETB_PERCENT_TO_DUTY(outputValue.Value)` path. The stock
maximum 1.25 becomes 80 % at the `−out·64` boundary, below the common 90 % cap, so no
stock-specific output branch is needed.

### 3.7 `EtbStockRegulator::getOutput` pseudocode

```cpp
float EtbStockRegulator::getOutput(percent_t target, percent_t actual, percent_t reference, float ub) {
    float r = reference;   // memoryless redundant TPS consensus, passed in by the caller

    // ---- Target reference generator (slew limiter 0x149/0x14a, §1.4) ----
    float rawTarget = target;
    float stepCoarse = cfg->etbStockSlewStepCoarse, stepFine = cfg->etbStockSlewStepFine;
    float threshClosed = cfg->etbStockSlewClosedThresh, threshOpen = cfg->etbStockSlewOpenThresh;
    if (!m_slewInitialized) {
        m_targetB = m_targetA = m_ref2 = m_prevRawTarget = rawTarget;
        m_slewInitialized = true;
    }
    float prevB = m_targetB, prevA = m_targetA;

    // coarse B: fine step (0.25%) toward the stop, coarse (5%) otherwise
    float stepUpper = (prevB >= threshOpen)   ? stepFine : stepCoarse;
    float stepLower = (prevB <= threshClosed) ? stepFine : stepCoarse;
    float candB = clampF(prevB - stepLower, rawTarget, prevB + stepUpper);
    bool cross = (candB <= threshClosed && prevB > threshClosed)
              || (candB >= threshOpen   && prevB < threshOpen);
    float B = cross ? clampF(threshClosed - stepFine, candB, threshOpen + stepFine) : candB;

    // fine A: velocity-matched step min(0x149, C); C = max(3, |Δraw|/2 + 3) counts
    float C = maxF(3.0f / 128.0f, fabsf(rawTarget - m_prevRawTarget) * 0.5f + 3.0f / 128.0f);
    float stepAUpper = minF((prevA >= threshOpen) ? stepFine : stepCoarse, C);
    float stepALower = minF((prevA <= threshClosed) ? stepFine : stepCoarse, C);
    float A = clampF(prevA - stepALower, B, prevA + stepAUpper);

    float e  = rawTarget - actual;   // FF error = raw target
    float de = (A - actual) - m_prevError;
    m_prevError = A - actual;        // P uses fine A

    float P = interpolate2d(de, cfg->etbStockPBins, cfg->etbStockPValues);

    float iIn = interpolate2d(B - r, cfg->etbStockIBins, cfg->etbStockIValues);
    m_iState += cfg->etbStockIFilterGain * (iIn - m_iState);
    float I = m_iState;

    float i2in = interpolate2d(m_ref2 - actual, cfg->etbStockI2Bins, cfg->etbStockI2Values);
    float i2cl = interpolate2d(actual - r, cfg->etbStockI2ClampBins, cfg->etbStockI2ClampValues);
    m_i2Accum = clampF(cfg->etbStockI2LimitMin, m_i2Accum + i2in * i2cl, cfg->etbStockI2LimitMax);
    bool i2Crossed = (m_ref2 <= r && r <= B) || (B <= r && r <= m_ref2);
    if (i2Crossed && fabsf(B - m_ref2) > cfg->etbStockI2Deadband) {
        m_i2Accum = 0;             // target-crossing reset, not an error deadband
    }
    float I2 = m_i2Accum;

    float D = interpolate2d(m_ref2 - actual, cfg->etbStockDBins, cfg->etbStockDValues)
            * interpolate2d(actual - r, cfg->etbStockDScaleBins, cfg->etbStockDScaleValues);

    float ff = interpolate2d(e, cfg->etbStockFf1Bins, cfg->etbStockFf1Values)
             + interpolate2d(e, cfg->etbStockFf2Bins, cfg->etbStockFf2Values);
    ff *= (B - actual >= 0)
        ? interpolate2d(B - r, cfg->etbStockIBins, cfg->etbStockFfScalePos)
        : interpolate2d(B - r, cfg->etbStockIBins, cfg->etbStockFfScaleNeg);

    m_targetB = B;
    m_targetA = A;
    m_ref2 = B;             // one-cycle-delayed B for I2/D
    m_prevRawTarget = rawTarget;

    float sum = clampF(-1.5625f, P + I + I2 + D + ff, 1.5625f);
    float out = sum * interpolate2d(ub, cfg->etbStockUbatGainBins, cfg->etbStockUbatGainValues);
    if (out > 0)      out = clampF(cfg->etbStockDutyMin, out, cfg->etbStockDutyMax);
    else if (out < 0) out = clampF(-cfg->etbStockDutyMax, out, -cfg->etbStockDutyMin);
    else              out = 0;
    return -out * 64.0f;   // positive = OPEN; stock 1.0 → 64% rusEFI duty
}

void EtbStockRegulator::reset(const char* /*reason*/) {
    m_prevError = 0;
    m_iState    = 0;
    m_i2Accum   = 0;
    m_ref2      = 0;
    m_targetB   = 0;
    m_targetA   = 0;
    m_prevRawTarget = 0;
    m_slewInitialized = false;
}
```

---

## 4. Phasing / flag

- New build-independent **runtime** bit `etbUseStockRegulator` (default `0`):
  - `0` → existing classic `Pid` + `etbBiasValues` path, byte-for-byte unchanged.
  - `1` → `getClosedLoop` routes to `EtbStockRegulator`; `getOpenLoop` returns 0;
    `setOutput` uses the common percent-to-duty conversion.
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
| `firmware/controllers/actuators/electronic_throttle.cpp` | `getClosedLoop` stock branch; `getOpenLoop` returns 0 in stock mode; common `setOutput`; init/reset stock state; `setDefaultEtbParameters` calls the stock default-populator |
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
  5. **Output scale:** stock maximum 1.25 maps to 80 % rusEFI duty and therefore remains
     below the common 90 % `ETB_DUTY_LIMIT`.

---

## 6. Validation plan

**Unit tests (no hardware, new test file `test_etb_stock.cpp` or in `test_etb.cpp`):**

1. **Direction:** with `a` fixed and `t = a + 5 %` (open command), assert
   `getOutput > 0` (positive = open). With `t = a − 5 %`, assert `getOutput < 0`.
2. **FF sign & magnitude:** feed a pure-error case with I/I2/P forced to zero by
   construction; assert `FF = (FF1+FF2)·scale` matches hand-computed values at ±5 %,
   ±20 %, ±2 %.
3. **I LPF:** step `t−r`, assert `I` converges to `C_0x139(x)` with the expected
   `0.60` exponential rate and does not overshoot.
4. **I2 symmetric:** assert the accumulator saturates at `+0.3125` under sustained
   opening and `−0.3125` under sustained closing; assert it returns toward 0 when the
   error `ref2 − a` reverses.
5. **Clamps:** assert `Σ` is clamped to `±1.5625`; assert output magnitude ∈
   `[0.046875, 1.25]` after Ubat gain; assert Ubat gain moves the output per `0x145`.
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

**Open hardware-fidelity items:**

- rusEFI uses `etbFreq = 800 Hz`; OEM TIM12 uses `30 MHz / (6 · 1332) = 3753.75 Hz`.
- The 200 Hz low-pass ahead of the rusEFI TPS sensors remains an additional filter, and
  the independent ADC source still updates at 500 Hz. Faster stock-position samples are
  repeated reads of the latest sensor values, not faster ADC acquisition.
- The OEM MA-2 reference filter is implemented, but its complete writer cross-reference
  chain is not fully proven.
- rusEFI reset zero-initializes the position rings; OEM prefill behavior can differ at
  startup and remains a startup-behaviour candidate.
- A fresh hardware log after the current axis/cadence baseline is still required.
