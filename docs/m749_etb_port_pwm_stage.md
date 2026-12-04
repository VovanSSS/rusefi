# M74.9 ETB output stage — signed `duty` → PWM duty-% (the missing scaling link)

This document extracts the **output stage** of the stock M74.9 (I865LB52, `Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin`, flash base `0x08000000`, little-endian) that
converts the position controller's **signed Q13 `duty`** into the actual **PWM duty-cycle %**
and the direction pin. It completes the chain already documented in
`docs/m749_throttle_idle_analysis.md` §5.2.2 (the controller itself is `FUN_08021920`).

## TL;DR — the number you need for the port

```
PWM duty-%  =  |duty_q13| / 12800 · 100   =  |duty_norm| · 64%
```

where `duty_q13` is the raw signed duty and `duty_norm = duty_q13 / 8192` (±1.0 = ±8192).

**`stock duty 1.0  ⇔  64 % rusEFI duty`**  (exact: `8192 / 12800 = 0.64`; with the
4-tick CCR quantization the concrete value is `852/1332 = 63.96 %`).

The divisor `12800 = 0x3200` is the **same** constant as the controller's fixed output
clamp `±0x3200 = ±1.5625 Q13`. In other words: the PWM full-scale (100 %) corresponds to
`|duty| = 1.5625` normalized (raw `0x3200`), *not* to `1.0`. That is why `1.0` maps to 64 %,
and it is the single scale factor to multiply every ported FF/P/I value by.

---

## 1. The full signed-duty → PWM magnitude chain

All in `FUN_08020ed0` (`0x08020ED0`, decompiled `/tmp/m749_decompiled.txt:29313-29347`,
disasm `/tmp/m749_disasm.txt` `0x8020ed0…0x8020f2a`).

```c
uint FUN_08020ed0(uint duty, undefined2 *outMag, undefined1 *outDir, undefined4 p4)
{
    uVar3 = FUN_08004904(DAT_08020f20, 0x147, p4, p4, p4);   // G = calibration 0x147
    uVar5 = (duty < 1) ? -(short)duty : duty;                // |duty| (sign-magnitude)
    iVar4 = uVar3 * uVar5;                                   // x = G * |duty|

    uVar1 = (u16)( ((int)((longlong)DAT_08020f24 * (longlong)iVar4 >> 0x2e)
                    - (iVar4 >> 0x1f) & 0xffffU) << 2 );     // m (CCR count)

    *DAT_08020f28 = uVar1;                                   // mirror (debug/telemetry)
    *outMag       = uVar1;                                   // magnitude -> caller
    uVar2 = FUN_0800494a(DAT_08020f20, 0x146, ~duty >> 0x1f); // direction -> cal 0x146
    *outDir = uVar2;
    return uVar3;                                            // returns G
}
```

Disassembly of the arithmetic core (exact):

```
8020eea: mul.w  r3, r5, r3      ; x = G * |duty|            (r3 = iVar4)
8020eee: ldr    r2, [pc,#52]    ; r2 = 0x51EB851F           (DAT_08020f24)
8020ef0: smull  r1, r2, r2, r3  ; (r1:r2) = (s64)0x51EB851F * (s32)x
8020ef4: asrs   r3, r3, #31     ; r3 = sign(x)
8020ef6: rsb    r3, r3, r2, asr #14  ; r3 = (hi32 >> 14) - sign(x) = (M*x) >> 46
8020efa: uxth   r3, r3          ; low 16 bits
8020efc: lsls   r3, r3, #2      ; << 2   (×4)
8020efe: uxth   r3, r3          ; low 16 bits
```

Step by step:

| step | expression | notes |
|---|---|---|
| 1 | `G = FUN_08004904(DAT_08020f20, 0x147, …)` | calibration **0x147 = 1332** (see §3) |
| 2 | `\|duty\|` | sign-magnitude of the signed Q13 duty (int16) |
| 3 | `x = G · \|duty\|` | 32-bit |
| 4 | `t = (0x51EB851F · x) >> 46` | signed multiply-high idiom = **`x / 51200`** (floor) |
| 5 | `m = t << 2` (truncated to u16) | `m = 4 · floor(x / 51200)` — the **CCR** value |

