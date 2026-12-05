# M74.9 ETB → rusEFI: порт стокового регулятора — итоги сессии

Сессия завершила перенос стокового регулятора положения дроссельной заслонки
Itelma M74.9 (`FUN_08021920`) в rusEFI «как есть», за runtime-флагом, с сохранением
классического PID-пути. Анализ/реверс-инжиниринг задокументированы ранее в
`m749_etb_port_controller_structure.md`, `m749_etb_port_pwm_stage.md`,
`m749_etb_port_ff_design.md`, `m749_etb_port_i2_design.md` и др. Здесь — что именно
реализовано, какие были грабли и как они решались.

## Коррекция (2026-12-04)

Ряд выводов этой сессии позже опровергнут дизассемблером (см.
`m749_etb_tuning_session_record.md`, «Сессия 3»):

- Реализованные здесь `actual = PRIMARY` (`Sensor::get(Tps1Primary)`) и **убранная
  P-мёртвая зона** — ошибки; откачены. На самом деле `actual` и `reference` — оба
  консенсус `0.5·(ch1+ch2)` (`Sensor::get(Tps1)`), но с **разными фильтрами входов**
  (уточнено 2026-12-05, «Сессия 5»): `actual` — медиана из 5, `reference` — скользящее
  среднее из 2.
- I2 (`0x13e`) индексируется `ref2 − actual` (предыдущий таргет − факт = ошибка), а
  не `reference − actual` (= split).
- I2-кламп (`0x140`) симметричный `±0.3125`, а не односторонний `[0, −0.15625]`.
- FF-scale (`0x13c`) — колонка `B − r` (таргет − консенсус ≈ ошибка), не `actual`.

## Ветка и коммиты

Ветка `m74_9-etb-stock-regulator` (от `maccan-tx-fix`). Реализация — 4 коммита:

| Коммит | Что |
|---|---|
| `72849b6300` | `EtbStockRegulator` + конфиг-поля + привязка в `EtbController` |
| `a8042f675c` | отключение 14/V (двойная Ubat-компенсация) + TS-диалог + unit-тесты |
| `2fac5767ea` | guard `&& isEtbMode()` + реструктуризация TS-диалога в отдельные пункты меню |
| `be33d960dc` | убрал условие `{ etbUseStockRegulator }`, из-за которого пункты были серыми |

## Что реализовано

### Регулятор `EtbStockRegulator` (`firmware/controllers/actuators/electronic_throttle_stock.{h,cpp}`)

Структура `Σ = P + I + I2 + D + FF` (все в Q13-плавающих):

- **P** — кривая `etbStockPBins/PValues` по Δerror.
- **I** — ФНЧ 1-го порядка `state += 0.60·(curve(target−reference) − state)`.
- **I2** — односторонний аккумулятор `0x13e`×`0x13f`, кламп `[−0.15625, 0]`.
- **D** — `etbStockDBins/DValues × DScale` (в этой калибровке = 0).
- **FF** — по ошибке: `(FF1(e) + FF2(e)) × scale(sign(e), actual)`.
- сумма клампится `±1.5625`, затем Ubat-gain (кривая `0x145`), затем два знаковых
  клампа: `duty>0 → [0.046875, 1.25]`, `duty<0 → [−1.25, −0.046875]`, `0 → 0`.
- выход `−out·64` — знак инвертирован (сток `+`=закрыть, rusEFI `+`=открыть);
  масштаб `stock 1.0 ⇔ 64% rusEFI duty` (делитель `0x3200=12800`, см. `m749_etb_port_pwm_stage.md`).

### Конфиг (`firmware/integration/rusefi_config.txt`)

- `bit etbUseStockRegulator` (дефолт «no»).
- `#define ETB_STOCK_*_CURVE_SIZE` + 25 полей `etbStock*` (P/I/FF1/FF2/FF-scale/I2/
  I2-clamp/D/D-scale/Ubat-gain + скаляры `etbStockIFilterGain`, `I2LimitMin/Max`,
  `DutyMax/Min`).
- **Важно:** поля добавлены после `etbBiasValues`, поэтому попали в
  `persistent_config_s`, а не в `engine_configuration_s`. Доступ — через глобальный
  `config->`, НЕ через `engineConfiguration->`.

### Привязка (`firmware/controllers/actuators/electronic_throttle.{cpp,impl.h}`)

- `init`/`reset` сбрасывают `m_stockRegulator`.
- `getClosedLoop`: при `config->etbUseStockRegulator && isEtbMode()` считает
  `reference = 0.5·(primary + secondary TPS)` и `batteryV`, возвращает
  `m_stockRegulator.getOutput(...)`.
- `getOpenLoop`: при том же условии — ранний возврат 0.
- `setDefaultEtbParameters()` → `setDefaultEtbStockParameters()` (стоковые дефолты).

### Моторный слой (`firmware/controllers/system/dc_motor.{h,cpp}`)

- `TwoPinDcMotor` получил флаг `setDisableVoltageCompensation(bool)` — пропускает
  член `14/V` в `set()` для ETB при включённом стоковом регуляторе (иначе двойная
  компенсация с `0x145`). Для wastegate/idle/stepper `14/V` остаётся.

