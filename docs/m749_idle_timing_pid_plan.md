# План: idle-УОЗ ПИД в rusEFI «максимально близко к стоку» (m74_9 / 21129)

Цель — воспроизвести стоковый контур зажигания холостого хода (`FUN_080a41cc`) со всеми
**сглаживаниями, rate-limit и гейтами**, но **БЕЗ торк-модели** (`0x6cd`/`0x6cc`/`0x6d2`,
момент→наполнение). Выход ПИД трактуем как **линейную добавку к УОЗ** (`timingPidCorrection`),
как это уже делает rusEFI.

Стоковые факты — из `m749_idle_ignition_analysis.md` (§3.5, §4.2, §4.4, §5.1) и
`m749_ignition_stock_vs_rusefi.md` (§1).

---

## 0. Сводная картина

| Сток | rusEFI (цель) |
|---|---|
| `FUN_080a41cc` P=`0x6b2` I=`0x6b3`, I-кламп `0x6b4`/`0x6b5` | `Pid m_timingPid` (`idleTimingPid_*` + новые `iTermMin/Max`) |
| гейты `0x6b7`/`0x6b8`/`0x6b9`/`0x6ba` + защёлка | **флаг idle** + существующие параметры (не новые поля) |
| soft entry (гейты послепуска) | `idleTimingSoftEntryTime` (ramp) + `idlePidActivationTime` (hard gate) |
| `FUN_08024298` асимметричный slew + кламп −30…+60° | новый асимметричный slew над линейной добавкой |
| `FUN_08023a94` PT1 `0x705` + scale `0x706` | (справочно) это фильтр фазы исполнителя, НЕ idle-ПИД |

---

## 1. Маппинг сток → rusEFI

| # | Сток | Стоковое уравнение | rusEFI | Статус |
|---|---|---|---|---|
| 1 | P | `adv_P = (0x6b2·err)>>3`, `0x6b2`=205 | `idleTimingPid_pFactor` | есть (поменять значение) |
| 1 | I | `acc32 += 0x6b3·err·256`, `0x6b3`=17 (Q16) | `idleTimingPid_iFactor` | есть (поменять) |
| 1 | I-кламп | `acc32 ∈ [0x6b4[0],0x6b4[1]]<<16` = [−960,1280] Q6 | `m_timingPid.iTermMin/Max` | **добавить** (полей конфига нет) |
| 1 | D | отсутствует | `idleTimingPid_dFactor = 0` | есть |
| 1 | масштаб | `0x7ad`=1.0 | — (float тождество) | не нужен |
| 2 | детектор ХХ | `0x6b6` окно RPM (значения сомнительны, см. §2.2) | **флаг idle** `Phase::Idling` | переиспользовать |
| 2 | время после пуска | `param_2 ≥ 0x6b7`=20 | `idlePidActivationTime` / `idleTimingSoftEntryTime` | переиспользовать |
| 2 | счётчик циклов | `param_3 ≥ 0x6b8`=150 | `afterCrankingIACtaperDuration` (кренкинг) | переиспользовать |
| 2 | окна ошибки адаптации | `param_4∈0x6ba`, `param_5∈0x6b9` | нет аналога | пропустить |
| 2 | защёлка | `prev(0x200036F0)!=0` | runtime `m_timingPidArmed` (не конфиг) | runtime |
| 3 | soft entry | гейты послепуска | `idleTimingSoftEntryTime` + `idlePidActivationTime` | есть (перенастроить) |
| 4 | асимметричный slew | `FUN_08024298`, state `0x20001F26`, кламп −0x50…+0xa0 | **новый slew** | **добавить** |
| 5 | PT1 фазы | `adv_filt += (0x705·(вход−adv_filt))>>13` | — (исполнитель иной) | справочно |

---

## 2. Точный маппинг чисел (Q → float-градусы)

### 2.1 ПИД

