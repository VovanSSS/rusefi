# M74.9 → rusEFI: «стоковый» режим датчиков CLT (ДТОЖ) и IAT (ДТВ) — план реализации

> Статус: **актуальный проект** (заменяет англоязычный `docs/m749_clt_iat_stock_port_design.md`,
> который подавал в конвертер **абсолютное напряжение** и тем самым воспроизводил тот же баг).
> Опирается на `docs/m749_clt_iat_stock_analysis.md` (прочитать обязательно).

---

## 0. Резюме (главные выводы, в т.ч. «недостающий кусок»)

1. Сток хранит CLT и IAT как 17-точечную **ратиометричную** таблицу «доля делителя → температура»:
   ось `X` — счёт, `Y` — °C. Ключевое соотношение (подгонка Steinhart–Hart R²≈0.999):

   ```
   X/1023 = R_ntc / (R_ntc + R_pullup) = V_узла / V_подтяжки
   ```

2. Сток вычисляет `X` из сырого 10-битного счёта АЦП через **скаляр `0x910` = `6221` (Q12)**:

   ```
   X = 6221/4096 · raw_10bit = 1.5188 · raw_10bit
   ```

3. **Недостающий кусок** (то, что предыдущий дизайн сделал неверно): в конвертер нужно подавать
   **безразмерное отношение** `X/1023` (или эквивалентный счёт `X`), а **не** абсолютные вольты.
   rusEFI даёт конвертеру `adcGetScaledVoltage() = V_узла` (вольты) — это НЕ ратиометрично.
   Правильный пересчёт в терминах того, что реально есть у rusEFI (12-битный АЦП, опора 3.3 В,
   делитель 2.0):

   ```
   X/1023 = 1.5188 · raw_12bit / 4095
          = 1.5188 · adcGetRawVoltage() / adcVcc
          = adcGetScaledVoltage() / 4.3455
   ```

   То есть отношение получается из **сырого счёта АЦП** умножением на `1.5188` и делением на
   полную шкалу — ровно так, как это делает сток, без каких-либо абсолютных вольт.

4. **Выведенное напряжение подтяжки**: из формулы при делителе `2.0` и опоре `3.3 В` следует

   ```
   V_подтяжки = 2.0 · 3.3 / 1.5188 = 6.6 / 1.5188 ≈ 4.3455 В  (≈ 4.35 В)
   ```

   Это **не** 5.0 В и **не** `VTRK = VBATT/2.5`. Именно фиксированные ≈4.35 В и делают сток
   ратиометричным (не зависящим от борта) — в этом суть. Подробный вывод — §2.4.

---

## 1. Обозначения

| Символ | Смысл |
|---|---|
| `raw_10bit` | стоковый 10-битный счёт АЦП (0..1023), опора VDDA = 3.3 В |
| `raw_12bit` | rusEFI 12-битный счёт АЦП (0..4095), опора VDDA = 3.3 В |
| `adcVcc` | опорное напряжение АЦП, `engineConfiguration->adcVcc = 3.3f` (V3V3) |
| `V_mcu` | напряжение на пине МК = `adcGetRawVoltage()` = `raw_12bit/4095 · adcVcc` |
| `D` | коэффициент делителя = `analogInputDividerCoefficient` = **2.0** для CLT/IAT |
| `V_узла` (`V_node`) | напряжение в точке NTC/подтяжка = `adcGetScaledVoltage()` = `V_mcu · D` |
| `K` | стоковый скаляр = `6221/4096` = **1.51879883…** |
| `X` | ось стоковой таблицы = `K · raw_10bit` |
| `V_подтяжки` | напряжение питания подтяжки (выводится, §2.4) |

---

## 2. Точный пересчёт (математика + числа)

### 2.1 Что реально получает конвертер

Для CLT (`EFI_ADC_39`) и IAT (`EFI_ADC_32`) цепочка такова
(`firmware/hw_layer/adc/adc_subscription.cpp` + `adc_inputs.cpp` + `adc_math.h`):

```
raw_12bit (0..4095)
  → adcGetRawVoltage()   = V_mcu  = raw_12bit/4095 · adcVcc        // напряжение на пине МК
  → adcGetScaledVoltage()= V_node = V_mcu · D                       // D = getAnalogInputDividerCoefficient()
```

