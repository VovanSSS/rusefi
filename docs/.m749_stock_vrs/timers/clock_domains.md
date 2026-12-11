# Stock I865LB52: RCC и tick domains TIM2/TIM5/TIM8/TIM13

Образ: raw Cortex-M4 Thumb-2 LE, base `0x08000000`, SHA-256
`ac052cd5cacf0385b4c2de794f6b1ad476e3f9f1badab5b8c54619854e428b39`.

## Результат

Для нормального stock clock init с работающим PLL восстановлено:

```text
HICK или HEXT = 8 MHz
PLLMS=4, PLLNS=480, PLLFR=2 (делитель 4)
SYSCLK = 8 MHz / 4 * 480 / 4 = 240 MHz
AHB HPRE=/1                         -> HCLK=240 MHz
APB1 PPRE1=/16                      -> PCLK1=15 MHz
APB2 PPRE2=/16                      -> PCLK2=15 MHz
AT32 timer multiplier при APB!=/1  -> TMRCLK1=TMRCLK2=30 MHz
```

| Timer | Bus/input | PSC | Tick | ARR/width в рассмотренном init |
|---|---|---:|---:|---|
| TIM2 | TMRCLK1=30 MHz | 29 | **1 MHz, 1 µs** | `0xffffffff`, 32-bit |
| TIM5 | TMRCLK1=30 MHz | 119 | **250 kHz, 4 µs** | `0xffff`, 16-bit |
| TIM8 | TMRCLK2=30 MHz | 29 | **1 MHz, 1 µs** | `0xffff` после descriptor init; позже ARR может меняться |
| TIM13 | TMRCLK1=30 MHz | 15 | **1.875 MHz, 533.333… ns** | `0xffff`, 16-bit |

Старое предположение TIM13 clock=36 MHz и tick=2.25 MHz **не подтвердилось и
противоречит фактическому RCC init**. Stock TIM2 и TIM8 имеют одинаковый 1 MHz
tick. Это также объясняет прямое использование TIM2-derived high/timeout при
программировании TIM8_CCR2.

Для current rusEFI NT=4 MHz:

| Stock величина | Время | NT=4 MHz |
|---|---:|---:|
| TIM2 short threshold 122 | **122 µs** | **488 NT** |
| граница reject 121 | 121 µs | 484 NT |
| TIM8 CC1 delay 30 | **30 µs** | **120 NT** |
| stock high/timeout clamp 39990 в TIM2/TIM8 ticks | 39.99 ms | 159960 NT |
| TIM5 tick | 4 µs | 16 NT |
| TIM13 tick | 533.333… ns | 2.133333… NT |

Формулы:

```c
tick_hz = 30000000 / (PSC + 1);       // нормальный stock clock
seconds = stock_ticks / tick_hz;
nt_ticks = stock_ticks * 4000000 / tick_hz;
```

Не переносить 122 как 122 NT или 122 µs без этой модели и не переносить delay30
как 30 NT. В minimal EXTI порте threshold 122 соответствует 488 NT только потому,
что stock TIM2 tick оказался 1 MHz; это не универсальное свойство текущего EXTI.

## 1. RCC/PLL/HSE init

Reset app `0x08080000` вызывает main init `0x08001400`, которая первым содержательным
шагом вызывает `0x080bb6b4`. RCC base = `0x40023800`.

Основные записи в `0x080bb6b4`:

- reset APB2/APB1 через RCC offsets `0x10`/`0x14` (`0xffff`, затем 0), поэтому
  предыдущее состояние TIM8 не сохраняется;
- `RCC_CR=0x81`, `RCC_CFGR=0`, `RCC_CIR=0`;
- HSE/HEXT enable: `0x080bb6fa..0x080bb700` устанавливает CR bit16;
  `0x080bb708..0x080bb718` ограниченно ждёт HSERDY bit17;
- `0x080bb71c..0x080bb732`: HPRE=0, PPRE1=7 (/16), PPRE2=7 (/16);
- `0x080bb960` настраивает и включает PLL.

PLL setup в `0x080bb960`:

```c
if (RCC_CR & HSERDY) {
    RCC_PLLCFG.PLLRCS = 1;            // HEXT
} else {
    RCC_PLLCFG.PLLRCS = 0;            // HICK
}
PLLMS = 4;                            // bits 0..3
PLLNS = 480;                          // bits 6..14
PLLFR = 2;                            // bits 16..18 => /4
RCC_CR.PLLON = 1;
bounded_wait(RCC_CR & PLLRDY);
if (PLL ready) {
    RCC_CFGR.SW = 2;                  // PLL
    bounded_wait(RCC_CFGR.SWS == 2);
} else {
    RCC_CFGR.SW = 0;                  // HICK failure path
}
```

