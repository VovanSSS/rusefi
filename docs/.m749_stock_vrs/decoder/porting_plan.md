# Stock 60-2 -> rusEFI: анализ и план порта

## Статус и объём

Это анализ для возможного будущего board-specific порта. Production, tune и общие
документы в рамках этой работы не изменялись.

Reference — тот же I865LB52 full flash с SHA-256
`ac052cd5cacf0385b4c2de794f6b1ad476e3f9f1badab5b8c54619854e428b39`.
Stock-факты ниже получены Ghidra и исполнением фактического Thumb-2 в Unicorn;
полные traces находятся в `decoder_results.json`, генераторы — в
`stock_decoder_emu.py` и `decoder_scenarios.py` рядом с этим файлом.

Цель, рассматриваемая здесь, — **algorithmic stock parity для 60-2**, а не
доказательство analog VRS, timer wiring или mechanical TDC parity.

## Решение

Не пытаться получить strict stock parity подбором
`triggerGapOverrideFrom/To` или добавлением ещё одного generic hook.
Нужен board-owned `M749Stock60_2Decoder` с двумя входными событиями:

- CC1/capture, соответствующее stock source 0;
- CC2/timeout, соответствующее stock source 1.

Нужен отдельный adapter к rusEFI index/sync/phase API. Generic
`TriggerDecoderBase::decodeTriggerEvent()` и central input filters в strict mode
не должны промежуточно изменять входной поток.

Причина: различия не ограничиваются ratio window. Отличаются startup,
событийная модель, целочисленная арифметика, timeout, reinit, counters, cam-half
и downstream correction. Одна замена `isSyncPoint()` была бы неполной: до неё
central уже может выбросить edge, а CC2 timeout в неё вообще не поступает.

## Направления ratio

Это необходимо фиксировать во всех тестах и комментариях:

```text
rusEFI generic gap = currentDuration / previousDuration
stock raw quotient = floor(128 * previous / current)
```

В нормальной stock 60-2 точке previous обычно равен `T`, а current равен `3T`.
Поэтому generic gap около 3, а stock raw quotient около 42.

Название `previous_long_interval` для stock numerator неверно для обычного
accepted 60-2: numerator — предыдущий ring interval, обычно обычный `T`.

Stock predicate, подтверждённый инструкциями `0x0801cdc2..0x0801cdce` и
полным decoder:

```c
raw = ((uint32_t)previous << 7) / current;
accepted = (uint8_t)((uint8_t)raw - 32) <= 19;
```

или, для `current != 0`:

```text
(raw mod 256) in [32, 51]
```

Для обычной, non-wrapped полосы это соответствует generic ratio:

```text
128/52 < current/previous <= 128/32
2.461538... < generic gap <= 4.0
```

Границы имеют разный тип включительности. Float-окно не воспроизводит uint8
wrap и не должно использоваться как формальная спецификация stock.

## Текущее m74_9 поведение по исходникам

Проверенный актуальный tune `firmware/config/boards/m74_9/21129.msq`:

- `overrideTriggerGaps=yes` (line 3353);
- gap 0: `1.6 < current/previous < 4.5` (lines 4903, 4921);
- gap 1: `0.85 < previous/previousPrevious < 1.35` (lines 4913, 4931);
- `globalTriggerAngleOffset=112` (line 1468);
- `useNoiselessTriggerDecoder=no` (line 4996);
- cam фактически включён: `camInputs1` назначен (line 598),
  `vvtMode1="Single Tooth"` (line 5433).

Комментарий `board_configuration.cpp:935-938`, утверждающий
`vvtMode1=Inactive` и `camInputs1=NONE`, не соответствует этому tune.
Нельзя строить strict-parity план на предположении «cam отключён».

Board defaults назначают PF8 как crank и PB9 как cam
(`board_configuration.cpp:147-148`).

Активные board hooks:

- `custom_board_syncAcceptToothLoss` (`board_configuration.cpp:968-977`):
  принимает count deficit 1..2 при `cranking.rpm <= rpm < 7000`,
  кроме `directSelfStimulation`; текущий `cranking.rpm=400`;
- `custom_board_syncGapAnchorCorrection` (`:988-996`): тот же RPM band и
  тот же self-stim exception;
- `custom_board_vrGapShiftPitch` (`:1001-1003`): возвращает значение обучаемой
  VR model.

Уже выключены и не должны включаться для strict stock:

