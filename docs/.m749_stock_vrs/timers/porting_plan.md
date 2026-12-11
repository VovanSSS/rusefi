# Портирование stock digital crank path на текущий m74_9

## Рамки и вывод

Это анализ и план, не изменение production. Stock-доказательства взяты из
`analysis.md` и исполнения исходного machine code в `unicorn_timers.py`.
Текущий rusEFI путь проверен по исходникам в рабочем дереве.

Главный вывод: для логического parity декодера не нужно копировать стоковую
цепочку TIM2/TIM13/TIM8/TIM3/TIM10. Нужны одинаковые selected-edge timestamps,
правила accept/reject и timeout-события. Их большая часть может работать поверх
существующего EXTI timestamp. Аппаратный capture на TIM13 нужен только для
устранения EXTI latency/quantization и точного register-level поведения.
Записи в TIM3/TIM10 PSC не нужны для decoder parity и опасны без отдельного
timer ownership: в текущем m74_9 TIM3 включён как PWM.

В текущем дереве нет `angle_clock.cpp`, `EFI_ANGLE_CLOCK`, `angleClockOnTooth`
или другой реализации отдельного angle clock. `mainTriggerCallback()` использует
angle queue и TIM5 scheduler. Исторические комментарии про TMR2 fires в
`hw_layer/ports/at32/interrupt_priority.h` не соответствуют отсутствующему коду;
этот план не предполагает, что старый angle clock всё ещё существует.

## 1. Точный текущий путь

### 1.1 Capture, timestamp, polarity

Board default: `firmware/config/boards/m74_9/board_configuration.cpp:147`
назначает `triggerInputPins[0]=Gpio::F8`. Tune `21129.msq` задаёт
`invertPrimaryTriggerSignal="Falling"`, `trigger_type="60-2"` и
`useNoiselessTriggerDecoder="no"`.

Путь по коду:

```text
PF8, оба фронта
  -> extiTriggerTurnOnInputPin()
     firmware/hw_layer/digital_input/trigger/trigger_input_exti.cpp:49-63
     PAL_EVENT_MODE_BOTH_EDGES
  -> efiExtiEnablePin()
     firmware/hw_layer/digital_input/digital_input_exti.cpp:67-106
     PAL_MODE_INPUT, регистрация channel/callback
  -> Vector9C (EXTI9_5) -> handleExtiIsr(8)
     digital_input_exti.cpp:275-292,314-320
       extiGetAndClearGroup1()
       level = palReadLine(channel.Line)
       timestamp = getTimeNowNt()
       queue.push({timestamp, 8, level})
       NVIC->STIR = I2C1_EV_IRQn
  -> STM32_I2C1_EVENT_HANDLER
     digital_input_exti.cpp:237-269
       32-entry queue -> shaft_callback(..., timestamp, level)
  -> shaft_callback()
     trigger_input_exti.cpp:24-37
       rise = level
       hwHandleShaftSignal(0, rise, timestamp)
  -> hwHandleShaftSignal()
     trigger_central.cpp:528-545
       boardRawTriggerEdge() до любого filter
       startup/self-stim/input-enable gates
  -> handleShaftSignal(int, bool, efitick_t)
     trigger_central.cpp:616-681
       invertPrimaryTriggerSignal -> trigger_event_e
       useful-edge selection
  -> TriggerCentral::handleShaftSignal()
     trigger_central.cpp:953-1138
       debounce/noise/timing gates -> decodeTriggerEvent()
```

Timestamp — не TIM13_CCR1. `getTimeNowNt()` (`firmware/util/efitime.cpp:19-21`)
вызывает `WrapAround62::update(getTimeNowLowerNt())`.
`getTimeNowLowerNt()` читает `SCHEDULER_TIMER_DEVICE->CNT`
(`ports/stm32/microsecond_timer_stm32.cpp:103-107`), где scheduler device — TIM5
(`ports/stm32/port_mpu_util.h:25-32`). NT = 4 MHz, 4 tick/us. `WrapAround62`
расширяет wrapping 32-bit TIM5 counter до 64-bit `efitick_t`
(`libfirmware/util/include/rusefi/rusefi_time_wraparound.h:16-37`).