HICK и HEXT numeric constants оба равны 8 MHz: `0x080bbba8` возвращает HICK,
а literal `0x080bbb1c` используется для HEXT. Поэтому HEXT-ready выбирает другой
источник, но не меняет результат 240 MHz при одинаковых PLL fields.

### Unicorn execution

`clock_domains.py` исполняет реальный `0x080bb6b4`, clock getter
`0x080bbab0`, divider selector `0x080bba4c` и clock selector `0x080bb7b4`.
Синтетические RCC read hooks моделируют HSERDY, PLLRDY и SWS. Получено:

| HSERDY | PLLRDY | RCC_PLLCFG | SYSCLK | Timer selectors 6/8 |
|---|---|---:|---:|---:|
| false | true | `0x00027804` (HICK) | 240 MHz | 30 MHz / 30 MHz |
| true | true | `0x00427804` (HEXT) | 240 MHz | 30 MHz / 30 MHz |
| false | false | `0x00027804` | 8 MHz | 1 MHz / 1 MHz |

Для обеих успешных branches `RCC_CFGR=0x0000fc0a`: SW=SWS=2, PPRE1=PPRE2=7,
HPRE=0. AHB/APB selectors возвращают `[1,16,16]`.

Clock selector results 0..8 в успешных branches:

```text
[8 MHz, 8 MHz, 0, 240 MHz, 30 MHz, 15 MHz, 30 MHz, 15 MHz, 30 MHz]
```

Selectors 6 и 8 вычисляют TMRCLK1/TMRCLK2. В их телах
`0x080bb814..0x080bb836` и `0x080bb858..0x080bb87a` есть явное умножение на 2;
`0x080bbb20` в этом build возвращает 2. На m74_9 используется AT32F435; это
независимо согласуется с AT32F435/437 `AT32_TMRCLK1/2 = PCLK * 2` при APB
divider !=1. Специального STM32 TIMPRE/HCLK режима к этой AT32 модели не
применяется.

### Конкретный failure branch

PLL-not-ready — не «общее неизвестно», а отдельный вычисленный режим:
SYSCLK=8 MHz, HCLK=8 MHz, PCLK1=PCLK2=0.5 MHz, оба timer input=1 MHz.
С теми же PSC это дало бы TIM2=TIM8=33.333… kHz, TIM13=62.5 kHz,
TIM5=8.333… kHz. Тогда threshold122=3.66 ms, а TIM8 delay30=900 µs.
Это failure-only значения, не нормальный stock режим. Сам факт PLL ready на
hardware бинарём не гарантируется; обе успешные HSE alternatives и failure branch
выполнены отдельно именно для разделения software model и silicon status.

## 2. Все найденные TIM8 CR1/PSC/ARR write paths

TIM8 base = `0x40010400`, CR1=`+0x00`, PSC=`+0x28`, ARR=`+0x2c`.
Поиск включал direct literal, computed base (`TIM2+0x10400`), generic timer tables
и descriptor-driven writers. RCC APB2 reset выполняется до этих writers.

### 2.1 Capture path не настраивает TIM8

`0x080109c4` вызывает `0x0801093c` только для TIM2/TIM5/TIM13.
`0x08005eec` пишет TIM8 CNT/CCR1/DIER/SR, но не CR1/PSC/ARR.
`0x08005de4` пишет CNT/CCR2, но не CR1/PSC/ARR.
`0x08006028`, `0x0800634c`, `0x08006490` используют DIER/SR, не CR1/PSC/ARR.
Unicorn journal для `0x08005eec` не содержит ни одной записи в эти три регистра.

### 2.2 Descriptor engine init: фактический PSC=29

Descriptor table = `0x0804db14`, timer pointer table = `0x0804dad8`.
TIM8 descriptors 27/28/29 находятся по `0x0804dc58/64/70`; их timer index=7
указывает на TIM8. Descriptor 27 имеет PSC field 29 по `0x0804dc5c`.

`0x080afd3c` проходит все 51 descriptor. При установленном descriptor bit0 он
вызывает generic init `0x08012a08`; при bit1 вызывает `0x08012c70`.
`0x080afd3c` вызывается из engine init `0x08094e4c`. Descriptor 27 имеет bit0=1,
поэтому PSC init достижим и исполнен.

В `0x08012a08`:

- `0x08012a96`, `0x08012a9e`, `0x08012aac`, `0x08012ab4` — CR1 field clears;
- `0x08012abe` — запись descriptor+4 в PSC;
- `0x08012ac6` — EGR.UG.

В `0x08012c70`:

- `0x08012cf2` — ARR.low16;
- `0x08012d62` — полный ARR в другой branch;
- `0x08012cfa`, `0x08012d02`, `0x08012d0a`, `0x08012d22` — CR1 OPM/UDIS/ARPE/CEN;
- другие writes этого generic scheduler относятся к CNT/CCR/DIER/SR.

`0x08012e5c` — generic stop/disable path; `0x08012eae` очищает CR1.CEN.
Он не пишет PSC/ARR.

Полный реальный descriptor loop в Unicorn от `0x080afd3c` до `0x080afd86` дал:

```text
TIM8 CR1 = 0x81       // ARPE | CEN
TIM8 PSC = 29
TIM8 ARR = 0xffff
```

Отфильтрованный machine-code MMIO log:

```text
0x08012abe -> TIM8_PSC = 29
0x08012cf2 -> TIM8_ARR = 0xffff
0x08012d0a -> TIM8_CR1 = 0x80
0x08012d22 -> TIM8_CR1 = 0x81
```

ARR не является постоянной величины всего runtime: последующие вызовы
`0x08012c70` могут записывать другие значения. PSC=29 при этом исходит из
fixed descriptor и найденный scheduler PSC не переписывает.

### 2.3 Другие generic writers без доказанного TIM8 вызова

`0x0801093c` теоретически может получить TIM8 из timer table и записать PSC/ARR,
но найденные вызовы из `0x080109c4` выбирают только TIM2/TIM5/TIM13.

`0x08008fa8` содержит TIM8 branch и инструкции PSC=23 (`0x08008ff6`),
ARR=9 (`0x08009018`) и CR1 writes. Однако единственный найденный caller
`0x08009a28` передаёт selector 6, который выбирает TIM7, не TIM8; Unicorn
подтверждает запись PSC=23 именно в TIM7 и отсутствие записи в TIM8.
Этот potential generic branch не использован для найденного TIM8 init и не меняет
доказанный PSC=29.

## 3. Связанные stock domains и conversion consequences

### TIM2 filter

`delta2=(uint16_t)(current2-previous2)` при TIM2=1 MHz:

```text
121 ticks = 121 µs = 484 NT -> reject
122 ticks = 122 µs = 488 NT -> accept
```

16-bit filter wrap = 65.536 ms = 262144 NT. Полный 32-bit TIM2 wrap =
4294.967296 s, но stock short filter всё равно использует только low16 delta.

### TIM8 delay и timeout

TIM8=1 MHz после descriptor init:

```text
TIM8_CCR1 = low16(TIM8_CNT + 30) -> задержка 30 µs = 120 NT
TIM8_CCR2 = low16(snapshot + high)
```

TIM2 и TIM8 имеют одинаковый tick, поэтому high/low numeric values не требуют
масштабирования между ними. При ARR wrap/позднем ISR время callback не равно
автоматически 30 µs от physical edge; 30 µs — compare interval в timer domain,
без NVIC и capture latency.

### TIM13 и TIM3/TIM10 PSC

TIM13=1.875 MHz. `delta13` измеряется в его low16 ticks; wrap =
65536/1875000 = 34.9632 ms.

`p=delta13-(delta13>>5)` — PSC, а не время. При нормальном clock:

```c
TIM3_or_TIM10_tick_hz = 30000000 / (p + 1);
```

Например delta13=122 даёт p=119 и 250 kHz. Это численно совпадает с TIM5 tick,
но не доказывает постоянную синхронность таймеров: p меняется от входного delta,
а EGR/CNT restore влияет на фазу.

## 4. Ограничения модели

- Нормальные 240/30 MHz доказаны для software clock configuration и обеих 8 MHz
  PLL source branches. Сам факт oscillator lock — вход синтетической модели.
- Unicorn не free-running считает CNT и не моделирует compare latency, RCC
  propagation delay или аналоговый HSE. Все ready/SWS inputs явно задаются.
- Динамический TIM8 ARR и runtime ordering не сводятся к начальному `0xffff`.
- Частота current rusEFI NT=4 MHz взята из текущего source config и не является
  дополнительным доказательством о stock hardware.
- Эти результаты не доказывают PF8/PB8 electrical coupling или TIM13->TIM2
  internal trigger; они закрывают только clock/tick white spot.

## 5. Воспроизведение

```sh
/opt/homebrew/bin/python3.14 docs/.m749_stock_vrs/timers/clock_domains.py
```

Скрипт записывает `clock_domains_results.json` и содержит assertions для PLL
branches, selectors, PSC/ARR capture init, TIM8 descriptor init, threshold122=488
NT и delay30=120 NT. Используется Unicorn 2.1.4, исполняется исходный stock
Thumb-2 machine code; вычисления не подменяют stock functions.