`AdcSubscription::SubscribeSensor(sensor, channel, lowpassCutoff)` при `voltsPerAdcVolt == 0`
подставляет `entry->VoltsPerAdcVolt = getAnalogInputDividerCoefficient(channel)`; в
`UpdateSubscribers()` конвертеру подаётся `adcGetRawVoltage() · VoltsPerAdcVolt`. Для CLT/IAT
это `V_node = V_mcu · 2.0` (вольты в точке NTC). Именно эти вольты и получал прежний дизайн —
и именно поэтому он был нератиометричен.

### 2.2 Пересчёт 12 бит ↔ 10 бит

Оба разрешения измеряют одно и то же напряжение `V_mcu` с одной опорой `adcVcc`:

```
raw_10bit = V_mcu / adcVcc · 1023
raw_12bit = V_mcu / adcVcc · 4095
⇒  raw_10bit = raw_12bit · 1023 / 4095
```

### 2.3 Точная формула `X` / `X/1023` через то, что есть у rusEFI

Подставляем:

```
X      = K · raw_10bit = K · raw_12bit · 1023/4095
X/1023 = K · raw_12bit / 4095
```

В терминах напряжений (`adcGetRawVoltage = V_mcu = raw_12bit/4095 · adcVcc`,
`adcGetScaledVoltage = V_node = V_mcu · D`):

```
X/1023 = K · V_mcu / adcVcc                        // (a) из «сырого» напряжения (до делителя)
       = K · V_node / (D · adcVcc)                 // (b) из «масштабированного» напряжения (после ×D)
       = V_node / (D · adcVcc / K)                 // (c) эквивалентно V_node / V_подтяжки
```

Числа для m74_9 (`D = 2.0`, `adcVcc = 3.3`, `K = 1.51879883`):

```
X/1023 = 1.51879883 · raw_12bit / 4095
       = 1.51879883 · V_mcu / 3.3
       = V_node / 4.3455
```

Масштабные коэффициенты для реализации:

| Назначение | Значение |
|---|---|
| `X/1023` из `raw_12bit` | `K / 4095 = 1.51879883/4095 = 0.00037089…` |
| `X/1023` из `V_mcu` (gain подписки) | `K / adcVcc = 1.51879883/3.3 = 0.46024…` |
| `X/1023` из `V_node` (если конвертер сам делит) | `K / (D·adcVcc) = 1.51879883/6.6 = 0.23012…` (т.е. делить на `4.3455`) |
| `X` (счёт) из `raw_12bit` | `K · 1023/4095 = 0.37935…` (т.е. `X = 0.37935 · raw_12bit`) |

### 2.4 Выведенное напряжение подтяжки

По определению ратиометричной доли для NTC на массу с подтяжкой к плюсу:

```
X/1023 = R_ntc/(R_ntc + R_pullup) = V_node / V_подтяжки
```

Сравнивая с (b): `V_node / V_подтяжки = K · V_node / (D · adcVcc)`, получаем

```
V_подтяжки = D · adcVcc / K = 2.0 · 3.3 / 1.51879883 = 6.6 / 1.51879883 ≈ 4.3455 В
```

**Вывод (помечено как «выведено»):** из стоковой таблицы + скаляра `1.5188` + делителя `2.0` +
опоры `3.3 В` следует напряжение подтяжки **≈ 4.35 В**. Это фиксированная (регулированная)
рельса, а не 5.0 В и не батарейно-следящая `VTRK = VBATT/2.5`. Ровно поэтому сток и не имеет
«−30 °C»-бага: у него нет плавающего по борту напряжения, которое надо было бы знать абсолютно.

> Примечание/риск: эмпирические записи в `CLAUDE.md` (08-2026) говорили «rail ≈ 5 В / VTRK».
> Это — **гипотеза** для клон-платы (rusEFI-конфиг жёстко задавал `bias_resistor=1500`,
> `supply=5.0`), которую данный вывод **заменяет**: стоковый скаляр однозначно даёт ≈4.35 В.
> Для порта значение рельсы не критично — порт воспроизводит **арифметику стока**
> (`X/1023 = 1.5188 · raw_12bit/4095`), а не абсолютные вольты. См. §9 «Риски».

