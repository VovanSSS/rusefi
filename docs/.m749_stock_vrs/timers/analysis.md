# Stock digital crank path: timer/filter analysis

Image SHA-256: `ac052cd5cacf0385b4c2de794f6b1ad476e3f9f1badab5b8c54619854e428b39`.
All addresses below were checked against the image with `disassemble_stock.py`; the
results in `unicorn_results.json` are executions of the original Thumb-2 machine
code by `unicorn_timers.py` (Unicorn 2.1.4), not reimplementations of the filter.

## 1. Exact event path

The application vector table is at `0x08001000`:

- IRQ28 vector `0x080010b0 = 0x08010f0b`;
- TIM8_UP/TIM13 IRQ44 vector `0x080010f0 = 0x08010f09`, which enters the
  infinite loop `0x08010f08: b .`;
- TIM8_CC IRQ46 vector `0x080010f8 = 0x08006491`.

The proved software path is:

```text
TIM2 CC1 pending + enabled
  -> 0x08010f0a
  -> 0x08006468: test TIM2 SR.CC1IF and DIER.CC1IE
  -> 0x08005eec: latch TIM3_CNT, TIM2_CCR1, TIM13_CCR1, TIM5_CNT;
                  arm TIM8 CC1
  -> TIM8 CC1 pending + enabled
  -> 0x08006490
  -> 0x08006028: mode/PB8/delta filter
  -> optional indirect call through 0x2000fedc
  -> 0x08019964
  -> 0x08013f54, callback index 2
  -> table 0x0803bf40[2] = 0x0802777d
  -> 0x0801c2c4(11, 8, 6, 7, 12)

TIM8 CC2 pending + enabled
  -> 0x08006490
  -> 0x0800634c
  -> optional indirect call through 0x2000fedc, then the same callback chain.
```

`0x080954de` passes index 2 to `0x0808857c`; the latter writes it to
`0x20001952` and registers `0x08019965` at `0x2000fedc`. Thus callback index 2
is proved, not assumed. Callback table entry 0 is `0x08094e19`, a plain return.

There is no TIM13 ISR or direct TIM13->callback software call in this path.
TIM13_CCR1 is read once by `0x08005f4a..0x08005f52`. TIM2 and TIM13 are separate
input-capture configurations on PB8 and PF8 respectively. No SMCR master/slave
or internal trigger connection is programmed by the inspected capture init.
Consequently the image proves the software dataflow above, but does not prove
an electrical connection between PF8 and PB8 or a hardware TIM13->TIM2 link.

## 2. Setup and register model

`0x080109c4` calls generic setup `0x0801093c` as follows:

| Call arguments | Timer | CR1 | PSC | ARR |
|---|---|---:|---:|---:|
| `(1,1,29)` | TIM2 `0x40000000` | `0x401`: CEN + bit10/PMEN | 29 | `0xffffffff` |
| `(4,0,119)` | TIM5 `0x40000c00` | `0x1`: CEN, bit10 clear | 119 | `0xffff` |
| `(10,0,15)` | TIM13 `0x40001c00` | `0x1`: CEN, bit10 clear | 15 | `0xffff` |

The generic setup clears ARPE/DIR/OPM/UDIS, writes PSC, issues EGR.UG, clears
UIF/UIE and starts the counter. It does not write CR2 or SMCR. In the emulated
reset state CR2=SMCR=0 for all four timers.

Enabled capture descriptors come from `0x0804f280`, descriptor words from
`0x0804f2f8`, timer bases from `0x0804f2c4`:

- descriptor 4: TIM2_CH1, PB8, AF1, CC1S=01 (IC1 on TI1), rising;
- descriptor 30: TIM13_CH1, PF8, AF9, CC1S=01, rising;
- GPIO setup `0x080107bc` sets MODER=alternate and PUPDR=0 for PF8.

After `0x080109c4 -> 0x08005b08 -> 0x08005c00` in Unicorn:

| Register | TIM2 | TIM5 | TIM13 | TIM8 |
|---|---:|---:|---:|---:|
| DIER | `0x0002` | 0 | `0x0002` | 0 |
| CCMR1 | `0x0101` | `0x0101` | `0x0001` | 0 |
| CCMR2 | 0 | `0x0101` | 0 | 0 |
| CCER | `0x0021` | 0 | `0x0001` | 0 |
| SMCR | 0 | 0 | 0 | 0 |

TIM2 CC1E and CC1IE are enabled. TIM13 CC1E/CC1IE are enabled, but its IRQ44
vector is the default infinite loop; this analysis does not establish NVIC
enable state. TIM8 PSC/ARR/CR1 are not configured by this capture-init path.
Its later uses are software compare operations on CNT/CCR1/CCR2, DIER and SR;
no TIM8 pin output is established here.

### Capture ISR `0x08005eec`

When state `0x2000feb0` bit3 is initially clear and `0x2000febb==0`:

```c
stats16(0x2000febc + 8)++;
TIM2_SR &= ~CC1IF;
TIM8_DIER.CC1IE = 0;
TIM8_SR &= ~(CC1IF | CC2IF);
TIM8_DIER.CC2IE = 0;
ram16(0x2000fe88) = (uint16_t)TIM3_CNT;
ram32(0x2000fe8c) = TIM2_CCR1;
ram32(0x2000fe78) = (uint16_t)TIM13_CCR1;
ram32(0x2000fea4) = TIM5_CNT;
TIM8_CNT = TIM2_CNT;
ram32(0x2000fee0) = (uint16_t)TIM8_CNT + ram16(0x2000fe94); // delay=30 after reset
if (ram32(0x2000fee0) <= 0xfffe &&
    ram32(0x2000fee0) < (uint16_t)TIM2_CNT) {
    ram32(0x2000fee0) = TIM2_CNT + 3;
    stats16(0x2000febc + 20)++;
}
state |= 8;
TIM8_CCR1.low16 = (uint16_t)(TIM8_CNT + ram16(0x2000fe94));
TIM8_SR &= ~CC1IF;
TIM8_DIER.CC1IE = 1;
```

If state bit3 was already set, TIM2_CCR1/TIM13_CCR1/TIM5_CNT are not latched;
TIM2_CNT goes to `0x2000fee0`, `0x2000feac=1`, and stats offset 30 increments.
If `0x2000febb!=0`, the three capture values are skipped even when bit3 was clear.

### Width and overflow

- TIM2 is explicitly put in 32-bit mode; TIM2_CCR1 and TIM2_CNT are read as 32-bit.
- TIM5 and TIM13 have ARR=`0xffff` and bit10 clear. TIM5_CNT is nevertheless read
  with a 32-bit load; with this setup its hardware high half must not be inferred
  from the synthetic high bits used in the harness.
- TIM8/TIM13 compare and capture calculations use low 16 bits.
- Both filter deltas are modulo 65536. There is no multi-overflow extension.
- `0x2000fe98` accumulates each accepted 16-bit TIM2 delta into a wrapping 32-bit sum.
- TIM8 CC1 compare is a low-16-bit `TIM8_CNT + delay`; the `0x2000fee0` special
  branch does not rewrite TIM8_CCR1.

PSC alone does not establish a tick rate. The subsequent RCC/PLL analysis in
`clock_domains.md` establishes the normal stock TIM2/TIM8=1 MHz, TIM5=250 kHz
and TIM13=1.875 MHz domains and the separate PLL failure branch.

## 3. Filter `0x08006028`

Names below are descriptive, not recovered symbols:

```c
state = ram16(0x2000feb0);
mode = ram8(0x2000fe74);             // reset default 1
threshold = ram16(0x2000fe92);       // stock init writes 122
noise = ram8(0x2000fe96);
busy = ram8(0x2000febb);
pin_high = GPIOB_IDR & 0x100;        // PB8, not an overcapture flag

// Entry always clears TIM8 CC1IF and disables CC1IE.
if (busy) {
    // Mode-specific rearm at 0x080062cc; no delta and no callback.
    // TIM8 CC2IF is cleared and CC2IE enabled.
    return;
}

switch (mode) {
case 0: reject_mode(); return;
case 1:
    if (!pin_high) reject_mode();    // stats +28, 0x2000feac=1, no callback
    ram8(0x2000fea0) = 1;
    break;
case 2:
    if (pin_high) reject_mode();
    ram8(0x2000fea0) = 0;
    break;
case 3:
    break;                            // PB8 ignored
}

if (state & 0x20) {
    // TIM8 CC2IF clear, CC2IE set; no accept counter and no callback.
    return;
}

if (!(state & 4)) {
    delta2 = (uint16_t)(ram32(0x2000fe8c) - ram32(0x2000fe9c));
    if (delta2 < threshold) {
        stats16(0x2000febc + 26)++;
        ram8(0x2000fe96) = 1;
        // TIM8 CC2IF clear, CC2IE set; previous2 is not advanced.
        return;                       // no CC1 callback
    }
}
stats16(0x2000febc + 12)++;

if (!(state & 0x10)) {
    if (!noise) {
        delta13 = (uint16_t)(ram32(0x2000fe78) - ram16(0x2000fea8));
        ram16(0x2000feaa) = delta13;
        ram16(0x2000fea8) = (uint16_t)ram32(0x2000fe78);
        if (delta13 != 0) {
            p = delta13 - (delta13 >> 5);
            old_cnt = (uint16_t)TIM3_CNT;
            TIM3_PSC.low16 = p;
            TIM3_EGR.UG = 1;
            TIM10_PSC.low16 = p;
            TIM10_EGR.UG = 1;
            TIM3_CNT.low16 = old_cnt;
            TIM10_CNT.low16 = old_cnt;
        } else {
            stats16(0x2000febc + 22)++;
        }
    }
} else {
    state &= ~0x10;
    ram16(0x2000fea8) = (uint16_t)ram32(0x2000fe78);
}

ram16(0x2000fe76) = ram16(0x2000fe88); // saved TIM3_CNT
ram16(0x2000feb8) = (uint16_t)(ram32(0x2000fe8c) - ram32(0x2000fe9c));
ram32(0x2000fe98) += ram16(0x2000feb8);
state &= ~4;
TIM8_SR &= ~CC2IF;
TIM8_DIER.CC2IE = 0;
ram32(0x2000fe9c) = ram32(0x2000fe8c); // previous TIM2 capture, full 32 bits
ram32(0x2000fe84) = ram32(0x2000fea4); // saved TIM5_CNT

if (ram8(0x2000fea1) == 1) {
    if (mode == 2) {
        0x08005aa8(1);                 // TIM2/TIM13 CC1P=0 (rising)
        ram8(0x2000febb) = 1;
    } else if (mode == 1) {
        0x08005aa8(2);                 // TIM2/TIM13 CC1P=1 (falling)
        ram8(0x2000febb) = 1;
    }
}
state |= 1;
if (ram32(0x2000fedc) != 0) {
    stats16(0x2000febc + 14)++;
    ram32(0x2000fedc)();               // always after accept, including fea1==1
}
```

A short reject sets the noise latch. An accepted event with noise still set does
not clear it and skips delta13/PSC updates; it still computes delta2 and calls
the callback. The decoder can clear the latch through `0x08005d20`; the CC2
countdown-expiry path also clears it.

TIM3/TIM10 PSC and EGR writes above are additional proved outputs of the stock
filter. They are not CCR2 writes and must not be omitted from a timing model.

## 4. TIM8 CC2 and the meaning of source=0/1

Normal CC2 handler `0x0800634c`:

```c
stats16(0x2000febc + 16)++;
TIM8_SR &= ~CC2IF;
ram16(0x2000fe76) = (uint16_t)TIM2_CNT;
if (state & 0x20) {
    if (ram16(0x2000feae) != 0) {
        ram16(0x2000feae)--;
        return;                        // wait bit remains set, no callback
    }
    state &= ~0x28;                    // clear wait and capture-error bits
    ram8(0x2000fe96) = 0;
    ram8(0x2000feac) = 0;
    TIM2_SR &= ~CC1IF;
    TIM2_DIER.CC1IE = 1;
    TIM2_CCER.CC1E = 1;
    // Execution then falls through to the normal CC2 path below.
}
TIM8_DIER.CC2IE = 0;
ram8(0x2000febb) = 0;
ram32(0x2000feb4) = TIM2_CNT;
ram32(0x2000fe84) = ram32(0x2000fea4);
0x08005aa8(mode);                      // 0: disable TIM2 CC1; 1/3: rising;
                                       // 2: falling; modes 1..3 also set TIM13 CC1P
state |= 0x16;                         // bits 1, 2 and 4
if (ram32(0x2000fedc) != 0) ram32(0x2000fedc)();
```

`0x08005de4(timeout)` also belongs to this model: it copies TIM2_CNT to TIM8_CNT,
stores timeout at `0x2000feb2`, and when `0x2000fe90==1` sets TIM8_CCR2 low16 to
`ram16(0x2000fe7c) + timeout`, clears CC2IF and enables CC2IE.

At decoder entry, `0x08005e64` consumes the capture state:

```c
if (state & 1) {
    state &= ~3;
    ram16(0x2000fe7c) = (uint16_t)ram32(0x2000fe9c);
    ram32(0x2000fe80) = ram32(0x2000fe9c);
    ram8(0x2000feba) = 0;              // normal TIM8 CC1 / TIM2 capture event
} else if (state & 2) {
    state &= ~2;
    ram16(0x2000fe7c) = (uint16_t)ram32(0x2000feb4);
    ram32(0x2000fe80) = ram32(0x2000feb4);
    ram8(0x2000feba) = 1;              // TIM8 CC2/timeout event, TIM2_CNT basis
} else {
    stats16(0x2000febc + 24)++;
}
```

If both bits are set, source 0 wins and clears both. Source 1 is exact software
shorthand for the CC2/timeout input path; it is not the callback-table index and
is not by itself proof of a physical missing tooth.

On the nominal decoder timing path, `0x0801c412..0x0801c47a` uses the latest
TIM2 delta from `0x2000feb8` and gain from `0x20001984`:

```c
high = clamp((period * (gain + 128)) >> 7, 122, 39990);
low  = clamp((period * (128 - gain)) >> 7, 122, 39990);
0x08005de4(high);                      // timeout / TIM8 CC2
0x08005dbc(low);                       // next short-delta threshold
```

## 5. Unicorn scenarios

Each row starts from a fresh synthetic reset/init unless stated otherwise.
`PSC3/10` is the value written to both timers; zero in reject rows means unchanged
from synthetic zero, not a stock runtime calibration value.