- `custom_board_requireValidatedSync=false` (`:911`);
- `custom_board_syncByPositionWhileCranking=false` (`:921`);
- `custom_board_syncGapHardening=false` (`:934`);
- `custom_board_syncEarlyGapWhileCranking=false` (`:950`).

`custom_board_triggerDebounceUs` в m74_9 не назначается, поэтому текущий
fallback равен нулю. Но это не отключает `isToothExpectedNow()`: последний
вызывается всегда на `trigger_central.cpp:996-999`.

`triggerGetToothProfileFactor()` уже всегда возвращает 1.0
(`m74_9_tooth_diag.cpp:540-543`). Значит, profile normalization сейчас не
меняет ratio, хотя generic code path остаётся.

`trigger_board_hooks.cpp` содержит только weak defaults и LTO-related
структуру вызовов; stock algorithm там отсутствует.

## Таблица алгоритмических различий

| Область | Stock, подтверждено машинным кодом/Unicorn | Текущий rusEFI | Вывод для strict parity |
|---|---|---|---|
| Входные события | CC1 capture = source 0; CC2 timeout = source 1. Source byte копируется в `0x200019a9` на `0x0801c2e2` | `decodeTriggerEvent()` получает только edge signal и timestamp (`trigger_decoder.cpp:532-538`). Отдельного CC2 event нет | Нужен второй входной API; нельзя эмулировать timeout «следующим обычным зубом» |
| Startup | После stock init state 7; последовательность 6,5,4,3,2 на первых source-0, затем state-2 sync | Generic ищет ratio sync без stock startup states; первый sync может быть принят сразу | Портировать state machine и ее init, не только gap predicate |
| Первый sync | State 2 -> 0, position 11; запись state `0x0801d0ec`, position `0x0801d12a` | Sync event становится generic index 0; `onShaftSynchronization()` очищает cycle state (`trigger_decoder.cpp:442-460`) | Нужен явный coordinate adapter; 11 не является generic index |
| Повторяющиеся sync | На clean virtual потоке 11,71,11,71 | 360° wheel + `synchronizationCounter % 2` формирует 720° (`trigger_central.cpp:1039-1045`) | Сопоставлять stock half и rusEFI parity тестами, не полагаться на совпадение смысла |
| Ratio arithmetic | 16-bit intervals, integer shift/UDIV, затем два UXTB | Float current/previous (`:618-620`) и float умножения в `isSyncPoint()` (`:1082-1088`) | Использовать целые stock ticks и точные truncation points |
| Обычный gap range | Generic-equivalent `(2.461538...,4]` для k=0 | Tune `(1.6,4.5)` | Текущее окно шире снизу и сверху |
| Uint8 wrap | Реальные дополнительные accepted bands; в полном decoder `previous=1000,current=416/444` дали position 71 | Float path не имеет uint8 wrap; wrap-like ratios отбрасываются окном | Strict parity должен воспроизводить wrap, включая последующие stock errors |
| Второй ratio | В inspected stock gap gate нет второго float ratio | Второй gap обязателен в `isSyncPoint()`; tune `0.85..1.35` | Не переносить второй generic gap в stock decoder |
| Position gate | Candidate требует free index 59 и unexpected=0 (`0x0801caee..0x0801cb00`) | Board hooks включают `guardSyncPosition`; допускаются candidates начиная с `expectedCount-2` (`:644-653`) | Портировать stock state/count, а не generic asymmetric window |
| Missing teeth | Missing mid-wheel в исследованном потоке ведёт к reject, трем late candidates, state 7/reinit и последующему resync | При active hook deficit -1/-2 сохраняет sync, `lastSyncWasClean=true` (`:873-885`) | Убрать m74_9 tooth-loss acceptance из strict path |
| Extra edge | Два `dt=500` вместо `1000`: оба сначала инкрементируют позицию; следующий нормальный зуб увеличивает stock errors; позже reinit/resync | Timing filter может выбросить edge до decoder; count/gate behavior другое | Сравнивать event-by-event, не только конечный sync |
| Double edge | `dt=0` сам инкрементирует position; следующий нормальный event увеличивает errors; затем reinit/resync | `isToothExpectedNow()` при RPM>1000 и angle<0.5° выбрасывает doubled edge (`trigger_central.cpp:868-885`); в RiseOnly generic same-edge ordering check не выполняется (`trigger_decoder.cpp:567-570`) | Strict path должен обходить generic drop и исполнять stock transition |
| Silence/timeout | CC2 участвует в state machine. Период выше предела дает state 255 | Более 1 с между событиями вызывает desync только при следующем decode (`:549-558`); `engineMovedRecently()` — отдельная эвристика (`trigger_central.cpp:86-101`) | Нужен настоящий CC2 callback; общих секундных эвристик недостаточно |
| Period limit | State 2 принимает average <=19994; 19995/20000 дали state 255; compare `0x0801d07a..0x0801d080` | Generic clamp duration на 10 секунд (`trigger_decoder.cpp:580-588`), без stock limit | Хранить raw stock domain; не сравнивать 19994 с несконвертированными NT ticks |
| Reinit | Rejected gap: late count 1,2,3; затем `0x200019a6=1`, state 7, error++; следующий event state 4/position 0 | Generic desync через count mismatch, затем ratio re-sync; другой путь и другие counters | Adapter должен отображать transitions, не подменять их простым «sync stayed true» |
| Counters | Раздельные accepted/late/source/unexpected/total state | `totalTriggerErrorCounter`, `orderingErrorCounter`, central drop counters | Не смешивать внутренние stock counters с generic именами; сохранять отдельную diagnostics trace |
| Anchor correction | В inspected stock decoder нет обучаемой `gapAnchorCorrectionDeg` | На validated sync измеряет `3-ratio`, обучает model и применяет `expectedPitch*6°` (`trigger_decoder.cpp:910-943`); central вычитает его из phase pair (`trigger_central.cpp:1107-1117`) | Для strict decoder scheduling correction отключить и обнулить |
| Self-stim | Stock synthetic reference одинаково исполняет один algorithm | Оба custom hook специально выключаются при `directSelfStimulation` | Strict mode не должен незаметно становиться другим algorithm на bench |
| Tooth profile | Stock threshold/adaptation не эквивалентен generic per-tooth float normalization | Сейчас m74_9 factor=1.0, поэтому активного эффекта нет | Ничего не «включать обратно» для parity |
| Cam | Stock half выбирает 11 или 71; в RAM-probe `19b0=0/1` дало 11/71 | Single Tooth cam через generic VVT и `syncEnginePhaseAndReport()` меняет sync parity | Нужен отдельный cam adapter и differential tests; нельзя просто удалить cam из текущего tune |
| Physical offset | 11/71 = 66°/426° — только внутренние stock software coordinates | `tdcPosition()` складывает shape offset и `globalTriggerAngleOffset`; текущее значение 112 | Не выводить 112 из 66/426 и не заменять offset decoder sync value |

