# M74.9 stock VRS, 60-2 decoder and trigger→TDC reference

## Scope and evidence

The analysis targets the I865LB52 full-flash image
`Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin`:

- size: 4,128,768 bytes (`0x3F0000`);
- SHA-256: `ac052cd5cacf0385b4c2de794f6b1ad476e3f9f1badab5b8c54619854e428b39`;
- raw little-endian Cortex-M4 Thumb-2, flash base `0x08000000`.

Ghidra 12.2 static analysis is combined with bounded Unicorn 2.1.4 execution of
the actual stock machine code. Unicorn models digital computations and required
MMIO state; it does not model the analog VR waveform, prove timer connectivity
on hardware, or establish mechanical TDC.

## Stock L9779 VRS configuration

The stock IC_EMS/L9779 path uses SPI1 with 16-bit MSB-first mode-3 frames and
CS on PE12. The literal at `0x08001fe0` requests 500000 Hz. The recovered normal
RCC setup produces PCLK2=15 MHz; clock selector `0x080122e0` chooses BR=4 (`/32`),
so stock SCK is 468750 Hz and CR1=`0x20`. An earlier synthetic selector run with
PCLK2=18 MHz produced 562500 Hz, but that was only an input-sensitivity case, not
the normal stock clock. The setup entry is `0x08001f5c`; see
`docs/.m749_stock_vrs/timers/clock_domains.md` for the executed RCC evidence.

The VR-related initial configuration is:

| Register | Value | Actual TX word | Interpretation |
|---|---:|---:|---|
| CONFIG1 | `0x02` | `0x0405` | fully adaptive VR mode |
| CONFIG3 | `0x00` | `0x0c01` | falling-edge filter off; hysteresis feedback before adaptive filter |
| CONFIG5 | `0x1a` | `0x1434` | auto hysteresis and auto time filter on; `VRS_HYST=010` (10 µA code); VR diagnosis off |
| CONFIG7 | `0x43` | `0x1c87` | bit4=0: adaptive filter remains active instead of the fixed 4 µs override; bits1:0 also enable non-VR OUT14/OUT13 low-battery functions |

TX packing is implemented at `0x08001468`, with parity at `0x08001420`. The
complete frame has odd parity. Bit names and analog thresholds come from ST
L9779WD-SPI DocID027721 Rev 2:
<https://www.st.com/resource/en/datasheet/l9779wd-spi.pdf>. The 10 µA setting
is not a measured voltage threshold at the ECU connector.

CONFIG7 also contains IGN/CPS/Stepper/output fields, so the complete `0x43`
byte is not VR-only; its bit4 nevertheless directly selects the fixed-filter
override documented in the VRS section. Setup is one-shot: once `0x20012021` is set, another `0x08001f5c`
call returns without rebuilding the shadow configuration.

No RPM-dependent or other runtime rewrite of VR CONFIG1/3/5 was found. The audit
covered a raw Thumb BL scan of the complete image, exact function-pointer and
primary-app literal scans, all five direct xrefs to generic SPI writer
`0x080124f0`, all xrefs to shadow-mask writer `0x080016c0`, and the module/output
dispatch. Synthetic execution of output channels 1..26 and 30 at both values
changed no VR shadow entry. A separate diagnostic transaction and the RX path
also leave CONFIG1/3/5 unchanged. After a synthetic SPI error, counter
`0x2001202a` increments, but the cleared dirty bit is not restored and no VR
setup/retry occurs. These are bounded negative results, not proof against an
arbitrary computed pointer or corrupted alias.

The bytes at `0x0804ef94` formerly described as a stock CONFIG5 ramp are instead
pairs `(port=5,pin=12)`, `(5,13)`, `(5,14)`, `(5,15)`. Function `0x080016fc`
routes them to GPIOE12..15. Unicorn executed global outputs 89..92 through the
real dispatcher and observed only those GPIO writes, no SPI call, and unchanged
CONFIG5=`0x1a`. The complete SPI audit and reproduction commands are in
`docs/.m749_stock_vrs/spi/findings.md`.

