# M74.9 ETB — Second Integrator (I2)

The stock M74.9 position controller and `EtbStockRegulator` contain a second, symmetric
error integrator in parallel with the main first-order I filter. The complete regulator is
documented in `m749_etb_port_controller_structure.md`; this file focuses on I2 semantics
and anti-windup.

## 1. Control law

I2 uses the one-control-cycle-delayed coarse target `ref2`, not the TPS redundancy split:

```
I2in = C_0x13e(ref2 − actual) · C_0x13f(actual − reference)
I2   = clamp(I2_previous + I2in, −0.3125, +0.3125)
```

- `actual` is the consensus of per-channel median-5 position values.
- `reference` is the consensus of per-channel 2-sample moving averages.
- `ref2` is the previous 5-ms control cycle's coarse target `B`.
- `0x13f` contains 1.0 at every point in this calibration, so its multiplier is effectively
  disabled. D (`0x142`) shares the I2 input axis and D-scale (`0x143`) shares the clamp
  axis, but all D data are zero.
- The I2 accumulator limit `0x140` is the 32-bit pair `[−1280<<16, +1280<<16]`, producing
  a symmetric contribution of ±0.3125 Q13.

The main I path is different: `I = I_previous + K·(Iin − I_previous)`, where
`K = etbStockIFilterGain`. It is a bounded low-pass filter, not a pure accumulator. Setting
that gain to zero freezes the main I state; it does not freeze I2.

## 2. Axes and calibration

All position/error quantities use **128 counts/%**: `0x3200 = 12800 = 100 %` and
`% = raw/128`. Table `0x1e5` at `0x080656C8` (`6400=50 %`, `12160=95 %`) and the OEM
target/actual/consensus clamps prove this scale. Curve DATA remain Q13 (`raw/8192`).

### I2 gain `0x13e`

| raw axis | error % | DATA raw | increment Q13 |
|---|---|---|---|
| −768 | −6.0 | 4 | +0.000488 |
| −512 | −4.0 | 22 | +0.002686 |
| −256 | −2.0 | 22 | +0.002686 |
| −112 | −0.875 | 26 | +0.003174 |
| −32 | −0.25 | 11 | +0.001343 |
| −16 | −0.125 | 5 | +0.000610 |
| +16 | +0.125 | −5 | −0.000610 |
| +32 | +0.25 | −11 | −0.001343 |
| +112 | +0.875 | −26 | −0.003174 |
| +256 | +2.0 | −22 | −0.002686 |
| +512 | +4.0 | −22 | −0.002686 |
| +768 | +6.0 | −4 | −0.000488 |

### I2 clamp axis `0x13f` / D-scale axis `0x143`

The shared raw bins `−384, −256, −128, −64, −32, −16, +16, +32, +64, +128, +256, +384`
decode to `−3, −2, −1, −0.5, −0.25, −0.125, +0.125, +0.25, +0.5, +1, +2, +3 %`.
Every `0x13f` value is 1.0. `0x143` is 0.5 at the endpoints and approximately 0.69995
between them.

The rusEFI fields are `etbStockI2Bins/Values`, `etbStockI2ClampBins/Values`, and
`etbStockI2LimitMin/Max`. Their defaults match the OEM table and the symmetric ±0.3125
limits.

## 3. Cadence and magnitude

OEM advances the position controller at 200 Hz (5 ms). On m74_9, rusEFI advances the TPS
rings at 1 kHz and evaluates I2 together with the rest of stock control every fifth tick.
Classic PID/autotune remain at 500 Hz and other boards keep their existing cadence.

At the largest calibrated increment 0.003174 per control cycle, filling the accumulator
from zero to either ±0.3125 rail takes about 99 cycles, or 0.49 s at 200 Hz. The actual
increment follows the interpolated curve and can be much smaller. The I2 contribution is
summed with P/I/D/FF before the common clamp and battery-voltage gain:

```
duty_rusEFI[%] = −64 · UbatGain · (P + I + I2 + D + FF)
```

The signed anti-stiction/saturation clamps are applied afterwards.

## 4. Target-crossing reset

After applying the symmetric clamp, OEM clears I2 when both conditions hold:

1. the reference consensus lies between `ref2` and the current coarse target `B`, meaning
   the target crossed the consensus during this control cycle;
2. `|B − ref2| > 0x25` position counts.

The literal threshold is **37/128 = 0.2890625 %**, exposed as `etbStockI2Deadband`.
Despite that historical field name, this is a **target-crossing reset threshold**, not an
acceptable position-error band.

Do not add an artificial I2 position-error deadband. Such a deadband would intentionally
preserve a residual target error and would conflict with the requirement to reach the
target. The existing reset addresses target-step windup; it does not declare any nonzero
steady-state position error acceptable.

## 5. Remaining fidelity checks

- The complete OEM writer-xref chain for the MA-2 reference filter is not fully proven.
- rusEFI reset zero-initializes the median/MA-2 rings, while OEM prefill behavior can
  differ at startup.
- The additional 200 Hz low-pass and independent 500 Hz ADC source remain differences from
  the faster repeated stock-position reads.
- A fresh hardware log is required after the current axis/cadence baseline.