## Что отключить или удалить для strict stock parity

Это план будущих изменений, не выполненные здесь production edits.

### Board configuration

1. Убрать m74_9 назначение `custom_board_syncAcceptToothLoss` из strict path.
   Нельзя оставлять его RPM-dependent: stock missing-tooth trace не принимает
   deficit 1..2 как validated clean sync.
2. Убрать `custom_board_syncGapAnchorCorrection` из strict path.
3. Убрать использование `custom_board_vrGapShiftPitch` для scheduling в strict
   path. Не вызывать `triggerObserveGapShift()` из stock sync.
4. Оставить выключенными `requireValidatedSync`, `syncByPositionWhileCranking`,
   `syncEarlyGapWhileCranking`, `syncGapHardening`. В частности, не включать
   `requireValidatedSync` «для безопасности»: это создало бы ещё одно не-stock
   ожидание полного оборота.
5. Не менять generic defaults для других boards. Если legacy generic m74_9 mode
   нужен, его hooks следует явно отделить от strict mode, а не выбирать
   неявно по RPM или self-stim.

### Generic decoder/central

В strict mode обходить:

- per-polarity debounce (`trigger_central.cpp:966-978`), даже если позднее его
  назначат на board;
- `TriggerNoiseFilter` (`:985-994`);
- `isToothExpectedNow()` (`:996-999`);
- generic `decodeTriggerEvent()` со всеми ratio/count/acceptance hooks.

`useNoiselessTriggerDecoder=no` само по себе этого не обеспечивает.

При входе в strict mode и при reset/config change явно установить
`gapAnchorCorrectionDeg=0`, чтобы значение, вычисленное предыдущим legacy
режимом, не осталось в RAM.

