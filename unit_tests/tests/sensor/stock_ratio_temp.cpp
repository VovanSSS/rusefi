/*
 * @file stock_ratio_temp.cpp
 *
 * Unit tests for the M74.9 stock CLT/IAT ratio-to-temperature converter
 * (StockRatioTempFunc<TSize>) and its sensor-level integration via the
 * useStockCltSensor flag.
 *
 * See docs/m749_clt_iat_cold_error_root_cause.md §10 for the full ADC chain,
 * and docs/m749_clt_iat_stock_analysis.md for the calibration tables.
 */

#include "pch.h"

#include "stock_ratio_temp_func.h"
#include "functional_sensor.h"
#include "thermistor_func.h"
#include "thermistors.h"
#include "init.h"
#include "boards.h"
#include "adc_subscription.h"
#include "board_overrides.h"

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

// Check a valid reading against the expected temperature (EPS2D).
static void expectTemp(CltStock& dut, float ratio, float expectedC) {
	auto r = dut.convert(ratio);
	ASSERT_TRUE(r.Valid);
	ASSERT_NEAR(expectedC, r.Value, EPS2D);
}

// Check an invalid reading and its specific error code.
static void expectError(CltStock& dut, float ratio, UnexpectedCode code) {
	auto r = dut.convert(ratio);
	ASSERT_FALSE(r.Valid);
	ASSERT_EQ(code, r.Code);
}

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

TEST(StockRatio, Clamping) {
	CltStock clt(cltRatio, cltDegC);
	expectTemp(clt, 0.02f, 123.68f);    // below first node, above short-circuit threshold
	expectTemp(clt, 0.9795f, -41.52f);  // above last node, below open-circuit threshold

	CltStock iat(iatRatio, iatDegC);
	expectTemp(iat, 0.02f, 121.38f);
	expectTemp(iat, 0.96f, -41.44f);
}

TEST(StockRatio, ShortCircuit) {
	CltStock clt(cltRatio, cltDegC);
	expectError(clt, 0.0f, UnexpectedCode::Low);                        // hard short to ground
	expectError(clt, M749_STOCK_SHORT_RATIO - 0.0005f, UnexpectedCode::Low);       // just below threshold
	expectTemp(clt, M749_STOCK_SHORT_RATIO + 0.0001f, 123.68f);                    // just above threshold, clamps to first node
}

TEST(StockRatio, OpenCircuit) {
	CltStock clt(cltRatio, cltDegC);
	expectTemp(clt, 0.9799f, -41.52f);                  // just below 0.98, clamps to last node
	expectError(clt, 0.9801f, UnexpectedCode::High);    // just above 0.98
}

TEST(StockRatio, VoltageToTemp) {
	CltStock clt(cltRatio, cltDegC);
	const float gain = M749_STOCK_ADC_CHAIN_SCALE / 3.3f;

	auto via = [&](float vmcu) { return clt.convert(vmcu * gain); };

	auto r = via(0.0f);    ASSERT_FALSE(r.Valid); ASSERT_EQ(UnexpectedCode::Low, r.Code);
	r = via(0.32864352f); ASSERT_TRUE(r.Valid); ASSERT_NEAR(89.50f, r.Value, EPS2D);
	r = via(2.03314212f); ASSERT_TRUE(r.Valid); ASSERT_NEAR(20.00f, r.Value, EPS2D);
	r = via(3.16100774f); ASSERT_TRUE(r.Valid); ASSERT_NEAR(-30.00f, r.Value, EPS2D);
	r = via(3.23f);    ASSERT_FALSE(r.Valid); ASSERT_EQ(UnexpectedCode::High, r.Code);
	r = via(3.3f);    ASSERT_FALSE(r.Valid); ASSERT_EQ(UnexpectedCode::High, r.Code);
}

// R = R_pullup · ratio/(1 − ratio);  ratio = R/(R + R_pullup)
static float ratioToR(float ratio, float pullup) { return pullup * ratio / (1.0f - ratio); }
static float rToRatio(float r, float pullup) { return r / (r + pullup); }