`x ≥ 0` always, so the `- (iVar4 >> 0x1f)` sign-correction term is 0; `t ≤ 333` and `m ≤ 1332`,
so both `& 0xffff` truncations are no-ops.

### Numeric value of `DAT_08020f24`

- `DAT_08020f24` is a **literal-pool constant** embedded in flash at `0x08020F24`, inside
  `FUN_08020ed0`. There is **no writer/init** — it is a compile-time constant (not a RAM variable).
- Raw value (verified from the binary): **`0x51EB851F` = 1374389535**.

`0x51EB851F` is the classic "multiply-high" reciprocal for division by 100. Re-used with a
46-bit total shift (`smull` high half `>>14`) it implements **division by `51200`**
(`= 100 · 2⁹`, since `2⁴⁶ / 51200 = 2³⁷ / 100`). Combined with the `<< 2` it yields the net
**`÷12800`**:

```
m  =  ((0x51EB851F · (G·|duty|)) >> 46) << 2
   =  4 · floor( G · |duty| / 51200 )
   =  4 · floor( 1332 · |duty| / 51200 )
   =  4 · floor( 333 · |duty| / 12800 )          (m is a multiple of 4)
```

---

## 2. Direction logic (PB15 high/low = which way)

`FUN_08020ed0` computes the direction argument with a **logical** shift (`lsrs`, not `asrs`):

```
8020f06: mvns r2, r4        ; r2 = ~duty
8020f08: lsrs r2, r2, #31   ; r2 = (~duty) >> 31  (LOGICAL) = 1 if duty>=0, 0 if duty<0
8020f0a: movw r1, #326      ; 0x146
8020f0e: ldr  r0, [pc,#16]  ; DAT_08020f20
8020f10: bl   0x800494a     ; FUN_0800494a(handle, 0x146, dirIndex)
```

`FUN_0800494a` (`0x0800494A`, decompiled `:3674`) is the *output-calibration* accessor. The
calibration **0x146** is a scalar (type `0`), so it goes through `FUN_08004368`
(`0x08004368`, decompiled `:3172`), which reads one byte:

```c
int FUN_08004368(int desc, int idx) {
    return *(char*)FUN_08005338( *(int*)(desc + 8) + idx );
}
```

Calibration 0x146 descriptor = `0x0804647C`, data pointer = `0x080656A4`, whose two bytes are
`{ 0x01, 0x00 }` (a 2-entry direction lookup table):

| `duty` sign | index `(~duty)>>31` | byte read | `*outDir` | PB15 |
|---|---|---|---|---|
| `duty ≥ 0` | 1 | `0x080656A5` = `0x00` | 0 | **low** |
| `duty < 0` | 0 | `0x080656A4` = `0x01` | 1 | **high** |

The byte is then written to the physical pin by `FUN_080030b4` → `FUN_08010680`:

- ETB channel descriptor at `0x0804EEEC`: `+7 = 0x01` (GPIOB), `+8 = 0x0F` (pin 15), `+9 = 0x1C` (PWM channel index).
- `FUN_08010680(port=1, pin=15, value)` (`0x08010680`, decompiled `:14666`) sets `BSRR` (`value==1` ⇒ pin high, `value==0` ⇒ pin low).

So **PB15 = direction**: `duty < 0` ⇒ PB15 **high**, `duty ≥ 0` ⇒ PB15 **low**.

The absolute open/close meaning (which TLE9201 `DIR` state opens vs closes) is a wiring/H-bridge
polarity matter not recoverable from the binary alone. Note the controller's final clamp is
`[0x49e, 0x49f] = [-10240, -384]` (i.e. its active/pushing direction is the negative one), so in
practice the stage drives PB15 high with magnitude `0.047…1.25` (≈3…80 % PWM).

---

## 3. `FUN_080030b4` — writing period + CCR + direction

Caller `FUN_080285f8` (`0x080285F8`, decompiled `:36537`, `:36641-36642`):

```c
uVar11 = FUN_08020ed0((int)*DAT_0802884c, &local_22, &local_25);   // -> G, out local_22=m, local_25=dir
FUN_080030b4(0, uVar11, local_22, local_25);                        // (ch0, period=G, ccr=m, dir)
```

