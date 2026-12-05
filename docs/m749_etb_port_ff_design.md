# M74.9 → rusEFI: Porting the stock ETB feed-forward (design)

> ⚠️ **SUPERSEDED (2026-12-04).** The claim below that опора (`DAT_08021d2c` = RAM `0x20001C90`) is a
> "slowly-moving learned hold" is **WRONG**. Disassembly (2026-12-04): опора is a
> **memoryless redundant-TPS consensus**; the "learned hold" is a *different* one-shot
> autozero state (D/E `0x20001C16` / `0x20001C18`) blended into the consensus input in
> one runtime path. Also, FF-scale (`0x13c`) is column-indexed by `B − r` (target −
> consensus ≈ **error**), not by `actual` (position). See
> `m749_etb_tuning_session_record.md` «Сессия 3». The historical analysis below is
> retained as-is.

Status: **design only** — no code or existing docs modified. This document decides *how*
to port the stock M74.9 position-regulator feed-forward (`FUN_08021920`, tables
`0x13b`/`0x13d`/`0x13c`) into rusEFI's `EtbController`, and why the stock FF cannot be
folded 1:1 into the existing `etbBiasValues` table.

Source documents referenced throughout:

- `docs/m749_etb_port_position_controller.md` — decoded tables (FF1 `0x13b`, FF2 `0x13d`, FF-scale `0x13c`).
- `docs/m749_throttle_idle_blockdiagrams.md` §1 — signal graph of `FUN_08021920` and the duty→PWM stage.
- `CLAUDE.md` — board sign convention ("positive = OPEN") and the current m74_9 `etbBiasValues` state.

---

## 1. Exact rusEFI code paths (file:line)

### 1.1 The control loop spine

`EtbController::update()` calls the generic `ClosedLoopController::update()`:

- `firmware/controllers/actuators/electronic_throttle.cpp:695` → `ClosedLoopController::update();`

`ClosedLoopController::getOutput()` (`firmware/controllers/closed_loop_controller.h:18-44`)
drives the whole cycle in this order, and **sums** the two contributions at line 43:

```cpp
// closed_loop_controller.h:31-43 (abridged)
expected<TOutput> openLoopResult   = getOpenLoop(setpoint.Value);       // line 31
expected<TOutput> closedLoopResult = getClosedLoop(setpoint.Value, observation.Value); // line 37
return openLoopResult.Value + closedLoopResult.Value;                  // line 43
```

So the final commanded duty is always:

```
output = getOpenLoop(target) + getClosedLoop(target, observation)
       = bias(target)         + PID(target, observation)
```

### 1.2 Feed-forward / bias: `getOpenLoop`

`firmware/controllers/actuators/electronic_throttle.cpp:412-434`

```cpp
expected<percent_t> EtbController::getOpenLoop(percent_t target) {
	switch(m_function){
		case DC_Throttle1:
		case DC_Throttle2: {
			etbFeedForward = interpolate2d(target, config->etbBiasBins, config->etbBiasValues); // line 417
			break;
		}
		...
	}
	return etbFeedForward;
}
```

- `etbFeedForward` is indexed by **target** (TPS position, %).
- `config` here is `engineConfiguration`; the fields are the 8-point arrays
  `etbBiasBins[]` / `etbBiasValues[]` declared in
  `firmware/integration/rusefi_config.txt:2085-2086` with `ETB_BIAS_CURVE_LENGTH = 8`
  (`rusefi_config.txt:160`).

### 1.3 Closed loop: `getClosedLoop`

`firmware/controllers/actuators/electronic_throttle.cpp:518-543`

```cpp
expected<percent_t> EtbController::getClosedLoop(percent_t target, percent_t observation) {
	if (m_shouldResetPid) { m_pid.reset(); ... }

	if (m_isAutotune) {
		...
		return getClosedLoopAutotune(target, observation);        // line 531
	} else {
		checkJam(target, observation);
		integralError = m_targetErrorAccumulator.accumulate(target - observation); // line 535
		float dt = m_cycleTimer.getElapsedSecondsAndReset(getTimeNowNt());
		m_lastPidDtMs = dt * 1000.0f;
		return m_pid.getOutput(target, observation, dt);           // line 541
	}
}
```

The PID error convention is `error = target − input`:

- `firmware/util/math/efi_pid.cpp:66-77` (`getUnclampedOutputWithPFactor`):
  `float error = (target - input) * errorAmplificationCoef;` then
  `pTerm = pFactor * error`, `updateITerm(iFactor * dTime * error)`,
  `dTerm = dFactor / dTime * (error - previousError)`, output = `pTerm + iTerm + dTerm + offset`.