TEST(StockRatio, ResistanceRoundTrip) {
	const float Rp = 2150.0f;
	CltStock clt(cltRatio, cltDegC);
	CltStock iat(iatRatio, iatDegC);

	// (T, ratio) for CLT and IAT.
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

	// Independence from R_pullup: the same ratio with a different nominal gives the same temperature.
	const float Rp2 = 2200.0f;
	float r2 = ratioToR(0.098521f, Rp2);
	expectTemp(clt, rToRatio(r2, Rp2), 90.0f);
}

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

// Auxiliary valid ADC channel for the integration tests.
constexpr adc_channel_e CH = EFI_ADC_12;

struct ScopedM749StockElectricalOverrides {
	std::optional<setup_custom_get_adc_float_type> supply = custom_board_getThermistorSupplyVoltage;
	std::optional<setup_custom_get_adc_float_type> divider = custom_board_getAnalogInputDividerCoefficient;

	ScopedM749StockElectricalOverrides() {
		custom_board_getThermistorSupplyVoltage = [](adc_channel_e) { return 3.3f; };
		custom_board_getAnalogInputDividerCoefficient = [](adc_channel_e) { return 1.0f; };
	}

	~ScopedM749StockElectricalOverrides() {
		custom_board_getThermistorSupplyVoltage = supply;
		custom_board_getAnalogInputDividerCoefficient = divider;
	}
};

TEST(StockRatio, CltFlagDisabledUsesThermistor) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE, [](engine_configuration_s* cfg) {
		cfg->clt.adcChannel = CH;          // arbitrary valid channel
		cfg->useStockCltSensor = 0;        // stock table disabled
	});

	// Regular thermistor calibration (as in Thermistor.Option1).
	setAtSensor(&engineConfiguration->clt, -13.9f, 73300, 23.7f, 10630, 60, 2280);
	initNewSensors();

	FunctionalSensor* s = (FunctionalSensor*)Sensor::getSensorOfType(SensorType::Clt);
	ASSERT_TRUE(s != nullptr);

	// The legacy path is a thermistor_t (FuncChain<ResistanceFunc, ThermistorFunc>).
	thermistor_t* chain = (thermistor_t*)s->getFunction();
	ASSERT_NE(nullptr, chain->getPtr<ThermistorFunc>());
}

TEST(StockRatio, CltFlagEnabledUsesStockTable) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE, [](engine_configuration_s* cfg) {
		cfg->clt.adcChannel = CH;
		cfg->useStockCltSensor = 1;
		cfg->analogInputDividerCoefficient = 2.0f;
	});
	ScopedM749StockElectricalOverrides overrides;

	// TEST_ENGINE's applyEngineType() sets mafAdcChannel = EFI_ADC_1 *after* the board
	// callback above runs, so this must be disabled here, not in the callback. In host
	// tests the file-static mafCurve binds invalid table references and delivering ADC
	// samples to it hangs (see CLAUDE.md / MapSensorReconfiguration).
	engineConfiguration->mafAdcChannel = EFI_ADC_NONE;
	engineConfiguration->maf2AdcChannel = EFI_ADC_NONE;

	// Load the default tables (as m74_9_boardDefaultConfiguration does).
	copyArray(engineConfiguration->cltStockRatioBins, cltRatio);
	copyArray(engineConfiguration->cltStockTempValues, cltDegC);
	initNewSensors();

	FunctionalSensor* s = (FunctionalSensor*)Sensor::getSensorOfType(SensorType::Clt);
	ASSERT_TRUE(s != nullptr);

	// StockRatioTempFunc<17> is selected.
	auto* stock = static_cast<StockRatioTempFunc<17>*>(s->getFunction());
	ASSERT_NE(nullptr, stock);

	// EngineTestHelper mocks CLT to 70 °C; clear it so the real ADC subscription
	// path is exercised.
	Sensor::resetMockValue(SensorType::Clt);

	setMockAdcVoltage(CH, 1.3412f);
	AdcSubscription::UpdateSubscribers(getTimeNowNt());

	auto r = Sensor::get(SensorType::Clt);
	ASSERT_TRUE(r.Valid);
	ASSERT_NEAR(39.3931f, r.Value, EPS2D);

	ASSERT_NEAR(0.40721210f, Sensor::getRaw(SensorType::Clt), EPS4D);
}