---

## 3. Что хранить и что подавать: вариант (A) vs (B)

Оба варианта математически эквивалентны. Выбираем **вариант (A) — безразмерная доля `X/1023`**.

| | (A) доля `X/1023` (0..1) | (B) счёт `X` (42..1002) |
|---|---|---|
| храним в `bins[]` | `X_i / 1023` | `X_i` (буквально из `.clb`) |
| подаём в конвертер | `1.5188 · raw_12bit / 4095` | `1.5188 · raw_12bit · 1023/4095` |
| домен входа конвертера | 0..1 (чистое отношение) | 0..1554 («растянутый счёт», полная шкала нефизична) |
| порог обрыва | `≈ 1.0` | `≈ 1023` |
| порог КЗ | `≈ 0` | `≈ 0` |
| читаемость в TS | ясная (0..1) | чуть менее очевидна |

**Обоснование (A):**

1. `X/1023` — это **само определение** ратиометричной доли `R/(R+R_pullup)`. Хранить и подавать
   именно её — значит явно зафиксировать «ратиометричность» и исключить возврат к абсолютным
   вольтам.
2. Домен конвертера 0..1 самодокументируем; пороги обрыва/КЗ ложатся на 1.0/0.0 (§7).
3. Формула `X/1023 = K · raw_12bit/4095` **не зависит** ни от `adcVcc`, ни от делителя `D`
   (оба сокращаются) — это максимально устойчивый к конфигурации пересчёт.
4. Значения `bins` для варианта (B) — это «растянутый счёт», у которого полная шкала (1554)
   не соответствует ничему физическому; доля (0..1) чище.

Полный список `X_i` (счёт) и `X_i/1023` (доля) обоих датчиков — в §6 (дефолты).

---

## 4. Архитектура

### 4.1 Новый конвертер `StockRatioTempFunc<TSize>`

Тонкая обёртка над уже существующим `interpolate2d` (`firmware/libfirmware/util/include/rusefi/interpolation.h`)
+ те же проверки валидности, что у `ThermistorFunc`. `interpolate2d`/`priv::getBin` уже клампит
выход за границы оси к крайним точкам — это ровно то же, что делает стоковый `FUN_08004a8c`.

Конвертер **не** использует `ResistanceFunc`, `bias_resistor` и напряжение питания для
преобразования (сток их не хранит). Вход — **доля `X/1023` (0..1)**.

### 4.2 Где подключается

`firmware/init/sensor/init_thermistors.cpp::configureTempSensorFunction()` — единая точка выбора
`LinearFunc` vs `thermistor_t`. Расширяем до 3-ветвевого выбора: **сток-таблица → linear → thermistor**,
и добавляем CLT/IAT-обёртку (см. псевдокод §8). Остальные 6 температурных слотов
(oil/fuel/ambient/compressor/aux1/aux2) не трогаем.

### 4.3 Прецедент: `etbUseStockRegulator` + `etbStock*`

Паттерн «флаг + `float[N]`-массивы, авто-экспорт в TS/консоль» уже реализован для ETB
(`firmware/controllers/actuators/electronic_throttle_stock.{h,cpp}` + блок `etbUseStockRegulator`/
`etbStock*Bins/Values` в `rusefi_config.txt`, ~строка 2093). Новый режим CLT/IAT устроен так же:
2 флага (по одному на датчик, дефолт выкл) + 4 массива (bins/values × 2 датчика).

---

## 5. Новые поля конфигурации

Все — в `firmware/integration/rusefi_config.txt`. `float[N]`-массивы авто-генерируются в
TunerStudio/консоль ровно как `etbStock*`.

### 5.1 `#define` размеров (рядом с thermistor-секцией, ~строка 529)

```c
#define CLT_STOCK_TABLE_SIZE 17
#define IAT_STOCK_TABLE_SIZE 17
```

Обе — 17 (стоковые `.clb`-кривые 17-точечные). Отдельные define, чтобы будущая калибровка с
иным числом точек могла разойтись без затрагивания второй.

### 5.2 Флаги + массивы (вставить после `ThermistorConf iat;` ~строка 669)