| Параметр | raw | стоковая математика | float-градусы | rusEFI |
|---|---|---|---|---|
| P | `0x6b2`=205 | `(205·err)>>3`, Q6 ÷64° | `205/512` = **0.4003906 °/rpm** | `pFactor` = **0.4004** |
| I | `0x6b3`=17 | `acc32 += 17·err·256` (Q16) | `17/16384`=0.001038 °/rpm за 20 мс; ×50 = **0.0519 °/rpm/с** | `iFactor` = **0.0519** |
| I-кламп | `0x6b4`/`0x6b5`=[−960,1280] | `acc32 ∈ [−960,1280]<<16` | **−15° / +20°** | `iTermMin`=−15, `iTermMax`=+20 |
| D | — | нет | 0 | `dFactor` = **0** |
| детектор ХХ | `0x6b6`=[9216,13440] | rpm×16 (сомнительно) | — | флаг idle `Phase::Idling` |

**Про класс `Pid`** (проверено по `firmware/util/math/efi_pid.cpp`):
- `error = target − input` (в `getIdleTimingAdjustment` это `getOutput(targetRpm, rpm, dt)`). Обороты
  ниже цели → положительный выход → добавка к УОЗ (знак совпадает с rusEFI-конвенцией, CLAUDE.md L1819).
- `pTerm = pFactor·error` → при `pFactor=0.4004` и error в об/мин даёт градусы.
- `updateITerm(iFactor·dTime·error)` → I накапливается как `iFactor·dt·error`. При `iFactor=0.0519`
  и `dt=0.005 с` (200 Гц) это эквивалент стокового `17/16384` за тик — разница 50 Гц (сток) vs
  200 Гц (rusEFI) поглощается автоматически (time-based).
- `dTerm = dFactor/dTime·(error−prev)` → при 0 нулевой.

**Нюанс клампа (важно):**
- Сток клампит **только I** (аккумулятор) в `[−15,+20]`, P не клампит; суммарная амплитуда у
  стока ограничивается ниже по цепочке (кривые эффективности + slew-clamp −30…+60°), которых нет.
- rusEFI `Pid::getOutput` клампит **итог** в `[minValue, maxValue]`.
- Рекомендация: выставить **оба** — `minValue=−15/maxValue=+20` (выход) и `iTermMin=−15/iTermMax=+20`
  (точный I-кламп). Без выходного клампа P=0.4004°/rpm на ошибке ~200 об/мин даст ~80° — бессмысленно.

### 2.2 Гейты

| Сток | raw | rusEFI-эквивалент | Точность |
|---|---|---|---|
| `param_2 ≥ 0x6b7` | 20 | `idlePidActivationTime` / `idleTimingSoftEntryTime` (время) | ✅ из msq |
| `param_3 ≥ 0x6b8` | 150 | `afterCrankingIACtaperDuration` (циклы после пуска) | ✅ из msq |
| `RPM ∈ 0x6b6` | [9216,13440] | **флаг idle** (`Phase::Idling`) | переиспользовать |
| `prev(0x200036F0)!=0` | защёлка | sticky `m_timingPidArmed` | ✅ |

Рекомендации: `idleTimingSoftEntryTime` ≈ 1–2 с, `idlePidActivationTime` ≈ 1–2 с. Детектор ХХ —
флаг `Phase::Idling` (существующая логика rusEFI с гистерезисом `idlePidRpmUpperLimit`/`idlePidRpmDeadZone`),
НЕ отдельное окно RPM.

### 2.3 Slew (`FUN_08024298`)

| Параметр | raw | значение |
|---|---|---|
| нижний кламп | `−0x50`=−80 | −80×0.375° = **−30°** |
| верхний кламп | `+0xa0`=+160 | +160×0.375° = **+60°** |
| состояние | `0x20001F26` | per-cyl предыдущее командное |
| асимметрия | рост→верхний предел, спад→шаг | точные °/с **не выведены** |

`0x20003EB0[cyl]` — это **per-cyl knock-ретард** (вычитается после slew), не шаг slew. Для
idle-ПИД (knock выключен) ≈ 0.

### 2.4 PT1 (`FUN_08023a94`) — справочно

`filt += alpha·(in − filt)`, `alpha = 0x705/8192` (raw не выведен), scale `0x706` = 1.0…1.05.
Это фильтр **фазового входа коленвала** в исполнителе «УОЗ→угол→TIM8», НЕ фильтр команды УОЗ и
НЕ часть idle-ПИД. Для idle-ПИД не переносить.

