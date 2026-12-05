# M74.9 ETB — Second Integrator (I2) → rusEFI: Port-or-Skip Design

> ⚠️ **SUPERSEDED (2026-12-04).** The central premise here — a **one-sided,
> closing-only I2** — was a mis-read of the disassembly. Correct: I2 (`0x13e`) is
> indexed by `ref2 − actual` (previous-cycle target − actual = **error**), not
> `reference − actual`; and its clamp `0x140` is **symmetric ±0.3125** (= ±2560 Q13),
> not one-sided `[0, −0.15625]`. See `m749_etb_tuning_session_record.md` «Сессия 3».
> **Also (2026-12-05):** the «fixed 2 ms / 500 Hz loop» assumption used below is
> **unconfirmed** — the stock loop rate is calibration-driven (see «Сессия 5»).
> The historical analysis below is retained as-is.

**Scope:** decide whether and how to port the stock position-controller's second,
one-sided integrator (`0x13e` / `0x13f` / `0x140`) into rusEFI's `EtbController`.
This document is a design proposal only — no code or existing docs are modified.

**Recommendation (TL;DR):** port I2 as a **small, self-contained one-sided
integrator added to `EtbController`** (option **c**), *not* inside the `Pid`
class, gated behind `etbI2Factor` so `0` = stock-behaviour-off. It is a
~30-line change. The gain is tiny (±0.0032 duty/cycle ≈ 1.8 % of the main-I
per-cycle rate), so skipping it is defensible; the only load-bearing effect is a
slow, bounded closing trim of up to 0.156 duty.

---

## 1. What rusEFI's `Pid` actually provides (file:line)

The single integrator lives in `Pid`, in `firmware/util/math/efi_pid.cpp` /
`.h`.

### 1.1 Integrator accumulation

`Pid::getUnclampedOutputWithPFactor` — `efi_pid.cpp:66-83`:

```cpp
float error = (target - input) * errorAmplificationCoef;
float pTerm = pFactorOverride * error;
updateITerm(parameters->iFactor * dTime * error);   // <-- single integrator, line 72
dTerm = parameters->dFactor / dTime * (error - previousError);
previousError = error;
...
return pTerm + iTerm + dTerm + getOffset();          // line 82
```

There is exactly **one** integral state, `iTerm` (declared in `pid_state_s`,
`firmware/live_data_generated/pid_state_generated.h:7-11`, offset 0). It is a
pure accumulator fed by `iFactor · dTime · error` — *not* the stock's 1st-order
LPF (`K=0x13a`).

### 1.2 Integrator clamp / anti-windup

`Pid::updateITerm` — `efi_pid.cpp:206-225`:

```cpp
void Pid::updateITerm(float value) {
	iTerm += value;
	...
	if (iTerm > parameters->maxValue * 100) iTerm = parameters->maxValue * 100;
	if (iTerm > iTermMax)                    iTerm = iTermMax;
	...
	if (iTerm < -parameters->maxValue * 100) iTerm = -parameters->maxValue * 100;
	if (iTerm < iTermMin)                    iTerm = iTermMin;
}
```

The clamp is **symmetric** around the two member fields `iTermMin`/`iTermMax`
(declared `efi_pid.h:71-72`, default `±1000000`). The `maxValue*100` lines are a
backstop only. Output is separately clamped to `[minValue, maxValue]` in
`Pid::getOutput` — `efi_pid.cpp:114-118`. An optional `conditionalIntegration`
flag (`efi_pid.h:77`, applied `efi_pid.cpp:89-112`) limits integral growth to the
available output authority, but still operates on the **single** `iTerm`.

### 1.3 `pid_s` config surface

`pid_s` is declared in `firmware/integration/rusefi_config.txt:384-392`:

```
struct pid_s
	float pFactor;    // ""
	float iFactor;    // ""
	float dFactor;    // ""
	int16_t offset;   // feedforward
	int16_t periodMs;
	int16_t minValue; // output min
	int16_t maxValue; // output max
end_struct
```