The current rusEFI driver writes `CONFIG1=0x02` and `CONFIG5=0xd8` in
`firmware/hw_layer/drivers/gpio/l9779.cpp`; it does not write CONFIG3 or CONFIG7.
Their reset values are `0x08` and `0x50`, respectively. Thus CONFIG3's functional
VR bits already match stock but its reserved bit3 differs, while reset CONFIG7
bit4=1 selects the fixed 4 µs filter override unlike stock. Strict byte parity
requires writes `02/00/1a/43`, producing frames `0405/0c01/1434/1c87`. The
complete `0x43` byte also changes OUT13/14 behavior; a VR-only alternative would
not be strict byte parity. See `docs/.m749_stock_vrs/spi/porting_plan.md`.

## Stock crank input and filtering

The working interrupt path starts at TIM2_CH1 capture on PB8, not at a TIM13
interrupt. TIM13_CH1 on PF8 is a separate capture whose value is read by the
TIM2 handler. Both captures are initially rising-edge; PF8 uses AF9/no pull and
PB8 uses AF1. Relevant setup functions are `0x080107bc`, `0x080109c4` and
`0x0801093c`, with calibration byte `0x080644c2=1`.

| Timer | CR1 | PSC | ARR | Capture state |
|---|---:|---:|---:|---|
| TIM2 | `0x401` | 29 | `0xffffffff` | CH1 rising, CC1E/CC1IE |
| TIM5 | `0x1` | 119 | `0xffff` | no enabled channel in this path |
| TIM13 | `0x1` | 15 | `0xffff` | CH1 rising, CC1E/CC1IE |

The application vectors at `0x08001000` route IRQ28 to `0x08010f0b` and TIM8_CC
IRQ46 to `0x08006491`. TIM8_UP/TIM13 IRQ44 points to the default infinite loop
at `0x08010f08`; the decoder is not driven by a separate PF8 EXTI or a TIM13 ISR.
Capture init writes no CR2/SMCR master/slave linkage. The image therefore proves
the following software dataflow, but not electrical PF8/PB8 coupling or an
internal TIM13→TIM2 hardware connection:

```text
TIM2 SR.CC1IF && DIER.CC1IE (PB8 capture)
  -> IRQ28: 0x08010f0a -> 0x08006468 -> 0x08005eec
  -> save TIM3_CNT, TIM2_CCR1, TIM13_CCR1 and TIM5_CNT
  -> TIM8_CNT = TIM2_CNT; arm TIM8_CCR1 with delay 30 (30 µs at the recovered 1 MHz TIM8 tick)
  -> TIM8 CC1: 0x08006490 -> accept/reject filter 0x08006028
  -> optional callback 0x08019964 -> 0x08013f54
  -> callback table 0x0803bf40[2] = 0x0802777d
  -> decoder 0x0801c2c4(11,8,6,7,12)

TIM8 CC2: 0x08006490 -> 0x0800634c -> the same indirect callback
```

Callback index 2 is registered by `0x080954de` through `0x0808857c`, which sets
`0x20001952=2` and `0x2000fedc=0x08019965`.

Capture ISR `0x08005eec` stores TIM3_CNT at `0x2000fe88`, full TIM2_CCR1 at
`0x2000fe8c`, low TIM13_CCR1 at `0x2000fe78`, and the TIM5_CNT load at
`0x2000fea4`. TIM5 and TIM13 are configured with 16-bit ARR; a 32-bit load does
not prove a wider configured counter. Filter deltas are modulo 65536, with no
multi-overflow extension. Accepted TIM2 deltas also accumulate into wrapping
32-bit `0x2000fe98`.

Filter `0x08006028` tests GPIOB IDR bit8 (PB8), mode byte `0x2000fe74`, state
`0x2000feb0` and threshold `0x2000fe92=122`. In default mode 1 a low PB8 rejects;
mode 2 rejects high PB8; mode 3 ignores the pin; mode 0 rejects. A short TIM2
delta below threshold sets sticky noise latch `0x2000fe96` and suppresses the
callback without advancing previous TIM2 capture `0x2000fe9c`. Direct execution
rejects delta=121 and accepts 122 and 123. The recovered normal TIM2 tick is
1 MHz, so threshold 122 means 122 µs, or 488 current rusEFI NT ticks at 4 MHz.
State bit2 bypasses the short-delta
check; state bit5 and busy byte `0x2000febb` have separate wait/rearm paths.

On an accepted event with noise clear, the stock computes:

```text
delta13 = (TIM13_CCR1 - previous_TIM13) mod 65536
p = delta13 - (delta13 >> 5)
TIM3_PSC = p;  TIM3_EGR.UG = 1
TIM10_PSC = p; TIM10_EGR.UG = 1
```