---

## 3. Псевдокод

### 3.1 ПИД (float-эквивалент)

```cpp
float err = targetRpm - rpm;                        // об/мин
m_timingPid.iTermMin = -15.0f;                      // сток 0x6b4[0]
m_timingPid.iTermMax = +20.0f;                      // сток 0x6b4[1]
// Pid::getOutput: iTerm += iFactor·dt·err, iFactor = 0.0519 °/rpm/с
float out = m_timingPid.getOutput(targetRpm, rpm, FAST_CALLBACK_PERIOD_MS / 1000.0f);
// выходной кламп: idleTimingPid_minValue = -15, maxValue = +20
```

### 3.2 Enable-гейты с защёлкой

```cpp
// детектор ХХ — существующий флаг Phase::Idling (гистерезис idlePidRpmUpperLimit/DeadZone)
bool inIdle = (phase == Phase::Idling);
// гейты послепуска — существующие параметры (время + циклы)
bool afterStartOk =
    engine->fuelComputer.running.timeSinceCrankingInSecs >= idlePidActivationTime &&
    engine->rpmCalculator.getRevolutionCounterSinceStart() >=
        interpolate2d(clt, config->afterCrankingIACtaperDurationBins, config->afterCrankingIACtaperDuration);

// sticky: взводится при выполнении условий; жёсткий сброс на выходе
if (!inIdle || tpsOut)
    m_timingPidArmed = false;
m_timingPidArmed = m_timingPidArmed || (inIdle && afterStartOk);

if (!m_timingPidArmed) { m_timingPid.reset(); return 0; }
```

### 3.3 Soft entry

```cpp
// ramp (существующий idleTimingSoftEntryTime) — линейное наращивание амплитуды 0→1
m_timingPid.setErrorAmplification(interpolateClamped(
    m_crankTaperEndTime, 0.0f, m_idleTimingSoftEntryEndTime, 1.0f, timeSinceCrankingInSecs));
// hard gate — существующие: время (idlePidActivationTime) + циклы (getCrankingTaperFraction ≥ 1)
if (timeSinceCrankingInSecs < idlePidActivationTime ||
    getCrankingTaperFraction(clt) < 1.0f) { m_timingPid.reset(); return 0; }
```

### 3.4 Асимметричный slew над линейной добавкой

```cpp
float raw = m_timingPid.getOutput(targetRpm, rpm, dt);
float dt  = FAST_CALLBACK_PERIOD_MS / 1000.0f;

float maxStep = (raw >= m_timingPidSlewed)
    ? dt * idleTimingPidSlewRiseRate      // рост (больше опережения)
    : dt * idleTimingPidSlewFallRate;     // спад (ретард)
float delta = clampF(raw - m_timingPidSlewed, -maxStep, +maxStep);
m_timingPidSlewed += delta;

m_timingPidSlewed = clampF(m_timingPidSlewed,
                           engineConfiguration->idleTimingPid_minValue,
                           engineConfiguration->idleTimingPid_maxValue);
return m_timingPidSlewed;
```

Направление асимметрии: у стока ретард (снятие момента) вводится через верхний предел slew —
снятие УОЗ контролируемее наращивания. Для резерва ХХ: наброс нагрузки → снятие ретарда (рост УОЗ)
ограничен; сброс → повторный ретард по своему шагу. Точные °/с не выведены — калибровать по логам
(старт: rise 10–20 °/с, fall 30–60 °/с).

---

## 4. Что есть / что добавить

**Уже есть:** `Pid` (p/i/d, выходной кламп, `iTermMin/Max` runtime-поля, anti-windup); soft entry
(`setErrorAmplification`); гейт по `Phase::Idling`; подключение `timingPidCorrection`;
`idleAdvance` + TPS-интерполяция; конфиг `idleTimingPid_*`/`idleTimingSoftEntryTime`/
`idlePidActivationTime`; time-based I (200 Гц).

