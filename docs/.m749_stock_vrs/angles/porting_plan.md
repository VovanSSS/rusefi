# M74.9: stock-equivalent VR/decoder/scheduler porting plan

## Scope and conclusion

Analysis only: current rusEFI sources, the I865LB52 stock image, Ghidra and
Unicorn. No production, tune or general documentation is changed here.

The current rusEFI `rpm -> VR amplitude -> hysteresis level -> learned gap
correction` model is a rusEFI-only compensation. No corresponding amplitude
measurement, `k`, five-level learned table, `alpha=0.1` training, VR-specific
MFS record or measured-gap-to-anchor correction was found in the stock VR /
trigger / scheduler paths.

For stock-equivalent scheduler logic, disable the gap-anchor compensation at
its enable hook, keep it zero from boot, and stop its model persistence. Do not
change `globalTriggerAngleOffset=112` as part of that operation: it is a
mechanical-coordinate setting, not the learned VR compensation.

Acceptance policy is a separate issue. The active widened gap windows and
running tooth-loss tolerance are also rusEFI-specific, but removing only the
angle correction does not make acceptance stock-equivalent.

## Current rusEFI VR model

Files:

- `firmware/config/boards/m74_9/m74_9_vr_model.h`
- `firmware/config/boards/m74_9/m74_9_vr_model.cpp`
- `firmware/config/boards/m74_9/board_configuration.cpp`

`m74_9_vr_model.cpp` implements:

```text
Vp = vrAmplitudePerRpm * rpm
level = first level bounded by PV = [930,1600,2300,3000] mV
expected shift = vrShiftTablePitch[level]
```

See `vrLevelForRpm()` at lines 71..82 and `vrExpectedShiftPitchForRpm()` at
91..93. `k<=0` selects level zero; it does not disable the correction.

Training is in `triggerObserveGapShift()` at lines 116..121:

```text
table[level] += 0.1 * (measuredPitch - table[level])
```

The five entries are seeded to `0.63` pitch. Each observation increments a
counter and marks the record dirty.

Persistence is real and independent of stock behaviour:

- record ID `EFI_VR_MODEL_RECORD_ID=7` in `controllers/storage.h`;
- magic `VRML`, version 1 and CRC in `VrModelRecord`;
- read/write handlers at `m74_9_vr_model.cpp:217..274`;
- boot read and save-on-stop in `m74_9VrModelPeriodic()` at lines 276..304;
- periodic registration at `board_configuration.cpp:1056..1065`.

The current board's `custom_board_allowFlashNow` returns true at
`board_configuration.cpp:1037..1040`; the model's own stopped check still
applies, but comments describing an active debounced allow gate are stale.

## Where the correction is learned and applied

### Decoder side

`controllers/trigger/trigger_decoder.cpp:910..943`:

```text
measuredGapRatio = toothDurations[0] / toothDurations[1]
measuredPitch = syncRatioAvg - measuredGapRatio
if 0 <= measuredPitch <= 1.5:
    triggerObserveGapShift(measuredPitch)
expectedPitch = custom_board_vrGapShiftPitch()
gapAnchorCorrectionDeg = expectedPitch * pitchDeg
```

For 60-2, `pitchDeg=6`. Only validated syncs and an enabled board hook reach
this block. The model value is applied immediately; it is not necessary to wait
for EMA convergence.

The active hooks are at `board_configuration.cpp:978..1003`:

- `custom_board_syncGapAnchorCorrection`: cranking RPM through 7000, except
  direct self-stimulation;
- `custom_board_vrGapShiftPitch`: returns the model's current level value.

### Scheduler side

`controllers/trigger/trigger_central.cpp:1048..1052` first computes:

```text
currentEngineDecodedPhase = eventAngle[current] - tdcPosition()
```

`findNextTriggerToothAngle()` applies the same TDC translation at
`trigger_central.cpp:919..947`. The anchor correction is then local to the
scheduler call at lines 1107..1117:

```text
correctedPhase     = wrap(currentEngineDecodedPhase - gapAnchorCorrectionDeg)
correctedNextPhase = wrap(nextPhase               - gapAnchorCorrectionDeg)
mainTriggerCallback(index, originalTimestamp, correctedPhase, correctedNextPhase)
```

`mainTriggerCallback()` sends that pair to:

- fuel: `handleFuel()` and `FuelSchedule::onTriggerTooth()`;
- general angle scheduling: `TriggerScheduler::scheduleEventsUntilNextTriggerTooth()`;
- ignition dwell/spark: `onTriggerEventSparkLogic()`.

For an event at fixed target angle `E`, `AngleBasedEvent::getAngleFromNow()` in
`controllers/system/timer/trigger_scheduler.cpp:183..194` changes from `E-P` to
`E-(P-C) = E-P+C`. `getTimeAfterAngle()` converts this to additional delay
`C * oneDegreeUs`. Thus a positive correction retards the scheduled event in
time; the input edge timestamp itself is unchanged.

Shifting both phases preserves between-teeth interpolation, but wrap/window
selection can change which tooth promotes an event. Differential tests should
check both the selected window and final callback time.

The correction does **not** modify:

- decoder indices, tooth durations or gap acceptance;
- `eventAngles`, RPM or the input timestamp;
- the stored `currentEngineDecodedPhase` used by VVT/board callbacks;
- `expectedNextPhase` diagnostics at `trigger_central.cpp:1078..1082`;
- `tdcPosition()` or the TDC mark scheduled by `tdcMarkCallback()`.

Important disable detail: central does not re-check the enable hook before
using `gapAnchorCorrectionDeg`. If the feature were disabled after a nonzero
value had already been written, the stale value would continue to apply. A
boot-time disable leaves the field at its initializer zero; a runtime disable
would also need an explicit reset. Removing only the model getter, setting
`k=0`, resetting the model or stopping periodic storage is not equivalent to
disabling the enable hook.

## Other current rusEFI-only trigger behaviour

### Running tooth-loss tolerance

`board_configuration.cpp:951..977` actively accepts a one/two-event deficit in
the cranking..7000 RPM band, except self-stimulation. Consumption is at
`trigger_decoder.cpp:856..900`.

This is not an angle correction, but it changes whether/when sync is retained
and re-anchored. For strict stock acceptance parity it must be disabled in a
separate, explicitly tested change.

The same hook contributes to `guardSyncPosition` at `trigger_decoder.cpp:648`.
Consequently, removing it also changes the position/elapsed-time guard path;
it is not merely a one-line change to the final deficit check.

Already disabled and needing no action for parity:

- `custom_board_requireValidatedSync=false`;
- `custom_board_syncByPositionWhileCranking=false`;
- `custom_board_syncGapHardening=false`;
- `custom_board_syncEarlyGapWhileCranking=false`;
- tooth-profile consumption: `m74_9_tooth_diag.cpp:540..543` always returns 1.

### Gap-window override

The current `21129.msq` has `overrideTriggerGaps=yes`, primary `[1.6,4.5]` and
secondary `[0.85,1.35]`. `TriggerCentral::applyTriggerGapOverride()` applies
these at `trigger_central.cpp:1355..1377`.

The compiled 60-2 defaults are `[1.6,3.75]` and `[0.85,1.15]`
(`trigger_structure.cpp:682..699`). Neither is the stock predicate. Turning the
override off is therefore not, by itself, proof of stock equivalence.

## Stock evidence

### No RPM-to-VR-level model or runtime VR ramp

Stock setup writes static initial `CONFIG1=0x02`, `CONFIG3=0x00`,
`CONFIG5=0x1a`. Direct BL, pointer, shadow-writer and module-dispatch xrefs
found no runtime rewrite of those VR entries. Unicorn output/error/diagnostic
paths kept their payloads unchanged.