Positive error (target above actual) therefore produces a positive PID output, and —
per the board convention — a positive duty **opens** the throttle (§5).

### 1.4 Setpoint: `getSetpointEtb`

`firmware/controllers/actuators/electronic_throttle.cpp:303-388`. Produces the TPS
target from the pedal map + idle adder + trim + rev-limiter + position clamps. The FF
design here does not touch it; it only consumes the resulting `target` and the
`observePlant()` value as `observation`.

### 1.5 Output: `setOutput`

`firmware/controllers/actuators/electronic_throttle.cpp:557-601`

```cpp
m_motor->set(ETB_PERCENT_TO_DUTY(outputValue.Value));   // line 592
```

with the clamp macro (`electronic_throttle.cpp:162-164`):

```cpp
#define ETB_DUTY_LIMIT 0.9f
#define ETB_PERCENT_TO_DUTY(x) (clampF(-ETB_DUTY_LIMIT, 0.01f * (x), ETB_DUTY_LIMIT))
```

i.e. the summed `openLoop + closedLoop` (already in **percent**) is clamped to ±90 % and
passed to the motor driver. Sign is preserved, only magnitude is clamped.

---

## 2. What `etbBiasValues` currently does, physically

`etbBiasValues` is a **target-indexed steady-state hold duty** — the *static*
position→duty characteristic of the throttle body: return-spring preload, spring rate,
and static friction as a function of blade angle. It answers the question *"what duty
holds the plate at target TPS in steady state, before the PID does anything?"*.

Evidence it is a hold/bias and not a transient term:

- It is indexed by **target** (the `etbBiasBins` comment is literally `target TPS value,
  0 to 100%`, `rusefi_config.txt:2085`), not by error.
- It is **non-zero at steady state**: the current m74_9 curve is
  `-12/-10/-8/-5/0/21/22/25` at bins `0/1/2/4/7/98/99/100` (`CLAUDE.md` §"m74_9 / 21129
  lessons…", line 1919-1920), i.e. ~+21…25 % duty holding the plate at high angle and
  ~−12…−5 % near the closed stop.
- It is added *before* the PID (`getOutput` line 43), so it is exactly the "base duty"
  the integrator rides on top of.

In stock terms, `etbBiasValues` is the rusEFI stand-in for the stock **"опора" /
reference state** `DAT_08021d2c` (a slowly-moving learned hold, `docs/m749_throttle_idle_blockdiagrams.md:156-160`),
*not* for the FF. The stock keeps the spring-hold in that state, and the FF separately
provides the transient, error-driven push.

---

## 3. Why stock error-indexed FF ≠ a target-indexed bias

| | Stock FF (`0x13b`+`0x13d`×`0x13c`) | rusEFI `etbBiasValues` |
|---|---|---|
| Index variable | **error = target − actual** (±10 % coarse, ±1 % fine) | **target TPS** (0…100 %) |
| Steady state (error≈0) | **≈ 0** (FF1(0)=0, FF2(0)=0) | **non-zero hold duty** (e.g. +21 % at high angle) |
| Transient (large error) | large, ≈ ±1.0…1.1 "duty" | only changes as *target* moves (slowly, smoothly) |
| Role | velocity/restoring "kick" toward target | spring-hold / bias |
| Sign convention | positive = **close** (see §5) | positive = **open** |

Three concrete reasons they cannot be re-binned 1:1:

1. **Steady state.** FF is *zero* at error=0 by construction; a bias table must be
   *non-zero* there to hold the plate. Re-binning FF onto a target axis gives you a
   table that is ~0 everywhere at steady state — it cannot hold the spring. You still
   need a separate hold term, which is exactly what `etbBiasValues` already is.

2. **Transient.** FF is a function of the *instantaneous* tracking error, which is only
   non-zero during a move. A target-indexed table has no access to that error, so it
   cannot reproduce the FF's transient authority at all.

3. **Sign / direction.** The FF is anti-symmetric in error (positive error → negative
   duty in stock sign), while a target-indexed bias is monotone in position. The two
   shapes are different objects, not two views of the same curve.

Conclusion: the FF must live as a **new, error-indexed** term; `etbBiasValues` stays as
the hold/bias.

---

## 4. Port options and trade-offs

### (a) Keep `etbBiasValues` as hold + ADD an error-indexed FF curve — **recommended**

- `etbBiasValues` keeps doing its hold/bias job (≈ stock "опора", static rather than
  learned).
- New `etbFfErrorBins[]` / `etbFfErrorValues[]` (error %, signed duty %) + a scalar
  gain, consumed inside `getClosedLoop` (added to the PID output).
- Faithful to stock structure (hold term + error term separated), minimal change,
  tunable, safe to default to "off" for other boards.
- Trade-off: one more table + one gain to tune; it *overlaps* rusEFI's P-term (both
  linear-in-error) so P/I should be re-tuned together with the FF, not added blindly.

