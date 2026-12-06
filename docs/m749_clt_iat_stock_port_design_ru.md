# M74.9 → rusEFI: «стоковый» режим датчиков CLT (ДТОЖ) и IAT (ДТВ) — план реализации

> Статус: **актуальный проект** (прежний англоязычный проект подавал в конвертер **абсолютное
> напряжение** и тем самым воспроизводил тот же баг — удалён). Опирается на
> `docs/m749_clt_iat_stock_analysis.md` (прочитать обязательно).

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
| КЗ на массу | `ratio < SHORT_RATIO` | `UnexpectedCode::Low` |
| Обрыв | `ratio > 0.98` | `UnexpectedCode::High` |

где

```
SHORT_RATIO = 0.05 В / V_подтяжки = 0.05 · K / (D · adcVcc)
            = 0.05 · 1.5188 / (2 · 3.3) ≈ 0.0115
```

Это аналог порога `ResistanceFunc` `raw < 0.05 В` (абсолютное напряжение узла), пересчитанный в
безразмерную долю. Порог обрыва `0.98` — ратиометричный (98 % шкалы), как `raw > 0.98·supply`.
Таблица CLT занимает `0.041..0.979`, IAT — `0.043..0.950`; порог КЗ `≈0.0115` лежит **ниже**
первого узла (ошибочный `0.05` был бы **выше** первого узла `0.041` и отрезал бы горячую точку
`123.68 °C`).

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
// Порог КЗ: 0.05 В узла в долях (см. §8).
constexpr float SHORT_RATIO = 0.05f * 6221.0f / 4096.0f / (2.0f * 3.3f); // ≈ 0.0115

template<int TSize>
class StockRatioTempFunc final : public SensorConverter {
public:
	StockRatioTempFunc(const float (&ratioBins)[TSize],
	                   const float (&tempValues)[TSize])
		: m_bins(ratioBins), m_values(tempValues) {}