The filter preserves the old TIM3/TIM10 counter values around those UG writes.
It then stores the TIM2 period at `0x2000feb8` and invokes the callback if the
pointer is nonzero. A sticky noise latch does not suppress later callbacks or
TIM2 period updates, but skips TIM13 delta and PSC updates until cleared through
`0x08005d20` or the CC2 countdown-expiry path. `0x2000fea1=1` can select a
mode-dependent polarity rearm, but the callback still runs.

TIM8 CC2 handler `0x0800634c` snapshots TIM2_CNT at `0x2000feb4` and enters the
same callback chain. Snapshot helper `0x08005e64` defines decoder source exactly:
source=0 is a normal CC1/TIM2 capture with timestamp from `0x2000fe9c`; source=1
is the CC2/timeout input with timestamp from `0x2000feb4`. If both state bits are
present, source 0 wins and clears both. Source=1 is not itself proof of a
physical missing tooth.

The decoder's nominal timing path at `0x0801c412..0x0801c47a` uses the TIM2
period and gain `0x20001984`:

```text
high = clamp((period * (gain + 128)) >> 7, 122, 39990)
low  = clamp((period * (128 - gain)) >> 7, 122, 39990)
```

`0x08005de4(high)` arms the TIM8 CC2 timeout and `0x08005dbc(low)` updates the
next short-delta threshold. These are MCU timing operations, not demonstrated
writes to the analog L9779 front end.

Full-path Unicorn execution with TIM2_CCR1=1122, TIM13_CCR1=2122 and
TIM2_CNT=`0x3000` observed TIM8_CCR1=`0x301e`, no callback in IRQ28, then one
callback after TIM8 CC1 with source=0 and snapshot=1122. A separate CC2 run
produced source=1 and the TIM2_CNT snapshot. Mode, busy, wait, sticky-noise,
null-callback, zero-delta and 16-bit-wrap cases are asserted in
`docs/.m749_stock_vrs/timers/unicorn_timers.py`; full registers and pseudocode are
in `docs/.m749_stock_vrs/timers/analysis.md`.

The harness uses static synthetic MMIO and manually enters the real vector
targets. TIM SR is modeled W0C; EGR side effects and autonomous timer execution
are not modeled. Separate executed RCC/descriptor analysis establishes normal
TIM2/TIM8=1 MHz, TIM5=250 kHz, TIM13=1.875 MHz and TIM8 PSC=29; see
`docs/.m749_stock_vrs/timers/clock_domains.md`. PLL lock, later dynamic TIM8 ARR,
physical cross-trigger connectivity, IRQ priorities and hardware latency remain
outside the binary/execution proof.

## Stock 60-2 synchronization and angle coordinates

The main decoder entry is `0x0801c2c4`. Its gap-validation block at
`0x0801cdb2..0x0801cdce` computes:

```c
raw = (previous_normal_interval << 7) / current_long_interval;
q = (uint8_t)raw;
accepted = (uint8_t)(q - 32) <= 19;
```

Without the `uint8_t` wrap, the accepted ratio is
`0.25 <= previous/current < 52/128` (0.40625). A normal 60-2 transition from a
short T interval to the long 3T interval gives approximately 1/3. Direct
Unicorn execution accepted `100/400` and `1000/2500`, and rejected `100/401`,
`1000/2450` and the reverse-direction `300/100` case.

The exact predicate for nonzero `current` is:

```text
raw = floor(128 * previous / current)
accepted iff (raw mod 256) is in [32,51]
```

Thus the `uint8_t` wrap creates additional accepted bands. Isolated execution of
the actual block accepts raw q=288 and 307, rejects 287 and 308, and accepts the
next wrapped band starting at q=544. With previous=1000, the full decoder accepts
the ordinary current interval 2462..4000 and the first wrapped interval
416..444; it rejects 2461, 4001, 415 and 445. A wrapped accept still increments
unexpected/timing error counters on the following ordinary tooth, so passing the
ratio predicate does not make the complete sequence clean. At current=0,
Unicorn's non-trapping UDIV model produces quotient zero and rejection; this does
not establish behavior with hardware divide-by-zero trapping enabled.

Unicorn executed the stock reset/init and full decoder without pre-seeding the
sync position. For synthetic 60-2 inputs at two time scales, the first real
source-0 event after two source-1 timeout events produced:

```text
11, 71, 11, 71
```