**Добавить (только чего нет в rusEFI):**
| Что | Тип | Зачем |
|---|---|---|
| `idleTimingPid_iTermMin/Max` (°) | конфиг | стоковый I-кламп −15…+20° |
| `idleTimingPidSlewRiseRate/FallRate` (°/с) | конфиг | асимметричный slew (настраиваемый) |
| `m_timingPidArmed` (sticky) + `m_timingPidSlewed` (float) | состояние | защёлка + состояние slew |
| загрузка `iTermMin/Max` в `m_timingPid` | код `init()`/`onConfigurationChange` | |

**Переиспользовать (НЕ дублировать):** детектор ХХ — `Phase::Idling`; время — `idlePidActivationTime`/`idleTimingSoftEntryTime`; циклы — `afterCrankingIACtaperDuration`.

---

## 5. Пошаговый план

### Фаза 0 — только `21129-1.msq` (без кода)
1. `useIdleTimingPidControl` = yes.
2. `idleTimingPid_pFactor` = 0.4004, `iFactor` = 0.0519, `dFactor` = 0.
3. `idleTimingPid_minValue` = −15, `maxValue` = +20.
4. `idleTimingSoftEntryTime` = 1.0 (1–2 с).
5. `idlePidActivationTime` = 1–2.
6. `idleAdvance` → фактический УОЗ ХХ 15–25° в полосе 700–1300 (не оптимум 31.5–43.5°).

*Проверка:* лог — `timingPidCorrection` в MLG в диапазоне −15…+20°, ПИД стабилизирует ХХ.

### Фаза 1 — I-кламп (конфиг + код)
- `rusefi_config.txt`: после `idleTimingPid` добавить `idleTimingPid_iTermMin/Max` (int16, аналог
  `idlerpmpid_iTermMin/Max`).
- `idle_thread.cpp` `init()`: `m_timingPid.iTermMin/Max = engineConfiguration->...`.
- Регенерация `engine_configuration_generated_structures_*.h`.

### Фаза 2 — enable-гейты + защёлка (код)
- Без новых конфиг-полей: детектор ХХ — `Phase::Idling`; время — `idlePidActivationTime`; циклы — `afterCrankingIACtaperDuration`.
- `idle_thread.h`: `bool m_timingPidArmed` (и `float m_timingPidSlewed` для фазы 3).
- `idle_thread.cpp` `getIdleTimingAdjustment()`: §3.2/§3.3 (окно, hard-гейты, защёлка), сброс при
  уходе из Idling / выходе из окна / нажатии педали.

### Фаза 3 — асимметричный slew (код + конфиг)
- `rusefi_config.txt`: `idleTimingPidSlewRiseRate/FallRate`.
- `idle_thread.cpp`: обернуть выход `getOutput` в §3.4, вести `m_timingPidSlewed`, сбрасывать вместе
  с `reset()`.

### Фаза 4 — (справочно, вне idle-ПИД)
- PT1 `0x705`/`0x706` и plausibility `0x70d` — исполнитель искры, не idle-ПИД. Отдельная задача.
- Мёртвая зона воздуха `0x480`=0.0048 — для развязки «зажигание быстрое + воздух медленный».

---

## 6. Итоговая таблица конфиг-правок (idle timing)

| Поле | Сейчас | → сток |
|---|---|---|
| `useIdleTimingPidControl` | no | **yes** |
| `idleTimingPid_pFactor` | 0.05 | **0.4004** |
| `idleTimingPid_iFactor` | 0.02 | **0.0519** |
| `idleTimingPid_dFactor` | 2.0E-4 | **0.0** |
| `idleTimingPid_minValue` | 10 | **−15** |
| `idleTimingPid_maxValue` | 30 | **+20** |
| `idleTimingPid_iTermMin/Max` | (нет) | **−15 / +20** (новые) |
| `idleTimingSoftEntryTime` | 0.0 | **1–2 с** |
| `idlePidActivationTime` | 0.0 | **1–2 с** |
| `idleTimingPidSlewRiseRate/FallRate` | (нет) | **калибр., °/с** (новые) |

---

## 7. Результаты доработки анализа (декомпиляция, 2026-12-05)