Не удалять весь `m74_9_vr_model.cpp` автоматически: там также amplitude/risk,
console и storage. Если после отсоединения correction останутся независимые
потребители, их следует сохранить. Удаление generic hooks возможно отдельной
чисткой только после проверки остальных boards и Windows/ELF fallback rules;
это не требуется для board-specific strict порта.

### Tune gaps

`overrideTriggerGaps` и обе пары From/To не должны участвовать в strict decoder.
Не предлагать значения `2.4615/4.0` как полный порт: это лишь k=0 projection,
которая не воспроизводит wrap, startup, CC2, ошибки и отсутствие второго ratio.

Текущий tune в этой работе не изменять.

## Предлагаемый board-specific decoder

### 1. State и входная модель

Board module должен хранить отдельные, явно типизированные поля:

- startup/decoder state;
- 16-bit capture timestamps и 16-bit current/ring intervals;
- free index и stock position 0..119;
- accepted, late, source, unexpected и total counters;
- sync marker, reinit request и cam-half state.

Никаких float ratio и RPM-dependent m74_9 exceptions в strict algorithm.

Входной API должен различать как минимум:

```text
onCc1Capture(raw timestamp)
onCc2Timeout(raw timestamp)
onCamState(stock-relevant state)
reset/reinit
```

Timestamp/period conversion должен быть определен отдельно. Предел 19994 относится
к stock raw domain; нельзя перенести это число в rusEFI NT без масштаба.

### 2. Algorithm

Портировать фактические transitions, включая:

- init state 7 и startup 6,5,4,3,2;
- state-2 average limit 19994;
- source-0/source-1 ветки;
- free index и position increment/wrap;
- gate free index 59/unexpected 0;
- точный uint8 ratio predicate, включая wrap;
- accepted/rejected writes, late threshold и reinit;
- отсутствие самостоятельного recovery из state 255 без external reinit;
- cam-half 11/71.

Stock Unicorn остаётся executable reference. Недопустимо писать сначала
C++ model, затем считать его независимым подтверждением самого себя.

### 3. Adapter к rusEFI

Не отдавать stock 11/71 напрямую как `TriggerDecodeResult.CurrentIndex`.
Вместо этого adapter должен:

- выдавать sync event в generic coordinate 0;
- сохранять stock position отдельно для differential trace;
- отображать stock half на `synchronizationCounter` parity;
- вызывать существующие synchronization/error listeners в определённых точках;
- не допускать лишнего increment engine-cycle/revolution counters при reinit;
- оставлять scheduling correction нулевой;
- использовать существующую `TriggerWaveform` только как downstream geometry,
  а не как источник stock sync windows.

Текущий `TriggerCentral::triggerState` — конкретный
`PrimaryTriggerDecoder`, а `decodeTriggerEvent()` не virtual
(`trigger_decoder.h:163-169`, `trigger_central.h:185-187`). Поэтому потребуется
явный board dispatch/adapter seam; одного weak `isSyncPoint` недостаточно.

Central post-decode обработку (`rpmShaftPositionCallback`, TDC mark,
`mainTriggerCallback`, cam/VVT) следует использовать через общий adapter,
не копировать непроверенную вторую реализацию.

### 4. Cam

Cam — обязательная часть порта, поскольку актуальный tune использует
Single Tooth. Adapter должен доказать:

- какой stock cam-state соответствует PB9 event;
- как stock 11/71 отображается в четность rusEFI crank cycles;
- что повторный cam или crank reinit не создаёт лишний 360° phase shift;
- что поведение одинаково при cam before/after gap и при потере crank sync.

До закрытия внешнего mapping допустим RAM-level differential test, но нельзя
называть это полным PB9 cam parity.

## Physical TDC и offset

`globalTriggerAngleOffset=112` не следует автоматически менять, обнулять или
«вычислять заново» из stock sync position.

Внутренние stock 11/71 находятся в 120-position coordinate, 6°/position.
Они не содержат независимого mechanical reference. Значения 66°, 426°,
условные 114° и существующие 112° не образуют доказательство совпадения.

Для decoder-only differential tests правильно зафиксировать rusEFI offset 0,
чтобы сравнивать sync/index без downstream calibration. Для production решения
physical offset остаётся отдельной calibration input, а не выводом gap ratio или
anchor-correction model.

`gapAnchorCorrectionDeg` также нельзя рассматривать как замену physical TDC:
это изменяемая scheduling correction, обучаемая из формы gap.

## Существующие unit tests, затрагиваемые изменениями