```c
bit useStockCltSensor,"yes","no";Use stock M74.9 ratio->temperature table for CLT instead of thermistor/linear.
bit useStockIatSensor,"yes","no";Use stock M74.9 ratio->temperature table for IAT instead of thermistor/linear.

float[CLT_STOCK_TABLE_SIZE] cltStockRatioBins;stock M74.9 CLT ratio bins (X/1023);"ratio", 1, 0, 0, 1, 6
float[CLT_STOCK_TABLE_SIZE] cltStockTempValues;stock M74.9 CLT temperature values;{bitStringValue(unitsLabels, useMetricOnInterface)}, {useMetricOnInterface ? 1 : 1.8}, {useMetricOnInterface ? 0 : 17.77777}, {useMetricOnInterface ? -55 : -67}, {useMetricOnInterface ? 200 : 392}, 2

float[IAT_STOCK_TABLE_SIZE] iatStockRatioBins;stock M74.9 IAT ratio bins (X/1023);"ratio", 1, 0, 0, 1, 6
float[IAT_STOCK_TABLE_SIZE] iatStockTempValues;stock M74.9 IAT temperature values;{bitStringValue(unitsLabels, useMetricOnInterface)}, {useMetricOnInterface ? 1 : 1.8}, {useMetricOnInterface ? 0 : 17.77777}, {useMetricOnInterface ? -55 : -67}, {useMetricOnInterface ? 200 : 392}, 2
```

| Поле | Тип | Дефолт | Единица | Min | Max | Разрядов |
|---|---|---|---|---|---|---|
| `useStockCltSensor` | `bit` | `0` (выкл) | — | — | — | — |
| `useStockIatSensor` | `bit` | `0` (выкл) | — | — | — | — |
| `cltStockRatioBins[17]` | `float[17]` | `X/1023` (§6) | `ratio` | 0 | 1 | 6 |
| `cltStockTempValues[17]` | `float[17]` | `Y` (°C, §6) | °C | −55 | 200 | 2 |
| `iatStockRatioBins[17]` | `float[17]` | `X/1023` (§6) | `ratio` | 0 | 1 | 6 |
| `iatStockTempValues[17]` | `float[17]` | `Y` (°C, §6) | °C | −55 | 200 | 2 |

6 знаков у `ratio` нужно, чтобы значения вида `0.041056`/`0.1871` корректно пережили
round-trip. Температуры — тот же блок `{bitStringValue(...)}`, что у `thermistor_conf_s`.

### 5.3 Переиспользуемые поля (что НЕ добавляем)

| Существующее поле/хук | Зачем переиспользуется |
|---|---|
| `ThermistorConf clt` / `ThermistorConf iat` (`.adcChannel`) | канал АЦП (сток-режим подписывается на тот же канал) |
| `useLinearCltSensor` / `useLinearIatSensor` | селектор linear/thermistor при выключенном сток-флаге; приоритет: сток → linear → thermistor |
| `cltSensorPulldown` / `iatSensorPulldown` | (не меняются) только для thermistor-ветки; в сток-режиме не используются |
| `interpolate2d` (+ `priv::getBin`) | готовый клампинг-лукап (как у стока) |
| `adcVcc` (3.3) | используется в gain подписки (§7) |
| `thermistor_conf_s` (`tempC_1..3`, `resistance_1..3`, `bias_resistor`) | **НЕ** используются сток-режимом |

Никаких новых полей для сопротивления/питания не добавляем — в этом смысл режима.

---

## 6. Дефолты таблиц (`setDefaultCltIatStockTables()`)

Функция `setDefaultCltIatStockTables()` заполняет 4 массива точными стоковыми значениями.
Рекомендуемое место — новый файл конвертера (или `m74_9/board_configuration.cpp` рядом с
дефолтами платы); вызов — в `m74_9_boardDefaultConfiguration()`.

### 6.1 CLT (ДТОЖ), калибровка id `0x12A`

