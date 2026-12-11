# I865LB52: PB9 to stock cam/scheduler mapping

## Scope

Same image and SHA-256 as the angle analysis. No production or tune changes.
The target is a strict **logical cam adapter**, not mechanical TDC or cylinder
numbering.

Evidence is Ghidra 12.2 plus Unicorn 2.1.4 execution of the actual Thumb-2.
Helpers are in `docs/.m749_stock_vrs/angles/`; generated logs are ignored.

## Executive result

There are two PB9 software paths which must not be conflated:

1. A generic digital-input/edge handler, reached through descriptor
   `0x0804e9d0/0x0804e9d4`, reads PB9 and maintains diagnostics state. Its
   optional callback is reset to null; no direct setter caller or direct write
   from this handler to the cam scheduler bytes was found.
2. The stock trigger scheduler itself reads PB9 through `0x080058e4`, stores the
   level in the cam-pattern state and uses that state during sync. This is the
   proved path to `0x200019b0/0x200019cd`.

Therefore a strict adapter must not assume that an independent PB9 edge callback
is the stock scheduler input. It must provide the PB9 **level at the stock
cam-pattern/sync event** and preserve the stock pattern and matcher state.

## PB9 reader: fully proved

`0x080058e4(camIndex)` computes `0x0804e9d4 + 5*camIndex` and reads bytes `+2`
and `+3`. For index zero the entry is:

```text
0x0804e9d4: 05 2f 01 09 01
                  port=1,pin=9
```

It calls:

```text
0x080058e4(0)
  -> 0x08010628(port=1,pin=9,&result)
     -> 0x0800ff24 validation
     -> GPIO port table 0x0804e060[1] = 0x40020400 = GPIOB
     -> GPIOB_IDR bit 9
```

`0x08010628` returns 0 on a valid read and writes 0/1 to the output byte. Its
caller converts an error to result sentinel 2. Thus 2 is not a cam level.

Unicorn inputs:

- validation enable `0x2000e245=1`;
- pin configuration byte `0x200002c4=1`, corresponding to validation table
  `0x20000190 + port*0xc0 + pin*0xc + 8`;
- GPIOB IDR bit 9 set or clear;
- cam index R0=0.

Observed outputs:

```text
IDR.bit9=0 -> low-level args (1,9), reader result 0
IDR.bit9=1 -> low-level args (1,9), reader result 1
```

Without the synthetic validation state the result was sentinel 2; those early
runs are not low/high evidence.

## External edge/snapshot paths

### Generic digital input handler

`0x0804e9d0` stores `0x080054e5`, the handler pointer immediately preceding the
PB9 entry. `0x080057ec` initializes input state and registers this handler.
`0x080054e4` directly calls `0x08010628(1,9,&sample)` at `0x0800558c` and
maintains state based at `0x2000fe20`.

Its optional callback is `state+0x2c`; reset code at `0x08005820` writes zero.
The setter at `0x08005a00` has neither direct BL callers nor a saved exact
function pointer in the image. No direct write from `0x080054e4` to
`0x200016f6/1736/199d/19b0/19b1/19cd` was found.

This is a bounded static result for the optional indirect callback. The proved
scheduler path below does not depend on it.

### Snapshot/copy side path

The third direct caller of `0x080058e4`, outside main decoder, is
`0x08018b04` in `0x08018aa4`. It writes:

```text
0x08018b0c: 0x200016fc[camIndex] = sampled level
```

`0x0801aa50` reads this byte at `0x0801bc30` and copies it into another state
array. This proves a snapshot side path, not a necessary scheduler link. No
conversion `0x200016fc -> 0x200019b0/19cd` was found.

All direct BL callers of the wrapper are:

```text
0x08018b04  snapshot/copy
0x0801dc16  main decoder normal cam-pattern path
0x0801ee4c  main decoder secondary/timeout-related path
```

## Main scheduler call chain

The proved crank callback chain is:

```text
TIM2/TIM8 capture handling
  -> 0x08019964
  -> 0x08013f54(callback index 2)
  -> table 0x0803bf40[2] = 0x0802777d
  -> 0x0802777c
  -> 0x0801c2c4(11,8,6,7,12)
```