### Прямые m74_9/custom-hook tests

Файл `unit_tests/tests/trigger/test_m749_board_hooks.cpp`:

1. `trigger.debounceIntegerMicrosecondBoundary` — закрепляет per-polarity
   debounce и truncation. В strict mode события должны идти в board decoder до
   этого фильтра; тест сохранить для legacy generic mode или дополнить отдельным
   strict expectation, а не незаметно изменить смысл.
2. `trigger.crankingTransition60_2ToothLossAcceptedWhileRunning` — прямо
   закрепляет не-stock accepted deficit 1..2. Для strict mode нужен новый
   stock-derived expected trace; старый тест относится только к legacy mode.
3. `trigger.crankingTransition60_2ToothLossDesyncsWhenRunningWithoutTolerance` —
   ближе к strict по desync, но не доказывает stock state 7/reinit/CC2 resync.
4. `trigger.crankingTransition60_2GapAnchorCorrectionAppliesModel` — закрепляет
   немедленное применение model correction. Strict test должен вместо этого
   требовать нулевую correction.
5. `trigger.crankingTransition60_2GapAnchorCorrectionTrainsFromInBandOnly` —
   закрепляет training calls. В strict mode таких calls быть не должно.

Эти tests используют `TEST_ENGINE` и вручную устанавливают optional hooks;
они не доказывают фактическую m74_9 board configuration. Нужен отдельный
board-selection test, включая оба значения `directSelfStimulation` и RPM выше,
внутри и ниже текущего band.

### Generic decoder/filter tests

Если shared fallback остаётся нетронутым, их ожидания не должны меняться. При
изменении shared code они обязательны к прогону:

- `TriggerDecoder.FindsFirstSyncPoint`;
- `TriggerDecoder.FindsSyncPointMultipleRevolutions`;
- `TriggerDecoder.TooManyTeeth_CausesError`;
- `TriggerDecoder.NotEnoughTeeth_CausesError`;
- `TriggerDecoder.PrimaryDecoderNoDisambiguation`;
- `TriggerDecoder.PrimaryDecoderNeedsDisambiguation`
  (`test_trigger_decoder_2.cpp`);
- `trigger.noiselessDecoder` (`test_trigger_noiseless.cpp`), включая noise#1,
  gap noise и множественные spikes;
- `real4b11.runningDoubledEdge` (`test_real_4b11.cpp`);
- `trigger.EarlyToothWithoutStopRequest`, `EarlyToothDuringRequestedStop`,
  `LateToothWithoutStopRequest`, `LateToothDuringRequestedStop`,
  `DoubledToothWithoutStopRequest`, `DoubledToothDuringRequestedStop`;
- `trigger.camDecoderFedWhileCrankNotSynchronized` (`test_cam_vvt_input.cpp`);
- `subaru.overrideGap` (`test_override_gaps`) при изменении override plumbing;
- parameterized `AllTriggersFixture.TestTrigger` для TT_TOOTHED_WHEEL_60_2 при
  изменении shape/defaults (`test_all_triggers.cpp`).

### Downstream integration tests

Они не заменяют differential decoder tests, но нужны после adapter/cam/offset
изменений:

- `cranking.testFasterEngineSpinningUp60_2`;
- `test_utils.spin60_2UntilDeg`;
- `big.testTriggerInputAdcReal` (остальные ADC tests в файле частично закомментированы);
- `fuelControl.phaseSyncExpectedOnlyWithCamInput`;
- `scheduler.poolHeadroomMinimalPins3000Rpm` и
  `scheduler.poolHeadroomMinimalPinsRpmStep`;
- `EngineModules.MapAveragingModule_onEnginePhase60_2_one_cylinder` и
  `EngineModules.MapAveragingModule_onEnginePhase60_2_one_cylinderCustomSampleWindow`.

Существующего test, который сравнивает фактический stock Thumb-2 с rusEFI,
нет. Существующие synthetic m74_9 tests проверяют только текущий generic decoder.

## Необходимые synthetic differential tests

Общий принцип: один canonical input trace подаётся в фактический stock binary
под Unicorn и в board decoder. Сравнение выполняется после каждого event, а не
только по итоговому `synchronized=true`.

Canonical record:

```text
event index, CC1/CC2, raw timestamp, raw period, cam input/state
```

Stock outputs:

```text
state, position, sync marker, free index,
accepted/late/source/unexpected/total counters,
reinit request, callback positions
```