### TS/console

- Диалог `etbStockDialog` (флаг + 5 скаляров) + 11 отдельных `etbStock*CurveDialog`
  (каждая кривая — свой пункт), сгруппированы в `groupMenu = "Stock M74.9 ETB
  regulator"` в меню «Controller». Все 12 пунктов всегда активны (без `{ etbUseStockRegulator }`).

### Unit-тесты (`unit_tests/tests/actuators/test_etb_stock.cpp`)

8 тестов: направление/знак, FF-по-ошибке и ноль в steady-state, I-ФНЧ, I2-односторонний,
насыщение 80%, кламп суммы ±1.5625 до Ubat-gain, пол duty-min, reset. Все проходят.

## Как решались проблемы (root causes)

1. **`error: 'struct engine_configuration_s' has no member named 'etbUseStockRegulator'`**
   — НЕ протухший PCH (как предполагалось в начале). Поля `etbStock*` сгенерировались в
   `persistent_config_s` (т.к. добавлены после `etbBiasValues`), а код обращался через
   `engineConfiguration` (`engine_configuration_s*`). Решение: `config->` вместо
   `engineConfiguration->`.

2. **Link errors (`undefined reference to EtbStockRegulator::...`)** — новый
   `electronic_throttle_stock.cpp` не был добавлен в список сборки. Решение: строка в
   `firmware/controllers/controllers.mk`.

3. **hex2dfu не запускается на macOS** — `bundle.mk` ставит `H2D =
   ../misc/encedo_hex2dfu/hex2dfu.bin` (Linux ELF). Обход (не коммитить): сборка с
   `H2D=../misc/hex2dfu/hex2dfu.mac` (Mach-O arm64 уже лежит в `misc/hex2dfu/`).

4. **Bootloader `No rule to make target 'blbuild/pch/pch.h'`** — протухший
   `firmware/bootloader/.dep/pch.h.gch.d` ссылался на удалённый `blbuild/pch/pch.h`.
   Решение: `rm -rf firmware/bootloader/.dep firmware/bootloader/blbuild`.

5. **Двойная Ubat-компенсация** — `dc_motor.cpp:61` множил `14/V`, а стоковый регулятор
   уже применял `0x145`. Решение: per-motor флаг, см. выше.

6. **Вёрстка ETB-диалога ехала** — изначально 11 кривых + 6 полей были в одном
   `etbStockDialog`, вставленном в `Center` бордера `etbDialog`. Решение: разнести на
   отдельные пункты меню (как у VE/ignition/torque таблиц).

7. **Пункты серые/недоступны** — `groupChildMenu = X, "Title", 0, { etbUseStockRegulator }`
   отключал пункты при флаге=0, включая сам «Settings» (замкнутый круг). Решение:
   убрать хвост `, 0, { etbUseStockRegulator }`.

8. **Диалог виден при открытии `.msq`, но не при подключении к ЭБУ** — консоль при
   подключении ищет `.ini` по сигнатуре и находила протухший
   `~/rusefi_m74_9.ini` (ветка `maccan-tx-fix`, хеш `3205755648`, без диалога) в
   домашней папке (путь `..` проверяется первым). Решение: удалить протухшие кеши
   (`~/rusefi_m74_9.ini`, `~/.rusEFI/ini_database/*.ini`,
   `~/.efiAnalytics/TunerStudio/config/ecuDef/*m74_9*.ini`) и положить свежий `.ini`
   (хеш `3253488842`) на место `~/rusefi_m74_9.ini`. Плюс — перепрошить прошивку с
   сигнатурой `3253488842`.

## Ключевые факты/решения

- **Масштаб duty:** stock `1.0 = 64%` rusEFI duty; overdrive `1.25 = 80%` (под клампом
  ±0.9, обрезки нет). Полный ход `1.5625 = 100%`.
- **ZW-область:** ETB-код (`EtbController::*`, `EtbStockRegulator::*`,
  `setDefaultEtbStockParameters`, `interpolate2d`) лежит в zero-wait флеше — линкер
  `m749.ld` захватывает `.text.*Etb*/etb*/Throttle*/throttle*` в `.m749_fast_text`.
- **Стоковые значения в бинарнике — только дефолты.** Рантайм-значения живут в
  `persistent_config_s` во флеше (MFS); читаются на старте, правятся в TS/консоли + Burn.

## Открытые follow-up

- Консоль не скачивает `.ini` с rusefi.com для локальных/неопубликованных сборок — при
  ручном подключении надо, чтобы свежий `.ini` лежал в проверяемом каталоге (или
  пользоваться локальным `firmware/tunerstudio/generated/rusefi_m74_9.ini`).
- `getClosedLoop`/`getOpenLoop` ветвятся по `etbUseStockRegulator && isEtbMode()` — для
  wastegate/idle уже корректно, но сам флаг глобальный (на платах с несколькими ETB
  регулятор применится ко всем троттлам разом).
- Единичная генерация `gen_config_board.sh` не пересобирает ramdisk: после правок
  `tunerstudio.template.ini`/`rusefi_config.txt` нужен `rm -f firmware/.ramdisk-sentinel`
  + пересборка, иначе вшитый в прошивку `.ini` останется старым.