1. ✅ **Окно RPM `0x6b6` = [576, 840] об/мин** — подтверждено (цепочка `0x200047a8=rpm×5 → ×2/5 → rpm×2 → фильтр ×8 → 0x20003C02=rpm×16`; якорь «Диапазон оборотов для AC»=Q1). Это **окно разрешения резерва УОЗ**: активен в 576–840, верх = тёплый целевой ХХ (840) — намеренно, чтобы не трогать холодный пуск/нагрузку выше. **В rusEFI всё равно использовать флаг idle (`Phase::Idling`)**, т.к. жёсткое окно привязано к стоковой цели 840 и не подстроится под твой таргет/нагрузку.
2. ✅ **Гейты послепуска** — **использовать текущие значения из msq** (не стоковые `0x6b7`/`0x6b8`):
   время — `idlePidActivationTime` / `idleTimingSoftEntryTime`; циклы — `afterCrankingIACtaperDuration`
   (таблица циклов после пуска). Стоковый числовой масштаб (`0x6b7`=20/`0x6b8`=150) не нужен.
3. ✅ **Частота задачи ПИД = 20 мс/50 Гц** (таск 20, период 4 тика × 5 мс) — подтверждено.
4. ⚠️ **Slew-ставки в стоке = 0** (отключены, чистый кламп −30…+60°). НО slew-механизм
   **реализовать с настраиваемыми ставками** (rise/fall, °/с) — пользователь будет менять значения.
   Стоковая структура `FUN_08024298`: рост ограничен верхним пределом `hi`, спад — шагом; состояние
   `0x20001F26`. Для rusEFI — два конфиг-поля `idleTimingPidSlewRiseRate`/`FallRate` (°/с), дефолт 0
   (отключено).
5. ✅ **Знак резерва: положительный выход ПИД = ОПЕРЕЖЕНИЕ** (исправлено 2026-12-05; прежний
   «=ретард» был неверен). Резерв — это **запрос момента, реализуемый опережением**. Цепочка:
   `err = цель(0x2000401C) − RPM(0x20003D40)` (в `FUN_08034564`) → RPM ниже цели → резерв `0x200040EC`
   РАСТЁТ → retard `0x20003DEA = −0x6cc(eff)` менее отрицателен → `command = optimal + retard` → опережение ↑.
   **Для rusEFI: `timingPidCorrection = +резерв` (БЕЗ инверсии)** — совпадает с rusEFI-конвенцией.
6. ✅ **PT1 `0x705` = 8192 → α = 0.5** (но это фильтр фазы исполнителя искры, не idle-ПИД).
7. **I-кламп vs выходной кламп**: сток клампит только I (`0x6b4`/`0x6b5` = −15…+20°); для rusEFI
   добавить `idleTimingPid_iTermMin/Max` + выходной кламп `minValue/maxValue` = −15/+20.
8. ✅ **Резерв-рампа (подтверждено, 2026-12-05):** сток — НЕ классический ПИД, а **генератор резерва с
   фиксированной скоростью**. Ошибка `err = цель(0x2000401C) − RPM(0x20003D40)` считается в `FUN_08034564`
   → знак рампы `0x200036F4`; `FUN_080a41cc` по этому флагу наращивает резерв `0x200040EC` фиксированным
   шагом (P=`(205·4)>>3`=102.5, I=`17·4·256`=17408/такт). Т.е. «P=0.4004°/rpm»/«I=0.052°/rpm/с» — это
   фиксированные шаги рампы, а не per-rpm усиления (вход «ошибки» `param_14`=`0x20003F8A` = константа 4).

## 8. Уточнения реализации (по замечаниям)

- **Не дублировать конфиг**: детектор ХХ — флаг `Phase::Idling` (существующая логика, гистерезис
  `idlePidRpmUpperLimit`/`idlePidRpmDeadZone`); гейт циклов — `afterCrankingIACtaperDuration`; время —
  `idlePidActivationTime` / `idleTimingSoftEntryTime`.
- **Работать с `21129-1.msq`** (текущие значения: `useIdleTimingPidControl=yes`, `p=0.02`, `i=0.05`,
  `d=0`, `min=-5`, `max=60`, `idlePidRpmUpperLimit=500`, `afterCrankingIACtaperDuration`=0×6,
  `idleAdvance`=8/45/45/20/…).