Порядок в fast IRQ существенен: сначала читается level, затем timestamp. Это
software timestamp после IRQ entry, а не аппаратный capture в момент фронта.
Level сохраняется в том же queue entry, поэтому поздний handoff не перечитывает
уже изменившийся PF8.

Приоритеты: EXTI fast capture = 0, I2C1_EV handoff = 4, TIM5 executor = 5
(`ports/at32/interrupt_priority.h:38-71`).

Полярность на 60-2:

- `TT_TOOTHED_WHEEL_60_2` создаёт `SyncEdge::RiseOnly`
  (`decoders/trigger_structure.cpp:682-683`);
- `isUsefulSignal()` пропускает только logical rising
  (`trigger_simulator.cpp:21-27`);
- physical falling даёт `isRising=false`; при `invert...=true` он превращается
  в `SHAFT_PRIMARY_RISING` и принимается (`trigger_central.cpp:624-632`);
- physical rising становится logical falling и отбрасывается.

Таким образом текущий tune выбирает physical falling как decoder edge. Stock
initial CC1P=0/rising — лишь начальное состояние; stock mode rearm меняет CC1P.
Нельзя вывести обязательную смену текущего tune из одного stock initial bit.

### 1.2 Debounce, noise и decoder

Порядок после mapping:

1. При выключенном `useNoiselessTriggerDecoder` неполезная полярность
   отбрасывается ещё в `trigger_central.cpp:659-668`.
2. `TriggerCentral::handleShaftSignal()` выполняет debounce
   (`:966-978`). `EFI_TRIGGER_DEBOUNCE` по общему default равен TRUE
   (`:44-46`), но m74_9 не назначает `custom_board_triggerDebounceUs`.
   `get_board_override_result(..., 0)` возвращает 0, поэтому фильтр фактически
   не работает. Кодовый debounce — per-polarity и сравнивает `efitick_t`
   timestamp; это не stock modulo-16 delta.
3. Accumulator noise filter запускается только при
   `useNoiselessTriggerDecoder=true` (`:985-994`). Текущий tune отключает его.
   Алгоритм `TriggerNoiseFilter::noiseFilter()` (`:712-766`) использует
   accumulated same-polarity periods, gap scaling и границы 2/3..5/4; он не
   является stock sticky-noise моделью.
4. `isToothExpectedNow()` (`:847-912`) при RPM>1000 отбрасывает doubled edge,
   если estimated advance от последнего tooth <0.5°. Остальные timing errors
   обычно только логируются. Это angle-domain gate, не fixed threshold 122.
5. `TriggerDecoderBase::decodeTriggerEvent()` получает исходный timestamp.
   `trigger_decoder.cpp:576-587` вычисляет signed-width `efitick_t` разницу,
   ограничивает её 10 секундами и сохраняет в 32-bit `toothDurations[0]`.
   Текущий decoder не делает stock `(uint16_t)(current - previous)`.

Board hooks `custom_board_syncAcceptToothLoss` и
`custom_board_syncGapAnchorCorrection` включены на m74_9 в диапазоне
cranking..7000 rpm (`board_configuration.cpp:968-996`). Они меняют sync/phase
после input path, но не реализуют stock short filter, sticky noise или CC2
source1.

### 1.3 Scheduling и angle clock

После успешного decode `TriggerCentral::handleShaftSignal()` вызывает:

- `rpmShaftPositionCallback()`;
- `tdcMarkCallback()`;
- `mainTriggerCallback(triggerIndex, timestamp, correctedPhase, nextPhase)`
  (`trigger_central.cpp:1068-1118`).

`mainTriggerCallback()` (`engine_cycle/main_trigger_callback.cpp:232-280`)
вызывает fuel, `TriggerScheduler::scheduleEventsUntilNextTriggerTooth()` и
spark logic. `TriggerScheduler` переносит due angle events в time scheduler
(`system/timer/trigger_scheduler.cpp:112-180`).
`getTimeAfterAngle()` использует `oneDegreeUs * angle`
(`engine_cycle/rpm_calculator.cpp:434-450`). Исполнение идёт через
`SingleTimerExecutor` и TIM5 CC1 (`single_timer_executor.cpp:122-198`,
`microsecond_timer_stm32.cpp:22-60`). Отдельного angle-clock timestamp или
TMR2 compare path в текущем коде нет.