| # | X (счёт) | X/1023 (доля) | °C |
|---|---|---|---|
| 0 | 42 | 0.041056 | 123.68 |
| 1 | 58 | 0.056696 | 107.85 |
| 2 | 74 | 0.072336 | 100.38 |
| 3 | 106 | 0.103617 | 87.98 |
| 4 | 138 | 0.134897 | 79.23 |
| 5 | 170 | 0.166178 | 72.08 |
| 6 | 234 | 0.228739 | 60.69 |
| 7 | 298 | 0.291300 | 52.27 |
| 8 | 426 | 0.416422 | 38.37 |
| 9 | 554 | 0.541544 | 27.35 |
| 10 | 682 | 0.666667 | 15.21 |
| 11 | 810 | 0.791789 | 2.80 |
| 12 | 874 | 0.854350 | −5.88 |
| 13 | 938 | 0.916911 | −17.13 |
| 14 | 970 | 0.948192 | −26.70 |
| 15 | 986 | 0.963832 | −31.17 |
| 16 | 1002 | 0.979472 | −41.52 |

### 6.2 IAT (ДТВ), калибровка id `0x106`

| # | X (счёт) | X/1023 (доля) | °C |
|---|---|---|---|
| 0 | 44 | 0.043011 | 121.38 |
| 1 | 76 | 0.074291 | 101.61 |
| 2 | 108 | 0.105572 | 86.80 |
| 3 | 140 | 0.136852 | 77.98 |
| 4 | 172 | 0.168133 | 69.97 |
| 5 | 204 | 0.199413 | 62.52 |
| 6 | 236 | 0.230694 | 57.09 |
| 7 | 300 | 0.293255 | 47.14 |
| 8 | 364 | 0.355816 | 38.67 |
| 9 | 492 | 0.480938 | 25.30 |
| 10 | 620 | 0.606061 | 11.59 |
| 11 | 748 | 0.731183 | −1.29 |
| 12 | 812 | 0.793744 | −8.77 |
| 13 | 876 | 0.856305 | −17.83 |
| 14 | 908 | 0.887585 | −24.63 |
| 15 | 940 | 0.918866 | −31.05 |
| 16 | 972 | 0.950146 | −41.44 |

Псевдокод дефолтов (значения `X/1023`):

```cpp
void setDefaultCltIatStockTables() {
	// CLT (ДТОЖ), id 0x12A. bins = X/1023, values = °C.
	const float cltRatio[17] = {
		0.041056f, 0.056696f, 0.072336f, 0.103617f, 0.134897f, 0.166178f, 0.228739f,
		0.291300f, 0.416422f, 0.541544f, 0.666667f, 0.791789f, 0.854350f, 0.916911f,
		0.948192f, 0.963832f, 0.979472f
	};
	const float cltDegC[17] = {
		123.68f, 107.85f, 100.38f, 87.98f, 79.23f, 72.08f, 60.69f, 52.27f, 38.37f,
		27.35f, 15.21f, 2.80f, -5.88f, -17.13f, -26.70f, -31.17f, -41.52f
	};

	// IAT (ДТВ), id 0x106.
	const float iatRatio[17] = {
		0.043011f, 0.074291f, 0.105572f, 0.136852f, 0.168133f, 0.199413f, 0.230694f,
		0.293255f, 0.355816f, 0.480938f, 0.606061f, 0.731183f, 0.793744f, 0.856305f,
		0.887585f, 0.918866f, 0.950146f
	};
	const float iatDegC[17] = {
		121.38f, 101.61f, 86.80f, 77.98f, 69.97f, 62.52f, 57.09f, 47.14f, 38.67f,
		25.30f, 11.59f, -1.29f, -8.77f, -17.83f, -24.63f, -31.05f, -41.44f
	};

	copyArray(config->cltStockRatioBins,  cltRatio);
	copyArray(config->cltStockTempValues, cltDegC);
	copyArray(config->iatStockRatioBins,  iatRatio);
	copyArray(config->iatStockTempValues, iatDegC);
}
```

Ось `bins` строго возрастает, `values` убывает — это соответствует требованию `interpolate2d`
к возрастающим bins.

---

## 7. Изменение `getAnalogInputDividerCoefficient()` / подписки

### 7.1 Что НЕ меняем

`getAnalogInputDividerCoefficient()` (`firmware/config/boards/m74_9/board_configuration.cpp`)
**остаётся как есть**: для CLT/IAT по-прежнему возвращает `analogInputDividerCoefficient = 2.0`.
Это физический делитель 2:1, и он нужен дефолтному (термисторному) пути
`ResistanceFunc`, который получает `V_node` в вольтах. Менять его на `1.5188` **нельзя** — это
сломает thermistor/linear-ветку.