The old interpretation of bytes `05 0c / 05 0d / 05 0e / 05 0f` as a stock
REG5 ramp is false for this image. At `0x0804ef94` they are `(port=5,pin=12..15)`:
GPIOE12..15. The route is `0x080016fc -> 0x08010680`; Unicorn global outputs
89..92 produced `(5,12..15,1)` and left CONFIG5=`0x1a`.

This is a bounded negative result over the identified VR paths, not a formal
proof against arbitrary computed pointers everywhere in the image.

### Speed-dependent timer thresholds are not a VR amplitude model

The stock decoder computes MCU timing thresholds such as:

```text
period * (gain + 128) >> 7
period * (128 - gain) >> 7
clamp(...,122,39990)
```

It loads gain through calibration `0x2a5` and updates timer helpers. These are
digital timing thresholds. There is no VR peak input, `k`, PV-level table,
learned per-level shift or L9779 level selection in this path.

### Gap acceptance and direct sync assignment

Stock gap predicate at `0x0801cdb2` is:

```text
q = uint8((previous_normal << 7) / current_long)
accepted = uint8(q - 32) <= 19
```

Without wrap this is `0.25 <= previous/current < 0.40625`; the uint8 wrap also
creates higher-ratio accepted bands. A normal short-to-long 60-2 transition
`1000/3000` is accepted.

After acceptance, stock assigns fixed positions from `0x080644d8=11`, adding 60
for the other half. Full reset/init and synthetic decoder execution produced
`11,71,11` at `0x200019cd`. There is no measured-deficit EMA and no persistent
anchor state in this decoder path.

Stock differential results include:

- long=2461 with previous=1000: q=52, rejected;
- long=2462: q=51, accepted and position becomes 71;
- long=4000: q=32, accepted;
- long=4001: q=31, rejected;
- wrap examples q=288..307 are accepted again.

In particular, ratio 2.36 used by the rusEFI compensation tests is rejected by
stock (`q=54`), while current rusEFI accepts it inside `[1.6,4.5]` and can apply
about `(3.0-2.36)*6=3.84` degrees of correction. This demonstrates two distinct
non-parities: acceptance and scheduler compensation.

### Stock cam and output scheduling are fixed-coordinate logic

Stock cam matching compares against internal positions 11 and 71 with tolerance
CAL `0x4bf=10`, selects half 0/1 at `0x200016f6`, then writes half/position to
`0x200019b0/19cd` at `0x0801eb7c/eb82`.

Ignition converter `0x08023a94` uses fixed 30-position cylinder-slot spacing.
Its `0x7b2` offset is an inline fixed calibration subtraction from two position
arrays, not learned VR gap correction. Injection converter `0x080250d0` likewise
uses calibration phases and fixed `[0,30,60,90]` offsets.

None of these labels establishes mechanical compression TDC1.

## Mechanical TDC must remain a separate coordinate

Current `21129.msq` and modified `21129-1.msq` both show
`globalTriggerAngleOffset=112`. The value is consumed by `tdcPosition()` in
`controllers/math/engine_math.h:41..47`:

```text
tdcPosition = triggerShape.tdcPosition + globalTriggerAngleOffset
              (+360 only when camSyncOnSecondCrankRevolution requests it)
```

The current tune selects `first`, so no extra 360 is added by that option.
For the 60-2 shape, `TriggerWaveform` initializes its own `tdcPosition` to zero.

The scheduler's effective translation is conceptually:

```text
eventAngle - (shapeTdc + globalOffset) - gapAnchorCorrectionDeg
```

The two subtractions have different ownership:

- `globalOffset` translates trigger coordinates to mechanical engine/TDC
  coordinates;
- `gapAnchorCorrectionDeg` is a rusEFI-only, model-driven compensation of the
  selected sync edge.

Disable the latter without zeroing or otherwise changing the former. Stock
66/426-degree internal sync coordinates and conditional proximity to 112/114
are not mechanical calibration evidence.

