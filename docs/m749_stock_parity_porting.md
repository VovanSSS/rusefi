# M74.9: план stock parity для L9779 VRS и триггера 60-2

## Область и критерий

Это анализ будущих доработок, а не применённый production patch. Использованы
текущие исходники rusEFI, I865LB52 full flash с SHA-256
`ac052cd5cacf0385b4c2de794f6b1ad476e3f9f1badab5b8c54619854e428b39`,
Ghidra 12.2 и исполнение фактического Thumb-2 в Unicorn 2.1.4.

Цель — одинаковые VRS control bytes и stock-эквивалентная логика trigger events.
Нужно различать:

1. **VRS byte parity:** точные управляющие байты L9779.
2. **Algorithmic parity:** одинаковые accept/reject, timeout, sync, cam-half и
   downstream phase decisions на одинаковом synthetic входе.
3. **Register/hardware parity:** те же capture/compare регистры и аппаратные
   timestamps. Это отдельный, более крупный вариант, не требуемый для одной только
   логики декодера.
4. **Mechanical calibration:** `globalTriggerAngleOffset` и механическая ВМТ не
   выводятся из алгоритмического parity.

Production source и tune не изменены.

## 1. L9779: необходимые управляющие байты

Текущий `L9779::vrs_configure()` в
`firmware/hw_layer/drivers/gpio/l9779.cpp:2534` пишет только CONFIG1=`02` и
CONFIG5=`d8`. Stock выполняет следующие VR-related записи:

| Регистр | Stock | Текущий rusEFI | Требуемое действие |
|---|---:|---:|---|
| CONFIG1 | `02` | Пишется `02` | Нет |
| CONFIG3 | `00` | Не пишется; reset `08` | Явно писать `00` для полного byte parity |
| CONFIG5 | `1a` | Пишется `d8` | Изменить на `1a` |
| CONFIG7 | `43` | Не пишется; reset `50` | Писать `43` для строгого stock byte parity |

Итоговые кадры с существующей odd parity:

```text
0405 0c01 1434 1c87
```

Функционально:

- CONFIG1 уже выбирает full adaptive;
- функциональные CONFIG3 `[1:0]` уже равны нулю после reset, но stock очищает и
  reserved bit3;
- CONFIG5 mode `11`, то есть auto hysteresis + auto time filter, одинаков у обоих;
  отличаются код `VRS_HYST` (`010` против `000`) и reserved `[7:6]`;
- CONFIG7 bit4 у стока равен нулю, оставляя адаптивный фильтр `Tn/32`; reset
  rusEFI `0x50` имеет bit4=1 и, согласно VRS note к Table 44, выбирает
  фиксированный фильтр около 4 мкс.

CONFIG7 является смешанным регистром: полный байт `43` также выбирает CPS mode и
включает low-battery функции OUT13/OUT14. Вариант `40` очистил бы только VR-related
bit4 при прочих reset-битах, но не был бы полным stock byte parity. Для заявленного
строгого критерия выбран `43`, с обязательным учётом его не-VR эффектов.

Минимальное будущее изменение ограничивается `vrs_configure()`: четыре записи с
существующей проверкой ошибки после каждой, обновлённые log/comments. Существующие
boot, ignition re-init и config-wipe heal уже вызывают эту функцию.

### Что не менять в VRS patch

- SPI frame, mode 3, MSB first, CS PE12 и parity helpers уже совпадают.
- SPI clock не управляет внутренним VRS-алгоритмом. Текущий BR4 при APB2=144 MHz
  даёт допустимые 4.5 MHz; stock BR4 при восстановленном нормальном PCLK2=15 MHz
  даёт 468.75 kHz. При APB2=144 MHz точное 468.75 kHz недостижимо power-of-two
  divider (144 MHz / 468.75 kHz = 307.2). Менять транспорт и WDA burst timing для
  VRS parity не требуется.
- Не добавлять RPM ramp или периодические VRS writes.
- Не менять CONFIG6, RESPTIME или WDA policy как часть VRS parity.