## 2. Stock -> текущий rusEFI: что именно переносить

Сокращения: **logic** — требуется для одинакового потока decoder events;
**full** — требуется для полной stock state/timeout модели; **driver** — нужен
board-specific timer/ICU код.

| Stock механизм | Текущее состояние | Обязательность и реализация |
|---|---|---|
| TIM2 PB8 capture + TIM13 PF8 capture; также TIM3_CNT/TIM5_CNT | Один PF8 EXTI, оба фронта; NT/TIM5 timestamp | Для logic достаточно одного физически правильного selected-edge stream. Два независимых capture не нужны, если это один и тот же логический сигнал. Точный dual-capture parity невозможно предположить без PB8 signal path. Аппаратный TIM13 timestamp требует driver. |
| Stock initial rising; mode rearm меняет CC1P | Physical falling -> logical rising на RiseOnly 60-2 | Для logic сохранить текущий selected falling; не копировать initial rising как постоянную настройку. Для полного state parity CC1P управляется mode/rearm в driver. |
| PB8 level gate: mode 0 reject, 1 high, 2 low, 3 any | Есть captured PF8 level и useful-edge filter; нет отдельной mode gate | Не нужен, если useful-edge selection уже даёт тот же поток. Нужен для full stock mode parity. Приближение возможно на EXTI `Level`, но это PF8 в fast IRQ, не PB8 в TIM8 CC1 ISR. Точная копия требует PB8 input и чтения в соответствующий момент. |
| TIM8 CC1 delay=30 после TIM2 capture | STIR handoff без fixed compare delay | Для arithmetic logic не нужен: исходный timestamp сохраняется. Для full нужен из-за порядка CC1/CC2, wait/countdown и отмены pending CC2. Можно логически моделировать через scheduler, но точный compare path требует driver. По `clock_domains.md`: TIM8=1 MHz, поэтому delay30=30 µs=120 NT. |
| `delta2=(uint16_t)(current2-previous2)` и такой же modulo16 delta13 | Decoder использует широкую разницу и 10 s clamp; debounce не modulo16 | Для stock filter parity обязателен явный cast к `uint16_t` внутри нового filter, не глобальная замена decoder arithmetic. Работает поверх EXTI timestamp, но numeric threshold требует согласования tick domain. |
| Short threshold `delta2 < 122`; 121 reject, 122 accept | Debounce inactive; noiseless off; есть только неэквивалентные angle/timing gates | Обязателен для stock accept/reject parity. Можно реализовать поверх EXTI. Нельзя заменить текущим `custom_board_triggerDebounceUs`: оно per-polarity и без stock state. По `clock_domains.md`: TIM2=1 MHz, поэтому 122=122 µs=488 NT. |
| Sticky `noise=1`; accept не очищает; позже пропускает delta13/PSC, но callback идёт | Есть drop counters и отдельный noiseless accumulator; нет такого latch | Для decoder-only accept/reject stream latch сам по себе не обязателен. Для full обязателен: влияет на последующие delta13/PSC и используется stock decoder path. Реализуется чисто в software. |
| `p=delta13-(delta13>>5)` -> TIM3/TIM10 PSC + EGR.UG + restore CNT | Нет такого вычисления; TIM3 PWM=TRUE, TIM10 PWM=FALSE | Для decoder parity не нужно. Для full сначала вычислять `p` в software и сравнивать с Unicorn. Записи в TIM3 запрещены в предлагаемом default без снятия PWM ownership. Фактические PSC writes нужны только при переносе связанного stock timer/angle-clock механизма; тогда нужен driver. |
| TIM8 CC2 timeout, timestamp=TIM2_CNT, source=1 | Есть >1 s desync и другие timeout/RPM checks, но нет synthetic decoder event на stock high threshold | Для full обязателен, если stock gap/timeout events участвуют в decode. Логически можно планировать на существующем TIM5 executor с cancellation на CC1 и saved event timestamp. Для точного TIM8 CC2 нужен compare driver. Не вызывать `hwHandleShaftSignal()` как для hardware edge: это загрязнит raw counters и повторно запустит input filter. |
| `high=clamp(period*(gain+128)>>7,122,39990)`, `low=clamp(period*(128-gain)>>7,122,39990)` | Нет этих формул; sync ratios/debounce/noiseless — другие алгоритмы | Нужны для full adaptive threshold/timeout parity; это чистые вычисления поверх timestamp. Формулы в stock analysis относятся к nominal path; implementation должен покрыть gain/state/noise branches теми же stock vectors, а не свести все пути к двум строкам без проверки. |
| CC1 accept/reject очищает pending CC2IF до CC2 dispatch | Нет TIM8 pending model | Для full обязательно сохранить ordering/cancellation semantics. В TIM5 logical модели это cancellation/rearm policy timeout slot, а не эмуляция SR ради самой SR. |