There is **no second-integrator field** and **no per-direction (asymmetric) I
clamp** in `pid_s`. The ETB-specific I-clamp is a *separate* pair of
`engine_configuration_s` scalars `etb_iTermMin` / `etb_iTermMax`
(`rusefi_config.txt:1567-1568`, `int16_t`, ±30000), applied in
`EtbController::init` — `electronic_throttle.cpp:202-205`:

```cpp
if (isEtbMode()) {
	m_pid.iTermMin = engineConfiguration->etb_iTermMin;
	m_pid.iTermMax = engineConfiguration->etb_iTermMax;
}
```

So rusEFI's current ETB integrator has **one** state and a **symmetric** clamp
(current board tune `21129.msq:1076-1077`: `etb_iTermMin=-20`,
`etb_iTermMax=20`, with `etb_pFactor=5.499`, `etb_iFactor=77.367`,
output ±20).

### 1.4 The existing subclasses (`PidCic`, `PidIndustrial`)

- **`PidCic`** (`efi_pid.cpp:228-269`): overrides `updateITerm` to replace the
  plain accumulator with a cascaded-integrator-comb (CIC) **moving average** of
  the integral (`iTermBuf[32]`, `efi_pid.h:101-107`), and `getOutput` returns the
  *unclamped* value (`efi_pid.cpp:247-249`). It changes the *character of the
  single* integral — it does **not** add a second one. Used for incremental idle
  IAC, not ETB.
- **`PidIndustrial`** (`efi_pid.cpp:277-322`): adds a derivative low-pass filter
  (`derivativeFilterLoss`) and output-based anti-windup (`antiwindupFreq`,
  `efi_pid.cpp:306-308`), still on the **single** `iTerm`, with the same
  symmetric clamp. Both extra parameters default to 0, in which case it is
  identical to `Pid` (`efi_pid.h:113-117`).

Neither subclass provides a second, independently-clamped, one-sided integrator.

---

## 2. What stock I2 is (physics)

From `docs/m749_etb_port_position_controller.md §1.7-1.9` and
`docs/m749_throttle_idle_blockdiagrams.md §1`:

```
I2in(curve 0x13e, axis = reference − actual)
      → × I2-clamp (0x13f, all 1.0 = disabled)
      → accumulator (DAT_08021d4c → RAM 0x20001CA0)
      → dead-zone/limit (0x140 = [0, −0.15625])
      → I2 term added into Σ (P + I + I2 + FF + D)
```

| element | value (Q13) | meaning |
|---|---|---|
| I2 gain `0x13e` | `[+0.00049 … +0.00317]` on negative error, `[−0.00049 … −0.00317]` on positive error (odd, 12 pts, axis −3…+3 %) | per-cycle increment ≈ **±0.0032 duty**, active only in a small-error band |
| I2-clamp `0x13f` | all `1.0` | a scale that is **disabled** by calibration |
| I2-limit `0x140` | `[0, −0.15625]` | accumulator clamped to **`[−0.156, 0]`** |

**Physical role:** the main integrator in stock is a 1st-order LPF
(`y = y_prev + 0.60·(x − y_prev)`, `0x13a`), so it has finite DC gain and settles
to its input — it does not ramp forever to cancel a *persistent* residual. I2 is
a **pure (slow) integrator** placed in parallel whose only job is to remove a
small **residual opening drift** (blade creeping open relative to reference due
to spring/zero/voltage drift). Its clamp `[−0.156, 0]` makes it **closing-only**:
it can add up to 0.156 duty of closing, and can never add opening. The gain is
deliberately tiny so the trim is slow and does not fight the fast P/I path; the
gain curve is shaped to act only near target (≈±0.06…2 % error) and to vanish by
±3 % (outer bins 4/8192 = 0.00049), where the main loop is authoritative.

### Effective magnitude

All in the same stock normalized-duty units (Q13, `1.0 = full scale`):