Полный chip parity шире VRS. Например, stock CONFIG6=`0a` против rusEFI `06`
различает VDD5_UV reset/WDA fault policy, а stock RESPTIME=`03` против rusEFI `0a`
меняет watchdog window. Это отдельные safety-решения, а не VR control bits. Полный
inventory всех 15 stock initial записей находится в
`docs/.m749_stock_vrs/spi/full_chip_comparison.md`.

## 2. Текущий rusEFI путь и принципиальные отличия

Текущий m74_9 использует:

```text
PF8 both-edges EXTI
  -> fast IRQ: level + расширенный TIM5 NT timestamp (4 MHz)
  -> 32-entry queue -> I2C1_EV handoff
  -> invertPrimaryTriggerSignal=Falling
  -> physical falling становится logical rising для 60-2 RiseOnly
  -> central filters -> generic decoder -> TIM5 scheduler
```

Stock использует TIM2_CC1/PB8, отдельный TIM13_CH1/PF8 capture, TIM8 CC1 filter и
TIM8 CC2 timeout. Но для algorithmic parity нужно воспроизвести события и решения,
а не обязательно сами регистры.

| Область | Stock | Текущий rusEFI | Доработка |
|---|---|---|---|
| Выбранный фронт | Начальный rising, затем mode/rearm меняет CC1P | Physical falling -> logical rising | Сохранить текущий selected falling; начальный stock rising не является постоянной настройкой |
| Short filter | `uint16_t` delta, `<122`; 121 reject/122 accept | Нет эквивалента; debounce неактивен | Board-local stock filter с явной tick-domain конвертацией |
| Noise | Sticky latch; accept его не очищает | Другой optional noiseless filter | Портировать stock state, не включать generic noise filter |
| Timeout | TIM8 CC2 -> source1 | Нет stock timeout event в decoder | Внутренний Timeout input через TIM5 scheduler либо TIM8 driver |
| Thresholds | `high/low=clamp(period*(gain±128)>>7,122,39990)` | Generic float ratio/timing gates | Портировать целочисленные формулы и state branches |
| Gap sync | Exact integer q + uint8 wrap, startup states и reinit | Generic float windows и count hooks | Отдельный board-owned decoder, не настройка override windows |
| Tooth loss | Исследованный missing flow ведёт к reject/reinit/resync | Deficit 1..2 принимается на 400..6999 RPM | Отключить m74_9 tolerance в strict path |
| Anchor | Фиксированные sync positions 11/71 | Обучаемая `gapAnchorCorrectionDeg` | Отключить и явно удерживать ноль |
| Cam | PB9 level + stock pattern state на sync event | Generic Single Tooth/VVT path | Board cam-pattern adapter, не edge-present Boolean |

Простая замена текущего primary gap override `(1.6,4.5)` на проекцию stock normal
band `(2.461538...,4.0]` не даст parity: останутся другие startup, timeout, uint8
wrap, second ratio, error/reinit и cam behavior.

## 3. Рекомендуемая архитектура algorithmic parity

### Board-local stock filter

Предлагаемый модуль:
`firmware/config/boards/m74_9/m74_9_stock_trigger_filter.{h,cpp}`.

Он должен хранить previous captures, 16-bit intervals, threshold/gain, sticky
noise, wait/countdown и timeout state. Входной контракт различает:

```text
NormalCapture(raw timestamp, selected level)
Timeout(saved raw timestamp)
reset/reinit
```

Минимальный вариант использует существующие EXTI timestamps, но вызывается через
явный strict dispatch до generic debounce/noise/`isToothExpectedNow()` и generic
`decodeTriggerEvent()`. Timeout идёт через отдельный internal entry, не через
`hwHandleShaftSignal()`: иначе он повторно загрязнит raw logger и input filters.

Один PF8 timestamp для TIM2/TIM13 fields является **single-capture approximation**,
а не доказательством stock dual-capture parity. Восстановленный нормальный stock
TIM2/TIM8 tick равен 1 MHz: threshold122=122 мкс=488 NT, delay30=30 мкс=120 NT,
clamp39990=39.99 мс=159960 NT. TIM13 имеет отдельный tick 1.875 MHz. Эти значения
не распространяются на вычисленный PLL-failure branch. Доказательства и формулы —
`docs/.m749_stock_vrs/timers/clock_domains.md`.