### Нерешённые hardware-only вопросы

Binary и текущие исходники не доказывают:

- электрическую связь PF8 и PB8 или наличие stock TIM2 signal на PB8;
- работу AF9 capture на конкретном кремнии и фактический путь цифрового фронта;
- TIM13->TIM2 internal trigger: в inspected stock init SMCR=0, такой связи из
  кода не видно;
- oscillator/PLL lock на hardware; нормальные clock domains и отдельный failure
  branch восстановлены в `clock_domains.md`;
- compare latency, ISR ordering на hardware и поведение при одновременном capture
  и overflow;
- analog VR zero crossing и механический TDC;
- влияние TIM3/TIM10 PSC writes на реальные stock outputs;
- безопасность repurposing TIM3/TIM8 на текущем ECU только по названию
  `PWM_USE_*`: нужен статический ownership review всех callers при реализации.

## 3. Минимальная архитектура: stock logical filter поверх EXTI

Цель: одинаковые selected-edge events и adaptive accept/reject/timeout logic,
без нового capture/compare peripheral driver.

### Компоненты

1. Новый board-local pure/stateful модуль, предлагаемое имя:
   `firmware/config/boards/m74_9/m74_9_stock_trigger_filter.{h,cpp}`.
   Состояние: previous capture low16, previous delta13, threshold, gain, sticky
   noise, wait/countdown и timeout slot. Он не читает TIM2/TIM13/TIM8/TIM3/TIM10.

2. Один default-accept hook до decoder, например
   `boardAcceptTriggerEdge(signal, timestamp)`:
   - объявление рядом с `trigger_central.h` hooks;
   - weak default в `trigger_board_hooks.cpp`/`trigger_central_hooks.inc`;
   - вызов после polarity mapping в `handleShaftSignal(int, bool, efitick_t)`,
     но до `isUsefulSignal()` в `trigger_central.cpp:659`, если stock filter
     должен видеть оба фронта;
   - default `true` сохраняет остальные boards.

   Если сознательно фильтруются только useful edges, hook можно поставить после
   useful-edge check, но это другой input contract и требует отдельных vectors.

3. Использовать существующие `ExtiQueueEntry::Timestamp` и `Level`.
   `delta2/delta13` вычисляются как `uint16_t` от выбранного capture stream.
   Использование одного PF8 timestamp для обоих полей должно быть названо
   single-capture approximation, а не доказанным stock dual-timer parity.

4. Оставить текущие inversion, 60-2 RiseOnly, decoder и downstream scheduling.
   Debounce остаётся 0, `useNoiselessTriggerDecoder=no`, чтобы не добавить
   второй неэквивалентный фильтр последовательно без анализа.

5. Для timeout использовать существующий `engine->scheduler`/TIM5:
   - dedicated `scheduling_s` в board module;
   - arm по `high`, cancel/rearm по правилам CC1;
   - callback получает saved logical timestamp, а не время позднего executor;
   - нужен internal entry с явным `TriggerEventOrigin::Timeout`, который идёт в
     decoder, минуя `boardRawTriggerEdge()` и повторный stock filter;
   - нельзя просто синтезировать hardware call через `hwHandleShaftSignal()`.

6. TIM8 delay30 и TIM3/TIM10 PSC registers в minimal не копируются. `p` можно
   вычислять и проверять как часть state model, но не записывать в PWM TIM3.
   Старый angle clock не воссоздаётся: после decode продолжает работать текущий
   TIM5 scheduler.