### (b) Re-bin FF by target — **fragile, reject**

- Re-binning FF (error→target) destroys the error signal: at steady state error=0 so the
  re-binned curve collapses to zero and loses all hold. To make it work you'd have to
  fold the FF *shape* into the bias at each target using an assumed error(t) history,
  which is not a single-valued function of target. Not maintainable, not faithful.

### (c) Single linear gain `Kff × error`

- FF1 is roughly linear with slope ≈ −0.09375 per % error over ±5 % and ≈ −0.10 per %
  error overall; FF2 adds a steeper ≈ −0.15625 per % error near zero (±1 %). Combined
  near-zero slope ≈ **−0.25 per % error** (stock sign), i.e. **+0.25 per % error** after
  the rusEFI sign flip.
- A single `Kff` can match *either* the near-zero slope (~0.25, but then it over-drives
  at large error) *or* the coarse slope (~0.10, but then it loses the fine near-zero
  boost that defeats stiction around the setpoint). It also loses the deliberate
  open/close asymmetry (|FF(−10 %)|=1.016 vs |FF(+10 %)|=0.938) and the ±10 % saturation
  shape.
- Trade-off: 1 scalar instead of a table — cheapest, good enough for a first smoke test,
  but not a faithful port. The curve in (a) costs almost nothing extra in rusEFI and is
  strictly better.

### (d) Skip FF (keep current bias) — what is lost

- rusEFI's PID is a *parallel* PID: its P-term is already linear in error. The stock
  "proportional" authority is split between a large FF (error-proportional) and a P that
  is actually a *damping* term (on Δerror). So rusEFI already has the "push toward
  target" that the stock gets from FF; skipping FF only means the transient response is
  shaped by rusEFI's P/D/I instead of by stock's FF.
- Quantified: the stock FF injects ≈ **0.25 %/1 % error near zero** (and ≈ 0.10 %/1 %
  error beyond ±1 %), saturating around ±100 % at ±10 % error. To match that transient
  aggressiveness with the PID alone you must raise `etb.pFactor` by roughly that amount,
  which also amplifies sensor noise into the output (the FF curve is noisier-input-free:
  it uses the same error, but its saturation and fine/coarse shape give a smoother,
  bounded kick than a raw large P).
- Net loss of skipping: slightly slower settle on large target steps, more integrator
  wind-up, and a larger P needed (more noise sensitivity). For a "drives fine" port this
  is acceptable; for "behaves like stock during transients" it is not.

---

## 5. Recommendation (Option a), concretely

### 5.1 New configuration fields (in `firmware/integration/rusefi_config.txt`)

Add immediately after the existing `etbBiasBins`/`etbBiasValues` block
(`rusefi_config.txt:2085-2086`):

```
#define ETB_FF_ERROR_CURVE_LENGTH 13

		float[ETB_FF_ERROR_CURVE_LENGTH] etbFfErrorBins;Position error (target - actual) in %, strictly ascending, stock M74.9 FF1+FF2 merged axis;"ETB FF error", 1, 0, -10, 10, 2
		float[ETB_FF_ERROR_CURVE_LENGTH] etbFfErrorValues;Error feed-forward duty, positive = open (stock M74.9 FF1+FF2, sign-flipped);"ETB FF duty", 1, 0, -150, 150, 1
		float etbFfGain;Overall gain on the error feed-forward, 0 disables it;"ETB FF gain", 1, 0, -2, 2, 2
```

- **`etbFfErrorBins`** — axis in **position error %** (target − actual), range −10…+10.
- **`etbFfErrorValues`** — signed duty in **%** (positive = open), range −150…+150
  (values legitimately exceed ±100 % at the ±10 % error endpoints; the stock's own duty
  clamp is ±1.25 = ±125 %).
- **`etbFfGain`** — scalar multiplier. Default **1.0** on m74_9 (stock shape), default
  **0.0** everywhere else (inert). This scalar absorbs the one open calibration unknown
  (stock Q13 "1.0" ↔ rusEFI duty % ↔ TIM12 ARR/PSC; see §5.5) without requiring the
  curve itself to be re-derived.

### 5.2 Stock-derived default curve

Combined `FF = FF1(error) + FF2(error)` with `FF-scale(0x13c) ≈ 1.0` (see §5.4), then
**sign-flipped** to rusEFI "positive = open". Exact fractions and the rounded % default:

| error % | FF1 (Q13) | FF2 (Q13) | FF_stock = FF1+FF2 | FF_rusEFI = −FF_stock | `etbFfErrorValues` (%, default) |
|---|---|---|---|---|---|
| −10.0   | +1.015625  | +0.15625 | +1.171875 | −1.171875 | **−117.19** |
| −7.5    | +0.5859375 | +0.15625 | +0.7421875| −0.7421875| **−74.22**  |
| −5.0    | +0.46875   | +0.15625 | +0.625    | −0.625    | **−62.50**  |
| −2.5    | +0.234375  | +0.15625 | +0.390625 | −0.390625 | **−39.06**  |
| −1.0    | +0.09375   | +0.15625 | +0.250    | −0.250    | **−25.00**  |
| −0.0625 | +0.005859  | +0.0234375| +0.029297| −0.029297 | **−2.93**   |
| 0.0     | 0.0        | 0.0      | 0.0       | 0.0       | **0.00**    |
| +0.0625 | −0.005859  | −0.0234375| −0.029297| +0.029297 | **+2.93**   |
| +1.0    | −0.09375   | −0.15625 | −0.250    | +0.250    | **+25.00**  |
| +2.5    | −0.234375  | −0.15625 | −0.390625 | +0.390625 | **+39.06**  |
| +5.0    | −0.46875   | −0.15625 | −0.625    | +0.625    | **+62.50**  |
| +7.5    | −0.5859375 | −0.15625 | −0.7421875| +0.7421875| **+74.22**  |
| +10.0   | −0.9375    | −0.15625 | −1.09375  | +1.09375  | **+109.38** |

Notes on the derivation:

- FF1 (`0x13b`) and FF2 (`0x13d`) are both piecewise-linear in error; FF2 is clamped
  beyond ±1 % (it is a "fine" correction). FF1 is a single straight line of slope
  −0.09375/%-error across −5…+5 %, with a knee at ±5 % and a steeper slope beyond
  ±7.5 % (hence the open/close asymmetry).
- The merged knot set `{-10, -7.5, -5, -2.5, -1, -0.0625, 0, +0.0625, +1, +2.5, +5,
  +7.5, +10}` is *exact* for FF1 (its −1.25/+1.25 knots are redundant) and captures
  FF2's fine ±1 %/±0.0625 % shape. 13 points, strictly ascending → satisfies rusEFI's
  ascending-axis rule (`firmware/util/math/efi_interpolation.h` `[tag:table_axis_order]`).
- `interpolate2d` clamps off-scale inputs to the endpoints
  (`firmware/libfirmware/util/include/rusefi/interpolation.h:39-45`), so |error| > 10 %
  saturates at ±109.38 % / ±117.19 % rather than extrapolating.

### 5.3 Code-change sketch

`firmware/controllers/actuators/electronic_throttle.cpp`, `EtbController::getClosedLoop`
(`:518-543`), the non-autotune branch:

```cpp
} else {
	checkJam(target, observation);

	integralError = m_targetErrorAccumulator.accumulate(target - observation);

	float dt = m_cycleTimer.getElapsedSecondsAndReset(getTimeNowNt());
	m_lastPidDtMs = dt * 1000.0f;

	// NEW: stock M74.9 error-indexed feed-forward (FUN_08021920 FF1+FF2),
	// sign-flipped to rusEFI "positive = OPEN". Zero at steady state by construction.
	float error = target - observation;   // %, + = target above actual
	float ff = config->etbFfGain
		* interpolate2d(error, config->etbFfErrorBins, config->etbFfErrorValues);
	etbErrorFeedForward = ff;             // optional: log for tuning

	return m_pid.getOutput(target, observation, dt) + ff;
}
```

Optional supporting changes:

- A `etbErrorFeedForward` float in `electronic_throttle_generated.h` (or reuse an
  existing output-channel field) so the FF is visible in TunerStudio while tuning.
- Default initialization, two levels:
  - **Generic** (`setDefaultEtbBiasCurve()`, `electronic_throttle.cpp:937-942`): set
    `etbFfGain = 0` and zero `etbFfErrorValues` so non-m74_9 boards are unchanged.
  - **m74_9** (board config, e.g. `firmware/config/boards/m74_9/prepend.txt` or a
    `setM74_9EtbFfCurve()` helper): apply the §5.2 table and `etbFfGain = 1.0`.

