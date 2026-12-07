#include "pch.h"

#include "adc_subscription.h"
#include "adc_inputs.h"
#include "functional_sensor.h"
#include "linear_func.h"
#include "thermistor_func.h"
#include "stock_ratio_temp_func.h"
#include "board_overrides.h"

std::optional<setup_custom_get_adc_float_type> custom_board_getThermistorSupplyVoltage;

// Each one could be linear, thermistor, or (for CLT/IAT only) a stock ratio->temp table
struct FuncPair {
	LinearFunc linear;
	thermistor_t thermistor;
	std::optional<StockRatioTempFunc<CLT_STOCK_TABLE_SIZE>> stockTable;
};

static CCM_OPTIONAL FunctionalSensor clt(SensorType::Clt, MS2NT(10));
static CCM_OPTIONAL FunctionalSensor iat(SensorType::Iat, MS2NT(10));
static CCM_OPTIONAL FunctionalSensor aux1(SensorType::AuxTemp1, MS2NT(10));
static CCM_OPTIONAL FunctionalSensor aux2(SensorType::AuxTemp2, MS2NT(10));

static CCM_OPTIONAL FunctionalSensor oilTempSensor(SensorType::OilTemperature, MS2NT(10));
static CCM_OPTIONAL FunctionalSensor fuelTempSensor(SensorType::FuelTemperature, MS2NT(10));
static CCM_OPTIONAL FunctionalSensor ambientTempSensor(SensorType::AmbientTemperature, MS2NT(10));
static CCM_OPTIONAL FunctionalSensor compressorDischargeTemp(SensorType::CompressorDischargeTemperature, MS2NT(10));

static FuncPair fclt, fiat, faux1, faux2, foil, ffuel, fambient, fcdt;

static void validateThermistorConfig(const char* msg, thermistor_conf_s& cfg) {
	if (cfg.tempC_1 >= cfg.tempC_2 || cfg.tempC_2 >= cfg.tempC_3) {
		firmwareError(
				ObdCode::OBD_ThermistorConfig,
				"Invalid thermistor %s configuration: please check that temperatures are in the ascending order %f %f "
				"%f",
				msg,
				(float)cfg.tempC_1,
				(float)cfg.tempC_2,
				(float)cfg.tempC_3);
	}
}

static SensorConverter&
configureTempSensorFunction(const char* msg, thermistor_conf_s& cfg, FuncPair& p, bool isLinear, bool isPulldown, adc_channel_e channel,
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
	} else /* sensor is thermistor */ {
		validateThermistorConfig(msg, cfg);

		const float supplyVoltage = get_board_override_result(custom_board_getThermistorSupplyVoltage, 5.0f, channel);
		p.thermistor.get<resist>().configure(supplyVoltage, cfg.bias_resistor, isPulldown);
		p.thermistor.get<therm>().configure(cfg);

		return p.thermistor;
	}
}

static void configTherm(
		const char* msg,
		FunctionalSensor& sensor,
		FuncPair& p,
		ThermistorConf& p_config,
		bool isLinear,
		bool isPulldown) {
	// nothing to do if no channel
	if (!isAdcChannelValid(p_config.adcChannel)) {
		return;
	}

	// Configure the conversion function for this sensor. The generic (non-CLT/IAT)
	// sensors never use the stock table, so the arrays passed here are unused.
	sensor.setFunction(configureTempSensorFunction(msg, p_config.config, p, isLinear, isPulldown, p_config.adcChannel,
			false,
			engineConfiguration->cltStockRatioBins,
			engineConfiguration->cltStockTempValues));
}

static void configureTempSensor(
		const char* msg,
		FunctionalSensor& sensor,
		FuncPair& p,
		ThermistorConf& p_config,
		bool isLinear,
		bool isPulldown = false) {
	auto channel = p_config.adcChannel;

	// Only register if we have a sensor
	if (!isAdcChannelValid(channel)) {
		return;
	}

	configTherm(msg, sensor, p, p_config, isLinear, isPulldown);

	// Register & subscribe
	AdcSubscription::SubscribeSensor(sensor, channel, 2);
	sensor.Register();
}