TEST(StockRatio, StockGainIncludesFullAdcChain) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE, [](engine_configuration_s* cfg) {
		cfg->clt.adcChannel = CH;
		cfg->useStockCltSensor = 1;
		cfg->analogInputDividerCoefficient = 2.0f;
	});
	ScopedM749StockElectricalOverrides overrides;

	// TEST_ENGINE's applyEngineType() sets mafAdcChannel = EFI_ADC_1 *after* the board
	// callback above runs, so this must be disabled here, not in the callback. In host
	// tests the file-static mafCurve binds invalid table references and delivering ADC
	// samples to it hangs (see CLAUDE.md / MapSensorReconfiguration).
	engineConfiguration->mafAdcChannel = EFI_ADC_NONE;
	engineConfiguration->maf2AdcChannel = EFI_ADC_NONE;

	copyArray(engineConfiguration->cltStockRatioBins, cltRatio);
	copyArray(engineConfiguration->cltStockTempValues, cltDegC);
	initNewSensors();

	// EngineTestHelper mocks CLT to 70 °C; clear it so the real ADC subscription path runs.
	Sensor::resetMockValue(SensorType::Clt);

	setMockAdcVoltage(CH, 2.0f);
	AdcSubscription::UpdateSubscribers(getTimeNowNt());

	ASSERT_NEAR(0.60723546f, Sensor::getRaw(SensorType::Clt), EPS4D);

	auto r = Sensor::get(SensorType::Clt);
	ASSERT_TRUE(r.Valid);
	ASSERT_NEAR(20.9763f, r.Value, EPS2D);
}

// [tag:m749_stock_temp_scale] MCU voltages recovered from the 2026-12-07 hot MLG.
TEST(StockRatio, HotLogStockScale) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE, [](engine_configuration_s* cfg) {
		cfg->clt.adcChannel = EFI_ADC_12;
		cfg->iat.adcChannel = EFI_ADC_6;
		cfg->useStockCltSensor = 1;
		cfg->useStockIatSensor = 1;
		cfg->analogInputDividerCoefficient = 2.0f;
	});
	ScopedM749StockElectricalOverrides overrides;
	engineConfiguration->mafAdcChannel = EFI_ADC_NONE;
	engineConfiguration->maf2AdcChannel = EFI_ADC_NONE;
	copyArray(engineConfiguration->cltStockRatioBins, cltRatio);
	copyArray(engineConfiguration->cltStockTempValues, cltDegC);
	copyArray(engineConfiguration->iatStockRatioBins, iatRatio);
	copyArray(engineConfiguration->iatStockTempValues, iatDegC);
	initNewSensors();
	Sensor::resetMockValue(SensorType::Clt);
	Sensor::resetMockValue(SensorType::Iat);

	setMockAdcVoltage(EFI_ADC_12, 0.41132655f);
	setMockAdcVoltage(EFI_ADC_6, 1.39668374f);
	AdcSubscription::UpdateSubscribers(getTimeNowNt());

	ASSERT_NEAR(0.12488603f, Sensor::getRaw(SensorType::Clt), EPS4D);
	ASSERT_NEAR(0.42405795f, Sensor::getRaw(SensorType::Iat), EPS4D);
	auto clt = Sensor::get(SensorType::Clt);
	auto iat = Sensor::get(SensorType::Iat);
	ASSERT_TRUE(clt.Valid);
	ASSERT_TRUE(iat.Valid);
	ASSERT_NEAR(82.0304f, clt.Value, EPS2D);
	ASSERT_NEAR(31.3780f, iat.Value, EPS2D);
}
