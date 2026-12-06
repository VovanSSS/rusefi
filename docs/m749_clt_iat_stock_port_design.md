# M74.9 → rusEFI: optional "stock" CLT/IAT temperature-sensor behavior (design)

Goal: add an **optional**, per-sensor, **default-OFF** alternative to the existing
rusEFI Steinhart–Hart thermistor path for CLT (ДТОЖ) and IAT (ДТВ), faithful to the
stock M74.9 (I865LB52) voltage→temperature lookup. This is the temperature-sensor
analogue of the already-landed `etbUseStockRegulator` work.

Source analysis: `docs/m749_clt_iat_stock_analysis.md` (read it; this document assumes it).

---

> **CORRECTION (2026-12-06).** The ECU is the **same** hardware — the Itelma M74.9 runs both
the stock firmware and rusEFI; there is no "stock vs clone" board difference. The stock table
is **ratiometric**: it stores the divider fraction `X/1023 = V_node/V_supply = R/(R+R_pullup)`,
so the supply voltage cancels and the reading is battery-independent (this is *why* the stock
has no −30 °C bug). The converter input must therefore be the **ratio** (raw ADC / full scale),
NOT an absolute "node volts" in volts. The earlier text below used "voltage / node volts";
read every "voltage" as "ratio (X/1023)".

## 1. Chosen architecture

### Recommendation: option (a) — a new voltage→temperature `SensorConverter` (17-point piecewise-linear)

The new mode is a **new `SensorConverter` that performs a 17-point VOLTAGE→temperature
lookup**, faithful to the stock `.clb` curves (CLT id `0x12A`, IAT id `0x106`). It does
**not** use `ResistanceFunc` and does **not** know anything about `bias_resistor` or a
supply voltage for the *conversion* (matching the stock, which stores no `R_pullup` /
`V_supply` — it is a pure voltage table + one ADC scalar).