static void configureCltIatTempSensor(
		const char* msg,
		FunctionalSensor& sensor,
		FuncPair& p,
		ThermistorConf& p_config,
		bool isLinear,
		bool isPulldown,
		bool useStockTable,
		const float (&ratioBins)[CLT_STOCK_TABLE_SIZE],
		const float (&tempValues)[CLT_STOCK_TABLE_SIZE]) {
	auto channel = p_config.adcChannel;

	// Only register if we have a sensor
	if (!isAdcChannelValid(channel)) {
		return;
	}

	sensor.setFunction(configureTempSensorFunction(msg, p_config.config, p, isLinear, isPulldown, channel,
			useStockTable, ratioBins, tempValues));

	// Register & subscribe. In stock mode the subscription gain converts MCU volts to the
	// dimensionless X/1023 ratio expected by StockRatioTempFunc (see design doc §7.2).
	if (useStockTable) {
		// Stock table maps X/1023 = R/(R + R_pullup) = V_node / V_supply.
		// V_node = V_mcu * divider, so feed the converter ratio = V_mcu * (divider / supply).
		// Must match the thermistor path (divider 2.0, supply 5.0 V) so both read the same °C.
		const float gain = getAnalogInputDividerCoefficient(channel)
			/ get_board_override_result(custom_board_getThermistorSupplyVoltage, 5.0f, channel);
		AdcSubscription::SubscribeSensor(sensor, channel, 2, gain);
	} else {
		AdcSubscription::SubscribeSensor(sensor, channel, 2);
	}
	sensor.Register();
}

void initThermistors() {
	if (!engineConfiguration->consumeObdSensors) {
		configureCltIatTempSensor(
				"clt",
				clt,
				fclt,
				engineConfiguration->clt,
				engineConfiguration->useLinearCltSensor,
				engineConfiguration->cltSensorPulldown,
				engineConfiguration->useStockCltSensor,
				engineConfiguration->cltStockRatioBins,
				engineConfiguration->cltStockTempValues);

		configureCltIatTempSensor(
				"iat",
				iat,
				fiat,
				engineConfiguration->iat,
				engineConfiguration->useLinearIatSensor,
				engineConfiguration->iatSensorPulldown,
				engineConfiguration->useStockIatSensor,
				engineConfiguration->iatStockRatioBins,
				engineConfiguration->iatStockTempValues);
	}

	configureTempSensor("oil temp", oilTempSensor, foil, engineConfiguration->oilTempSensor, false);

	configureTempSensor("fuel temp", fuelTempSensor, ffuel, engineConfiguration->fuelTempSensor, false);

	configureTempSensor("ambient temp", ambientTempSensor, fambient, engineConfiguration->ambientTempSensor, false);

	configureTempSensor(
			"compressor discharge temp",
			compressorDischargeTemp,
			fcdt,
			engineConfiguration->compressorDischargeTemperature,
			false);

	configureTempSensor("aux1", aux1, faux1, engineConfiguration->auxTempSensor1, false);

	configureTempSensor("aux2", aux2, faux2, engineConfiguration->auxTempSensor2, false);
}

// Returns the last resistance measured by the given thermistor's conversion chain, in ohms.
// Returns 0 if the sensor is not configured, uses a linear (non-thermistor) calibration,
// or the last conversion failed (dead short / open circuit).
// This exposes the exact value computed by ResistanceFunc::convert() so TunerStudio can show
// a live resistance gauge on thermistor calibration dialogs, see issue #9788.
float getThermistorResistance(SensorType type) {
	switch (type) {
	case SensorType::Clt:
		return fclt.thermistor.get<resist>().getLastResistance();
	case SensorType::Iat:
		return fiat.thermistor.get<resist>().getLastResistance();
	case SensorType::AuxTemp1:
		return faux1.thermistor.get<resist>().getLastResistance();
	case SensorType::AuxTemp2:
		return faux2.thermistor.get<resist>().getLastResistance();
	default:
		return 0;
	}
}

void deinitThermistors() {
	AdcSubscription::UnsubscribeSensor(clt, engineConfiguration->clt.adcChannel);
	AdcSubscription::UnsubscribeSensor(iat, engineConfiguration->iat.adcChannel);
	AdcSubscription::UnsubscribeSensor(oilTempSensor, engineConfiguration->oilTempSensor.adcChannel);
	AdcSubscription::UnsubscribeSensor(fuelTempSensor, engineConfiguration->fuelTempSensor.adcChannel);
	AdcSubscription::UnsubscribeSensor(ambientTempSensor, engineConfiguration->ambientTempSensor.adcChannel);
	AdcSubscription::UnsubscribeSensor(
			compressorDischargeTemp, engineConfiguration->compressorDischargeTemperature.adcChannel);
	AdcSubscription::UnsubscribeSensor(aux1, engineConfiguration->auxTempSensor1.adcChannel);
	AdcSubscription::UnsubscribeSensor(aux2, engineConfiguration->auxTempSensor2.adcChannel);
}