TIM8 delay30, PB8 level gate и физические TIM3/TIM10 PSC writes не требуются для
минимальной decoder logic. Полный compare/level-ordering parity требует отдельного
timer driver.

### Board-owned stock 60-2 decoder

Предлагаемый `M749Stock60_2Decoder` должен исполнять собственную state machine:

- init state 7 и startup 6,5,4,3,2;
- NormalCapture/source0 и Timeout/source1 ветки;
- free index, position 0..119 и sync 11/71;
- condition `(floor(128*previous/current) mod 256) in [32,51]`;
- stock accepted/rejected counters, late threshold, reinit и state 255 behavior;
- period limit 19994 в исходном stock tick domain;
- fixed sync coordinates без learned correction.

Generic `PrimaryTriggerDecoder::decodeTriggerEvent()` не virtual, поэтому нужен
явный board dispatch/adapter seam. Недостаточно заменить только `isSyncPoint()`.

Adapter к rusEFI должен:

- отображать stock sync в generic index 0, сохраняя stock position отдельно;
- отображать persistent stock half `0x200019b0` в crank-cycle parity;
- сохранять event-by-event listener/error semantics и catch-up positions;
- не создавать лишние engine-cycle increments на reinit;
- передавать исходный edge timestamp в существующий TIM5 scheduler;
- оставлять `gapAnchorCorrectionDeg=0`.

Generic decoder и defaults других boards не меняются.

### Cam adapter

Актуальный tune использует `Single Tooth`; старый комментарий о выключенном cam
неверен. Strict adapter должен подавать **PB9 level на stock sync/pattern event**,
а не подменять его generic edge callback.

В stock normal path sample сохраняется в `0x20001864`, CAL `0x4d6/0x4d7` управляют
pattern match/attempt/valid state, persistent half находится в `0x200019b0`, а
position — в `0x200019cd`. All-low control также становится pattern-valid и выбирает
half=1/position=71. Поэтому `pattern_valid` нельзя заменить признаком «был cam edge».

Special matcher 11/71±10 является отдельным gated path. Его working result
`0x200016f6` не следует путать с persistent half. Полный путь и ограничения находятся
в `docs/.m749_stock_vrs/angles/cam_mapping.md`.

## 4. Удаление rusEFI-only компенсаций из strict path

В `firmware/config/boards/m74_9/board_configuration.cpp` и связанном decoder path:

1. Не назначать `custom_board_syncAcceptToothLoss` для strict mode. Это также
   меняет `guardSyncPosition`, поэтому требуются отдельные transition tests.
2. Не включать `custom_board_syncGapAnchorCorrection` и не вызывать
   `triggerObserveGapShift()` из stock sync.
3. Не использовать `custom_board_vrGapShiftPitch` для scheduling. При входе/reset
   strict mode явно устанавливать `gapAnchorCorrectionDeg=0`: central не перечитывает
   enable hook перед применением ранее сохранённого значения.
4. Если модель больше не нужна, убрать `m74_9VrModelPeriodic()` из board callback,
   чтобы прекратить record-7 read/write. Существующий MFS record стирать не нужно.
5. Оставить выключенными `requireValidatedSync`, `syncByPositionWhileCranking`,
   `syncEarlyGapWhileCranking` и `syncGapHardening`.
6. Не менять алгоритм по RPM или `directSelfStimulation`: strict synthetic run должен
   исполнять тот же algorithm, что и обычный вход.

Текущая модель `Vp=k*rpm -> five levels -> EMA alpha=0.1 -> persistent table` в
проверенных stock paths не найдена. Положительная correction сейчас вычитается из
current/next phase перед `mainTriggerCallback()` и задерживает fuel/spark на
`correction*oneDegreeUs`. Например, gap2.36 текущий rusEFI принимает и компенсирует
примерно на 3.84°, тогда как stock отклоняет его (`q=54`). Acceptance и scheduler
parity поэтому проверяются отдельно.

`globalTriggerAngleOffset=112` не менять и не выводить из 11/71, 66/426° или
условных 114°. Это отдельная mechanical-coordinate calibration.

## 5. Необязательный полный timer/register parity