- **Знак**: выход ПИД применять как `timingPidCorrection = +reserve` (БЕЗ инверсии, совпадает с rusEFI).
- **Java-консоль + графики**: добавить конфигурацию по аналогии со сток ETB, онлайн-конфигурацию,
  и те же графики в логе, что для ETB.

## 9. Java-консоль, логи и burn (по аналогии с ETB)

### 9.1 Редактируемые параметры в консоли (конфиг-поля `rusefi_config.txt` → `.ini`)

Все поля ниже попадают в генерируемый `.ini` (TunerStudio/Java-консоль) и редактируются онлайн.
Группа «Idle → Ignition timing PID»:

| Поле | Тип | Ед. | Назначение | Статус |
|---|---|---|---|---|
| `useIdleTimingPidControl` | bit | — | вкл/выкл контур | есть |
| `idleTimingPid_pFactor` | float | °/rpm | P-усиление | есть |
| `idleTimingPid_iFactor` | float | °/rpm/с | I-усиление | есть |
| `idleTimingPid_dFactor` | float | — | D (не нужен) | есть |
| `idleTimingPid_minValue` | float | ° | нижний кламп выхода | есть |
| `idleTimingPid_maxValue` | float | ° | верхний кламп выхода | есть |
| `idleTimingPid_iTermMin` | int16 | ° | I-кламп низ | **добавить** |
| `idleTimingPid_iTermMax` | int16 | ° | I-кламп верх | **добавить** |
| `idleTimingPidSlewRiseRate` | float | °/с | slew рост | **добавить** |
| `idleTimingPidSlewFallRate` | float | °/с | slew спад | **добавить** |
| `idleTimingSoftEntryTime` | float | с | плавное включение (ramp) | есть |
| `idlePidActivationTime` | float | с | гейт после пуска (время) | есть (переисп.) |
| `idlePidRpmUpperLimit` | int16 | RPM | верх ХХ | есть (переисп.) |
| `idlePidRpmDeadZone` | int | RPM | мёртвая зона | есть (переисп.) |
| `useSeparateAdvanceForIdle` | bit | — | отдельная idle-таблица УОЗ | есть |

### 9.2 Таблицы (кривые)

| Таблица | Тип | Ось | Назначение |
|---|---|---|---|
| `idleAdvance` / `idleAdvanceBins` | кривая 8 т. | rpm | фактический УОЗ на ХХ |
| `afterCrankingIACtaperDuration` / `...Bins` | кривая 6 т. | CLT | циклы после пуска (переисп. для гейта) |

### 9.3 Графики в логе (как для ETB)

ETB-поля заданы в `firmware/controllers/actuators/electronic_throttle.txt` (структура
`electronic_throttle_s`) с категорией `@@GAUGE_CATEGORY_ETB@@`; они автоматически попадают в MLG-лог
(`log_fields_generated.h` / `sensors.java`) и рисуются на графиках. По аналогии добавить в live-data
структуру idle (`idle_state_s`/`ignition_state_s`) и output-каналы:

| Поле | Ед. | Что |
|---|---|---|
| `idleTimingPidOutput` | ° | выход ПИД (резерв) |
| `idleTimingPidError` | rpm | ошибка `target − rpm` |
| `idleTimingPidTarget` | rpm | целевые обороты ХХ |
| `idleTimingPidActive` | — | флаг разрешения (защёлка) |
| `idleTimingPidSlewed` | ° | выход после slew |

Уже есть поле `timingPidCorrection` («Idle: Timing adjustment», категория «Timing») — достаточно как
базовый канал; остальные добавить в ту же категорию «Timing» (или новую «Idle timing»).

### 9.4 Применение в рантайме (burn)

- Все поля — в `rusefi_config.txt`, т.е. **онлайн-конфигурируемы**: попадают в `.ini` и применяются по
  Burn (запись страницы настроек) без перезагрузки.
- Поля ПИД (`idleTimingPid_*`, включая новые `iTermMin/Max`/`SlewRise/FallRate`) перечитываются в
  `IdleController::init()` / `onConfigurationChange()` (как уже делает `getIdleTimingAdjustment`), чтобы
  burn применялся на лету.
- Таблицы `idleAdvance` / `afterCrankingIACtaperDuration` — кривые, тоже burn-онлайн.