rusEFI outputs после adapter:

```text
stock-equivalent internal trace,
decoded index, sync flag, sync parity, error/listener transitions,
gapAnchorCorrectionDeg, callback phase
```

### Минимальная матрица

| Группа | Вход | Обязательные stock-derived ожидания |
|---|---|---|
| Init | Reset + первые source-0 | State 7, затем 6,5,4,3,2; нет предзаполненной position |
| Clean sync | 58 CC1 + 2 CC2, повторить 5 циклов | Sync 11,71,11,71; callbacks соответствуют каждому переходу |
| Timestamp wrap | T=1000, start=60000 | Тот же normalized trace, что при start=0 |
| Periods | T=250,1000,4096,19994 | Одинаковая normalized clean sequence |
| Period rejection | T=19995 и 20000 | State 255 на первом post-gap CC1; position остаётся 56 в reference scenario |
| Ratio k=0 | previous/current = 127/512,128/512,207/512,208/512 | Reject,accept,accept,reject |
| Ratio wrap | 287/128,288/128,307/128,308/128 | Reject,accept,accept,reject |
| Вторая wrap band | 544/128 и 564/128 | Accept/reject |
| Полный gap | previous=1000,current=2461/2462 | q52 reject/pos69; q51 accept/pos71 |
| Полный gap high | current=4000/4001 | q32 accept/pos71; q31 reject/pos69 |
| Полный wrap | current=415/416/444/445 | q308 reject; q307 accept; q288 accept; q287 reject |
| Wrap aftermath | Обычный зуб после current=416/444 | Position продолжает расти, но unexpected/total counters увеличиваются |
| Rejected resync | Три late candidates | State 7/reinit/error++; следующий state 4/position 0; clean recovery |
| Extra | Два CC1 dt=500 вместо 1000 | Обе позиции сначала растут; error на следующем нормальном зубе; позже reinit/recovery |
| Double | Дополнительный CC1 dt=0 | Position растёт на double; error на следующем нормальном; никакого premature generic drop |
| Missing one | Один mid-wheel CC1 отсутствует, следующий dt=2000 | Gap raw=384 -> reject; три late; reinit; recovery |
| Silent five | Пять CC1 отсутствуют, следующий dt=6000 | Тот же проверенный stock reinit/recovery trace |
| CC2 burst | CC2 events в state 0 после установившегося чистого участка | State 255 на третьем в reference scenario; decoder-only recovery отсутствует |
| External reinit | Вызов stock init после state 255, затем clean cycle | State 7 и последующий sync 11 |
| Cam half | Матрица 199d/19b0/19b1 из `decoder_results.json` | 11/71 согласно stock; adapter parity соответствует выбранной half |
| Callback catch-up | Полный accepted long gap | Stock callback positions 69,70,71; adapter не должен потерять или дублировать engine cycles |
| Strict configuration | RPM<400,400..6999,>=7000; self-stim on/off | Алгоритм не меняется, tooth-loss/model hooks не активируются |
| Correction reset | Legacy correction !=0, затем strict/reset | `gapAnchorCorrectionDeg=0`, training не вызывается |

### Differential harness requirements

- Stock side должна исполнять фактический `0x0801c2c4`, а не Python/C++
  переimplementation predicate.
- C++ side должна исполнять новый board decoder, а отдельный integration test —
  настоящий central adapter.
- Сохранять первое расхождение с полным prefix trace; одного final hash
  недостаточно для локализации.
- Включить повторный запуск и сравнение byte-identical trace.
- Generic other-board tests должны остаться зелеными без изменения их expected
  values, если strict реализован действительно board-specific.

## Рекомендуемый порядок будущей реализации

1. Добавить stock-vs-board differential harness и clean/boundary tests до
   production изменений.
2. Реализовать board-owned state machine и raw CC1/CC2 input model.
3. Добавить adapter и проверить stock position -> rusEFI index/parity без
   physical-offset изменений.
4. Подключить strict dispatch до generic filters; legacy generic оставить
   изолированным для других boards.
5. Отсоединить m74_9 tooth-loss и learned anchor correction от strict path;
   проверить reset/stale state.
6. Закрыть cam mapping и cam/crank reinit differential tests.
7. Только после event-by-event parity подключать downstream scheduling и
   выполнять существующие integration suites.
8. Physical TDC оставить отдельной нерешённой calibration задачей; не смешивать
   её с algorithmic stock parity.