Если потребуется аппаратный capture вместо EXTI software timestamp, добавить
board-specific `m74_9_stock_crank_timer.{h,cpp}` с явным ownership TIM13/TIM8 и
внутренним NormalCapture/Timeout API.

Штатного включения TIM13 ICU недостаточно: текущий ChibiOS не содержит готового
TIM13 ISR body, TIM8_UP/TIM13 делят IRQ44, а TIM8 уже сконфигурирован как PWM.
Нужен explicit combined-vector/IRQ46 dispatcher и ownership review.

Не переносить TIM3/TIM10 PSC writes в default: TIM3 уже используется PWM. Для
decoder parity достаточно вычислять `p=delta13-(delta13>>5)` как проверяемое
software state. Реальные PSC/angle-output timers — отдельный проект output timing,
а не скрытая часть crank input patch.

Бинарь не доказывает электрическую связь PB8/PF8, аналоговый zero crossing или
механическую ВМТ. Эти ограничения не заменяются synthetic Unicorn execution.

## 6. Порядок реализации

1. Добавить characterization tests текущего поведения и stock-vs-board differential
   harness до production edits. Stock side обязан исполнять фактический Thumb-2.
2. Отдельно применить L9779 byte patch `02/00/1a/43` и обновить связанные comments.
3. Реализовать pure stock filter и прогнать host/Unicorn boundary vectors.
4. Реализовать board-owned 60-2 state machine и raw Capture/Timeout input.
5. Добавить adapter к rusEFI index/parity/listeners; не менять physical offset.
6. Подключить strict dispatch до generic filters и TIM5 timeout с cancellation и
   saved timestamp. Legacy generic path изолировать от других boards.
7. Отсоединить tooth-loss tolerance, learned correction и model persistence от
   strict path; проверить stale/reset state.
8. Подключить cam-pattern adapter и проверить reinit/repeated sync.
9. Только после event-by-event parity подключать downstream scheduling и выполнять
   полные integration suites.
10. Полный TIM13/TIM8 register driver рассматривать отдельно, только если нужен
    аппаратный timestamp или точная CC1/CC2 ordering.

## 7. Проверки будущего изменения

Минимальная differential-матрица:

- clean 58 Capture + 2 Timeout, пять циклов: sync 11,71,11,71;
- startup states и period vectors 250/1000/4096/19994/19995/20000;
- timestamp wrap;
- ratio boundaries 127/128/207/208 и wrapped 287/288/307/308;
- полный gap previous=1000/current=2461/2462/4000/4001/415/416/444/445;
- extra, double, one missing и five missing events;
- short delta121/122, zero delta, modulo16 wrap, sticky noise и wait countdown;
- Timeout source1, cancellation/rearm и CC1-before-CC2 ordering;
- catch-up callbacks 69,70,71;
- PB9 low/high на sync, all-low/all-high controls и matcher boundaries;
- reinit/repeated sync без лишнего 360° shift;
- strict algorithm не зависит от RPM/self-stim, correction остаётся нулевой;
- существующий MFS record не влияет на output и не перезаписывается.

Сравнение выполняется после каждого event с первым расхождением и полным prefix
trace, а не только по final sync flag/hash. После focused tests обязательны полный
trigger suite, полный host unit tests и штатный board build:

```sh
cd unit_tests
./test.sh M749StockTriggerFilter
./test.sh trigger
./test.sh

bash firmware/config/boards/m74_9/compile_m74_9.sh
```

## Детальные отчёты

- `docs/.m749_stock_vrs/spi/porting_plan.md` — управляющие байты и transport.
- `docs/.m749_stock_vrs/spi/full_chip_comparison.md` — полный initial L9779 setup.
- `docs/.m749_stock_vrs/timers/porting_plan.md` — текущий EXTI и timer architecture.
- `docs/.m749_stock_vrs/timers/clock_domains.md` — stock ticks и conversion.
- `docs/.m749_stock_vrs/decoder/porting_plan.md` — decoder/adapter и tests.
- `docs/.m749_stock_vrs/angles/porting_plan.md` — VR correction и scheduler effect.
- `docs/.m749_stock_vrs/angles/cam_mapping.md` — PB9/pattern/half mapping.