Ограничение minimal: это algorithmic parity по выбранным synthetic inputs, не
cycle-accurate или hardware-timestamp parity. По `clock_domains.md` нормальный
stock TIM2 tick=1 MHz, поэтому threshold122=488 NT; conversion не распространяется
на PLL failure branch или на TIM13/TIM5 без их собственных коэффициентов.

## 4. Полная архитектура: board-specific capture/compare + общая state machine

Цель: воспроизвести также capture delay, polarity rearm, CC2/source1 и регистрные
границы, оставив общий decoder неизменным.

### Предлагаемые файлы и символы

- `m74_9_stock_trigger_filter.{h,cpp}` — общая pure state machine, одинаково
  вызываемая из EXTI minimal и timer full вариантов.
- `firmware/config/boards/m74_9/m74_9_stock_crank_timer.{h,cpp}` — прямой
  board-specific register driver, не общий trigger core.
- `firmware/hw_layer/ports/stm32/stm32_icu.cpp` — существующий
  `getIcuParams(Gpio::F8)` уже знает TIM13_CH1/AF9, но это только pin selector,
  не готовый trigger driver.
- `ports/at32/at32f4/cfg/mcuconf.h` и `ports/at32/AT32F4xx/at32_isr.h` —
  ownership/vector configuration при реализации.
- `trigger_central.cpp` / `trigger_central.h` — только узкий internal entry для
  `NormalCapture`/`Timeout`, без board register operations.

### Capture

- TIM13_CH1/PF8/AF9, PSC/ARR и CC1P/CC1E/CC1IE принадлежат driver.
- TIM13 ISR входит в stock-compatible capture handler, сохраняет CCR1 и нужный
  second timestamp domain, затем arms CC1 delay.
- PB8/TIM2 добавляется только как явно отдельный input contract. Пока binary не
  доказывает PB8 signal path, full single-PF8 вариант обязан маркировать общий
  timestamp как approximation. Нельзя создать «два stock capture» двумя чтениями
  одного CCR и выдать их за независимые измерения.
- Если нужен только лучший timestamp, TIM13 capture может сразу поставлять
  `NormalCapture` в общий filter; TIM2/TIM8 не обязательны.

### TIM8 CC1/CC2 и вектора

Текущий mcuconf: `STM32_ICU_USE_TIM13=FALSE`, `STM32_PWM_USE_TIM8=TRUE`.
AT32 объединяет TIM8_UP/TIM13 на IRQ44/`VectorF0` и называет его только
`STM32_TIM8_UP_HANDLER` (`at32_isr.h:141-158`). ChibiOS STM32 ICU не имеет TIM13
ISR body: при включении без suppress получается `#error`
(`hal_icu_lld.c:414-418`). Поэтому «включить `STM32_ICU_USE_TIM13`» недостаточно.

Full driver должен явно выбрать один вариант:

- combined `VectorF0` dispatcher с разбором TIM8_UP/TIM13 SR/DIER;
- либо доказанно unused TIM8 PWM + compile-time suppression и sole ownership;
- отдельный TIM8_CC IRQ46/`VectorF8` dispatcher для CC1/CC2.

Нельзя безусловно установить `STM32_TIM8_SUPPRESS_ISR`: текущий PWM driver уже
публикует handlers (`hal_pwm_lld.c:321-362`). Нельзя молча переназначить TIM3:
`STM32_PWM_USE_TIM3=TRUE` в текущем mcuconf.

Driver использует:

```c
ccr1 = (uint16_t)(capture_cnt + delay);
ccr2 = (uint16_t)(last_snapshot + timeout);
delta2 = (uint16_t)(current2 - previous2);
delta13 = (uint16_t)(current13 - previous13);
p = delta13 - (delta13 >> 5);
```

SR W0C, DIER enable, CC1-before-CC2 и отмена pending CC2 должны быть частью
driver contract. При порте только логики достаточно соблюдать эквивалентный event
ordering; регистры ради регистров не нужны.

### Decoder и scheduling