| quantity | value | note |
|---|---|---|
| I2 per-cycle gain | ±0.0032 | at ±0.44…±1 % error |
| main-I LPF coefficient `0x13a` | 0.60 | `4915/8192` |
| P `0x141` | ±0.547 | `4480/8192` |
| main-I input curve `0x139` | ±0.375 | `3072/8192` |
| I2 clamp `0x140` | 0.156 | `1280/8192` |
| duty saturation `0x49e` | ±1.25 | |

- I2 gain is **0.53 %** of the main-I coefficient and **0.58 %** of P — ~200×
  weaker instantaneously.
- I2's *sustained* authority (0.156) is **12.5 %** of the full-duty saturation,
  and **42 %** of the main-I input range — so it is *not* negligible once it has
  wound up; it is simply very slow to wind (≈0.156/0.0032 ≈ **49 cycles ≈ 100 ms**
  at ±1 % error, ≈0.5 s at ±0.06 % error, at the fixed 2 ms loop).

---

## 3. Is I2 worth porting at all?

**Net: a marginal but real improvement; the mechanism is cheap, the benefit is a
small steady-state accuracy/closing-bias correction.**

Quantified loss if skipped:

1. The only thing lost is the one-sided, slow **closing anti-drift** — a residual
   opening error that the main LPF-I (finite DC gain) does not fully cancel. Its
   total authority is 0.156 duty ≈ 12.5 % of saturation; in the *current* rusEFI
   board tune (`21129.msq`, output ±20 %) that is ≈ 0.78 % of the ±20 duty range,
   i.e. a fraction of a percent of blade angle at most.
2. Its instantaneous contribution (±0.0032/cycle) is ~1.8 % of the current
   `etb_iFactor` per-cycle rate (`77.367 · 0.002 · 1 % ≈ 0.155/cycle`), so it will
   never destabilise the loop; conversely, omitting it cannot cause instability,
   only a small steady-state offset.