| Scenario | Input | Callbacks | RAM / peripheral result |
|---|---|---:|---|
| short boundary | delta=121, threshold=122, mode=3 | 0 | noise=1, previous2=1000, short reject +1 |
| exact boundary | delta=122 | 1 | previous2=1122, delta13=delta2=122, PSC3/10=119, EGR.UG=1 |
| above boundary | delta=123 | 1 | delta13=delta2=123, PSC3/10=120 |
| zero | delta=0, threshold=122 | 0 | short reject, noise=1 |
| zero allowed | delta=0, threshold=0 | 1 | delta2=0, no PSC update, zero-delta13 counter +1 |
| 16-bit wrap | previous=`0xfffe`, current=`0x007e` | 1 | delta13=delta2=128, PSC3/10=124 |
| filter bypass | delta=1, state bit2=1 | 1 | accepted, delta2=1 |
| wait | state bit5=1 | 0 | no accept, TIM8 CC2IE=1 |
| noise already latched | TIM13 delta=200, noise=1 | 1 | delta2=200; delta13 remains 0 and PSC unchanged |
| fea1=1, mode=3 | accepted delta=122 | 1 | conditional branch runs; callback is not suppressed |
| fea1=1, mode=2 | accepted delta=122 | 1 | rising rearm, busy=1, callback still runs |
| null callback | accepted delta=122, callback pointer=0 | 0 | accept state and RAM commit still occur |
| mode 0 | delta=500 | 0 | mode reject +1 |
| mode 1, PB8 low | delta=500 | 0 | mode reject +1 |
| mode 1, PB8 high | delta=500 | 1 | pin latch=1, delta2=500, PSC3/10=485 |
| mode 2, PB8 high | delta=500 | 0 | mode reject +1 |
| mode 2, PB8 low | delta=500 | 1 | pin latch=0, delta2=500, PSC3/10=485 |
| mode 3 | delta=500, either PB8 level | 1 | PB8 ignored |
| busy | `0x2000febb=1` | 0 | busy rearm path, no filter delta |

Full-path execution with TIM2_CCR1=1122, TIM13_CCR1=2122,
TIM2_CNT=`0x3000`, TIM5_CNT=`0x12345678` produced:

```text
after IRQ28: fe8c=1122, fe78=2122, fea4=0x12345678,
             TIM8_CNT=0x3000, TIM8_CCR1=0x301e, callback=0
after TIM8 CC1: callback=1
after 0x08005e64: source=0, snapshot32=1122
TIM13_CCR1 reads during IRQ28 = 1
```

For a normal TIM8 CC2 with TIM2_CNT=`0x12345678` and saved TIM5_CNT=
`0x89abcdef`, callback=1, `0x2000feb4=0x12345678`, `0x2000fe84=0x89abcdef`,
and the decoder snapshot selects source=1. With wait bit set and countdown=1,
callback counts after three CC2 invocations are 0,1,2: the first decrements to
zero; the second clears wait and proceeds through the normal callback path.

With TIM8 CC1 and CC2 both pending, a CC1 reject clears CC2IF before the IRQ
wrapper tests CC2. The observed result is no callback. Accept also clears CC2IF.
Thus a pending CC2 cannot be assumed to survive a CC1 dispatch.

Actual callback dispatch produced no decoder call for index 0 and exactly one
call for stock index 2 with `(r0,r1,r2,r3,arg5)=(11,8,6,7,12)`.

## 6. MMIO model and limitations

The harness maps the original flash, synthetic RAM, GPIO/timer MMIO and a stack.
It executes init, both IRQ wrappers, both TIM8 handlers, the snapshot helper and
callback dispatcher. MMIO details:

- CNT/CCR/PSC/ARR and RAM values are synthetic and static; timers do not free-run.
- Capture and compare interrupts are invoked manually by entering the real vector
  targets; no NVIC preemption or hardware latency is modeled.
- TIM SR uses a shadow W0C model (`new = old & written`) so stale pending bits do
  not appear merely because Unicorn otherwise treats MMIO as ordinary RAM.
- EGR is logged as a plain write. UG preload/reset side effects are not modeled;
  the covered filter path explicitly restores TIM3/TIM10 CNT after UG.
- PB8 is supplied directly through GPIOB IDR bit8.
- `0x08012c70`, reached from reset helper `0x080064c4`, is a no-op stub. The
  callback and decoder entry are separate observation hooks. The actual callback
  dispatcher and wrapper execute in the dispatch tests.
- Synthetic 32-bit TIM5_CNT values demonstrate the load width only; they do not
  claim that a 16-bit-configured hardware counter can produce those high bits.

Not established by this analysis: PF8/PB8 electrical coupling, any internal timer
cross-trigger, oscillator/PLL lock on hardware, hardware compare latency,
interrupt priorities, or analog VR behavior. Timer clocks and TIM8 PSC/ARR init
are recovered in `clock_domains.md`.
No hardware linkage is inferred solely from the software sequence.