Full timer path вызывает тот же internal decoder entry, что и minimal. Timeout
имеет source=1 и timestamp из saved capture-time counter, не executor now.
После decode остаются текущие `mainTriggerCallback()`, angle queue и TIM5
executor. Stock TIM3/TIM10 PSC algorithm можно исполнять как software state
без hardware writes. Реальные PSC/angle-output timers — отдельный проект после
ownership и clock-model проверок, не скрытая часть crank input port.

## 5. Проверки после реализации

Сейчас production и host tests не изменяются. Ниже — обязательный тестовый
контракт для будущего патча.

### Host

Предлагаемый `unit_tests/tests/trigger/test_m749_stock_trigger_filter.cpp`:

- `shortDelta121RejectsAnd122Accepts`;
- `deltaUsesModulo16AcrossWrap` (`0xfffe -> 0x007e` даёт 128);
- `zeroDeltaSkipsPscButMayAcceptAtThresholdZero`;
- `noiseLatchSkipsDelta13AndPscButStillDeliversCallback`;
- `mode1HighMode2LowAndMode3IgnoresLevel`;
- `singleCaptureFallbackIsExplicit` — два использования одного timestamp не
  считаются независимым PB8/TIM13 proof;
- `physicalFallingBecomesUsefulRise60_2` для текущего tune;
- `debounceRemainsInactiveWithoutBoardHook`;
- `highLowGainAndClampVectors` — gain 0/128, нижняя/верхняя clamp и nominal
  points;
- `acceptedCc1CancelsTimeout`, `rejectedCc1RearmsTimeout`;
- `cc2TimeoutProducesSource1WithSavedTimestamp`;
- `waitCountdownExpiresThenCallsBack` — cumulative callbacks 0,1,2;
- `timeoutDoesNotReachRawHardwareLogger`;
- `bothCaptureAndTimeoutPendingUseStockOrdering`;
- `currentAngleSchedulingReceivesOriginalEdgeTimestamp`.

Существующие `test_m749_board_hooks.cpp` и `test_trigger_noiseless.cpp`
покрывают другой debounce/noise алгоритм и не должны использоваться как
доказательство stock parity. `libfirmware/util/test/test_wraparound.cpp` уже
покрывает расширение NT counter; отдельно тестируется low16 stock filter wrap.

Команды после реализации:

```sh
cd unit_tests
./test.sh M749StockTriggerFilter
./test.sh trigger
```

### Unicorn differential oracle

`unicorn_timers.py` уже исполняет stock machine code и подтверждает 121/122,
wrap, sticky noise, mode/PB8, PSC=119 при delta13=122, CC2 source1 и CC1/CC2
ordering. Его synthetic trace должен стать oracle для host state machine:

1. Одинаковые входные capture/level/timeout sequences подаются в stock Unicorn
   и в host implementation.
2. Сравниваются accept/reject, callback count, previous captures, delta2/delta13,
   sticky noise, `p`, timeout/source и порядок callback.
3. Отдельно записываются intentional differences minimal: нет TIM8 delay, нет
   реальных PSC writes, общий PF8 timestamp, TIM5 timeout вместо TIM8 CC2.
4. Для full driver Unicorn MMIO trace проверяет AF9, CC1P/CC1E/CC1IE, DIER/SR,
   low16 wrap, CC1 delay, CC2 timeout и vector order. Это проверка register
   writes, не доказательство hardware connectivity или timing.

Board compile после будущего implementation:

```sh
bash firmware/config/boards/m74_9/compile_m74_9.sh
```

Он проверит ownership/vector/link конфликты, но не заменит differential tests и
не докажет аппаратный путь.

## 6. Рекомендуемый порядок

1. Вынести pure stock filter state machine и прогнать host/Unicorn vectors.
2. Подключить minimal hook к существующему EXTI timestamp, сохранив текущую
   falling->RiseOnly полярность и отсутствие дополнительных filters.
3. Добавить TIM5 logical timeout/source1 с cancellation и saved timestamp.
4. Только если нужен аппаратный timestamp или точная CC1/CC2 ordering —
   добавлять board-specific TIM13/TIM8 driver с explicit vector ownership.
5. Не переносить TIM3/TIM10 PSC writes и не воссоздавать angle clock, пока не
   поставлена отдельная задача на stock output/angle timing. Для crank decoder
   parity они не требуются.