Relevant practical car observation (`CLAUDE.md`, "Idle (ETB) State Machine &
Scaling" and the cranking-blade-drop note at L1300): the *observed* cranking-time
blade drops are traced to the **hardware ETC_EN / WDA / PB13 3.3V path**, not to
this software integrator. The idle hunt that motivated the current air/timing
split is a limit-cycle from the air-I saturation, also unrelated to I2. So I2 is
**not** implicated in any currently-observed symptom — it is a factory
refinement, not a bug fix.

**Conclusion:** I2 is worth porting *only if* the goal is a faithful "как сток"
position loop and/or the bench shows a small persistent opening bias at closed
loop. It is **safe to skip** for a first bring-up. Because the implementation is
cheap and can be shipped disabled, the recommended route is to port the
mechanism now with stock defaults, and leave it trivially switchable off.

---

## 4. Port options and trade-offs

### (a) Skip I2

- **Loss:** no closing anti-drift; residual opening steady-state error bounded by
  ≈0.156 duty ≈ 0.78 % of the current rusEFI output range (≈ a fraction of a
  percent of blade angle). No stability impact.
- **Cost:** zero.
- **Verdict:** acceptable for bring-up; leaves a known, small fidelity gap.

### (b) Fold I2 into the main I by making `iTermMin` more negative

- **Not equivalent.** rusEFI has a *single* integrator state `iTerm`
  (`efi_pid.cpp:72`) with one gain `iFactor` and a symmetric clamp
  (`efi_pid.cpp:215-224`). Deepening `etb_iTermMin` only widens that one
  integrator's lower rail; it does **not** create a second, slow, parallel
  state. The main integrator moves at the *fast* `iFactor` rate and would fill
  any extra negative headroom almost immediately on closing error — it cannot
  reproduce a 0.0032-gain slow trim.
- It also breaks the one-sidedness: the same fast integrator still accumulates
  positive on opening error, so you get more-aggressive closing recovery, not a
  closing-only bias. This changes main-loop tuning, not an I2 port.
- **Verdict:** reject as a substitute; it is a different control law.

### (c) Add a second one-sided integrator to `EtbController` (new field + small code change)

- Faithful, minimal, and keeps `Pid` unchanged. See §5 for the full sketch.
- **Trade-offs:** a second state that must be reset in sync with `m_pid`, and a
  sign convention that must be bench-verified (the stock internal sign is
  resolved in the output stage `FUN_08020ed0`, which this port does not
  reproduce 1:1).
- **Verdict:** **recommended.**

### (d) Reuse `PidIndustrial` / `PidCic` as a base

- **Not applicable.** `PidIndustrial` only adds derivative filtering +
  anti-windup to the *single* integrator; `PidCic` only changes the *single*
  integrator into a CIC moving-average and returns unclamped output. Neither
  offers a second, independently-clamped integrator. They are candidates for the
  **main** PID (in particular `PidIndustrial` if the stock LPF-I is to be
  approximated more closely), not for I2.
- **Verdict:** reject for I2; orthogonal concern.

---

## 5. Recommendation — option (c), second one-sided integrator in `EtbController`

Keep `Pid`/`pid_s` untouched. Add a dedicated I2 state to the ETB controller and
three config scalars. Ship with stock defaults; `etbI2Factor = 0` disables the
term (byte-for-byte current behaviour).

### 5.1 New config fields (`rusefi_config.txt`, next to `etb_iTermMin/Max`)

```
float etbI2Factor;Stock M74.9 second integrator (I2) gain: closing-only anti-drift, duty per % error per 2ms loop. 0 disables.;"", 1, 0, -100, 100, 5
float etbI2Limit;Stock M74.9 I2 closing clamp magnitude: accumulator is clamped to [-etbI2Limit, 0];"", 1, 0, 0, 100, 3
float etbI2Window;Stock M74.9 I2 active window: |target-actual| below which I2 integrates (%).;"%", 1, 0, 0, 100, 2
```

**Defaults (from stock data):**

| field | stock source | default | rationale |
|---|---|---|---|
| `etbI2Factor` | `0x13e` data `22/8192` at ±1 % error | **0.0027** | per-2 ms-cycle increment, duty per % error (loop is locked 500 Hz → 2 ms, `ETB_LOOP_FREQUENCY 500`). Matches the stock fixed-period semantics exactly. |
| `etbI2Limit` | `0x140` element 1 `−1280/8192` | **0.156** | closing clamp magnitude. |
| `etbI2Window` | `0x13e` axis where gain collapses (≈0 at ±3 %) | **2.0** | % error band; outside it I2 is frozen (stock gain → ~0 by ±3 %). |

Note: the stock `0x13e` is a *curve*, not a scalar. It is, however, essentially a
boxcar "±0.0032 inside ±(0.06…2) %, ~0 outside". A scalar gain + a window
reproduces it within calibration noise. If the exact asymmetric shape is later
wanted, upgrade `etbI2Factor` to a 12-pt `etbI2Bins[]/etbI2Values[]` pair
(mirroring `0x13e`), consumed via `interpolate2d(error, bins, values)` — the
mechanism below is unchanged; only the gain lookup changes.

### 5.2 Code-change sketch

**(1)** `firmware/controllers/actuators/electronic_throttle_impl.h` — add the
state next to `m_pid` (currently `electronic_throttle_impl.h:98`):

```cpp
Pid m_pid;
// Stock M74.9 I2: slow one-sided closing anti-drift integrator (see docs/m749_etb_port_i2_design.md)
float m_i2Term = 0.0f;
```

**(2)** `firmware/controllers/actuators/electronic_throttle.cpp`,
`EtbController::getClosedLoop` (`electronic_throttle.cpp:518-543`) — reset the
state with the PID and add the term to the closed-loop output:

```cpp
if (m_shouldResetPid) {
	m_pid.reset();
	m_i2Term = 0.0f;                     // <-- new
	onTransitionEvent(TransitionEvent::EtbPidReset);
	m_shouldResetPid = false;
}
...
} else {
	checkJam(target, observation);

	float error = target - observation;                       // already computed below
	integralError = m_targetErrorAccumulator.accumulate(error);

	float dt = m_cycleTimer.getElapsedSecondsAndReset(getTimeNowNt());
	m_lastPidDtMs = dt * 1000.0f;

	float closedLoop = m_pid.getOutput(target, observation, dt);

	// --- stock M74.9 I2 (second, one-sided integrator) ---
	if (engineConfiguration->etbI2Factor != 0.0f
		&& fabsf(error) < engineConfiguration->etbI2Window) {
		// sign chosen so a persistent OPENING drift (observation > target,
		// error < 0) drives m_i2Term more NEGATIVE (= closing).
		// The stock's internal sign is resolved in the output stage, so
		// bench-verify this one sign on first enable.
		m_i2Term += engineConfiguration->etbI2Factor * error;
		m_i2Term = clampF(-engineConfiguration->etbI2Limit, m_i2Term, 0.0f);
		closedLoop += m_i2Term;
	}

	return closedLoop;
}
```

`clampF(min, val, max)` already exists (`firmware/libfirmware/util/include/rusefi/rusefi_math.h:37`).

Notes:

- The loop period is fixed at 2 ms (`ETB_LOOP_FREQUENCY 500`,
  `electronic_throttle_impl.h:25`), so a **per-cycle** gain is correct and avoids
  the `dt` scaling the main PID needs. If the period ever becomes configurable,
  multiply by `dt / 0.002`.
- Resetting `m_i2Term` is piggy-backed on the existing `m_shouldResetPid` path, so
  config changes (`onConfigurationChange`, `electronic_throttle.cpp:235-242`) and
  fault resets both clear I2 exactly when the main I is cleared.
- The term is added *after* `m_pid.getOutput` and its `[minValue,maxValue]`
  clamp, so I2 is a true parallel trim outside the main PID's output limit.
  This matches stock (I2 is summed into Σ *before* the final duty clamp, but
  after the internal PID math) — if strict ordering matters, add it before the
  final output clamp in `setOutput` instead; functionally identical here given
  the tiny magnitude.

### 5.3 Effort / risk

- **Effort:** ~30 lines of C++ + 3 config fields + regenerate
  `engine_configuration_generated_*` (ConfigDefinition.jar). No `pid_s`/`Pid`
  changes, no TS XML beyond the normal regeneration.
- **Risk:** **low.** The term is bounded (`[−0.156, 0]`), slow, one-sided, and
  fully disabled at `etbI2Factor = 0`. The only real risk is the **sign** of
  `etbI2Factor`; it is a one-line change and is verifiable in seconds on the
  bench (hold the blade open against the stop and watch `i2Term`/duty move
  closing, or simply observe it never commands opening).
- **Validation:** unit test can reuse `resetElectronicThrottleForUnitTest()` /
  `etbPidReset()` (`electronic_throttle.cpp:793-815`) to assert `m_i2Term` resets
  and clamps to `[−0.156, 0]`; plus a bench check that `etbI2Factor = 0` leaves
  `getClosedLoop` bit-identical to today.

---

## Appendix — sign-convention caveat

The extracted tables are unambiguous about *magnitude* and *one-sidedness*
(clamp `[−0.156, 0]`, gain ±0.0032). The *direction* mapping (which signed duty
is "close" in stock) is resolved in the stock output stage
`FUN_08020ed0`/`FUN_080030b4` (`0x146` direction table) and is **not** reproduced
here. rusEFI's own convention is explicit: **positive duty = OPEN**
(`CLAUDE.md`, "Idle (ETB) State Machine", L1801). Therefore the recommended code
defines I2 as *closing-only* in rusEFI terms (accumulator `[−0.156, 0]`, added to
output) and flags the one `etbI2Factor` sign for a 5-second bench confirmation.