The only direct BL to main decoder `0x0801c2c4` is `0x0802778c`.
`0x08027796` subsequently calls `0x0801aa50`, but that post-processing call is
not needed to explain the direct PB9 reader in the decoder.

At decoder entry, `0x200019aa` supplies event flags. The cam block is entered
when bit 3 (`8`) is set. On ordinary position increments the observed status was
`0x10`; on the clean sync event it was `0x18`, so the synthetic PB9 read occurs
at the sync/pattern event, not on every tooth.

## Normal cam-pattern path: PB9 to scheduler

At `0x0801c352` the decoder reads special-matcher gate `0x2000173a`.
Reset/default is zero, so the normal path runs:

1. `0x0801c35c` reads scheduler half `0x200019b0`.
2. `0x0801c36c` copies it into working byte `0x200016f6`.
3. `0x0801c356` reads `0x2000199d`; the loop bound is based on `2-value`.
4. `0x0801dc16` calls `0x080058e4(camIndex)`.
5. `0x0801dc1c` writes the level to `0x20001864[camIndex]`.
6. Calibration `0x4d7` and pattern data `0x4d6` determine expected level/edge
   transitions. `0x2000185e` accumulates matches and `0x20001866` attempts.
7. When the counts match, `0x0801dd1c` sets `0x20001860=1`.
8. The valid decision uses the matcher latch `0x20001736` OR pattern-valid
   `0x20001860`. If valid, the local position becomes `11 + 60*half`; otherwise
   the previous half/position are retained.
9. `0x0801eb80` writes final half to `0x200019b0` and
   `0x0801eb86` writes final position to `0x200019cd`.

The code also modifies `0x200016f6` in the normal path (`0x0801dcc8`).
Consequently it is a working/matcher byte, not a clean persistent half variable.
The persistent scheduler half is `0x200019b0`.

### Full actual-decoder GPIO differential

A fresh reset/init and 61 synthetic decoder events were executed. Validation
state was initialized as above. In the high case GPIOB bit 9 was high only on
event 60, the first clean sync; otherwise it was low.

```text
all-low control:
  0x20001864=0
  0x20001860=1
  0x200019b0=1
  0x200019cd=71

high only at first clean sync:
  write 0x0801dc1c -> 0x20001864=1
  write 0x0801dd1c -> 0x20001860=1
  0x200019b0=0
  0x200019cd=11
```

This is end-to-end machine-code evidence for PB9 level -> pattern state ->
scheduler half/position. It also proves that `pattern_valid=1` is not synonymous
with "a real cam edge occurred": the all-low control becomes valid under the
stock calibration. An adapter must not replace the pattern algorithm with a
generic edge-present Boolean.

## Special matcher `0x0801da42..0x0801db00`

This path runs only when `0x2000173a==1`. It is separate from the normal pattern
path above.

Inputs:

- current scheduler position from `0x200019cd`;
- `0x200016f5` history index;
- previous position array `0x20001830[index]`;
- interval/half-history array `0x20001744[index]`;
- mode/extrapolation byte `0x20001746`;
- ROM `0x080644d8=11`;
- tolerance CAL `0x4bf=10` positions.

It compares against targets 11 and 71 with circular distance. On first match:

```text
target 11 -> 0x200016f6=0
target 71 -> 0x200016f6=1
0x20001736=1  // store at 0x0801daa4
0x20001746=0
```

Bounded Unicorn execution of the actual block gave:

```text
position 11 or 21 -> selected 0, valid=1
position 22       -> no match, selected remains 0xff, valid=0
position 61/71/81 -> selected 1, valid=1
position 82       -> no match, selected remains 0xff, valid=0
```

If the valid latch was already set, the matcher preserves the previous selected
value rather than freely switching it on every later match.

Static-only limitation: no direct nonzero writer to `0x2000173a` was found. Its
known writes are reset-to-zero in the post-processing/reset paths. The special
path is therefore proved by direct bounded execution, but its activation through
an arbitrary indirect/external state writer is not proved by the normal stream.

## State bytes: actual roles and xref results