Current cam configuration also needs to be read from the tune, not from the
stale comment at `board_configuration.cpp:935..938`: `21129.msq` currently has
cam input 1 assigned, `vvtMode1=Single Tooth`, `engineSyncCam=Intake First Bank`
and `maxCamPhaseResolveRpm=0`. Stock cam-half labels and rusEFI cam-half labels
can be compared logically, but neither supplies mechanical TDC.

## Safe implementation sequence for a future requested production change

1. **Add characterization coverage first.** Keep global offset 112 and all cam
   settings fixed. Record current decoder decisions, corrected phase pairs and
   scheduled callback times for clean, compressed, stretched, missing and extra
   tooth streams.

2. **Disable only gap-anchor compensation.** Make
   `custom_board_syncGapAnchorCorrection` false from boot (or remove the board
   assignment and use the weak default). Assert `gapAnchorCorrectionDeg==0` from
   boot. Do not use `k=0` as the disable mechanism.

3. **Stop VR-model persistence separately.** Remove `m74_9VrModelPeriodic()`
   from the board slow callback if the model is no longer used. Leaving the
   existing MFS record untouched is sufficient; no erase is needed. Diagnostics
   may remain compiled, but must not feed scheduling or issue record-7 writes.

4. **Handle tooth-loss tolerance in a separate change.** Disable
   `custom_board_syncAcceptToothLoss` only with tests covering both its deficit
   acceptance and its `guardSyncPosition` side effect.

5. **Treat gap predicate parity as its own implementation.** Do not describe
   merely disabling `overrideTriggerGaps` as stock parity. If exact parity is
   required, implement/test the actual stock q/uint8 predicate and its expected
   count/state transitions explicitly.

6. **Do not bundle mechanical or L9779 static-configuration changes.** Neither
   global offset nor static CONFIG1/3/5 selection is a substitute for the
   software compensation decision.

## Host and stock-differential validation matrix

All of this can be validated without physical measurements:

- Existing host tests in `unit_tests/tests/trigger/test_m749_board_hooks.cpp`
  already pin model application, in-band-only training, tooth-loss acceptance
  and desync-without-tolerance. Update expectations deliberately when a future
  production change disables a feature.
- Clean 3.0 gap: disabling correction must leave callback times bit-for-bit or
  within the chosen host numeric tolerance relative to an explicit zero-anchor
  baseline.
- Compressed 2.36 gap: current model test produces 3.84 degrees; disabled logic
  must produce zero correction. Stock rejects this input, so record acceptance
  separately from output timing.
- Stock boundary vectors 2461/2462 and 4000/4001, plus uint8-wrap vectors,
  should be compared between actual stock Unicorn execution and rusEFI host
  decoder. Compare sync/recovery events, not just one Boolean.
- For scheduler A/B, keep global offset 112 fixed and compare event-to-event
  deltas modulo 180/720, selected phase windows and callback timestamps. Do not
  use absolute stock position zero as mechanical TDC.
- Cam tests should compare only internal half selection and recovery for cam
  positions around 11/71. Keep physical cylinder numbering and compression TDC
  out of the assertion.
- Mock storage should show no record-7 read/write requests after the model is
  disabled and no effect of a pre-existing record on scheduler output.
- Run focused host tests first, then the full trigger suite and full host unit
  tests before considering any production change complete.

## Verification performed for this analysis

- Stock `scan_xrefs.py` was rerun against the requested image; direct BL,
  pointer and literal-load results are consistent with the static VR path above.
- Stock `unicorn_spi.py` completed with `ALL SYNTHETIC CHECKS PASSED`: exhaustive
  parity, 8704 packing cases, static VR frames, 100 additional flush calls with
  zero VR frames, 54 output cases with zero VR-shadow changes, GPIOE12..15
  routing, error/diagnostic paths and the clock selector.
- `cd unit_tests && ./test.sh crankingTransition60_2GapAnchorCorrectionAppliesModel`
  passed. It confirms the current 0.64-pitch model value becomes 3.84 degrees
  and that a changed model value is applied on the next sync.
- No production or tune change was made, and no physical capture is required
  by this plan.