### 7.2 Что меняем — только для сток-режима

В сток-режиме подписка должна подавать конвертеру **долю `X/1023`**, а не `V_node`. Делаем это
через явный 4-й параметр `SubscribeSensor(...)` (gain), **не трогая** глобальный делитель:

```
adcGetRawVoltage() · gain = V_mcu · (K / adcVcc) = X/1023
```

т.е.

```cpp
constexpr float STOCK_CLT_IAT_ADC_SCALE = 6221.0f / 4096.0f; // = 1.5188
float stockRatioPerAdcVolt = STOCK_CLT_IAT_ADC_SCALE / engineConfiguration->adcVcc;
// = 1.5188 / 3.3 = 0.46024 на m74_9
AdcSubscription::SubscribeSensor(sensor, channel, 2, stockRatioPerAdcVolt);
```

(для не-стокового пути остаётся `SubscribeSensor(sensor, channel, 2)` → gain по умолчанию
`getAnalogInputDividerCoefficient() = 2.0`).

> Замечание: имя поля `VoltsPerAdcVolt` здесь формально «volts per volt», но по факту это
> «доля на вольт МК» (`0.46024`). Функционально это просто gain, применённый к `V_mcu`;
> комментарий в коде это поясняет. Альтернатива (если хочется сохранить консольный вывод
> `divider=2.0` осмысленным) — оставить подписку как есть и делить `V_node` на `4.3455` внутри
> конвертера; рекомендуем всё же gain-подход, т.к. он хранит ровно стоковую арифметику
> (скаляр `1.5188` до лукапа) и не вводит выведенную константу `4.3455`.

Итог по §7: **`getAnalogInputDividerCoefficient()` не трогаем; меняем только 4-й аргумент
`SubscribeSensor` в сток-ветке CLT/IAT.**

---

## 8. Пороги обрыва / КЗ в сток-режиме

Сток ловит обрыв/КЗ **отдельно** в диагностике `FUN_080aa0b4` (analysis §5): КЗ на массу → счёт ≈ 0,
обрыв → узел всплывает к шине → `X → 1023` (полная шкала таблицы), т.е. `X/1023 → 1.0`.

В rusEFI-каркасе датчика ошибки выражаются кодами `UnexpectedCode::Low` (КЗ) / `High` (обрыв)
(как в `ResistanceFunc`). В домене доли `X/1023`:

| Событие | Условие (доля) | Код |
|---|---|---|
| КЗ на массу | `ratio < 0.05` | `UnexpectedCode::Low` |
| Обрыв | `ratio > 0.98` | `UnexpectedCode::High` |

Константы `0.05` и `0.98` зеркалят `ResistanceFunc` (`raw < 0.05` и `raw > 0.98·supply`), но в
безразмерном домене 0..1 (вместо вольт 0..supply). Таблица CLT занимает `0.041..0.979`, IAT —
`0.043..0.950`, поэтому пороги лежат чуть за пределами таблицы — в «ошибочной» зоне.

Дополнительно, по образцу `ThermistorFunc`, после лукапа сохраняем границы валидности результата:
`celsius < −50 → Low`, `celsius > CLT_UPPER_VALIDATION_LIMIT (250) → High` — как защита от
рукописной таблицы (штатно таблица клампится в `[123.68, −41.52]`, эти границы не срабатывают).

---

## 9. Псевдокод

### 9.1 Конвертер (`firmware/controllers/sensors/converters/stock_ratio_temp_func.h`)