Placement rationale: the FF lives in `getClosedLoop` (not `getOpenLoop`) because it is a
function of the *error*, which only exists once both target and observation are known,
and it is summed with the PID output — exactly where `getOutput()` (line 43) expects a
"closed-loop" contribution. It is *not* added in the autotune path (autotune bypasses the
PID and must not see FF).

### 5.4 The FF-scale (`0x13c`) position dependence — explicit simplification

Stock multiplies by `FF-scale(error_sign, position)`, a 2×16 table that is **≈1.0** over
the relevant operating band:

- = 1.0 everywhere for position ∈ (−1.5 %, +3.6 %);
- 1.20 at position < −1.5 %; and 0.95→0.80 at position > +6 %.

For a first port we **assume `FF-scale = 1.0`** (folded out). The only meaningful
deviation is at the position extremes (> +6 % opening, < −1.5 % closing). If the port
later needs it, add a second 2D correction — do *not* complicate v1. This is a
documented, deliberate simplification, not an accident.

### 5.5 Effort / risk

- **Effort**: small. ~1 config declaration block, ~1 static `float[13]` default table,
  ~6 lines in `getClosedLoop`, ~1 optional logging field. Includes a config regeneration
  + TunerStudio `.ini` rebuild (the standard rusEFI flow) and a bench/loop-time sanity
  check. Estimate a few hours.
- **Risk**: low, because the FF defaults to `etbFfGain = 0` (inert) on non-m74_9 boards
  and is bounded by the ±90 % output clamp. The two genuine risks:
  1. **Sign error** — mitigated below (§6) and by a bench test (command a small positive
     error, confirm positive duty/opening).
  2. **Magnitude scale** — the exact mapping "stock Q13 1.0 → rusEFI duty %" depends on
     the stock PWM conversion (`mag = 1332·|duty|/12800`, `0x147`) and the TIM12 ARR/PSC,
     which are *not* in the extracted tables. `etbFfGain` exists precisely to absorb this
     without re-deriving the curve; start at 1.0 and scale up/down on the bench.
  3. **Interaction with P/I** — because rusEFI P is also error-proportional, adding FF
     effectively raises transient gain; expect to lower `etb.pFactor` (or keep FF gain
     modest) after enabling FF. Not a correctness risk, but a re-tune step.

---

## 6. Sign verification (positive = OPEN)

Trace of the full sign chain:

1. **Stock regulator** `FUN_08021920(actual, target)` computes `error = target − actual`.
   From `docs/m749_throttle_idle_blockdiagrams.md:145`: *"при target < actual (закрытие)
   FF > 0"* — i.e. **positive signed duty = close**, negative = open in the stock's
   internal space. This is corroborated by the FF1 table itself: at error = −10 %
   (target below actual, must close) FF1 = **+1.016**; at error = +10 % (must open)
   FF1 = **−0.938**.
2. **rusEFI PID** `Pid::getOutput(target, input)` (`efi_pid.cpp:69`): `error = target −
   input`; positive error → positive pTerm/iTerm → positive duty. `ETB_PERCENT_TO_DUTY`
   preserves sign (clamps magnitude only, `electronic_throttle.cpp:164`).
3. **Board duty direction** (`CLAUDE.md`, §"m74_9 / 21129 lessons…" and §"Idle (ETB)
   State Machine & Scaling"): **positive duty = OPEN on this board** ("the pedal works
   through the +21 bias", "positive duty = OPEN on this board").

Therefore the stock signed-duty and rusEFI duty are **opposite** in sign, and the port
must negate:

```
FF_rusEFI(error) = − FF_stock(error)
```

Sanity check on the recommended table: at error = +10 % (target above actual → must
open), `etbFfErrorValues[+10%] = +109.38 %` → positive → **opens**. ✓ At error = −10 %
(must close), value = −117.19 % → negative → **closes**. ✓ The §5.2 table already
includes this flip.

---

## 7. Summary

- `etbBiasValues` stays: it is the **hold/bias** (≈ stock "опора"), target-indexed,
  non-zero at steady state. Do **not** rebin the FF onto it.
- Add a **new error-indexed FF curve** `etbFfErrorBins/Values` + `etbFfGain`, consumed in
  `getClosedLoop`, representing stock `FF1+FF2` with `FF-scale≈1.0` and the stock→rusEFI
  **sign flip** (positive = open).
- Ship the stock-derived 13-point curve (§5.2), default `etbFfGain = 1.0` on m74_9 and
  `0.0` (inert) elsewhere; use `etbFfGain` to absorb the one un-extracted calibration
  unknown (stock Q13 → PWM % scale).
- Effort is small and isolated; the main follow-ups are a bench sign test and a P/I
  re-tune after enabling FF.