	SensorResult convert(float ratio) const override {
		// Обрыв/КЗ — в терминах доли. Порог КЗ ≈ 0.0115, обрыв > 0.98.
		if (ratio < SHORT_RATIO) {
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

---

## 13. Тесты (`unit_tests/tests/sensor/stock_ratio_temp.cpp`)

> Раздел описывает **полную логику** юнит-тестов нового конвертера `StockRatioTempFunc<TSize>` и
> интеграции флага `useStockCltSensor`. По нему можно писать тест-файл без дополнительных
> выкладок. Имена кейсов — по образцу `TEST(StockRatio, Xxx)`. Температуры сравниваются с
> `ASSERT_NEAR(..., EPS2D)` (`EPS2D = 0.01f`), доли — с `ASSERT_NEAR(..., EPS4D)` (`0.0001f`),
> коды ошибок — `ASSERT_FALSE(r.Valid)` + `ASSERT_EQ(UnexpectedCode::Xxx, r.Code)`.
>
> ⚠️ **Порог КЗ** (см. §8 и §13.5): в `ResistanceFunc` порог КЗ — это **вольты** (`raw < 0.05 В` —
> напряжение узла), а не доля. В домене доли корректный порог — `SHORT_RATIO = 0.05 В/V_подтяжки
> ≈ 0.0115`. Если использовать `0.05` как долю, первая точка CLT (`42/1023 = 0.041056`) попадёт в
> зону «КЗ» и таблица потеряет самую горячую точку `123.68 °C`.

### 13.1 Общий каркас (хелперы)

Тест-файл использует те же таблицы, что и дефолты §6. Чтобы не зависеть от порядка инициализации
платы, массивы объявляются **локально в тесте** (конвертер хранит ссылки на них):

```cpp
#include "pch.h"
#include "stock_ratio_temp_func.h"      // StockRatioTempFunc<TSize>
#include "functional_sensor.h"           // FunctionalSensor, getFunction()
#include "init.h"                        // initNewSensors()
#include "engine_test_helper.h"          // EngineTestHelper, TEST_ENGINE
#include "boards.h"                      // setMockAdcVoltage()

// CLT (ДТОЖ), id 0x12A — bins = X/1023, values = °C.
static const float cltRatio[17] = {
	0.041056f, 0.056696f, 0.072336f, 0.103617f, 0.134897f, 0.166178f, 0.228739f,
	0.291300f, 0.416422f, 0.541544f, 0.666667f, 0.791789f, 0.854350f, 0.916911f,
	0.948192f, 0.963832f, 0.979472f
};
static const float cltDegC[17] = {
	123.68f, 107.85f, 100.38f, 87.98f, 79.23f, 72.08f, 60.69f, 52.27f, 38.37f,
	27.35f, 15.21f, 2.80f, -5.88f, -17.13f, -26.70f, -31.17f, -41.52f
};

// IAT (ДТВ), id 0x106.
static const float iatRatio[17] = {
	0.043011f, 0.074291f, 0.105572f, 0.136852f, 0.168133f, 0.199413f, 0.230694f,
	0.293255f, 0.355816f, 0.480938f, 0.606061f, 0.731183f, 0.793744f, 0.856305f,
	0.887585f, 0.918866f, 0.950146f
};
static const float iatDegC[17] = {
	121.38f, 101.61f, 86.80f, 77.98f, 69.97f, 62.52f, 57.09f, 47.14f, 38.67f,
	25.30f, 11.59f, -1.29f, -8.77f, -17.83f, -24.63f, -31.05f, -41.44f
};

using CltStock = StockRatioTempFunc<17>;

// Проверка «валидное значение ≈ ожидаемое» и «код ошибки». NAN — маркер «ждём ошибку».
static void expectTemp(CltStock& dut, float ratio, float expectedC) {
	auto r = dut.convert(ratio);
	ASSERT_TRUE(r.Valid);
	ASSERT_NEAR(expectedC, r.Value, EPS2D);
}
```

Хелпер для ошибок (проверяет и невалидность, и конкретный код):

```cpp
static void expectError(CltStock& dut, float ratio, UnexpectedCode code) {
	auto r = dut.convert(ratio);
	ASSERT_FALSE(r.Valid);
	ASSERT_EQ(code, r.Code);
}
```

### 13.2 Известные точки (17 CLT + 17 IAT)

`TEST(StockRatio, CltKnownPoints)` / `TEST(StockRatio, IatKnownPoints)`: цикл `i = 0..16`,
`convert(bins[i]) == values[i]`. Полный список долей и температур уже дан массивами в §13.1
(они совпадают с таблицами §6.1/§6.2). Итог — каждая калиброванная точка воспроизводится точно
(на узле интерполяция вырождается в сам узел, расхождение только от float-округления):

```cpp
TEST(StockRatio, CltKnownPoints) {
	CltStock dut(cltRatio, cltDegC);
	for (size_t i = 0; i < 17; i++) {
		expectTemp(dut, cltRatio[i], cltDegC[i]);
	}
}
TEST(StockRatio, IatKnownPoints) {
	CltStock dut(iatRatio, iatDegC);
	for (size_t i = 0; i < 17; i++) {
		expectTemp(dut, iatRatio[i], iatDegC[i]);
	}
}
```

### 13.3 Интерполяция

Кусочно-линейная интерполяция между соседними узлами (`interpolate2d` → `linterp`). Ожидаемые
значения посчитаны вручную: `t = low + (ratio − bin_i)/(bin_{i+1} − bin_i) · (high − low)`.

`TEST(StockRatio, Interpolation)`:

| Датчик | вход `ratio` | ожидание °C | как получено |
|---|---|---|---|
| CLT | `0.048876` | `115.765` | середина `0.041056..0.056696` → `(123.68+107.85)/2` |
| CLT | `0.099782` | `89.50` | точка ≈89.5 °C между `100.38`/`87.98` |
| CLT | `0.617298` | `20.00` | между `27.35` (0.541544) и `15.21` (0.666667) |
| CLT | `0.959738` | `−30.00` | между `−26.70` (0.948192) и `−31.17` (0.963832) |
| IAT | `0.718651` | `0.00` | между `11.59` (0.606061) и `−1.29` (0.731183) |
| IAT | `0.529308` | `20.00` | между `25.30` (0.480938) и `11.59` (0.606061) |

Детали ключевых точек:

- **CLT середина первого сегмента**: `ratio = (0.041056 + 0.056696)/2 = 0.048876`,
  `t = (123.68 + 107.85)/2 = 115.765`.
- **CLT ≈ 89.5 °C**: `frac = (100.38 − 89.5)/(100.38 − 87.98) = 0.8774`,
  `ratio = 0.072336 + 0.8774·(0.103617 − 0.072336) = 0.099782`.
- **IAT ≈ 0 °C**: `frac = 11.59/(11.59 − (−1.29)) = 0.8998`,
  `ratio = 0.606061 + 0.8998·(0.731183 − 0.606061) = 0.718651`.

```cpp
TEST(StockRatio, Interpolation) {
	CltStock clt(cltRatio, cltDegC);
	expectTemp(clt, 0.048876f, 115.765f);
	expectTemp(clt, 0.099782f, 89.50f);
	expectTemp(clt, 0.617298f, 20.00f);
	expectTemp(clt, 0.959738f, -30.00f);

	CltStock iat(iatRatio, iatDegC);
	expectTemp(iat, 0.718651f, 0.00f);
	expectTemp(iat, 0.529308f, 20.00f);
}
```

### 13.4 Клампинг

`priv::getBin` клампит: `value ≤ bins[0] → {0, 0}` (держится первая температура), `value ≥ bins[last]
→ {last−1, 1}` (держится последняя температура). Проверяем обе стороны для обоих датчиков.

`TEST(StockRatio, Clamping)`:

| Датчик | вход `ratio` | ожидание °C | смысл |
|---|---|---|---|
| CLT | `0.02` | `123.68` | ниже первого узла `0.041056`, но выше порога КЗ |
| CLT | `0.9795` | `−41.52` | выше последнего узла `0.979472`, но ниже порога обрыва `0.98` |
| IAT | `0.02` | `121.38` | ниже первого узла `0.043011` |
| IAT | `0.96` | `−41.44` | выше последнего узла `0.950146`, ниже `0.98` |

```cpp
TEST(StockRatio, Clamping) {
	CltStock clt(cltRatio, cltDegC);
	expectTemp(clt, 0.02f,   123.68f);   // ниже первого узла → 123.68
	expectTemp(clt, 0.9795f, -41.52f);   // выше последнего узла → −41.52

	CltStock iat(iatRatio, iatDegC);
	expectTemp(iat, 0.02f,  121.38f);
	expectTemp(iat, 0.96f,  -41.44f);
}
```

### 13.5 Ошибки КЗ / обрыв (и корректный порог КЗ)

Конвертер работает в домене **доли** `ratio = X/1023 = V_node/V_подтяжки`. Пороги:

| Событие | Порог (доля) | Код |
|---|---|---|
| КЗ на массу | `ratio < SHORT_RATIO` | `UnexpectedCode::Low` |
| Обрыв | `ratio > 0.98` | `UnexpectedCode::High` |

**Точное значение порога КЗ.** В `ResistanceFunc` порог КЗ — это **абсолютное напряжение**
`raw < 0.05 В` (напряжение узла `V_node`), а **не** «0.05 доли». Пересчёт в долю:

```
SHORT_RATIO = 0.05 В / V_подтяжки
            = 0.05 · K / (D · adcVcc)
            = 0.05 · (6221/4096) / (2 · 3.3)
            = 311.05 / 27033.6
            ≈ 0.011506   (≈ 0.0115)
```

Эквиваленты порога КЗ:

| Домен | Значение |
|---|---|
| доля `ratio` | `≈ 0.011506` |
| `V_mcu` (пин МК, до ×2.0) | `0.05/2 = 0.025 В` |
| `raw_12bit` | `0.025/3.3·4095 ≈ 31` |

Порог обрыва `0.98` — это уже **ратиометричная** величина (98 % шкалы), прямой аналог
`0.98·supply` из `ResistanceFunc`, и в домене доли он корректен (последний узел CLT `0.979472`
и IAT `0.950146` лежат ниже `0.98`).

`TEST(StockRatio, ShortCircuit)` — «чуть ниже / чуть выше» порога КЗ:

| вход `ratio` | ожидание |
|---|---|
| `0.0` | `Low` |
| `0.011` (чуть ниже `0.0115`) | `Low` |
| `0.0116` (чуть выше `0.0115`) | `Valid`, `123.68` (кламп к первому узлу) |

`TEST(StockRatio, OpenCircuit)` — «чуть ниже / чуть выше» порога обрыва `0.98`:

| вход `ratio` | ожидание |
|---|---|
| `0.9799` (чуть ниже `0.98`) | `Valid`, `−41.52` (кламп к последнему узлу) |
| `0.9801` (чуть выше `0.98`) | `High` |

```cpp
TEST(StockRatio, ShortCircuit) {
	CltStock clt(cltRatio, cltDegC);
	expectError(clt, 0.0f,    UnexpectedCode::Low);
	expectError(clt, 0.011f,  UnexpectedCode::Low);   // < 0.011506
	expectTemp (clt, 0.0116f, 123.68f);               // > 0.011506, кламп к 0.041056
}
TEST(StockRatio, OpenCircuit) {
	CltStock clt(cltRatio, cltDegC);
	expectTemp (clt, 0.9799f, -41.52f);               // < 0.98, кламп к 0.979472
	expectError(clt, 0.9801f, UnexpectedCode::High);   // > 0.98
}
```

> В §9.1 конвертер уже использует `constexpr float SHORT_RATIO` (≈ 0.0115) — порог КЗ
> `if (ratio < SHORT_RATIO)`. Это гарантирует, что первая точка CLT `0.041056` не трактуется
> как КЗ.

### 13.6 Вольтажи: `V_mcu` → доля → температура

Конвертер **не знает** про gain — он получает уже долю. Цепочка «напряжение МК → доля»
выполняется **до** конвертера подпиской: `ratio = V_mcu · gain`, `gain = K/adcVcc = 1.5188/3.3`.
Поэтому тесты делятся на два уровня.

**13.6.1 Масштабирование `K/adcVcc`** — `TEST(StockRatio, AdcScale)`. Проверяем сами константы
и тождество `ratio = V_mcu · gain` (конвертер тут не участвует):

```cpp
TEST(StockRatio, AdcScale) {
	constexpr float K = 6221.0f / 4096.0f;           // = 1.51879883…
	ASSERT_NEAR(1.518799f, K, EPS4D);

	constexpr float adcVcc = 3.3f;
	float gain = K / adcVcc;                          // доля на вольт МК
	ASSERT_NEAR(0.460242f, gain, EPS4D);

	// ratio = V_mcu · gain
	ASSERT_NEAR(0.099782f, 0.21680f * gain, EPS4D);  // → 89.5 °C
	ASSERT_NEAR(0.617298f, 1.34121f * gain, EPS4D);  // → 20 °C
}
```

**13.6.2 `V_mcu` → температура** — `TEST(StockRatio, VoltageToTemp)`. Здесь вручную считаем
`ratio = V_mcu · 0.460242` и подаём в конвертер; это то же, что делает подписка в проде.
Значения сверены с таблицей:

| `V_mcu`, В | `ratio = V_mcu·0.460242` | ожидание |
|---|---|---|
| `0.0` | `0.0` | `Low` (КЗ) |
| `0.2168` | `0.0998` | `89.50 °C` |
| `1.3412` | `0.6173` | `20.00 °C` |
| `2.0853` | `0.9597` | `−30.00 °C` |
| `2.2` | `1.0125` | `High` (обрыв) |
| `3.3` | `1.5188` | `High` (обрыв, полная шкала) |

```cpp
TEST(StockRatio, VoltageToTemp) {
	CltStock clt(cltRatio, cltDegC);
	const float gain = 6221.0f / 4096.0f / 3.3f;   // 0.460242

	auto via = [&](float vmcu) { return clt.convert(vmcu * gain); };

	auto r = via(0.0f);    ASSERT_FALSE(r.Valid); ASSERT_EQ(UnexpectedCode::Low, r.Code);
	r = via(0.2168f); ASSERT_TRUE(r.Valid); ASSERT_NEAR(89.50f, r.Value, EPS2D);
	r = via(1.3412f); ASSERT_TRUE(r.Valid); ASSERT_NEAR(20.00f, r.Value, EPS2D);
	r = via(2.0853f); ASSERT_TRUE(r.Valid); ASSERT_NEAR(-30.00f, r.Value, EPS2D);
	r = via(2.2f);    ASSERT_FALSE(r.Valid); ASSERT_EQ(UnexpectedCode::High, r.Code);
	r = via(3.3f);    ASSERT_FALSE(r.Valid); ASSERT_EQ(UnexpectedCode::High, r.Code);
}
```

### 13.7 Сопротивления (round-trip)

Связь `ratio = R/(R+R_pullup)` ⟺ `R = R_pullup · ratio/(1−ratio)`. Тест берёт температуру из
таблицы, вычисляет сопротивление при фиксированном `R_pullup`, затем обратно `ratio =
R/(R+R_pullup)` и проверяет `convert(ratio) ≈ та же температура`. **Тест не зависит от
`R_pullup`**: `R/(R+R_pullup)` возвращает ровно исходную долю при любом номинале (это чистый
round-trip, демонстрирующий согласованность формулы сопротивления и таблицы).

Пары «температура ↔ сопротивление» для `R_pullup = 1500 Ом` (номинал клона):

| T, °C | CLT доля | CLT R, Ом | IAT доля | IAT R, Ом |
|---|---|---|---|---|
| `90` | `0.098521` | `164` | `0.098814` | `164` |
| `20` | `0.617298` | `2419` | `0.529308` | `1687` |
| `0` | `0.811970` | `6477` | `0.718651` | `3831` |
| `−20` | `0.926292` | `18852` | `0.866287` | `9718` |
| `−40` | `0.977175` | `64220` | `0.945811` | `26181` |

```cpp
// R = R_pullup · ratio/(1 − ratio);  ratio = R/(R + R_pullup)
static float ratioToR(float ratio, float pullup) { return pullup * ratio / (1.0f - ratio); }
static float rToRatio(float r, float pullup)   { return r / (r + pullup); }

TEST(StockRatio, ResistanceRoundTrip) {
	const float Rp = 1500.0f;
	CltStock clt(cltRatio, cltDegC);
	CltStock iat(iatRatio, iatDegC);

	// (T, ratio) для CLT и IAT
	const float cltT[5] = {90, 20, 0, -20, -40};
	const float cltR[5] = {0.098521f, 0.617298f, 0.811970f, 0.926292f, 0.977175f};
	const float iatT[5] = {90, 20, 0, -20, -40};
	const float iatR[5] = {0.098814f, 0.529308f, 0.718651f, 0.866287f, 0.945811f};

	for (int i = 0; i < 5; i++) {
		float r = ratioToR(cltR[i], Rp);
		expectTemp(clt, rToRatio(r, Rp), cltT[i]);

		r = ratioToR(iatR[i], Rp);
		expectTemp(iat, rToRatio(r, Rp), iatT[i]);
	}

	// Независимость от R_pullup: тот же ratio при другом номинале даёт ту же температуру.
	const float Rp2 = 2200.0f;
	float r2 = ratioToR(0.098521f, Rp2);
	expectTemp(clt, rToRatio(r2, Rp2), 90.0f);
}
```

### 13.8 Границы результата (защита от «испорченной» таблицы)

После лукапа конвертер проверяет `celsius < −50 → Low`, `celsius > 250 → High` (как
`ThermistorFunc`). Для теста берём **искусственную** 2-точечную таблицу, где результат выходит
за границы; штатные таблицы (диапазон `[123.68, −41.52]`) эти границы не трогают.

`TEST(StockRatio, ResultBounds)`:

| значения `values[]` | вход `ratio` | результат лукапа | ожидание |
|---|---|---|---|
| `{260, 260}` | `0.15` | `260` | `High` (>250) |
| `{−60, −60}` | `0.15` | `−60` | `Low` (<−50) |
| `{250, 250}` | `0.15` | `250` | `Valid`, `250` (граница включительно) |
| `{−50, −50}` | `0.15` | `−50` | `Valid`, `−50` (граница включительно) |

```cpp
TEST(StockRatio, ResultBounds) {
	float bins[2] = {0.1f, 0.2f};

	float hi[2] = {260.0f, 260.0f};
	StockRatioTempFunc<2> fHi(bins, hi);
	auto r = fHi.convert(0.15f);
	ASSERT_FALSE(r.Valid); ASSERT_EQ(UnexpectedCode::High, r.Code);

	float lo[2] = {-60.0f, -60.0f};
	StockRatioTempFunc<2> fLo(bins, lo);
	r = fLo.convert(0.15f);
	ASSERT_FALSE(r.Valid); ASSERT_EQ(UnexpectedCode::Low, r.Code);

	float okHi[2] = {250.0f, 250.0f};
	StockRatioTempFunc<2> fOkHi(bins, okHi);
	r = fOkHi.convert(0.15f);
	ASSERT_TRUE(r.Valid); ASSERT_NEAR(250.0f, r.Value, EPS2D);

	float okLo[2] = {-50.0f, -50.0f};
	StockRatioTempFunc<2> fOkLo(bins, okLo);
	r = fOkLo.convert(0.15f);
	ASSERT_TRUE(r.Valid); ASSERT_NEAR(-50.0f, r.Value, EPS2D);
}
```

### 13.9 Интеграция: флаг `useStockCltSensor` (уровень датчика)

По образцу `Thermistor.Option1` из `therm_func.cpp`: `EngineTestHelper` + `initNewSensors()` +
`Sensor::get(SensorType::Clt)`. Ключевая проверка — **какой конвертер выбран** и **что он получает**.

Общий каркас:

```cpp
// вспомогательный канал (любой валидный)
constexpr adc_channel_e CH = EFI_ADC_12;
```

**Флаг выключен (`useStockCltSensor = 0`) — прежний thermistor-путь.**
`TEST(StockRatio, CltFlagDisabledUsesThermistor)`:

```cpp
TEST(StockRatio, CltFlagDisabledUsesThermistor) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE, [](engine_configuration_s* cfg) {
		cfg->clt.adcChannel = CH;          // произвольный валидный канал
		cfg->useStockCltSensor = 0;        // сток-таблица выключена
	});
	// обычная термисторная калибровка (как в Thermistor.Option1)
	setAtSensor(&engineConfiguration->clt, -13.9f, 73300, 23.7f, 10630, 60, 2280);
	initNewSensors();

	FunctionalSensor* s = (FunctionalSensor*)Sensor::getSensorOfType(SensorType::Clt);
	ASSERT_TRUE(s != nullptr);

	// прежний путь — это thermistor_t (FuncChain<ResistanceFunc, ThermistorFunc>)
	thermistor_t* chain = (thermistor_t*)s->getFunction();
	ASSERT_NE(nullptr, chain->getPtr<ThermistorFunc>());

	// stock-конвертер НЕ создаётся: getFunction() возвращает thermistor_t, а не StockRatioTempFunc
	// (при желании можно добавить static_assert/динамическую проверку типа)
}
```

**Флаг включён (`useStockCltSensor = 1`) — `StockRatioTempFunc`.**
`TEST(StockRatio, CltFlagEnabledUsesStockTable)`:

```cpp
TEST(StockRatio, CltFlagEnabledUsesStockTable) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE, [](engine_configuration_s* cfg) {
		cfg->clt.adcChannel = CH;
		cfg->useStockCltSensor = 1;        // сток-таблица включена
	});
	// загружаем дефолтные таблицы (как делает m74_9_boardDefaultConfiguration)
	copyArray(engineConfiguration->cltStockRatioBins,  cltRatio);
	copyArray(engineConfiguration->cltStockTempValues, cltDegC);
	initNewSensors();

	FunctionalSensor* s = (FunctionalSensor*)Sensor::getSensorOfType(SensorType::Clt);
	ASSERT_TRUE(s != nullptr);

	// выбран StockRatioTempFunc<17>
	auto* stock = static_cast<StockRatioTempFunc<17>*>(s->getFunction());
	ASSERT_NE(nullptr, stock);

	// V_mcu = 1.3412 В → ratio = 0.6173 → ≈20 °C (gain подписки = 1.5188/3.3)
	setMockAdcVoltage(CH, 1.3412f);
	AdcSubscription::UpdateSubscribers(getTimeNowNt());

	auto r = Sensor::get(SensorType::Clt);
	ASSERT_TRUE(r.Valid);
	ASSERT_NEAR(20.00f, r.Value, EPS2D);

	// raw — это уже доля ratio = V_mcu · gain, а не вольты узла
	ASSERT_NEAR(0.617298f, Sensor::getRaw(SensorType::Clt), EPS4D);
}
```

Замечания по интеграционному тесту:

- **Канал**: `cfg->clt.adcChannel = CH` задаётся в board-callback (как `auxTempSensor1.adcChannel`
  в `Option1`), иначе канал невалиден и `initThermistors()` пропустит CLT.
- **`consumeObdSensors`**: в `TEST_ENGINE` он `false`, поэтому ветка `!consumeObdSensors` в
  `initThermistors()` срабатывает и CLT/IAT конфигурируются локально (не через CAN-OBD).
- **Фильтр**: подписка ставит low-pass 2 Гц, но на первом `UpdateSubscribers` вызывается
  `cookSteadyState`, поэтому одного вызова достаточно (без ожидания установления).
- **`Sensor::getRaw(Clt)`** для сток-режима возвращает **долю** (сырой вход конвертера), для
  thermistor-режима — вольты узла `V_node`. Это удобный маркер выбранного пути.
- То же самое симметрично для IAT: `useStockIatSensor` + `SensorType::Iat` + канал `cfg->iat.adcChannel`.

### 13.10 Сводка тест-кейсов

| Кейс | Что проверяет |
|---|---|
| `StockRatio.CltKnownPoints` / `IatKnownPoints` | 17+17 калиброванных точек точно |
| `StockRatio.Interpolation` | линейная интерполяция в 6 средних точках |
| `StockRatio.Clamping` | кламп к первой/последней температуре за границами оси |
| `StockRatio.ShortCircuit` | КЗ: `ratio < 0.0115 → Low`, «чуть выше» — `Valid` |
| `StockRatio.OpenCircuit` | обрыв: `ratio > 0.98 → High`, «чуть ниже» — `Valid` |
| `StockRatio.AdcScale` | константы `K = 1.5188`, `gain = 0.460242` |
| `StockRatio.VoltageToTemp` | цепочка `V_mcu → ratio → °C` (6 точек, вкл. КЗ/обрыв) |
| `StockRatio.ResistanceRoundTrip` | `T ↔ R` round-trip при `R_pullup=1500`, независимость от номинала |
| `StockRatio.ResultBounds` | границы `−50`/`250 °C` на «испорченной» таблице |
| `StockRatio.CltFlagDisabledUsesThermistor` | `useStockCltSensor=0` → thermistor-путь |
| `StockRatio.CltFlagEnabledUsesStockTable` | `useStockCltSensor=1` → `StockRatioTempFunc` + gain подписки |

---

## 14. Fallback-температура при ошибке датчика («Fallback temp»)

> Цель: когда CLT (ДТОЖ) в ошибке, **не терять** топливные коррекции и, главное, **не пропускать
> прайминг-пульс**. Поле «Fallback temp» задаёт температуру ОЖ, которую ЭБУ подставляет **только
> в числовой лукап** (ось температуры таблиц). Валидность датчика и диагностика при этом
> **не маскируются** — ошибка по-прежнему видна (см. §14.5).

### 14.1 Сводка потребителей CLT/IAT и их текущее поведение при ошибке

> Опорные значения сверены по коду на момент написания плана. «Лукап» = число идёт в ось
> таблицы (`interpolate2d/3d`); «гейт» = число используется в условии включения/выключения.

| Потребитель (файл : функция) | Тип | Текущее поведение при ошибке | Рекомендация |
|---|---|---|---|
| `engine_cycle/prime_injection.cpp` : `getPrimeDuration()` (L14-35) | лукап | CLT невалиден → `return 0` (**пульс пропадает**) | **заменить на fallback** |
| `algo/fuel_math.cpp` : `getCrankingFuel3()` (L42-88) — базовая таблица | лукап | `Sensor::getOrZero(Clt)` → **0 °C** (L51) | **заменить на fallback** |
| `algo/fuel_math.cpp` : `getCrankingFuel3()` — множитель ОЖ (L62) | лукап | `Sensor::get(Clt).value_or(20)` → **20 °C** | **заменить на fallback** |
| `algo/fuel_math.cpp` : `getCltFuelCorrection()` (WUE, L412-419) | лукап | `if (!clt) return 1` → **1** (нейтрально) | **заменить на fallback** |
| `algo/fuel_math.cpp` : `getPostCrankingFuelCorrection()` (ASE, L430-453) | лукап | `Sensor::getOrZero(Clt)` → **0 °C** (L444) | **заменить на fallback** |
| `algo/wall_fuel.cpp` : `computeTau()` / `computeBeta()` (L77-87 / L112-122) | лукап | `value_or(90)` → **90 °C** | **заменить на fallback** |
| `algo/flex_transient.h` : `getFlexTransientMult()` (L21-33) | лукап | CLT `value_or(90)` → **90 °C** | **заменить на fallback** |
| `algo/fuel_math.cpp` : `getIatFuelCorrection()` (L421-428) | лукап | `if (!iat) return 1` → **1** | **оставить** (IAT, не CLT) |
| `algo/airmass/alphan_airmass.cpp` : `getAirmass()` (L12-21) | лукап | IAT `value_or(standardIat)` → `STD_IAT` | **оставить** (IAT) |
| `algo/ignition/ignition_state.cpp` : `getCltTimingCorrection()` (L181-191) | коррекция | `if (!clt) return 0` → **0** (без коррекции) | **оставить** (зажигание, не топливо) |
| `algo/ignition/ignition_state.cpp` : `getAdvanceCorrections()` (L198-208) | коррекция | IAT невалиден → **0** | **оставить** (IAT/зажигание) |
| `actuators/idle_thread.cpp` : `getIdlePosition()` (L444-445) | лукап | `Sensor::getOrZero(Clt)` → **0 °C** («безопасный высокий ХХ») | **оставить** (ХХ, не смесь) |
| `math/speed_density.cpp` : `getTCharge()` (L66-104) | лукап | оба невалидны → **0 °C**; иначе CLT или IAT | **оставить** (смесь CLT+IAT, см. §14.4) |
| `algo/fuel/dfco.cpp` : `commonGuards()` (L9-37) | **гейт** | `if (!clt || clt.Value <= coastingFuelCutClt) return false` → **DFCO выкл** | **не трогать** (гейт по валидности) |
| `math/closed_loop_fuel.cpp` : `getCorrectionState()` (L89-99) | **гейт** | `if (!clt.Valid || clt.Value < cfg.minClt) → stftDisabledClt` | **не трогать** (гейт по валидности) |
| `trigger/trigger_central.cpp` : `handleKickStart()` (L586-616) | — | CLT/IAT **не использует** (только RPM + dwell) | **не трогать** (не потребитель) |

Итог по «возможно/проверить» из постановки: `kick_start` **не является** потребителем CLT/IAT —
он гейтится по RPM (`KICK_START_MODE_MAX_RPM`) и dwell, температуру не читает.

### 14.2 Проект конфиг-поля

- **Имя (структура):** `cltFallbackTemperature`. Выбираем общее имя `clt…`, а не `prime…`, потому
  что по рекомендации §14.4 поле переиспользуется всеми CLT-потребителями топливного тракта, а не
  только праймингом. В TS оно показывается с человекочитаемой подписью **«Fallback temp»** (см. ниже).
- **Тип:** `int16_t`, **целые °C**, **без `autoscale`**.
  - Температурные скалярные поля в rusEFI — целочисленные (°C) с метрико/имперским выражением
    `unitsLabels`; float-скаляров-температур в конфиге нет.
  - `int16_t` (а не `int8_t`) — чтобы покрыть диапазон до `CLT_UPPER_LIMIT` (дефолт **250** °C) и
    отрицательную зону холодного пуска; `int8_t` обрезается на 127 °C.
  - `autoscale` (он генерирует `scaled_channel<T,N,D>`) нужен только для дробного разрешения
    (как `primingDelay` — `0.01` с). Для целых градусов разрешение и так `1.0`, поэтому `autoscale`
    не нужен.
- **Единицы/мин/макс/digits:** по образцу `vvtControlMinClt` (`int16_t`, CLT-порог).
- **Дефолт:** `0` (°C). Задаётся в `default_fuel.cpp` → `setDefaultPriming()` (рядом с кривой
  прайминга); фактически 0 получается и нулевой инициализацией структуры, но явная установка
  самодокументирует намерение.

Строка в `firmware/integration/rusefi_config.txt` — **сразу после `primingDelay`** (строка ~1467):

```
	int16_t cltFallbackTemperature;Fallback coolant temperature used for fuel calculations when the CLT sensor is in error (keeps the priming pulse and cold-start fuel corrections active).;{bitStringValue(unitsLabels, useMetricOnInterface)}, {useMetricOnInterface ? 1 : 1.8}, {useMetricOnInterface ? 0 : 17.77777}, {useMetricOnInterface ? -40 : -40}, {useMetricOnInterface ? @@CLT_UPPER_LIMIT@@ : @@CLT_UPPER_LIMIT@@ * 1.8 + 32}, 0
```

Подпись в TS (`firmware/tunerstudio/tunerstudio.template.ini`) — **сразу после** строки
`field = "Priming delay", primingDelay` (строка ~5033):

```
			field = "Fallback temp",	cltFallbackTemperature
```

> Имя структуры (`cltFallbackTemperature`) и подпись в TS («Fallback temp») — разные вещи:
> подпись задаётся литералом в `.ini`, имя — идентификатором в `.txt`. Поэтому можно держать
> «правильное» имя в коде и человекочитаемую подпись в диалоге.

### 14.3 Подключение в прайминг (до/после)

Минимальная правка `firmware/controllers/engine_cycle/prime_injection.cpp` — убрать ранний
`return 0` и брать значение с fallback. `SensorResult::value_or()` подставляет число **только для
лукапа**, не меняя валидность датчика.

**До:**

```cpp
floatms_t PrimeController::getPrimeDuration() const {
	auto clt = Sensor::get(SensorType::Clt);

	// If the coolant sensor is dead, skip the prime. The engine will still start fine, but may take a little longer.
	if (!clt) {
		return 0;
	}

	float primeMassMg;
	if (engineConfiguration->flexCranking && Sensor::hasSensor(SensorType::FuelEthanolPercent)) {
		auto flex = Sensor::get(SensorType::FuelEthanolPercent).value_or(50);
		primeMassMg = interpolate3d(
			engineConfiguration->primeFlexTable,
			engineConfiguration->primeFlexBins, flex,
			engineConfiguration->primeBins, clt.Value
		);
	} else {
		primeMassMg = interpolate2d(clt.Value, engineConfiguration->primeBins, engineConfiguration->primeValues);
	}
	...
}
```

**После:**

```cpp
floatms_t PrimeController::getPrimeDuration() const {
	// If the coolant sensor is dead, still fire the prime using the configured fallback
	// temperature. The sensor fault itself is still reported by the sensor checker.
	float clt = Sensor::get(SensorType::Clt).value_or(engineConfiguration->cltFallbackTemperature);

	float primeMassMg;
	if (engineConfiguration->flexCranking && Sensor::hasSensor(SensorType::FuelEthanolPercent)) {
		auto flex = Sensor::get(SensorType::FuelEthanolPercent).value_or(50);
		primeMassMg = interpolate3d(
			engineConfiguration->primeFlexTable,
			engineConfiguration->primeFlexBins, flex,
			engineConfiguration->primeBins, clt
		);
	} else {
		primeMassMg = interpolate2d(clt, engineConfiguration->primeBins, engineConfiguration->primeValues);
	}
	...
}
```

> Семантика осталась та же, что у соседнего flex-датчика: `value_or(50)` для этанола уже делает
> ровно то же — «если датчик невалиден, подставь число». Прайминг просто перенимает этот паттерн
> вместо `return 0`.

### 14.4 Область применения: только прайминг или шире

**Рекомендация: одно поле, и применить его ко всем CLT-потребителям топливного тракта** (прайминг,
базовая таблица кранинга, множитель ОЖ кранинга, ASE, WUE, wall_fuel, flex-transient).

Плюсы унификации:

- Один «рубильник» для всей смеси: тюнер задаёт одну «аварийную» температуру и предсказуемо
  получает её везде, где считается топливо по CLT. Сейчас разброс `0/20/90/1` — это магические
  константы, которые трудно объяснить и невозможно настроить.
- Устраняет главную боль — пропадающий прайминг и «скачущие» в 0/20/90 °C коррекции при обрыве
  ДТОЖ на холодном/горячем пуске.

Минусы/риски унификации (учитываем, но они перекрываются):

- Меняет поведение при ошибке для WUE (`1 → fallback`) и ASE (`0 → fallback`): это **желаемое**
  изменение — коррекции перестают «отваливаться» в нейтраль/ноль.
- Один дефолт `0 °C` для всех — это **холодная** (богатая) точка; но это ровно то, что уже делает
  `getOrZero(Clt)` в базе кранинга и ASE, т.е. поведение по умолчанию консервативно-безопасное
  (не обеднение). Тюнер может поднять значение при необходимости.

Что **не** трогаем:

- **IAT-потребители** (`getIatFuelCorrection` → `1`, `alphan_airmass` → `standardIat`, ignition IAT →
  `0`): поле «Fallback temp» семантически — температура **ОЖ**, а не воздуха; дефолт `0 °C` — плохой
  fallback для воздуха. IAT оставляет своё текущее поведение.
- **Коррекция зажигания по CLT** (`getCltTimingCorrection` → `0`): это зажигание, а не смесь;
  нейтральный `0` при ошибке — разумный дефолт.
- **Холостой ход** (`getIdlePosition` → `0 °C`): это целевой ХХ, а не состав смеси; текущий
  «безопасный высокий ХХ» оставляем.
- **`getTCharge`** (зарядная температура, смесь CLT+IAT): менять не обязательно — её текущий
  fallback уже безопасен (0 °C / одно из другого). Можно как опцию в будущем, но не в этом плане.

### 14.5 Как не сломать диагностику

Ключевое различие — **подменяем число, а не валидность**:

- Ошибка датчика рождается в цепочке сенсора/конвертера и фиксируется `SensorChecker::check()`.
  Для CLT это `OBD_Clt_Low = 117` (P0117), `OBD_Clt_High = 118` (P0118), `OBD_Clt_Timeout = 115`
  (P0115); для IAT — `OBD_Iat_Low = 112` (P0112), `OBD_Iat_High = 113` (P0113). См.
  `firmware/controllers/sensors/sensor_checker.cpp` (L60-76) и `firmware/controllers/algo/obd_error_codes.h`
  (L138-150).
- `Sensor::get(Clt).value_or(fallback)` возвращает число, но **не** делает `SensorResult` валидным:
  флаг ошибки и код (`UnexpectedCode::Low/High/Timeout`) остаются. Консоль/LiveData и
  `SensorChecker` продолжают видеть датчик в ошибке.
- Поэтому «гейты» по валидности (`dfco.cpp` `!clt`, `closed_loop_fuel.cpp` `!clt.Valid`) **не
  заменяем** на fallback — они и должны продолжать выключать DFCO/STFT, когда датчик мёртв.
  Fallback подставляется **только** в числовой лукап топливных таблиц.

Практическое правило: если код сейчас делает `if (!clt) return …` / `if (!clt.Valid)` — это **гейт**,
его оставляем; если `getOrZero(...)` / `value_or(N)` / `clt.Value` идёт в `interpolate*` — это **лукап**,
и его можно заменить на `value_or(cltFallbackTemperature)`.

### 14.6 Тест-логика

Тесты уровня `getPrimeDuration()` (мок-датчик + `MockInjectorModel2`), по образцу существующего
`TEST(priming, duration)` в `unit_tests/tests/ignition_injection/test_startOfCrankingPrimingPulse.cpp`.

1. **Датчик в ошибке → пульс считается по fallback.** Сбрасываем мок CLT
   (`Sensor::resetMockValue(SensorType::Clt)` или `Sensor::setInvalidMockValue(SensorType::Clt)`),
   задаём `engineConfiguration->cltFallbackTemperature = 50` и раскладываем
   `primeBins[i] = i * 10` / `primeValues[5] = 75` (как в текущем тесте). Тогда fallback 50 °C попадает
   в bin 5 = 75 мг → `getInjectionDuration(0.075f)`.
2. **При валидном датчике fallback не используется.** Ставим `Sensor::setMockValue(SensorType::Clt, 20)`
   (или любое Y ≠ fallback) и проверяем, что результат соответствует **фактическому** значению Y, а не
   fallback.

```cpp
TEST(priming, fallbackTempUsedWhenCltInvalid) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);

	MockInjectorModel2 injectorModel;
	engine->module<InjectorModelPrimary>().set(&injectorModel);

	for (size_t i = 0; i < efi::size(engineConfiguration->primeBins); i++) {
		engineConfiguration->primeBins[i] = i * 10;
	}
	engineConfiguration->primeValues[5] = 75;         // 50 °C -> 75 mg
	engineConfiguration->cltFallbackTemperature = 50;  // fallback = 50 °C

	// CLT в ошибке: пульс считается по fallback (50 °C -> 0.075 г), а не пропадает.
	Sensor::setInvalidMockValue(SensorType::Clt);
	EXPECT_CALL(injectorModel, getInjectionDuration(0.075f)).WillOnce(Return(20.0f));
	EXPECT_EQ(20, engine->module<PrimeController>()->getPrimeDuration());

	// Валидный CLT: fallback НЕ используется.
	Sensor::setMockValue(SensorType::Clt, 20);         // 20 °C -> bin 2 -> primeValues[2]
	engineConfiguration->primeValues[2] = 42;          // 42 мг
	EXPECT_CALL(injectorModel, getInjectionDuration(0.042f)).WillOnce(Return(13.0f));
	EXPECT_EQ(13, engine->module<PrimeController>()->getPrimeDuration());
}
```

> Существующая ассерция `EXPECT_EQ(0, getPrimeDuration())` после `resetMockValue(Clt)` (в
> `TEST(priming, duration)`, L70-72) после этой правки должна быть **обновлена**: вместо `0`
> ожидается длительность, посчитанная по `cltFallbackTemperature`. То же касается любого теста,
> который полагался на «нет CLT → нет прайминга».

При желании тест-логику можно расширить симметрично на `getCrankingFuel3()` и `computeTau()`:

- `getCrankingFuel3`: CLT в ошибке + `cltFallbackTemperature = X` → базовое топливо и множитель
  считаются по X (а не 0 / 20 °C).
- `computeTau()/computeBeta()`: CLT в ошибке + fallback = X → лукап по X (а не по 90 °C).

Диагностический регресс проверяется отдельно: `Sensor::setInvalidMockValue(SensorType::Clt)` +
`Sensor::get(SensorType::Clt).Valid == false` (валидность не подменена), и код ошибки
`UnexpectedCode::Low/High` остаётся тем же — fallback на это не влияет.