```cpp
#pragma once
#include "sensor_converter_func.h"
#include <rusefi/interpolation.h>   // interpolate2d (уже клампит как сток)

// Верный порт стоковой M74.9 lookup-таблицы «доля X/1023 → температура».
// Вход — уже безразмерная доля X/1023 (0..1), полученная из raw_12bit:
//   X/1023 = 1.5188 * raw_12bit / 4095
// Ни bias_resistor, ни напряжение питания для преобразования НЕ используются.
template<int TSize>
class StockRatioTempFunc final : public SensorConverter {
public:
	StockRatioTempFunc(const float (&ratioBins)[TSize],
	                   const float (&tempValues)[TSize])
		: m_bins(ratioBins), m_values(tempValues) {}

	SensorResult convert(float ratio) const override {
		// Обрыв/КЗ — в терминах доли (зеркалит ResistanceFunc: 0.05 / 0.98).
		if (ratio < 0.05f) {
			return UnexpectedCode::Low;    // КЗ на массу
		}
		if (ratio > 0.98f) {
			return UnexpectedCode::High;   // обрыв: узел всплыл к шине, X→1023
		}

		// Клампинг за границы — как стоковый FUN_08004a8c.
		float celsius = interpolate2d(ratio, m_bins, m_values);

		// Границы валидности (как ThermistorFunc).
		if (celsius < -50.0f) {
			return UnexpectedCode::Low;
		}
		if (celsius > CLT_UPPER_VALIDATION_LIMIT) {
			return UnexpectedCode::High;
		}
		return celsius;
	}

	void showInfo(float /*ratio*/) const override { }

private:
	const float (&m_bins)[TSize];
	const float (&m_values)[TSize];
};
```

### 9.2 Подключение (`firmware/init/sensor/init_thermistors.cpp`)

```cpp
// FuncPair получает слот сток-таблицы (задействуется только для CLT/IAT).
struct FuncPair {
	LinearFunc linear;
	thermistor_t thermistor;
	std::optional<StockRatioTempFunc<CLT_STOCK_TABLE_SIZE>> stockTable;
};

// 3-ветвевой выбор: сток-таблица -> linear -> thermistor.
static SensorConverter& configureTempSensorFunction(
		const char* msg, thermistor_conf_s& cfg, FuncPair& p,
		bool isLinear, bool isPulldown, adc_channel_e channel,
		bool useStockTable,
		const float (&ratioBins)[CLT_STOCK_TABLE_SIZE],
		const float (&tempValues)[CLT_STOCK_TABLE_SIZE]) {
	if (useStockTable) {
		p.stockTable.emplace(ratioBins, tempValues);
		return *p.stockTable;
	}
	if (isLinear) {
		p.linear.configure(cfg.resistance_1, cfg.tempC_1, cfg.resistance_2, cfg.tempC_2, -50, 250);
		return p.linear;
	}
	// существующий thermistor-путь без изменений
	validateThermistorConfig(msg, cfg);
	const float supplyVoltage =
		get_board_override_result(custom_board_getThermistorSupplyVoltage, 5.0f, channel);
	p.thermistor.get<resist>().configure(supplyVoltage, cfg.bias_resistor, isPulldown);
	p.thermistor.get<therm>().configure(cfg);
	return p.thermistor;
}

// CLT/IAT-обёртка: та же подписка, но для сток-режима gain = 1.5188/adcVcc.
static void configureCltIatTempSensor(
		const char* msg, FunctionalSensor& sensor, FuncPair& p,
		ThermistorConf& p_config, bool isLinear, bool isPulldown,
		bool useStockTable,
		const float (&ratioBins)[CLT_STOCK_TABLE_SIZE],
		const float (&tempValues)[CLT_STOCK_TABLE_SIZE]) {
	auto channel = p_config.adcChannel;
	if (!isAdcChannelValid(channel)) {
		return;
	}
	sensor.setFunction(configureTempSensorFunction(msg, p_config.config, p,
			isLinear, isPulldown, channel, useStockTable, ratioBins, tempValues));

	if (useStockTable) {
		constexpr float STOCK_CLT_IAT_ADC_SCALE = 6221.0f / 4096.0f; // 1.5188
		float gain = STOCK_CLT_IAT_ADC_SCALE / engineConfiguration->adcVcc; // доля на вольт МК
		AdcSubscription::SubscribeSensor(sensor, channel, 2, gain);
	} else {
		AdcSubscription::SubscribeSensor(sensor, channel, 2);
	}
	sensor.Register();
}

void initThermistors() {
	if (!engineConfiguration->consumeObdSensors) {
		configureCltIatTempSensor("clt", clt, fclt, engineConfiguration->clt,
				engineConfiguration->useLinearCltSensor,
				engineConfiguration->cltSensorPulldown,
				engineConfiguration->useStockCltSensor,
				engineConfiguration->cltStockRatioBins,
				engineConfiguration->cltStockTempValues);

		configureCltIatTempSensor("iat", iat, fiat, engineConfiguration->iat,
				engineConfiguration->useLinearIatSensor,
				engineConfiguration->iatSensorPulldown,
				engineConfiguration->useStockIatSensor,
				engineConfiguration->iatStockRatioBins,
				engineConfiguration->iatStockTempValues);
	}
	// oil/fuel/ambient/compressor/aux1/aux2 — без изменений.
}
```