`FUN_080030b4` (`0x080030B4`, decompiled `:1711-1749`, disasm `0x80030b4…0x8003162`) builds the
PWM registers through the struct at RAM `0x20011F4C` (channel 0) and calls `FUN_080119a0`:

```c
// puVar2 = 0x20011F4C ; puVar2[0]=period, puVar2[1]=ccr, byte[4]=direction
if (param_2 == 0) { puVar2[0]=1; puVar2[1]=0; }          // G==0 -> disabled
else {
    puVar2[0] = param_2;                                  // period = G
    puVar2[1] = (param_2 < param_3) ? param_2 : param_3;  // ccr = min(G, m)
}
*(u8*)(puVar2 + 4) = direction;
FUN_080119a0(channel /*=0x1C*/, period=puVar2[0], ccr=puVar2[1]);
FUN_08010680(port=1, pin=15, value=direction);
```

`FUN_080119a0` (`0x080119A0`, decompiled `:15801`) writes the timer registers:

```c
*(uint*)(timer + 0x2c) = period - 1;   // ARR = G - 1 = 1331
*(uint*)(timer + CCRx) = ccr;          // CCR = min(G, m)
```

So the PWM period is **`ARR+1 = G = 1332` ticks** and the duty register is **`CCR = m`**
(clamped to `G`). Duty fraction = `CCR / (ARR+1) = m / 1332`.

---

## 4. TIM12 configuration and PWM frequency

- Timer selection table `DAT_080117a0 = 0x0804F24C` (flash), index **9** = **`0x40001800`**
  = **TMR12** on **APB1** (AT32F435; confirmed by the presence of `TMR20 @ 0x40014C00` in the
  same table and RCC at `0x40023800`).
- Configured by `FUN_080116dc(9, 0, 0, 0, 5)` (`0x080116DC`, decompiled `:15663`, called from
  `FUN_08011b08` `:15898`):
  - `PSC = param_5 = 5` (register offset `0x28`, `puVar2[10]`).
  - `BDTR[15] MOE` set (`puVar2[0x11] |= 0x8000`), `DTG=0`.
  - `CTRL1` bits: ARPE (bit 7) set; CKD/clock-div bits 9:8 = 0; bit 10 = 0.
- Period is **dynamic**, written every loop as `ARR = G-1 = 1331` by `FUN_080119a0` (see §3).

PWM frequency:

```
f_pwm = TCLK_TIM12 / ((PSC+1) · (ARR+1)) = TCLK_TIM12 / (6 · 1332) = TCLK_TIM12 / 7992
```

**`CCR per unit magnitude`** (continuous): `m / G = (|duty|/12800) / 1`, i.e. the CCR count per
unit of normalized duty `|duty_norm|` is `1332 · 0.64 = 852` (before the `×4` quantization).

### ⚠️ Timer clock is the uncertain part

I could **not** unambiguously recover the stock firmware's PLL/APB1 prescaler from the provided
decompiled/disasm (the clock init lives in the bootloader/early-init path that is not clearly
mapped in these files). `TIM12` is an APB1 timer, so `TCLK_TIM12 = AT32_TMRCLK1 = PCLK1`
(`×2` when the APB1 prescaler `≠ /1`).

- The rusEFI drop-in firmware for this exact board runs **AT32F435 @ 288 MHz** with
  `TIMCLK1 = 288 MHz` (see `CLAUDE.md`; `board_configuration.cpp` comments "288 MHz"). If the
  stock firmware uses the same clock, then **`f_pwm = 288e6 / 7992 ≈ 36.0 kHz`**.
- Even if the stock clock is lower (e.g. 72/144/168 MHz), the result stays in the
  **≈9…36 kHz** range — it is **not** 800 Hz.

> **This does not confirm the "~800 Hz" assumption.** `800 Hz` is the rusEFI firmware's
> *config choice* (`DEFAULT_ETB_PWM_FREQUENCY 800`, `electronic_throttle_impl.h:26`), not the
> stock binary's carrier. The stock binary drives TMR12 with `PSC=5 / ARR=1331`, which is a
> multi-kHz H-bridge carrier (~36 kHz at 288 MHz), not 800 Hz. The scale factor in §5 is
> independent of this clock and is unaffected by it.