at RAM position `0x200019cd`. The ROM source is `0x080644d8=11`; the second
half adds 60 positions. The position increments with subsequent timestamps.
The internal cycle is 120 positions × 6° = 720°, so the sync coordinates are
66° and 426°. These are stock software coordinates, not physical-TDC measurements.

The harness executes reset `0x08080000`, startup through `0x08001418`, actual
decoder init `0x08019974`, and decoder entry `0x0801c2c4` with the same arguments
as caller `0x0802777c`: `(11,8,6,7,12)`. It does not pre-seed the position.
Timestamp, period and synthetic source are supplied at `0x2000fe7c`,
`0x2000feb8` and `0x2000feba`. The harness supplies source directly at this RAM
boundary; the executed stock CC1/CC2 meaning of those values is defined above.

The startup state variable is `0x200019d1`. A constant-period source-0 sequence
moves through states 6,5,4,3,2 while position advances to 9. The synthetic wheel
then supplies 58 source-0 events and two source-1 events. The first source-0 of
the next wheel changes state 2→0 at `0x0801d0ec` and writes position 11 at
`0x0801d12a`; subsequent halves alternate 11/71. This initial state-2 sync is a
different path from the later ratio-gap block. The real ignition callback
`0x08023724` receives position 11 on the first sync and 12 on the next event.

For five-cycle synthetic runs, normalized `(source,state,position,free_index)`
traces are identical at periods 250, 1000, 4096 and 19994, including a run whose
initial timestamp crosses the 16-bit wrap. Their SHA-256 is
`8c95c2f7b9400a74e0749ff4cd9894d3a4f6662156277e2d85c1e5988f9b2129`.
At periods 19995 and 20000, the first post-gap source-0 enters state 255 with
position 56. The corresponding stock instructions at `0x0801d06a..0x0801d086`
compare the averaged period against literal 19994 and take the state-255 branch
above it.

Additional full-decoder scenarios establish:

- On an accepted long event, `0x08023724` is called for positions 69,70,71:
  the stock performs position catch-up rather than one callback at only 71.
- An extra half-period edge or a zero-delta double edge advances position and
  free index; the following ordinary tooth increments error counters. The
  shifted wheel no longer confirms the expected gap, reaches state 7 after
  late candidates, reinitializes, and can subsequently recover sync 11.
- A single missing tooth produces a 2T event; at the next physical gap the
  stock computes previous=1000/current=3000, wrapped q=128, and rejects it.
  Three late candidates lead to state 7/reinit before clean-gap recovery.
  Five silently omitted teeth follow the same reinit/recovery class.
- Five consecutive source-1 events in state 0 set state 255 on the third; the
  bounded decoder-only run then stops changing position. Calling actual
  `0x08019974` sets state 7, after which a clean synthetic cycle recovers 11.
- Descriptive counter locations and writer addresses are `0x20001985`
  (late/rejected gap candidates), `0x2000198a` (unexpected/source/timing),
  `0x2000198d` (source-1 events), `0x2000198f` (aggregate errors on the tested
  paths), `0x20001990` (accepted gaps), and `0x200019a6` (reinit request).

Complete input sequences, PC/RAM traces and assertions are in
`docs/.m749_stock_vrs/decoder/`; `decoder_results.json` has SHA-256
`4bdbbf702b682b06b845b9ecded50236b3d2c78205040d509080aea088b6b515`.

The ignition converter `0x08023a94` uses 0.375°/LSB and a 1920-count angle
coordinate. It produces both a dynamically corrected position and a base
position. For slot `c` and advance `B=0x20002070[c]`:

```text
B0 = 480 - B; if B0 < 0, use 2400 - B
A  = B0 - dynamic_correction(CAL 0x706, tooth frequency, 0x200020e8)
if A < 0, add 1920 once
P_dynamic = floor((A + 8) / 16) - mode_offset + 30*c
P_base    = floor((B0 + 9) / 16) - mode_offset + 30*c
angle_dynamic = (A + 480*c), wrapped by the code
angle_base    = (B0 + 480*c), wrapped by the code
```

The positions are written to `0x20002018[c]` and `0x2000201c[c]`; angles go to
`0x20001fcc[c]` and `0x20001fd4[c]`. The wrap is a one-shot branch in the
machine code, not a general modulo operation for arbitrary external inputs.
Calibration `0x7b2`, data `0x08068214=[1,1,1]`, subtracts one position inside
this converter's two position arrays in the tested mode. It does not subtract
from either angle array or change the sync coordinate.