Why (a) over (b) ("resistance→temperature table replacing Steinhart–Hart while reusing
`ResistanceFunc`"):

- **Faithfulness / no duplication.** The stock stores *voltage*, not resistance. Reusing
  `ResistanceFunc` would force us to (re)construct `R_ntc = pullup / (supply/V − 1)`, which
  is exactly the part of the chain that causes the rusEFI bug: it assumes a fixed 5.0 V supply,
  so it is NOT ratiometric (and drifts with the battery). A ratio table is the one
  representation that is *self-contained* and needs no `R_pullup`/`V_supply`.
- **Reuse what already exists.** rusEFI already has a generic clamped piecewise-linear
  converter, `TableFunc` (`firmware/controllers/sensors/converters/table_func.h`), built on
  `interpolate2d` (`firmware/libfirmware/util/include/rusefi/interpolation.h`). Its
  `priv::getBin` already clamps off-scale inputs to the endpoints (`value <= bins[0] → {0,0}`
  and `value >= bins[last] → {last-1, 1.0}`), which is *exactly* the stock index clamp in
  `FUN_08004a8c`. We reuse `interpolate2d`; we do **not** write new interpolation code.
- **No new supply assumption.** Option (b) would need a supply voltage and pull-up resistor
  to produce ohms; that re-opens the battery-tracking problem and duplicates parameters the
  stock never had.

The one thing `TableFunc` does not provide is the **validity/fault** behavior that rusEFI's
sensor model expects (open/short → `UnexpectedCode::Low/High`, and the `-50 °C` / high-limit
bounds used by `ThermistorFunc`). So we add a thin wrapper (`StockVoltageTempFunc`, §4.1) that
*calls `interpolate2d`* and then applies the same validity checks as `ThermistorFunc`. This is
a wrapper around existing math, not a re-implementation of interpolation.

### Domain: the converter input is already "node volts"

The `FunctionalSensor` for CLT/IAT receives a **float voltage in volts**, already scaled by
the divider coefficient:

- `AdcSubscription::SubscribeSensor(sensor, channel, …)` sets `entry->VoltsPerAdcVolt =
  getAnalogInputDividerCoefficient(channel)` (`firmware/hw_layer/adc/adc_subscription.cpp`),
  and `adcGetScaledVoltage()` = `adcGetRawVoltage() * getAnalogInputDividerCoefficient(channel)`.
- The existing `ResistanceFunc::convert` therefore receives **volts at the NTC node**
  (its `supply / voltage − 1` math is in volts). The new converter plugs into the same point
  and receives the same volts.

Consequences:

- **ADC resolution (10-bit stock vs 12-bit rusEFI) is irrelevant.** rusEFI normalizes ADC
  counts to a float voltage (via `adcVcc`/`adcRawValueToRawVoltage`) *before* the converter.
  The converter only ever sees volts. The stock's `X = count × 3.3/1023` is exactly a
  normalization to volts; we store the X axis in **volts** directly.
- **The divider is handled upstream, not inside the converter.** The stock's firmware scalar
  `0x910 = 1.5188` (≈ 5.0/3.3) is a *count-scale* into the table index — it is NOT evidence of a
  different divider; both firmwares run on the same board. For the ratio table to be correct,
  the converter must receive `raw / full_scale` (the same ratio the stock's `X/1023` is), so it
  stays divider-agnostic.

### Supply-voltage domain

The stock table is **ratio-referenced** (`X/1023 = R/(R+R_pullup)`), so it does **not** consume
a supply voltage for conversion — there is no `supply/voltage` term to get wrong, which is the
whole point. (Any residual "which rail" question is the same for stock and rusEFI since the
board is identical.)

The only place a "supply" notion remains is the **open-circuit threshold**. We reuse the
existing `custom_board_getThermistorSupplyVoltage` hook (default `5.0 V`) for that threshold
only (§4.1), mirroring `ResistanceFunc`'s `raw > 0.98 * supply`. This keeps the default at
5.0 V and **does not** feed a live battery-tracking rail (see §6 — the 2026-09-18 revert note
in CLAUDE.md is a standing warning against feeding live VBATT into this path).

### Where it plugs in

`firmware/init/sensor/init_thermistors.cpp::configureTempSensorFunction()` is the single
decision point that picks `LinearFunc` vs `thermistor_t` (ResistanceFunc+ThermistorFunc). We
extend it to a 3-way branch: **stock voltage table → linear → thermistor**, and add a
CLT/IAT-specific `configureCltIatTempSensor()` wrapper (§4.2). The six remaining temperature
slots (oil/fuel/ambient/compressor/aux1/aux2) are untouched.

---

## 2. New config fields + reused fields

All new fields go in `firmware/integration/rusefi_config.txt`. The `float[N]` arrays are
auto-generated into TunerStudio/console curves exactly like the `etbStock*` arrays (§5).

### 2.1 `#define` sizes (near the top of the thermistor section, ~line 529)

```c
#define CLT_STOCK_TABLE_SIZE 17
#define IAT_STOCK_TABLE_SIZE 17
```

Both are 17 (the stock `.clb` curves are 17-point). They are separate defines so a future
stock calibration with a different point count can diverge without touching the other.

### 2.2 Flags + arrays (insert after `ThermistorConf iat;` at ~line 668)

```c
bit useStockCltSensor,"yes","no";Use the stock M74.9 voltage->temperature table for CLT instead of thermistor/linear.
bit useStockIatSensor,"yes","no";Use the stock M74.9 voltage->temperature table for IAT instead of thermistor/linear.

float[CLT_STOCK_TABLE_SIZE] cltStockVoltageBins;stock M74.9 CLT voltage bins;"V", 1, 0, 0, 5, 4
float[CLT_STOCK_TABLE_SIZE] cltStockTempValues;stock M74.9 CLT temperature values;{bitStringValue(unitsLabels, useMetricOnInterface)}, {useMetricOnInterface ? 1 : 1.8}, {useMetricOnInterface ? 0 : 17.77777}, {useMetricOnInterface ? -55 : -67}, {useMetricOnInterface ? 200 : 392}, 2

float[IAT_STOCK_TABLE_SIZE] iatStockVoltageBins;stock M74.9 IAT voltage bins;"V", 1, 0, 0, 5, 4
float[IAT_STOCK_TABLE_SIZE] iatStockTempValues;stock M74.9 IAT temperature values;{bitStringValue(unitsLabels, useMetricOnInterface)}, {useMetricOnInterface ? 1 : 1.8}, {useMetricOnInterface ? 0 : 17.77777}, {useMetricOnInterface ? -55 : -67}, {useMetricOnInterface ? 200 : 392}, 2
```

| Field | Type | Default | Unit | Min | Max | Digits |
|---|---|---|---|---|---|---|
| `useStockCltSensor` | `bit` | `0` (off) | — | — | — | — |
| `useStockIatSensor` | `bit` | `0` (off) | — | — | — | — |
| `cltStockVoltageBins[17]` | `float[17]` | stock `.clb` X (§3) | V | 0 | 5 | 4 |
| `cltStockTempValues[17]` | `float[17]` | stock `.clb` Y (§3) | °C | −55 | 200 | 2 |
| `iatStockVoltageBins[17]` | `float[17]` | stock `.clb` X (§3) | V | 0 | 5 | 4 |
| `iatStockTempValues[17]` | `float[17]` | stock `.clb` Y (§3) | °C | −55 | 200 | 2 |

The bins use `"V", 1, 0, 0, 5, 4` (4 decimals so `0.1355`/`0.1871` survive round-trip). The
temperature values use the same metric/Fahrenheit-aware `{bitStringValue(...)}` block already
used by `thermistor_conf_s`'s `tempC_1/2/3`, with 2 decimals.

### 2.3 EXISTING fields that are REUSED (and how)

| Existing field / hook | Reused for | Justification |
|---|---|---|
| `ThermistorConf clt` / `ThermistorConf iat` (`.adcChannel`) | the ADC channel | The stock mode subscribes the *same* channel; no new channel field. |
| `analogInputDividerCoefficient` + `getAnalogInputDividerCoefficient(channel)` | divider, upstream | Already converts ADC volts → node volts for the converter; unchanged in the converter. |
| `useLinearCltSensor` / `useLinearIatSensor` | still the linear/thermistor selector when the stock flag is OFF | Precedence: stock flag first, then linear, then thermistor (§4.2). No new "thermistor vs linear" flag. |
| `cltSensorPulldown` / `iatSensorPulldown` | (unchanged) only for thermistor mode | Stock mode has no resistance, so pulldown is unused there but kept for the default path. |
| `custom_board_getThermistorSupplyVoltage` (default `5.0 V`) | **open-circuit threshold only** | Reused to compute `raw > 0.98·supply` (same meaning as "the thermistor pull-up rail"); not used for conversion. |
| `interpolate2d` (and `priv::getBin`) | the clamped lookup | Existing, generic, and already clamps exactly like stock; we do not duplicate it. |
| `thermistor_conf_s` (`tempC_1..3`, `resistance_1..3`, `bias_resistor`) | **NOT used** by stock mode | They remain the default Steinhart/linear calibration; stock mode bypasses them entirely (they are not the same meaning as a voltage table). |

Nothing new is added for resistance/supply — that is the point of this mode.

---

## 3. Defaults — `setDefaultCltIatStockTables()`

A new `setDefaultCltIatStockTables()` populates the four arrays with the exact stock `.clb`
values (X in volts = count × 3.3/1023; Y in °C). Suggested location:
`firmware/controllers/sensors/converters/stock_voltage_temp_func.cpp` (or, to keep it with the
board that owns it, the same file that declares it; call site in §4.3).

```cpp
void setDefaultCltIatStockTables() {
	// CLT (ДТОЖ), stock calibration id 0x12A. X = volts, Y = °C.
	const float cltVolts[17] = {
		0.1355f, 0.1871f, 0.2387f, 0.3419f, 0.4452f, 0.5484f, 0.7548f, 0.9613f,
		1.3742f, 1.7871f, 2.2f,    2.6129f, 2.8194f, 3.0258f, 3.129f,  3.1806f, 3.2323f
	};
	const float cltDegC[17] = {
		123.68f, 107.85f, 100.38f, 87.98f, 79.23f, 72.08f, 60.69f, 52.27f,
		38.37f,  27.35f,  15.21f,  2.80f,  -5.88f, -17.13f, -26.70f, -31.17f, -41.52f
	};

	// IAT (ДТВ), stock calibration id 0x106.
	const float iatVolts[17] = {
		0.1419f, 0.2452f, 0.3484f, 0.4516f, 0.5548f, 0.6581f, 0.7613f, 0.9677f,
		1.1742f, 1.5871f, 2.0f,    2.4129f, 2.6194f, 2.8258f, 2.929f,  3.0323f, 3.1355f
	};
	const float iatDegC[17] = {
		121.38f, 101.61f, 86.80f, 77.98f, 69.97f, 62.52f, 57.09f, 47.14f,
		38.67f,  25.30f,  11.59f, -1.29f, -8.77f, -17.83f, -24.63f, -31.05f, -41.44f
	};

	copyArray(config->cltStockVoltageBins, cltVolts);
	copyArray(config->cltStockTempValues,  cltDegC);
	copyArray(config->iatStockVoltageBins, iatVolts);
	copyArray(config->iatStockTempValues,  iatDegC);
}
```

These are stored in °C (metric). The temperature bins/values are already in ascending-X /
descending-Y order as the stock stores them, matching `interpolate2d`'s ascending-bins
requirement.

---

## 4. Pseudocode

### 4.1 New converter class

New file `firmware/controllers/sensors/converters/stock_voltage_temp_func.h`.

```cpp
#pragma once
#include "sensor_converter_func.h"
#include <rusefi/interpolation.h>      // interpolate2d (already clamps like stock)

// Faithful port of the stock M74.9 voltage->temperature lookup (17-point curve).
// Input is ALREADY node voltage in volts (post analogInputDividerCoefficient).
// No bias_resistor, no supply is used for conversion (the stock stores none).
template<int TSize>
class StockVoltageTempFunc final : public SensorConverter {
public:
	StockVoltageTempFunc(const float (&voltageBins)[TSize],
	                     const float (&tempValues)[TSize],
	                     float supplyVoltage /* open-circuit rail only */)
		: m_bins(voltageBins)
		, m_values(tempValues)
		, m_supplyVoltage(supplyVoltage)
	{}

	SensorResult convert(float raw) const override {
		// Open/short detection, mirroring ResistanceFunc thresholds. The supply
		// is used ONLY here, for the open threshold; conversion is supply-free.
		if (raw < 0.05f) {
			return UnexpectedCode::Low;    // dead short to ground
		}
		if (raw > m_supplyVoltage * 0.98f) {
			return UnexpectedCode::High;   // open circuit: node floats to the rail
		}

		// Clamped piecewise-linear lookup. interpolate2d/getBin clamp off-scale
		// inputs to the endpoints, matching the stock index clamp in FUN_08004a8c
		// (value <= axis[0] -> idx 0; value >= axis[16] -> idx 16).
		float celsius = interpolate2d(raw, m_bins, m_values);

		// Same validity bounds as ThermistorFunc::convert.
		if (celsius < -50.0f) {
			return UnexpectedCode::Low;
		}
		if (celsius > CLT_UPPER_VALIDATION_LIMIT) {
			return UnexpectedCode::High;
		}
		return celsius;
	}

	void showInfo(float /*raw*/) const override { }

private:
	const float (&m_bins)[TSize];
	const float (&m_values)[TSize];
	float m_supplyVoltage = 5.0f;
};
```

Notes:

- `interpolate2d` requires array references, so the arrays are stored by reference and the
  converter is constructed at runtime with the config arrays. To live in the static `FuncPair`
  it is wrapped in `std::optional` (engaged only in stock mode), avoiding the need for a
  default constructor.
- Because the table is intrinsically clamped to `[123.68 … −41.52]`, the `-50/250` bounds
  normally never fire; they are retained for consistency with `ThermistorFunc` and as a guard
  against a hand-edited table.

### 4.2 Wiring in `init_thermistors.cpp`

```cpp
// FuncPair gains a stock-table slot (engaged only for CLT/IAT stock mode):
struct FuncPair {
	LinearFunc linear;
	thermistor_t thermistor;
	std::optional<StockVoltageTempFunc<CLT_STOCK_TABLE_SIZE>> stockTable;
};

// 3-way branch: stock voltage table -> linear -> thermistor.
static SensorConverter& configureTempSensorFunction(
		const char* msg, thermistor_conf_s& cfg, FuncPair& p,
		bool isLinear, bool isPulldown, adc_channel_e channel,
		bool useStockTable,
		const float (&voltageBins)[CLT_STOCK_TABLE_SIZE],
		const float (&tempValues)[CLT_STOCK_TABLE_SIZE]) {
	if (useStockTable) {
		// Supply override is reused ONLY for the open-circuit threshold.
		const float supply =
			get_board_override_result(custom_board_getThermistorSupplyVoltage, 5.0f, channel);
		p.stockTable.emplace(voltageBins, tempValues, supply);
		return *p.stockTable;
	}

	if (isLinear) {
		p.linear.configure(cfg.resistance_1, cfg.tempC_1, cfg.resistance_2, cfg.tempC_2, -50, 250);
		return p.linear;
	}

	// existing thermistor path unchanged
	validateThermistorConfig(msg, cfg);
	const float supplyVoltage =
		get_board_override_result(custom_board_getThermistorSupplyVoltage, 5.0f, channel);
	p.thermistor.get<resist>().configure(supplyVoltage, cfg.bias_resistor, isPulldown);
	p.thermistor.get<therm>().configure(cfg);
	return p.thermistor;
}

// CLT/IAT wrapper: same subscription as before, plus the stock flag + arrays.
static void configureCltIatTempSensor(
		const char* msg, FunctionalSensor& sensor, FuncPair& p,
		ThermistorConf& p_config, bool isLinear, bool isPulldown,
		bool useStockTable,
		const float (&voltageBins)[CLT_STOCK_TABLE_SIZE],
		const float (&tempValues)[CLT_STOCK_TABLE_SIZE]) {
	auto channel = p_config.adcChannel;
	if (!isAdcChannelValid(channel)) {
		return;
	}
	sensor.setFunction(configureTempSensorFunction(msg, p_config.config, p,
			isLinear, isPulldown, channel, useStockTable, voltageBins, tempValues));
	AdcSubscription::SubscribeSensor(sensor, channel, 2);
	sensor.Register();
}

void initThermistors() {
	if (!engineConfiguration->consumeObdSensors) {
		configureCltIatTempSensor("clt", clt, fclt,
				engineConfiguration->clt,
				engineConfiguration->useLinearCltSensor,
				engineConfiguration->cltSensorPulldown,
				engineConfiguration->useStockCltSensor,
				engineConfiguration->cltStockVoltageBins,
				engineConfiguration->cltStockTempValues);

		configureCltIatTempSensor("iat", iat, fiat,
				engineConfiguration->iat,
				engineConfiguration->useLinearIatSensor,
				engineConfiguration->iatSensorPulldown,
				engineConfiguration->useStockIatSensor,
				engineConfiguration->iatStockVoltageBins,
				engineConfiguration->iatStockTempValues);
	}

	// oil / fuel / ambient / compressor / aux1 / aux2: unchanged, stock flag off.
	// ...
}
```

Precedence: `useStock{Clt,Iat}Sensor` → `useLinear{Clt,Iat}Sensor` → thermistor. rusEFI
behavior is the default because both stock flags are `0`.

Impact on `getThermistorResistance()` (same file): in stock mode CLT/IAT no longer use
`ResistanceFunc`, so that helper returns `0` for those two sensors — expected, since stock
mode is voltage-based. The TS live-resistance gauge is simply unavailable for a stock-mode
sensor (documented, not a bug).

### 4.3 Board-override changes (m74_9)

The divider is already applied upstream, so **the converter needs no divider code**. The only
board question is whether the coefficient for CLT/IAT returns the *stock* 0.66:1 inverse
(`1.5188`) or the *clone* 2:1 (`2.0`).

`firmware/config/boards/m74_9/board_configuration.cpp` today:

```cpp
float getAnalogInputDividerCoefficient(adc_channel_e hwChannel) {
	// MAP/TPS/PPS special-case -> 1.555f
	// narrowband EFI_ADC_37 -> 1.0f
	return engineConfiguration->analogInputDividerCoefficient;   // 2.0 for CLT/IAT
}
```

Recommended (and guarded, so the clone's existing resistance path is untouched):

```cpp
float getAnalogInputDividerCoefficient(adc_channel_e hwChannel) {
	// ... existing MAP/TPS/PPS + narrowband cases ...

#if M74_9_STOCK_CLT_IAT_DIVIDER   // 1 only for a true stock board (0.66:1), else 0
	if (hwChannel == EFI_ADC_39 /* CLT */ || hwChannel == EFI_ADC_32 /* IAT */) {
		return 1.5188f;   // stock firmware scalar 0x910 = 6221/4096 (inverse of 0.66:1)
	}
#endif
	return engineConfiguration->analogInputDividerCoefficient;
}
```

- The stock board (0.66:1 divider) needs `1.5188f` for CLT/IAT so the converter sees true
  node volts matching the table's X axis.
- The clone board (2:1) keeps `2.0f`; enabling the stock table on the clone is possible but
  **not faithful** because the clone rail is battery-tracking VTRK (§6). Do not change the
  clone's coefficient — that would break the existing resistance/Steinhart path which is
  correct for the clone's physical 2:1 divider.
- **No `custom_board_getThermistorSupplyVoltage` change is needed**: the stock table does not
  need a supply for conversion, and the open threshold stays at the existing `5.0 V` default.

Call site for defaults (m74_9 only, not shared): in
`m74_9_boardDefaultConfiguration()` (`firmware/config/boards/m74_9/board_configuration.cpp`,
next to the existing `iat.config.*` defaults), add `setDefaultCltIatStockTables();`. This keeps
the stock defaults board-local, unlike `setDefaultEtbStockParameters()` (which is shared and
applied from `setDefaultEtbParameters()`). Declare the function in
`firmware/controllers/sensors/converters/stock_voltage_temp_func.h`.

---

## 5. TunerStudio / Java console exposure

The auto-generated path already works for this exact shape:

- `float[N]` arrays in `firmware/integration/rusefi_config.txt` are turned into editable
  curves/tables by the config generator (`gen_config`), exactly like `etbStockPBins`/
  `etbStockPValues` etc. No hand-written Java dialog is required.
- The two `bit` flags become ordinary on/off drop-downs (same as `useLinearCltSensor`).
- After editing `rusefi_config.txt`, the normal generated-config regen is required (the same
  step used when the `etbStock*` fields were added): regenerate `engine_configuration_s` +
  the `.ini`, then rebuild firmware and console. The board's `.msq` defaults
  (`firmware/config/boards/m74_9/*.msq`) should be re-exported so the new curves carry their
  stock defaults for fresh configs (the board-default code in §4.3 already writes them at
  first boot, so the `.msq` update is for UI/round-trip fidelity only).

No board-specific TunerStudio template change is needed; the curves appear under the same
"Thermistors / Temperature" dialog group as the existing `clt`/`iat` fields (grouping is
driven by field ordering/`group` annotations in the config, mirroring the ETB curves).

---

## 6. Risks / notes

- **The hardware is the SAME ECU** (the Itelma M74.9 runs both the stock firmware and rusEFI;
  there is no "stock vs clone" board difference). The stock table is **ratiometric**: it stores
  the divider fraction `X/1023 = V_node/V_supply = R/(R+R_pullup)`, so the supply voltage cancels
  and the reading is battery-independent — this is exactly why the stock does NOT have the −30 °C
  bug. The converter must therefore consume the **ratio** (raw ADC / full scale), NOT an absolute
  "node volts"; consuming absolute voltage would reintroduce the same battery dependence as the
  current `ResistanceFunc` 5.0 V assumption. (See docs/m749_clt_iat_stock_analysis.md §7.)
- **Do not feed live VBATT into the open threshold.** CLAUDE.md (2026-09-18) records that a
  live battery-tracking supply made CLT/IAT jump with battery transients (raw is 2 Hz
  low-passed while VBATT is 20 Hz). Reuse the *fixed* `custom_board_getThermistorSupplyVoltage`
  default (`5.0 V`) only, never a live rail.
- **ADC resolution rescale is already handled.** 10-bit (stock) vs 12-bit (rusEFI) is invisible
  to the converter because rusEFI normalizes to volts first. No `× 1023/4095` rescale is
  needed anywhere.
- **Open/short thresholds.** The stock detects open/short in a *separate* diagnostic
  (`FUN_080aa0b4`), not in the table. We reproduce the effect inside the converter with the
  same `raw < 0.05` / `raw > 0.98·supply` thresholds as `ResistanceFunc` so rusEFI's
  P0117/P0118 (CLT) and P0112/P0113 (IAT) still fire. Without this, an open would silently
  clamp at −41.5 °C forever.
- **`getThermistorResistance()` returns 0 in stock mode** for CLT/IAT (no `ResistanceFunc`
  in the chain); the live-resistance gauge is unavailable for those sensors.
- **Out of scope:** the stock's separate open/short diagnostic thresholds, the clone→stock
  hardware migration, moving pull-ups to VDDA, and any changes to the six non-CLT/IAT
  temperature slots. The divider coefficient remains a per-board constant; a future dedicated
  stock-board target should set `1.5188` (guarded) rather than the clone's `2.0`.

---

## Summary of files touched (implementation, not done here)

- `firmware/controllers/sensors/converters/stock_voltage_temp_func.h` (new converter +
  `setDefaultCltIatStockTables` declaration; `.cpp` optional).
- `firmware/init/sensor/init_thermistors.cpp` (3-way branch + CLT/IAT wrapper).
- `firmware/integration/rusefi_config.txt` (2 flags + 4 arrays + 2 `#define`s).
- `firmware/config/boards/m74_9/board_configuration.cpp` (guarded 1.5188 divider cases +
  call `setDefaultCltIatStockTables()` in board defaults).
- `unit_tests/tests/sensor/` (new `test_stock_voltage_temp.cpp`, mirroring
  `unit_tests/tests/sensor/table_func.cpp`).