---

## 5. Final conversion formula and worked examples

Given the signed Q13 duty `d` (raw), `|d| = abs(d)`:

```
CCR  = 4 · floor( 333 · |d| / 12800 )        (then clamped to G=1332)
ARR  = 1331,  period = 1332
duty-% = CCR / 1332 · 100
direction = (d < 0) ? PB15 high : PB15 low
```

Continuous form (neglecting the 4-tick quantization):

```
duty-% ≈ |d| / 12800 · 100  =  |d|/8192 · 64%  =  |d_norm| · 64%
```

Worked examples (exact integer path, `G=1332`, `M=0x51EB851F`):

| `d` (norm) | `d_q13` | `|d|` | `x = 1332·|d|` | `t = x>>46`-equiv (`/51200`) | `CCR = 4t` | duty-% |
|---|---|---|---|---|---|---|
| **+1.0** | `+8192` | 8192 | 10 911 744 | 213 | **852** | **63.96 %** |
| **+0.5** | `+4096` | 4096 | 5 455 872 | 106 | **424** | 31.83 % |
| **−1.0** | `−8192` | 8192 | 10 911 744 | 213 | **852** | 63.96 % (dir high) |
| +1.25 | `+10240` | 10240 | 13 639 680 | 266 | 1064 | 79.88 % |
| **+1.5625 (full)** | `+12800` | 12800 | 17 049 600 | 333 | **1332** | **100.00 %** |
| +0.047 (min clamp) | `+384` | 384 | 511 488 | 9 | 36 | 2.70 % |

(`t = (0x51EB851F · x) >> 46`; the `/51200` and the `×4` combine to `÷12800`.)

## 6. Scale factor for the FF/P/I port

```
stock duty 1.0   ⇔   64 % rusEFI duty          (exact: 0.64 = 8192 / 12800)
stock duty 1.5625 ⇔ 100 % rusEFI duty           (the fixed clamp ±0x3200)
```

To port a stock Q13 value `v` (raw, `8192 = 1.0`) into rusEFI duty-%:

```
rusEFI_duty_% = |v| · 64 / 8192        // == |v| / 128
               = v_norm · 64           // v_norm = v / 8192
```

Equivalently, a rusEFI duty-% value `p` corresponds to stock normalized duty `p / 64`
(i.e. `p / 64 · 8192` raw Q13).

## 7. Key addresses (summary)

| item | address / ref |
|---|---|
| `FUN_08020ed0` (duty→PWM) | `0x08020ED0` (decomp `:29313`, disasm `0x8020ed0`) |
| `DAT_08020f24` (÷51200 magic) | **`0x51EB851F`** @ flash `0x08020F24` (literal, no writer) |
| `DAT_08020f20` (cal table base) | `0x0803C004` |
| calibration **0x147** (period `G`) | **1332** (descriptor `0x080464A0`, value `0x080656B0`) |
| calibration **0x146** (direction LUT) | `{1,0}` @ `0x080656A4` (descriptor `0x0804647C`) |
| `FUN_080030b4` (write PWM) | `0x080030B4` (decomp `:1711`, disasm `0x80030b4`) |
| `FUN_080119a0` (ARR/CCR write) | `0x080119A0` (decomp `:15801`) |
| `FUN_080116dc` (timer init, PSC) | `0x080116DC` (decomp `:15663`) |
| `FUN_08010680` (GPIO set) | `0x08010680` (decomp `:14666`) |
| `FUN_08004904` / `FUN_0800494a` / `FUN_08004368` | `0x08004904` / `0x0800494A` / `0x08004368` (decomp `:3621` / `:3674` / `:3172`) |
| timer base table | `0x0804F24C`, index 9 = TMR12 `0x40001800` (APB1) |
| ETB channel desc (port/pin/ch) | `0x0804EEEC` = GPIOB(1) / PB15(15) / channel(0x1C) |
| PWM registers | PSC = 5, ARR = 1331 (period 1332), CCR = `min(1332, m)` |