| Address | Proved role | Important writers/readers |
|---|---|---|
| `0x200016f6` | Special matcher result and normal-path working state; not pure persistent half | copy from half at `0x0801c36c`; matcher write at `0x0801da9c`; normal-path mutation at `0x0801dcc8` |
| `0x20001736` | Matcher-established valid latch | set at `0x0801daa4`; read in valid decision around `0x0801dd4e..0x0801dd50`; reset to zero in `0x0801aa50` reset paths |
| `0x2000173a` | Selects special matcher when 1 | read at `0x0801c352`; reset to zero at `0x0801ed3c` and post-processing reset; no direct nonzero writer found |
| `0x20001860` | Normal pattern-valid state | set at `0x0801dd1c`; reset at `0x0801ed36` |
| `0x20001864` | Latest direct PB9 sample per cam index | write at `0x0801dc1c`; read for expected-level comparison at `0x0801dc42` |
| `0x2000199d` | Scheduler mode/count input; exact semantic name not recovered | read at `0x0801c356`; reset to zero at `0x0801d698` and `0x0801d8a0`; no direct nonzero writer found |
| `0x200019b0` | Actual scheduler crank half | reset at `0x0801d6ee`; sync toggle at `0x0801cb42`; conditional resync writes around `0x0801d0f4/0x0801d15e`; final cam write at `0x0801eb80` |
| `0x200019b1` | Crank-filter-derived scheduler state, **not PB9 cam sample/match** | writes at `0x0801cfac` and `0x0801d38c` from `0x08005d08()`, which reads `0x2000fea0` |
| `0x200019cd` | Current 0..119 scheduler position | read at `0x0801c340`; increment/wrap around `0x0801caaa`; sync writes at `0x0801cb60` and `0x0801d128`; final cam write at `0x0801eb86` |

Raw BL/pointer and literal-load scans are reproduced by `cam_xrefs.py`.
Exact-pool scans alone are insufficient for computed array pointers; Unicorn
write-watch was used to confirm the actual sample/valid/scheduler writes.

## Adapter specification for strict stock parity

1. Feed PB9 as a **level sampled at the stock sync/pattern event**. Do not use a
   generic VVT edge callback as a substitute.
2. Preserve the normal pattern state: latest sample, match/attempt counters,
   pattern-valid and working half. In particular, do not require an edge before
   accepting the stock all-low control result.
3. Keep special matcher gate, history arrays, latch and tolerance as distinct
   state. Do not rename `0x200019b1` as cam match or `0x2000199d` as a proven cam
   sensor count.
4. Treat `0x200019b0` as the persistent half and `0x200019cd` as position. Map
   half to rusEFI crank parity only in the adapter; do not write PB9 directly to
   generic scheduler state.
5. On invalid input preserve the stock previous half/position behaviour. On
   reinit clear only the states cleared by stock; repeated cam/sync must not add
   an extra 360-degree shift.
6. Do not route this logical mapping through `globalTriggerAngleOffset`. The
   current value 112 is downstream mechanical calibration and is unchanged by
   this analysis.

Minimum differential cases:

- PB9 low and high on first clean sync, with the exact state/write trace above;
- all-low and all-high controls, proving that valid is not edge detection;
- matcher positions 11/21/22 and 61/71/81/82;
- repeated sync with valid already set, checking no extra 360-degree phase shift;
- crank reinit with valid/pattern state reset exactly as stock;
- cam before/after gap and loss of crank sync, comparing event-by-event state;
- verify that no generic `0x200019b1` crank-filter value is overwritten by PB9.

## Reproduction and verification

```bash
docs/.m749_stock_vrs/angles/.venv/bin/python \
  docs/.m749_stock_vrs/angles/cam_xrefs.py

docs/.m749_stock_vrs/angles/.venv/bin/python \
  docs/.m749_stock_vrs/angles/unicorn_cam.py
```

Ghidra outputs and Unicorn logs are under ignored `angles/results/`.
`unicorn_cam.py` completed successfully with the reader, matcher and full
decoder results quoted above. Python compilation checks for the helpers pass.
No physical measurements were used or requested.