### 9.3 Дефолты платы (`firmware/config/boards/m74_9/board_configuration.cpp`)

В `m74_9_boardDefaultConfiguration()` (рядом с `iat.config.*`) добавить:

```cpp
setDefaultCltIatStockTables();
```

(дефолты сток-таблиц — платные, не разделяемые, как у board-local дефолтов).

---

## 10. Файлы, которых касается реализация

- `firmware/controllers/sensors/converters/stock_ratio_temp_func.h` (новый конвертер +
  `setDefaultCltIatStockTables()`; при необходимости `.cpp`).
- `firmware/init/sensor/init_thermistors.cpp` (3-ветвевой выбор + CLT/IAT-обёртка + gain подписки).
- `firmware/integration/rusefi_config.txt` (2 флага + 4 массива + 2 `#define`).
- `firmware/config/boards/m74_9/board_configuration.cpp` (вызов `setDefaultCltIatStockTables()`).
- `unit_tests/tests/sensor/` (новый `test_stock_ratio_temp.cpp`, по образцу `table_func.cpp`).

---

## 11. Риски / открытые вопросы

1. **Напряжение подтяжки (выведено ≈4.35 В) против старых записей «≈5 В / VTRK».** Значение
   `4.3455 В` выведено из стокового скаляра `1.5188` + делителя `2.0` + опоры `3.3 В`. Это
   противоречит гипотезе `CLAUDE.md` (08-2026) о `VTRK = VBATT/2.5`. Для **порта** это не важно
   (порт воспроизводит `X/1023 = 1.5188·raw_12bit/4095`, а не вольты), но перед доводкой
   желательно подтвердить рельсу стендовым замером. Число `4.3455` — «выведено», не измерено.
2. **Не подавать живой VBATT/VTRK в порог обрыва.** `CLAUDE.md` (2026-09-18) фиксирует: живая
   батарейно-следящая рельса заставляла CLT/IAT прыгать при просадках (raw фильтруется на 2 Гц,
   VBATT на 20 Гц). В сток-режиме порог обрыва задан в **безразмерной доле** (`>0.98`), поэтому
   живой вольтаж вообще не участвует.
3. **`getThermistorResistance()` в сток-режиме возвращает 0** для CLT/IAT (нет `ResistanceFunc`
   в цепочке) — живой «омметр» в TS для таких датчиков недоступен (документировано, не баг).
4. **Квантование 10↔12 бит.** Пересчёт `raw_10bit = raw_12bit·1023/4095` точный (с точностью до
   округления АЦП); сток квантует грубее (10 бит). Расхождение ≤ 1 младшего 10-битного разряда —
   незначимо.
5. **Вне области таблицы** (`ratio > 0.98` для CLT / `0.95` для IAT) показание уходит в обрыв, а не
   в дальнейшее «похолодание» — это соответствует стоку (таблица обрывается на −41.5/−41.4 °C,
   дальше — диагностика обрыва).
6. **Только CLT/IAT.** Шесть остальных температурных слотов не меняются; `useStock*` для них
   отсутствует (и не нужен).

---

## 12. Итог «недостающего куска» (кратко)

- Конвертер должен получать **долю** `X/1023 = 1.5188 · raw_12bit / 4095`, а не абсолютные вольты.
- Реализация: в сток-ветке подписки `SubscribeSensor(sensor, channel, 2, 1.5188/adcVcc)` →
  конвертер получает долю (0..1); `getAnalogInputDividerCoefficient()` **не трогаем**.
- Храним `bins[]` как `X/1023` (0..1), `values[]` как °C (вариант A).
- Напряжение подтяжки (выведено): `V_подтяжки = 2.0 · 3.3 / 1.5188 ≈ 4.35 В`.