With zero dynamic-correction inputs, direct execution gives positions
`29,59,89,119` at zero advance and dynamic position 27 versus base position 29
for frequency=30000 and phase offset=375. The ignition state scanner at
`0x08023724`, called by the main scheduler at `0x0801fc06`, consumes the dynamic
position in state 1 and the base position in state 2.

The main decoder itself reads the PB9 level at the sync/pattern event through
`0x080058e4`, entry `0x0804e9d4` and port table `0x0804e060`; it does not depend
on a separate generic cam-edge callback. The sample is stored at
`0x20001864`, and CAL `0x4d6/0x4d7` drive the pattern algorithm. Full actual-
decoder execution with PB9 high only on the first clean sync produced persistent
half=0/position=11; the all-low control produced half=1/position=71. Both set
pattern-valid `0x20001860=1`, so pattern validity is not an edge-present flag.
Final scheduler writes are `0x0801eb80` for persistent half `0x200019b0` and
`0x0801eb86` for position `0x200019cd`.

A separate special matcher at `0x0801da42..0x0801db00` runs only when
`0x2000173a==1`. It accepts positions 11 and 71 with tolerance CAL `0x4bf=10`:
direct execution selects working result 0/valid=1 at 11 and 21, result 1/valid=1
at 61, 71 and 81, and no match at 22 and 82. Matcher result `0x200016f6` is also
modified by the normal path and is not the persistent half; `0x20001736` is its
valid latch. No direct nonzero writer for the special-matcher gate was found, so
its activation is static-only/unproved in the normal stream. Full mapping and
execution inputs are in `docs/.m749_stock_vrs/angles/cam_mapping.md`. These are
internal 720° phase facts, not a physical cylinder identification.

The injection calculation `0x080250d0` uses ROM slot offsets
`0x080685a8=[0,30,60,90]`. After repeated calls with the stationary test inputs
in `docs/.m749_stock_vrs/angles/unicorn_angles.py`, the actual machine code
converges to positions `[84,114,24,54]`, or `[504,684,144,324]°` in the internal
coordinate. CAL `0x4ae=[-8,+2]` limits each update relative to the preceding
phase. Scheduler calls at `0x0801fc14` and `0x0801fc66` connect this calculation
to the same position domain, but do not establish physical injector or cylinder
numbering.

## Mechanical TDC remains uncalibrated

No available m74.9/I865LB52 recording contains simultaneous stock crank+cam and
an independent physical marker for cylinder #1 compression TDC. Existing MLG
logs, `.teeth` files, ECU-generated Sync/TDC fields, and the MSQ value
`globalTriggerAngleOffset=112` cannot establish that mechanical reference.

If stock position zero is assumed to be TDC1, a sync coordinate `P_sync=66°`
means that sync is 66° after that reference. Forward distances are then:

| Target | Conditional forward distance |
|---|---:|
| nearest TDC of any cylinder at 180° spacing | 114° |
| next TDC of the same cylinder after 360° | 294° |
| next TDC1 after a complete 720° cycle | 654° |

For `P_sync=426°`, the nearest any-cylinder TDC is also 114° ahead, while the
compression-TDC1 distance depends on cam phase. None of these numbers is a
confirmed rusEFI setting. In particular, 66° is not a positive
`globalTriggerAngleOffset`, and the proximity of conditional 114° to the current
112° is not independent proof.

The general conversion for a growing angle coordinate is:

```text
forward_offset = (T_reference - P_sync) mod cycle_length
```

The available binary establishes the internal coordinates in this formula but
does not supply `T_reference`. Consequently it does not yield a numeric
`globalTriggerAngleOffset`.

## Binary-derived porting constraints

- Treat the SPI words, timer thresholds, decoder state transitions and internal
  angle coordinates as separate facts; none alone establishes an analog edge
  displacement or mechanical TDC.
- Do not derive a rusEFI trigger offset from the proximity of conditional 114°
  to the existing 112° tune value.
- Do not carry over the current m74.9 gap-anchor correction as a stock fact.
- Exercise additional synthetic edge streams against the actual stock machine
  code when testing decoder boundaries. A reimplementation of the suspected
  algorithm is not a substitute for executing the binary.
- Keep analog L9779 behavior, physical timer connectivity and mechanical TDC
  outside the set of claims established by Ghidra or Unicorn.
