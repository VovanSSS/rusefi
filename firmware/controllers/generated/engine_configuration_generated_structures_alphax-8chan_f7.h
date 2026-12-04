// this section was generated automatically by rusEFI tool config_definition-all.jar based on (unknown script) integration/rusefi_config.txt
// by class com.rusefi.output.CHeaderConsumer
// begin
#pragma once
#include "rusefi_types.h"
// start of stft_cell_cfg_s
struct stft_cell_cfg_s {
	/**
	 * Maximum % that the short term fuel trim can add
	 * units: %
	 * offset 0
	 */
	scaled_channel<uint8_t, 10, 1> maxAdd;
	/**
	 * Maximum % that the short term fuel trim can remove
	 * units: %
	 * offset 1
	 */
	scaled_channel<uint8_t, 10, 1> maxRemove;
	/**
	 * Commonly referred as Integral gain.
	 * Time constant for correction while in this cell: this sets responsiveness of the closed loop correction. A value of 5.0 means it will try to make most of the correction within 5 seconds, and a value of 1.0 will try to correct within 1 second.
	 * Lower values makes the correction more sensitive, higher values slow the correction down.
	 * units: sec
	 * offset 2
	 */
	scaled_channel<uint16_t, 10, 1> timeConstant;
};
static_assert(sizeof(stft_cell_cfg_s) == 4);

// start of stft_s
struct stft_s {
	/**
	 * Below this RPM, the idle region is active, idle+300 would be a good value
	 * units: RPM
	 * offset 0
	 */
	scaled_channel<uint8_t, 1, 50> maxIdleRegionRpm;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1
	 */
	uint8_t alignmentFill_at_1[1] = {};
	/**
	 * Below this engine load, the overrun region is active
	 * When tuning by MAP the units are kPa/psi, e.g. 30 would mean 30kPa. When tuning TPS, 30 would be 30%
	 * units: load
	 * offset 2
	 */
	uint16_t maxOverrunLoad;
	/**
	 * Above this engine load, the power region is active
	 * When tuning by MAP the units are kPa/psi
	 * units: load
	 * offset 4
	 */
	uint16_t minPowerLoad;
	/**
	 * When close to correct AFR, pause correction. This can improve stability by not changing the adjustment if the error is extremely small, but is not required.
	 * units: %
	 * offset 6
	 */
	scaled_channel<uint8_t, 10, 1> deadband;
	/**
	 * Minimum coolant temperature before closed loop operation is allowed.
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 7
	 */
	int8_t minClt;
	/**
	 * Below this AFR, correction is paused
	 * units: afr
	 * offset 8
	 */
	scaled_channel<uint8_t, 10, 1> minAfr;
	/**
	 * Above this AFR, correction is paused
	 * units: afr
	 * offset 9
	 */
	scaled_channel<uint8_t, 10, 1> maxAfr;
	/**
	 * Time after startup before closed loop operation is allowed.
	 * units: seconds
	 * offset 10
	 */
	uint8_t startupDelay;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 11
	 */
	uint8_t alignmentFill_at_11[1] = {};
	/**
	 * offset 12
	 */
	stft_cell_cfg_s cellCfgs[STFT_CELL_COUNT] = {};
};
static_assert(sizeof(stft_s) == 28);

// start of ltft_s
struct ltft_s {
	/**
	 * Enables lambda sensor long term fuel corrections data gathering into LTFT trim tables
	offset 0 bit 0 */
	bool enabled : 1 {};
	/**
	 * Apply LTFT trims into fuel calculation on top of VE table.
	 * We do not adjust VE table automatically, please click 'Apply to VE' if you want to adjust your VE tables and reset trims.
	offset 0 bit 1 */
	bool correctionEnabled : 1 {};
	/**
	offset 0 bit 2 */
	bool unusedBit_2_2 : 1 {};
	/**
	offset 0 bit 3 */
	bool unusedBit_2_3 : 1 {};
	/**
	offset 0 bit 4 */
	bool unusedBit_2_4 : 1 {};
	/**
	offset 0 bit 5 */
	bool unusedBit_2_5 : 1 {};
	/**
	offset 0 bit 6 */
	bool unusedBit_2_6 : 1 {};
	/**
	offset 0 bit 7 */
	bool unusedBit_2_7 : 1 {};
	/**
	offset 0 bit 8 */
	bool unusedBit_2_8 : 1 {};
	/**
	offset 0 bit 9 */
	bool unusedBit_2_9 : 1 {};
	/**
	offset 0 bit 10 */
	bool unusedBit_2_10 : 1 {};
	/**
	offset 0 bit 11 */
	bool unusedBit_2_11 : 1 {};
	/**
	offset 0 bit 12 */
	bool unusedBit_2_12 : 1 {};
	/**
	offset 0 bit 13 */
	bool unusedBit_2_13 : 1 {};
	/**
	offset 0 bit 14 */
	bool unusedBit_2_14 : 1 {};
	/**
	offset 0 bit 15 */
	bool unusedBit_2_15 : 1 {};
	/**
	offset 0 bit 16 */
	bool unusedBit_2_16 : 1 {};
	/**
	offset 0 bit 17 */
	bool unusedBit_2_17 : 1 {};
	/**
	offset 0 bit 18 */
	bool unusedBit_2_18 : 1 {};
	/**
	offset 0 bit 19 */
	bool unusedBit_2_19 : 1 {};
	/**
	offset 0 bit 20 */
	bool unusedBit_2_20 : 1 {};
	/**
	offset 0 bit 21 */
	bool unusedBit_2_21 : 1 {};
	/**
	offset 0 bit 22 */
	bool unusedBit_2_22 : 1 {};
	/**
	offset 0 bit 23 */
	bool unusedBit_2_23 : 1 {};
	/**
	offset 0 bit 24 */
	bool unusedBit_2_24 : 1 {};
	/**
	offset 0 bit 25 */
	bool unusedBit_2_25 : 1 {};
	/**
	offset 0 bit 26 */
	bool unusedBit_2_26 : 1 {};
	/**
	offset 0 bit 27 */
	bool unusedBit_2_27 : 1 {};
	/**
	offset 0 bit 28 */
	bool unusedBit_2_28 : 1 {};
	/**
	offset 0 bit 29 */
	bool unusedBit_2_29 : 1 {};
	/**
	offset 0 bit 30 */
	bool unusedBit_2_30 : 1 {};
	/**
	offset 0 bit 31 */
	bool unusedBit_2_31 : 1 {};
	/**
	 * When close to correct AFR, pause correction. This can improve stability by not changing the adjustment if the error is extremely small, but is not required.
	 * units: %
	 * offset 4
	 */
	scaled_channel<uint8_t, 10, 1> deadband;
	/**
	 * Maximum % that the long term fuel trim can add
	 * units: %
	 * offset 5
	 */
	scaled_channel<uint8_t, 10, 1> maxAdd;
	/**
	 * Maximum % that the long term fuel trim can remove
	 * units: %
	 * offset 6
	 */
	scaled_channel<uint8_t, 10, 1> maxRemove;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 7
	 */
	uint8_t alignmentFill_at_7[1] = {};
	/**
	 * Commonly referred as Integral gain.
	 * Time constant for correction while in this cell: this sets responsiveness of the closed loop correction. A value of 30.0 means it will try to make most of the correction within 30 seconds, and a value of 300.0 will try to correct within 5 minutes.
	 * Lower values makes the correction more sensitive, higher values slow the correction down.
	 * units: sec
	 * offset 8
	 */
	scaled_channel<uint16_t, 10, 1> timeConstant[STFT_CELL_COUNT] = {};
};
static_assert(sizeof(ltft_s) == 16);

// start of pid_s
struct pid_s {
	/**
	 * offset 0
	 */
	float pFactor;
	/**
	 * offset 4
	 */
	float iFactor;
	/**
	 * offset 8
	 */
	float dFactor;
	/**
	 * Linear addition to PID logic
	 * Also known as feedforward.
	 * offset 12
	 */
	int16_t offset;
	/**
	 * PID dTime
	 * units: ms
	 * offset 14
	 */
	int16_t periodMs;
	/**
	 * Output Min Duty Cycle
	 * offset 16
	 */
	int16_t minValue;
	/**
	 * Output Max Duty Cycle
	 * offset 18
	 */
	int16_t maxValue;
};
static_assert(sizeof(pid_s) == 20);

// start of MsIoBox_config_s
struct MsIoBox_config_s {
	/**
	 * offset 0
	 */
	MsIoBoxId id;
	/**
	 * offset 1
	 */
	MsIoBoxVss vss;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2
	 */
	uint8_t alignmentFill_at_2[2] = {};
};
static_assert(sizeof(MsIoBox_config_s) == 4);

// start of cranking_parameters_s
struct cranking_parameters_s {
	/**
	 * This sets the RPM limit below which the ECU will use cranking fuel and ignition logic, typically this is around 350-450rpm.
	 * units: RPM
	 * offset 0
	 */
	int16_t rpm;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2
	 */
	uint8_t alignmentFill_at_2[2] = {};
};
static_assert(sizeof(cranking_parameters_s) == 4);

// start of gppwm_channel
struct gppwm_channel {
	/**
	 * Select a pin to use for PWM or on-off output.
	 * offset 0
	 */
	output_pin_e pin;
	/**
	 * If an error (with a sensor, etc) is detected, this value is used instead of reading from the table.
	 * This should be a safe value for whatever hardware is connected to prevent damage.
	 * units: %
	 * offset 2
	 */
	uint8_t dutyIfError;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3
	 */
	uint8_t alignmentFill_at_3[1] = {};
	/**
	 * Select a frequency to run PWM at.
	 * Set this to 0hz to enable on-off mode.
	 * units: hz
	 * offset 4
	 */
	uint16_t pwmFrequency;
	/**
	 * Hysteresis: in on-off mode, turn the output on when the table value is above this duty.
	 * units: %
	 * offset 6
	 */
	uint8_t onAboveDuty;
	/**
	 * Hysteresis: in on-off mode, turn the output off when the table value is below this duty.
	 * units: %
	 * offset 7
	 */
	uint8_t offBelowDuty;
	/**
	 * Selects the Y axis to use for the table.
	 * offset 8
	 */
	gppwm_channel_e loadAxis;
	/**
	 * Selects the X axis to use for the table.
	 * offset 9
	 */
	gppwm_channel_e rpmAxis;
	/**
	 * offset 10
	 */
	scaled_channel<int16_t, 2, 1> loadBins[GPPWM_LOAD_COUNT] = {};
	/**
	 * offset 26
	 */
	int16_t rpmBins[GPPWM_RPM_COUNT] = {};
	/**
	 * units: duty
	 * offset 42
	 */
	scaled_channel<uint8_t, 2, 1> table[GPPWM_LOAD_COUNT][GPPWM_RPM_COUNT] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 106
	 */
	uint8_t alignmentFill_at_106[2] = {};
};
static_assert(sizeof(gppwm_channel) == 108);

// start of air_pressure_sensor_config_s
struct air_pressure_sensor_config_s {
	/**
	 * kPa/psi value at low volts
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 0
	 */
	float lowValue;
	/**
	 * kPa/psi value at high volts
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 4
	 */
	float highValue;
	/**
	 * offset 8
	 */
	air_pressure_sensor_type_e type;
	/**
	 * offset 9
	 */
	adc_channel_e hwChannel;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 10
	 */
	uint8_t alignmentFill_at_10[2] = {};
};
static_assert(sizeof(air_pressure_sensor_config_s) == 12);

// start of MAP_sensor_config_s
struct MAP_sensor_config_s {
	/**
	 * offset 0
	 */
	float samplingAngleBins[MAP_ANGLE_SIZE] = {};
	/**
	 * MAP averaging sampling start crank degree angle
	 * units: deg
	 * offset 32
	 */
	float samplingAngle[MAP_ANGLE_SIZE] = {};
	/**
	 * offset 64
	 */
	float samplingWindowBins[MAP_WINDOW_SIZE] = {};
	/**
	 * MAP averaging angle crank degree duration
	 * units: deg
	 * offset 96
	 */
	float samplingWindow[MAP_WINDOW_SIZE] = {};
	/**
	 * offset 128
	 */
	air_pressure_sensor_config_s sensor;
};
static_assert(sizeof(MAP_sensor_config_s) == 140);

/**
 * @brief Thermistor known values

*/
// start of thermistor_conf_s
struct thermistor_conf_s {
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 0
	 */
	float tempC_1;
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 4
	 */
	float tempC_2;
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 8
	 */
	float tempC_3;
	/**
	 * units: Ohm
	 * offset 12
	 */
	float resistance_1;
	/**
	 * units: Ohm
	 * offset 16
	 */
	float resistance_2;
	/**
	 * units: Ohm
	 * offset 20
	 */
	float resistance_3;
	/**
	 * Pull-up resistor value on your board
	 * units: Ohm
	 * offset 24
	 */
	float bias_resistor;
};
static_assert(sizeof(thermistor_conf_s) == 28);

// start of linear_sensor_s
struct linear_sensor_s {
	/**
	 * offset 0
	 */
	adc_channel_e hwChannel;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1
	 */
	uint8_t alignmentFill_at_1[3] = {};
	/**
	 * units: volts
	 * offset 4
	 */
	float v1;
	/**
	 * offset 8
	 */
	float value1;
	/**
	 * units: volts
	 * offset 12
	 */
	float v2;
	/**
	 * offset 16
	 */
	float value2;
};
static_assert(sizeof(linear_sensor_s) == 20);

// start of ThermistorConf
struct ThermistorConf {
	/**
	 * offset 0
	 */
	thermistor_conf_s config;
	/**
	 * offset 28
	 */
	adc_channel_e adcChannel;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 29
	 */
	uint8_t alignmentFill_at_29[3] = {};
};
static_assert(sizeof(ThermistorConf) == 32);

// start of injector_s
struct injector_s {
	/**
	 * This is your injector flow at the fuel pressure used in the vehicle
	 * See units setting below
	 * offset 0
	 */
	float flow;
	/**
	 * units: volts
	 * offset 4
	 */
	scaled_channel<int16_t, 100, 1> battLagCorrBattBins[VBAT_INJECTOR_CURVE_SIZE] = {};
	/**
	 * Injector correction pressure
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 20
	 */
	scaled_channel<uint32_t, 10, 1> battLagCorrPressBins[VBAT_INJECTOR_CURVE_PRESSURE_SIZE] = {};
	/**
	 * ms delay between injector open and close dead times
	 * units: ms
	 * offset 36
	 */
	scaled_channel<int16_t, 100, 1> battLagCorrTable[VBAT_INJECTOR_CURVE_PRESSURE_SIZE][VBAT_INJECTOR_CURVE_SIZE] = {};
};
static_assert(sizeof(injector_s) == 100);

// start of trigger_config_s
struct trigger_config_s {
	/**
	 * https://wiki.rusefi.com/All-Supported-Triggers
	 * offset 0
	 */
	trigger_type_e type;
	/**
	 * units: number
	 * offset 4
	 */
	int customTotalToothCount;
	/**
	 * units: number
	 * offset 8
	 */
	int customSkippedToothCount;
};
static_assert(sizeof(trigger_config_s) == 12);

// start of afr_sensor_s
struct afr_sensor_s {
	/**
	 * offset 0
	 */
	adc_channel_e hwChannel;
	/**
	 * offset 1
	 */
	adc_channel_e hwChannel2;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2
	 */
	uint8_t alignmentFill_at_2[2] = {};
	/**
	 * units: volts
	 * offset 4
	 */
	float v1;
	/**
	 * units: AFR
	 * offset 8
	 */
	float value1;
	/**
	 * units: volts
	 * offset 12
	 */
	float v2;
	/**
	 * units: AFR
	 * offset 16
	 */
	float value2;
};
static_assert(sizeof(afr_sensor_s) == 20);

// start of idle_hardware_s
struct idle_hardware_s {
	/**
	 * units: Hz
	 * offset 0
	 */
	int solenoidFrequency;
	/**
	 * offset 4
	 */
	output_pin_e solenoidPin;
	/**
	 * offset 6
	 */
	Gpio stepperDirectionPin;
	/**
	 * offset 8
	 */
	Gpio stepperStepPin;
	/**
	 * offset 10
	 */
	pin_output_mode_e solenoidPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 11
	 */
	uint8_t alignmentFill_at_11[1] = {};
};
static_assert(sizeof(idle_hardware_s) == 12);

// start of dc_io
struct dc_io {
	/**
	 * offset 0
	 */
	Gpio directionPin1;
	/**
	 * offset 2
	 */
	Gpio directionPin2;
	/**
	 * Acts as EN pin in two-wire mode
	 * offset 4
	 */
	Gpio controlPin;
	/**
	 * offset 6
	 */
	Gpio disablePin;
};
static_assert(sizeof(dc_io) == 8);

// start of vr_threshold_s
struct vr_threshold_s {
	/**
	 * units: rpm
	 * offset 0
	 */
	scaled_channel<uint8_t, 1, 50> rpmBins[6] = {};
	/**
	 * units: volts
	 * offset 6
	 */
	scaled_channel<uint8_t, 100, 1> values[6] = {};
	/**
	 * offset 12
	 */
	Gpio pin;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 14
	 */
	uint8_t alignmentFill_at_14[2] = {};
};
static_assert(sizeof(vr_threshold_s) == 16);

// start of wbo_s
struct wbo_s {
	/**
	 * offset 0
	 */
	can_wbo_type_e type;
	/**
	 * offset 1
	 */
	can_wbo_re_id_e reId;
	/**
	 * offset 2
	 */
	can_wbo_aem_id_e aemId;
	/**
	 * offset 3
	 */
	can_wbo_re_hwidx_e reHwidx;
	/**
	offset 4 bit 0 */
	bool enableRemap : 1 {};
	/**
	offset 4 bit 1 */
	bool unusedBit_5_1 : 1 {};
	/**
	offset 4 bit 2 */
	bool unusedBit_5_2 : 1 {};
	/**
	offset 4 bit 3 */
	bool unusedBit_5_3 : 1 {};
	/**
	offset 4 bit 4 */
	bool unusedBit_5_4 : 1 {};
	/**
	offset 4 bit 5 */
	bool unusedBit_5_5 : 1 {};
	/**
	offset 4 bit 6 */
	bool unusedBit_5_6 : 1 {};
	/**
	offset 4 bit 7 */
	bool unusedBit_5_7 : 1 {};
	/**
	offset 4 bit 8 */
	bool unusedBit_5_8 : 1 {};
	/**
	offset 4 bit 9 */
	bool unusedBit_5_9 : 1 {};
	/**
	offset 4 bit 10 */
	bool unusedBit_5_10 : 1 {};
	/**
	offset 4 bit 11 */
	bool unusedBit_5_11 : 1 {};
	/**
	offset 4 bit 12 */
	bool unusedBit_5_12 : 1 {};
	/**
	offset 4 bit 13 */
	bool unusedBit_5_13 : 1 {};
	/**
	offset 4 bit 14 */
	bool unusedBit_5_14 : 1 {};
	/**
	offset 4 bit 15 */
	bool unusedBit_5_15 : 1 {};
	/**
	offset 4 bit 16 */
	bool unusedBit_5_16 : 1 {};
	/**
	offset 4 bit 17 */
	bool unusedBit_5_17 : 1 {};
	/**
	offset 4 bit 18 */
	bool unusedBit_5_18 : 1 {};
	/**
	offset 4 bit 19 */
	bool unusedBit_5_19 : 1 {};
	/**
	offset 4 bit 20 */
	bool unusedBit_5_20 : 1 {};
	/**
	offset 4 bit 21 */
	bool unusedBit_5_21 : 1 {};
	/**
	offset 4 bit 22 */
	bool unusedBit_5_22 : 1 {};
	/**
	offset 4 bit 23 */
	bool unusedBit_5_23 : 1 {};
	/**
	offset 4 bit 24 */
	bool unusedBit_5_24 : 1 {};
	/**
	offset 4 bit 25 */
	bool unusedBit_5_25 : 1 {};
	/**
	offset 4 bit 26 */
	bool unusedBit_5_26 : 1 {};
	/**
	offset 4 bit 27 */
	bool unusedBit_5_27 : 1 {};
	/**
	offset 4 bit 28 */
	bool unusedBit_5_28 : 1 {};
	/**
	offset 4 bit 29 */
	bool unusedBit_5_29 : 1 {};
	/**
	offset 4 bit 30 */
	bool unusedBit_5_30 : 1 {};
	/**
	offset 4 bit 31 */
	bool unusedBit_5_31 : 1 {};
};
static_assert(sizeof(wbo_s) == 8);

// start of vvl_s
struct vvl_s {
	/**
	 * units: %
	 * offset 0
	 */
	int8_t fuelAdderPercent;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1
	 */
	uint8_t alignmentFill_at_1[3] = {};
	/**
	 * Retard timing to remove from actual final timing (after all corrections) due to additional air.
	 * units: deg
	 * offset 4
	 */
	float ignitionRetard;
	/**
	 * offset 8
	 */
	int minimumTps;
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 12
	 */
	int16_t minimumClt;
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 14
	 */
	int16_t maximumMap;
	/**
	 * units: afr
	 * offset 16
	 */
	scaled_channel<uint8_t, 10, 1> maximumAfr;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 17
	 */
	uint8_t alignmentFill_at_17[1] = {};
	/**
	 * units: rpm
	 * offset 18
	 */
	uint16_t activationRpm;
	/**
	 * units: rpm
	 * offset 20
	 */
	uint16_t deactivationRpm;
	/**
	 * units: rpm
	 * offset 22
	 */
	uint16_t deactivationRpmWindow;
};
static_assert(sizeof(vvl_s) == 24);

// start of rotational_idle_accumulator_s
struct rotational_idle_accumulator_s {
	/**
	 * Accumulator adder
	 * offset 0
	 */
	uint8_t acc_adder;
	/**
	 * Max value for the rotational idle accumulator to skip
	 * offset 1
	 */
	uint8_t acc_max;
	/**
	 * Rotational pattern shift
	 * offset 2
	 */
	uint8_t acc_offset;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3
	 */
	uint8_t alignmentFill_at_3[1] = {};
};
static_assert(sizeof(rotational_idle_accumulator_s) == 4);

// start of rotational_idle_s
struct rotational_idle_s {
	/**
	 * rotational idle enable feature
	offset 0 bit 0 */
	bool enabled : 1 {};
	/**
	offset 0 bit 1 */
	bool unusedBit_1_1 : 1 {};
	/**
	offset 0 bit 2 */
	bool unusedBit_1_2 : 1 {};
	/**
	offset 0 bit 3 */
	bool unusedBit_1_3 : 1 {};
	/**
	offset 0 bit 4 */
	bool unusedBit_1_4 : 1 {};
	/**
	offset 0 bit 5 */
	bool unusedBit_1_5 : 1 {};
	/**
	offset 0 bit 6 */
	bool unusedBit_1_6 : 1 {};
	/**
	offset 0 bit 7 */
	bool unusedBit_1_7 : 1 {};
	/**
	offset 0 bit 8 */
	bool unusedBit_1_8 : 1 {};
	/**
	offset 0 bit 9 */
	bool unusedBit_1_9 : 1 {};
	/**
	offset 0 bit 10 */
	bool unusedBit_1_10 : 1 {};
	/**
	offset 0 bit 11 */
	bool unusedBit_1_11 : 1 {};
	/**
	offset 0 bit 12 */
	bool unusedBit_1_12 : 1 {};
	/**
	offset 0 bit 13 */
	bool unusedBit_1_13 : 1 {};
	/**
	offset 0 bit 14 */
	bool unusedBit_1_14 : 1 {};
	/**
	offset 0 bit 15 */
	bool unusedBit_1_15 : 1 {};
	/**
	offset 0 bit 16 */
	bool unusedBit_1_16 : 1 {};
	/**
	offset 0 bit 17 */
	bool unusedBit_1_17 : 1 {};
	/**
	offset 0 bit 18 */
	bool unusedBit_1_18 : 1 {};
	/**
	offset 0 bit 19 */
	bool unusedBit_1_19 : 1 {};
	/**
	offset 0 bit 20 */
	bool unusedBit_1_20 : 1 {};
	/**
	offset 0 bit 21 */
	bool unusedBit_1_21 : 1 {};
	/**
	offset 0 bit 22 */
	bool unusedBit_1_22 : 1 {};
	/**
	offset 0 bit 23 */
	bool unusedBit_1_23 : 1 {};
	/**
	offset 0 bit 24 */
	bool unusedBit_1_24 : 1 {};
	/**
	offset 0 bit 25 */
	bool unusedBit_1_25 : 1 {};
	/**
	offset 0 bit 26 */
	bool unusedBit_1_26 : 1 {};
	/**
	offset 0 bit 27 */
	bool unusedBit_1_27 : 1 {};
	/**
	offset 0 bit 28 */
	bool unusedBit_1_28 : 1 {};
	/**
	offset 0 bit 29 */
	bool unusedBit_1_29 : 1 {};
	/**
	offset 0 bit 30 */
	bool unusedBit_1_30 : 1 {};
	/**
	offset 0 bit 31 */
	bool unusedBit_1_31 : 1 {};
	/**
	 * rotational idle cut mode
	 * offset 4
	 */
	RotationalCutMode cut_mode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 5
	 */
	uint8_t alignmentFill_at_5[3] = {};
	/**
	 * Automatic engagement of rotational idle
	offset 8 bit 0 */
	bool auto_engage : 1 {};
	/**
	offset 8 bit 1 */
	bool unusedBit_35_1 : 1 {};
	/**
	offset 8 bit 2 */
	bool unusedBit_35_2 : 1 {};
	/**
	offset 8 bit 3 */
	bool unusedBit_35_3 : 1 {};
	/**
	offset 8 bit 4 */
	bool unusedBit_35_4 : 1 {};
	/**
	offset 8 bit 5 */
	bool unusedBit_35_5 : 1 {};
	/**
	offset 8 bit 6 */
	bool unusedBit_35_6 : 1 {};
	/**
	offset 8 bit 7 */
	bool unusedBit_35_7 : 1 {};
	/**
	offset 8 bit 8 */
	bool unusedBit_35_8 : 1 {};
	/**
	offset 8 bit 9 */
	bool unusedBit_35_9 : 1 {};
	/**
	offset 8 bit 10 */
	bool unusedBit_35_10 : 1 {};
	/**
	offset 8 bit 11 */
	bool unusedBit_35_11 : 1 {};
	/**
	offset 8 bit 12 */
	bool unusedBit_35_12 : 1 {};
	/**
	offset 8 bit 13 */
	bool unusedBit_35_13 : 1 {};
	/**
	offset 8 bit 14 */
	bool unusedBit_35_14 : 1 {};
	/**
	offset 8 bit 15 */
	bool unusedBit_35_15 : 1 {};
	/**
	offset 8 bit 16 */
	bool unusedBit_35_16 : 1 {};
	/**
	offset 8 bit 17 */
	bool unusedBit_35_17 : 1 {};
	/**
	offset 8 bit 18 */
	bool unusedBit_35_18 : 1 {};
	/**
	offset 8 bit 19 */
	bool unusedBit_35_19 : 1 {};
	/**
	offset 8 bit 20 */
	bool unusedBit_35_20 : 1 {};
	/**
	offset 8 bit 21 */
	bool unusedBit_35_21 : 1 {};
	/**
	offset 8 bit 22 */
	bool unusedBit_35_22 : 1 {};
	/**
	offset 8 bit 23 */
	bool unusedBit_35_23 : 1 {};
	/**
	offset 8 bit 24 */
	bool unusedBit_35_24 : 1 {};
	/**
	offset 8 bit 25 */
	bool unusedBit_35_25 : 1 {};
	/**
	offset 8 bit 26 */
	bool unusedBit_35_26 : 1 {};
	/**
	offset 8 bit 27 */
	bool unusedBit_35_27 : 1 {};
	/**
	offset 8 bit 28 */
	bool unusedBit_35_28 : 1 {};
	/**
	offset 8 bit 29 */
	bool unusedBit_35_29 : 1 {};
	/**
	offset 8 bit 30 */
	bool unusedBit_35_30 : 1 {};
	/**
	offset 8 bit 31 */
	bool unusedBit_35_31 : 1 {};
	/**
	 * Engage rotational idle under this Driver Intent.
	 * units: %TPS
	 * offset 12
	 */
	uint8_t max_tps;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 13
	 */
	uint8_t alignmentFill_at_13[3] = {};
	/**
	 * Rotational Idle Auto engage CLT
	offset 16 bit 0 */
	bool auto_engage_clt_enable : 1 {};
	/**
	offset 16 bit 1 */
	bool unusedBit_69_1 : 1 {};
	/**
	offset 16 bit 2 */
	bool unusedBit_69_2 : 1 {};
	/**
	offset 16 bit 3 */
	bool unusedBit_69_3 : 1 {};
	/**
	offset 16 bit 4 */
	bool unusedBit_69_4 : 1 {};
	/**
	offset 16 bit 5 */
	bool unusedBit_69_5 : 1 {};
	/**
	offset 16 bit 6 */
	bool unusedBit_69_6 : 1 {};
	/**
	offset 16 bit 7 */
	bool unusedBit_69_7 : 1 {};
	/**
	offset 16 bit 8 */
	bool unusedBit_69_8 : 1 {};
	/**
	offset 16 bit 9 */
	bool unusedBit_69_9 : 1 {};
	/**
	offset 16 bit 10 */
	bool unusedBit_69_10 : 1 {};
	/**
	offset 16 bit 11 */
	bool unusedBit_69_11 : 1 {};
	/**
	offset 16 bit 12 */
	bool unusedBit_69_12 : 1 {};
	/**
	offset 16 bit 13 */
	bool unusedBit_69_13 : 1 {};
	/**
	offset 16 bit 14 */
	bool unusedBit_69_14 : 1 {};
	/**
	offset 16 bit 15 */
	bool unusedBit_69_15 : 1 {};
	/**
	offset 16 bit 16 */
	bool unusedBit_69_16 : 1 {};
	/**
	offset 16 bit 17 */
	bool unusedBit_69_17 : 1 {};
	/**
	offset 16 bit 18 */
	bool unusedBit_69_18 : 1 {};
	/**
	offset 16 bit 19 */
	bool unusedBit_69_19 : 1 {};
	/**
	offset 16 bit 20 */
	bool unusedBit_69_20 : 1 {};
	/**
	offset 16 bit 21 */
	bool unusedBit_69_21 : 1 {};
	/**
	offset 16 bit 22 */
	bool unusedBit_69_22 : 1 {};
	/**
	offset 16 bit 23 */
	bool unusedBit_69_23 : 1 {};
	/**
	offset 16 bit 24 */
	bool unusedBit_69_24 : 1 {};
	/**
	offset 16 bit 25 */
	bool unusedBit_69_25 : 1 {};
	/**
	offset 16 bit 26 */
	bool unusedBit_69_26 : 1 {};
	/**
	offset 16 bit 27 */
	bool unusedBit_69_27 : 1 {};
	/**
	offset 16 bit 28 */
	bool unusedBit_69_28 : 1 {};
	/**
	offset 16 bit 29 */
	bool unusedBit_69_29 : 1 {};
	/**
	offset 16 bit 30 */
	bool unusedBit_69_30 : 1 {};
	/**
	offset 16 bit 31 */
	bool unusedBit_69_31 : 1 {};
	/**
	 * Rotational Idle Auto engage CLT.
	 * units: C
	 * offset 20
	 */
	int8_t auto_engage_clt;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 21
	 */
	uint8_t alignmentFill_at_21[3] = {};
	/**
	 * Rotational Idle accumulators
	 * offset 24
	 */
	rotational_idle_accumulator_s accumulators[3] = {};
};
static_assert(sizeof(rotational_idle_s) == 36);

// start of i2c_config_s
struct i2c_config_s {
	/**
	offset 0 bit 0 */
	bool enabled : 1 {};
	/**
	offset 0 bit 1 */
	bool unusedBit_1_1 : 1 {};
	/**
	offset 0 bit 2 */
	bool unusedBit_1_2 : 1 {};
	/**
	offset 0 bit 3 */
	bool unusedBit_1_3 : 1 {};
	/**
	offset 0 bit 4 */
	bool unusedBit_1_4 : 1 {};
	/**
	offset 0 bit 5 */
	bool unusedBit_1_5 : 1 {};
	/**
	offset 0 bit 6 */
	bool unusedBit_1_6 : 1 {};
	/**
	offset 0 bit 7 */
	bool unusedBit_1_7 : 1 {};
	/**
	offset 0 bit 8 */
	bool unusedBit_1_8 : 1 {};
	/**
	offset 0 bit 9 */
	bool unusedBit_1_9 : 1 {};
	/**
	offset 0 bit 10 */
	bool unusedBit_1_10 : 1 {};
	/**
	offset 0 bit 11 */
	bool unusedBit_1_11 : 1 {};
	/**
	offset 0 bit 12 */
	bool unusedBit_1_12 : 1 {};
	/**
	offset 0 bit 13 */
	bool unusedBit_1_13 : 1 {};
	/**
	offset 0 bit 14 */
	bool unusedBit_1_14 : 1 {};
	/**
	offset 0 bit 15 */
	bool unusedBit_1_15 : 1 {};
	/**
	offset 0 bit 16 */
	bool unusedBit_1_16 : 1 {};
	/**
	offset 0 bit 17 */
	bool unusedBit_1_17 : 1 {};
	/**
	offset 0 bit 18 */
	bool unusedBit_1_18 : 1 {};
	/**
	offset 0 bit 19 */
	bool unusedBit_1_19 : 1 {};
	/**
	offset 0 bit 20 */
	bool unusedBit_1_20 : 1 {};
	/**
	offset 0 bit 21 */
	bool unusedBit_1_21 : 1 {};
	/**
	offset 0 bit 22 */
	bool unusedBit_1_22 : 1 {};
	/**
	offset 0 bit 23 */
	bool unusedBit_1_23 : 1 {};
	/**
	offset 0 bit 24 */
	bool unusedBit_1_24 : 1 {};
	/**
	offset 0 bit 25 */
	bool unusedBit_1_25 : 1 {};
	/**
	offset 0 bit 26 */
	bool unusedBit_1_26 : 1 {};
	/**
	offset 0 bit 27 */
	bool unusedBit_1_27 : 1 {};
	/**
	offset 0 bit 28 */
	bool unusedBit_1_28 : 1 {};
	/**
	offset 0 bit 29 */
	bool unusedBit_1_29 : 1 {};
	/**
	offset 0 bit 30 */
	bool unusedBit_1_30 : 1 {};
	/**
	offset 0 bit 31 */
	bool unusedBit_1_31 : 1 {};
	/**
	 * offset 4
	 */
	i2c_speed_e speed;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 5
	 */
	uint8_t alignmentFill_at_5[1] = {};
	/**
	 * offset 6
	 */
	Gpio sdaPin;
	/**
	 * offset 8
	 */
	Gpio sclPin;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 10
	 */
	uint8_t alignmentFill_at_10[2] = {};
};
static_assert(sizeof(i2c_config_s) == 12);

// start of pca9685_config_s
struct pca9685_config_s {
	/**
	 * Inverted outputs, if set active level will be 0
	offset 0 bit 0 */
	bool inverted : 1 {};
	/**
	 * Open Drain outputs
	offset 0 bit 1 */
	bool od : 1 {};
	/**
	offset 0 bit 2 */
	bool unusedBit_2_2 : 1 {};
	/**
	offset 0 bit 3 */
	bool unusedBit_2_3 : 1 {};
	/**
	offset 0 bit 4 */
	bool unusedBit_2_4 : 1 {};
	/**
	offset 0 bit 5 */
	bool unusedBit_2_5 : 1 {};
	/**
	offset 0 bit 6 */
	bool unusedBit_2_6 : 1 {};
	/**
	offset 0 bit 7 */
	bool unusedBit_2_7 : 1 {};
	/**
	offset 0 bit 8 */
	bool unusedBit_2_8 : 1 {};
	/**
	offset 0 bit 9 */
	bool unusedBit_2_9 : 1 {};
	/**
	offset 0 bit 10 */
	bool unusedBit_2_10 : 1 {};
	/**
	offset 0 bit 11 */
	bool unusedBit_2_11 : 1 {};
	/**
	offset 0 bit 12 */
	bool unusedBit_2_12 : 1 {};
	/**
	offset 0 bit 13 */
	bool unusedBit_2_13 : 1 {};
	/**
	offset 0 bit 14 */
	bool unusedBit_2_14 : 1 {};
	/**
	offset 0 bit 15 */
	bool unusedBit_2_15 : 1 {};
	/**
	offset 0 bit 16 */
	bool unusedBit_2_16 : 1 {};
	/**
	offset 0 bit 17 */
	bool unusedBit_2_17 : 1 {};
	/**
	offset 0 bit 18 */
	bool unusedBit_2_18 : 1 {};
	/**
	offset 0 bit 19 */
	bool unusedBit_2_19 : 1 {};
	/**
	offset 0 bit 20 */
	bool unusedBit_2_20 : 1 {};
	/**
	offset 0 bit 21 */
	bool unusedBit_2_21 : 1 {};
	/**
	offset 0 bit 22 */
	bool unusedBit_2_22 : 1 {};
	/**
	offset 0 bit 23 */
	bool unusedBit_2_23 : 1 {};
	/**
	offset 0 bit 24 */
	bool unusedBit_2_24 : 1 {};
	/**
	offset 0 bit 25 */
	bool unusedBit_2_25 : 1 {};
	/**
	offset 0 bit 26 */
	bool unusedBit_2_26 : 1 {};
	/**
	offset 0 bit 27 */
	bool unusedBit_2_27 : 1 {};
	/**
	offset 0 bit 28 */
	bool unusedBit_2_28 : 1 {};
	/**
	offset 0 bit 29 */
	bool unusedBit_2_29 : 1 {};
	/**
	offset 0 bit 30 */
	bool unusedBit_2_30 : 1 {};
	/**
	offset 0 bit 31 */
	bool unusedBit_2_31 : 1 {};
	/**
	 * offset 4
	 */
	i2c_bus_e i2c_bus;
	/**
	 * I2C address of chip (dec)
	 * offset 5
	 */
	uint8_t i2c_addr;
	/**
	 * PWM frequency (one for all outputs)
	 * units: Hz
	 * offset 6
	 */
	uint16_t pwm_freq;
};
static_assert(sizeof(pca9685_config_s) == 8);

// start of can_sniffer_channel_s
struct can_sniffer_channel_s {
	/**
	 * Sniffer listens to this CAN channel
	offset 0 bit 0 */
	bool read : 1 {};
	/**
	 * Sniffer also listen to what RusEFI ECU says
	offset 0 bit 1 */
	bool listenOurs : 1 {};
	/**
	 * Messages transmitted from PC will be also handled by RusEFI ECU like it received from CAN
	offset 0 bit 2 */
	bool handleInjected : 1 {};
	/**
	offset 0 bit 3 */
	bool unusedBit_3_3 : 1 {};
	/**
	offset 0 bit 4 */
	bool unusedBit_3_4 : 1 {};
	/**
	offset 0 bit 5 */
	bool unusedBit_3_5 : 1 {};
	/**
	offset 0 bit 6 */
	bool unusedBit_3_6 : 1 {};
	/**
	offset 0 bit 7 */
	bool unusedBit_3_7 : 1 {};
	/**
	offset 0 bit 8 */
	bool unusedBit_3_8 : 1 {};
	/**
	offset 0 bit 9 */
	bool unusedBit_3_9 : 1 {};
	/**
	offset 0 bit 10 */
	bool unusedBit_3_10 : 1 {};
	/**
	offset 0 bit 11 */
	bool unusedBit_3_11 : 1 {};
	/**
	offset 0 bit 12 */
	bool unusedBit_3_12 : 1 {};
	/**
	offset 0 bit 13 */
	bool unusedBit_3_13 : 1 {};
	/**
	offset 0 bit 14 */
	bool unusedBit_3_14 : 1 {};
	/**
	offset 0 bit 15 */
	bool unusedBit_3_15 : 1 {};
	/**
	offset 0 bit 16 */
	bool unusedBit_3_16 : 1 {};
	/**
	offset 0 bit 17 */
	bool unusedBit_3_17 : 1 {};
	/**
	offset 0 bit 18 */
	bool unusedBit_3_18 : 1 {};
	/**
	offset 0 bit 19 */
	bool unusedBit_3_19 : 1 {};
	/**
	offset 0 bit 20 */
	bool unusedBit_3_20 : 1 {};
	/**
	offset 0 bit 21 */
	bool unusedBit_3_21 : 1 {};
	/**
	offset 0 bit 22 */
	bool unusedBit_3_22 : 1 {};
	/**
	offset 0 bit 23 */
	bool unusedBit_3_23 : 1 {};
	/**
	offset 0 bit 24 */
	bool unusedBit_3_24 : 1 {};
	/**
	offset 0 bit 25 */
	bool unusedBit_3_25 : 1 {};
	/**
	offset 0 bit 26 */
	bool unusedBit_3_26 : 1 {};
	/**
	offset 0 bit 27 */
	bool unusedBit_3_27 : 1 {};
	/**
	offset 0 bit 28 */
	bool unusedBit_3_28 : 1 {};
	/**
	offset 0 bit 29 */
	bool unusedBit_3_29 : 1 {};
	/**
	offset 0 bit 30 */
	bool unusedBit_3_30 : 1 {};
	/**
	offset 0 bit 31 */
	bool unusedBit_3_31 : 1 {};
};
static_assert(sizeof(can_sniffer_channel_s) == 4);

// start of engine_configuration_s
struct engine_configuration_s {
	/**
	 * http://rusefi.com/wiki/index.php?title=Manual:Engine_Type
	 * offset 0
	 */
	engine_type_e engineType;
	/**
	 * offset 2
	 */
	uint16_t startButtonSuppressOnStartUpMs;
	/**
	 * The target engine speed (RPM) to maintain during launch.
	 * units: rpm
	 * offset 4
	 */
	uint16_t launchRpm;
	/**
	 * units: rpm
	 * offset 6
	 */
	uint16_t rpmHardLimit;
	/**
	 * Engine sniffer would be disabled above this rpm
	 * units: RPM
	 * offset 8
	 */
	uint16_t engineSnifferRpmThreshold;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 10
	 */
	uint8_t alignmentFill_at_10[2] = {};
	/**
	 * Enable LTIT (Long Term Idle Trim) learning
	offset 12 bit 0 */
	bool ltitEnabled : 1 {};
	/**
	offset 12 bit 1 */
	bool useMetricOnInterface : 1 {};
	/**
	offset 12 bit 2 */
	bool useLambdaOnInterface : 1 {};
	/**
	offset 12 bit 3 */
	bool unusedBit_9_3 : 1 {};
	/**
	offset 12 bit 4 */
	bool unusedBit_9_4 : 1 {};
	/**
	offset 12 bit 5 */
	bool unusedBit_9_5 : 1 {};
	/**
	offset 12 bit 6 */
	bool unusedBit_9_6 : 1 {};
	/**
	offset 12 bit 7 */
	bool unusedBit_9_7 : 1 {};
	/**
	offset 12 bit 8 */
	bool unusedBit_9_8 : 1 {};
	/**
	offset 12 bit 9 */
	bool unusedBit_9_9 : 1 {};
	/**
	offset 12 bit 10 */
	bool unusedBit_9_10 : 1 {};
	/**
	offset 12 bit 11 */
	bool unusedBit_9_11 : 1 {};
	/**
	offset 12 bit 12 */
	bool unusedBit_9_12 : 1 {};
	/**
	offset 12 bit 13 */
	bool unusedBit_9_13 : 1 {};
	/**
	offset 12 bit 14 */
	bool unusedBit_9_14 : 1 {};
	/**
	offset 12 bit 15 */
	bool unusedBit_9_15 : 1 {};
	/**
	offset 12 bit 16 */
	bool unusedBit_9_16 : 1 {};
	/**
	offset 12 bit 17 */
	bool unusedBit_9_17 : 1 {};
	/**
	offset 12 bit 18 */
	bool unusedBit_9_18 : 1 {};
	/**
	offset 12 bit 19 */
	bool unusedBit_9_19 : 1 {};
	/**
	offset 12 bit 20 */
	bool unusedBit_9_20 : 1 {};
	/**
	offset 12 bit 21 */
	bool unusedBit_9_21 : 1 {};
	/**
	offset 12 bit 22 */
	bool unusedBit_9_22 : 1 {};
	/**
	offset 12 bit 23 */
	bool unusedBit_9_23 : 1 {};
	/**
	offset 12 bit 24 */
	bool unusedBit_9_24 : 1 {};
	/**
	offset 12 bit 25 */
	bool unusedBit_9_25 : 1 {};
	/**
	offset 12 bit 26 */
	bool unusedBit_9_26 : 1 {};
	/**
	offset 12 bit 27 */
	bool unusedBit_9_27 : 1 {};
	/**
	offset 12 bit 28 */
	bool unusedBit_9_28 : 1 {};
	/**
	offset 12 bit 29 */
	bool unusedBit_9_29 : 1 {};
	/**
	offset 12 bit 30 */
	bool unusedBit_9_30 : 1 {};
	/**
	offset 12 bit 31 */
	bool unusedBit_9_31 : 1 {};
	/**
	 * Disable multispark above this engine speed.
	 * units: rpm
	 * offset 16
	 */
	scaled_channel<uint8_t, 1, 50> multisparkMaxRpm;
	/**
	 * Above this RPM, disable AC. Set to 0 to disable check.
	 * units: rpm
	 * offset 17
	 */
	scaled_channel<uint8_t, 1, 50> maxAcRpm;
	/**
	 * Above this TPS, disable AC. Set to 0 to disable check.
	 * units: %
	 * offset 18
	 */
	uint8_t maxAcTps;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 19
	 */
	uint8_t alignmentFill_at_19[1] = {};
	/**
	 * Above this CLT, disable AC to prevent overheating the engine. Set to 0 to disable check.
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 20
	 */
	int16_t maxAcClt;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 22
	 */
	uint8_t alignmentFill_at_22[2] = {};
	/**
	 * Just for reference really, not taken into account by any logic at this point
	 * units: CR
	 * offset 24
	 */
	float compressionRatio;
	/**
	 * Voltage when the idle valve is closed.
	 * You probably don't have one of these!
	 * units: mv
	 * offset 28
	 */
	uint16_t idlePositionMin;
	/**
	 * Voltage when the idle valve is open.
	 * You probably don't have one of these!
	 * 1 volt = 1000 units
	 * units: mv
	 * offset 30
	 */
	uint16_t idlePositionMax;
	/**
	 * EMA filter constant for LTIT (0-255)
	 * units: 0-255
	 * offset 32
	 */
	uint8_t ltitEmaAlpha;
	/**
	 * RPM range to consider stable idle
	 * units: rpm
	 * offset 33
	 */
	uint8_t ltitStableRpmThreshold;
	/**
	 * Minimum time of stable idle before learning
	 * units: s
	 * offset 34
	 */
	uint8_t ltitStableTime;
	/**
	 * LTIT learning rate
	 * units: %/s
	 * offset 35
	 */
	uint8_t ltitCorrectionRate;
	/**
	 * Delay after ignition ON before LTIT learning/application
	 * units: s
	 * offset 36
	 */
	uint8_t ltitIgnitionOnDelay;
	/**
	 * Delay after ignition OFF before LTIT save
	 * units: s
	 * offset 37
	 */
	uint8_t ltitIgnitionOffSaveDelay;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 38
	 */
	uint8_t alignmentFill_at_38[2] = {};
	/**
	 * Minimum LTIT multiplicative correction value
	 * units: %
	 * offset 40
	 */
	float ltitClampMin;
	/**
	 * Maximum LTIT multiplicative correction value
	 * units: %
	 * offset 44
	 */
	float ltitClampMax;
	/**
	 * LTIT table regional smoothing intensity (0=no smoothing)
	 * units: ratio
	 * offset 48
	 */
	scaled_channel<uint8_t, 100, 1> ltitSmoothingIntensity;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 49
	 */
	uint8_t alignmentFill_at_49[3] = {};
	/**
	 * Minimum threshold of PID integrator for LTIT correction
	 * units: %
	 * offset 52
	 */
	float ltitIntegratorThreshold;
	/**
	 * offset 56
	 */
	output_pin_e mainRelayPin;
	/**
	 * offset 58
	 */
	Gpio sdCardCsPin;
	/**
	 * offset 60
	 */
	Gpio canTxPin;
	/**
	 * offset 62
	 */
	Gpio canRxPin;
	/**
	 * Pin that activates the reduction/cut for shifting. Sometimes shared with the Launch Control pin
	 * offset 64
	 */
	switch_input_pin_e torqueReductionTriggerPin;
	/**
	 * Fuel enrichment adder percentage.
	 * units: %
	 * offset 66
	 */
	int8_t launchFuelAdderPercent;
	/**
	 * Time after which the throttle is considered jammed.
	 * units: sec
	 * offset 67
	 */
	scaled_channel<uint8_t, 50, 1> etbJamTimeout;
	/**
	 * offset 68
	 */
	output_pin_e tachOutputPin;
	/**
	 * offset 70
	 */
	pin_output_mode_e tachOutputPinMode;
	/**
	 * Additional idle % while A/C is active
	 * units: %
	 * offset 71
	 */
	uint8_t acIdleExtraOffset;
	/**
	 * This parameter sets the latest that the last multispark can occur after the main ignition event. For example, if the ignition timing is 30 degrees BTDC, and this parameter is set to 45, no multispark will ever be fired after 15 degrees ATDC.
	 * units: deg
	 * offset 72
	 */
	uint8_t multisparkMaxSparkingAngle;
	/**
	 * Configures the maximum number of extra sparks to fire (does not include main spark)
	 * units: count
	 * offset 73
	 */
	uint8_t multisparkMaxExtraSparkCount;
	/**
	 * units: RPM
	 * offset 74
	 */
	int16_t vvtControlMinRpm;
	/**
	 * offset 76
	 */
	injector_s injector;
	/**
	 * offset 176
	 */
	injector_s injectorSecondary;
	/**
	 * Does the vehicle have a turbo or supercharger?
	offset 276 bit 0 */
	bool isForcedInduction : 1 {};
	/**
	 * On some Ford and Toyota vehicles one of the throttle sensors is not linear on the full range, i.e. in the specific range of the positions we effectively have only one sensor.
	offset 276 bit 1 */
	bool useFordRedundantTps : 1 {};
	/**
	offset 276 bit 2 */
	bool enableKline : 1 {};
	/**
	offset 276 bit 3 */
	bool overrideTriggerGaps : 1 {};
	/**
	offset 276 bit 4 */
	bool unusedBit_enableFan1WithAc : 1 {};
	/**
	offset 276 bit 5 */
	bool unusedBit_enableFan2WithAc : 1 {};
	/**
	 * Enable secondary spark outputs that fire after the primary (rotaries, twin plug engines).
	offset 276 bit 6 */
	bool enableTrailingSparks : 1 {};
	/**
	 * TLE7209 and L6205 use two-wire mode. TLE9201 and VNH2SP30 do NOT use two wire mode.
	offset 276 bit 7 */
	bool etb_use_two_wires : 1 {};
	/**
	 * Subaru/BMW style where default valve position is somewhere in the middle. First solenoid opens it more while second can close it more than default position.
	offset 276 bit 8 */
	bool isDoubleSolenoidIdle : 1 {};
	/**
	offset 276 bit 9 */
	bool useEeprom : 1 {};
	/**
	 * Switch between Industrial and Cic PID implementation
	offset 276 bit 10 */
	bool useCicPidForIdle : 1 {};
	/**
	offset 276 bit 11 */
	bool useTLE8888_cranking_hack : 1 {};
	/**
	 * Kick-start cranking mode: below 800 RPM both coils are charged right at the trigger mark and fired a dwell-time later, normal spark scheduling is suppressed.
	offset 276 bit 12 */
	bool kickStartCranking : 1 {};
	/**
	 * This uses separate ignition timing and VE tables not only for idle conditions, also during the postcranking-to-idle taper transition (See also afterCrankingIACtaperDuration).
	offset 276 bit 13 */
	bool useSeparateIdleTablesForCrankingTaper : 1 {};
	/**
	offset 276 bit 14 */
	bool launchControlEnabled : 1 {};
	/**
	offset 276 bit 15 */
	bool antiLagEnabled : 1 {};
	/**
	 * For cranking either use the specified fixed base fuel mass, or use the normal running math (VE table). Note: in 'Fuel Map' (running math) mode the base mass already reflects the flex-adjusted stoich ratio, so the cranking flex multipliers act as ADDITIONAL enrichment on top of that - do not re-apply the full ethanol correction there.
	offset 276 bit 16 */
	bool useRunningMathForCranking : 1 {};
	/**
	 * Shall we display real life signal or just the part consumed by trigger decoder.
	 * Applies to both trigger and cam/vvt input.
	offset 276 bit 17 */
	bool displayLogicLevelsInEngineSniffer : 1 {};
	/**
	offset 276 bit 18 */
	bool useTLE8888_stepper : 1 {};
	/**
	offset 276 bit 19 */
	bool usescriptTableForCanSniffingFiltering : 1 {};
	/**
	 * Print incoming and outgoing first bus CAN messages in rusEFI console
	offset 276 bit 20 */
	bool verboseCan : 1 {};
	/**
	 * Experimental setting that will cause a misfire
	 * DO NOT ENABLE.
	offset 276 bit 21 */
	bool artificialTestMisfire : 1 {};
	/**
	 * On some Ford and Toyota vehicles one of the pedal sensors is not linear on the full range, i.e. in the specific range of the positions we effectively have only one sensor.
	offset 276 bit 22 */
	bool useFordRedundantPps : 1 {};
	/**
	offset 276 bit 23 */
	bool cltSensorPulldown : 1 {};
	/**
	offset 276 bit 24 */
	bool iatSensorPulldown : 1 {};
	/**
	offset 276 bit 25 */
	bool allowIdenticalPps : 1 {};
	/**
	offset 276 bit 26 */
	bool overrideVvtTriggerGaps : 1 {};
	/**
	 * If enabled - use onboard SPI Accelerometer, otherwise listen for CAN messages
	offset 276 bit 27 */
	bool useSpiImu : 1 {};
	/**
	offset 276 bit 28 */
	bool enableStagedInjection : 1 {};
	/**
	offset 276 bit 29 */
	bool useIdleAdvanceWhileCoasting : 1 {};
	/**
	offset 276 bit 30 */
	bool unusedBit_104_30 : 1 {};
	/**
	offset 276 bit 31 */
	bool unusedBit_104_31 : 1 {};
	/**
	 * Closed voltage for primary throttle position sensor
	 * offset 280
	 */
	tps_limit_t tpsMin;
	/**
	 * Fully opened voltage for primary throttle position sensor
	 * offset 282
	 */
	tps_limit_t tpsMax;
	/**
	 * TPS error detection: what throttle % is unrealistically low?
	 * Also used for accelerator pedal error detection if so equipped.
	 * units: %
	 * offset 284
	 */
	int16_t tpsErrorDetectionTooLow;
	/**
	 * TPS error detection: what throttle % is unrealistically high?
	 * Also used for accelerator pedal error detection if so equipped.
	 * units: %
	 * offset 286
	 */
	int16_t tpsErrorDetectionTooHigh;
	/**
	 * offset 288
	 */
	cranking_parameters_s cranking;
	/**
	 * Dwell duration while cranking
	 * units: ms
	 * offset 292
	 */
	float ignitionDwellForCrankingMs;
	/**
	 * Once engine speed passes this value, start reducing ETB angle.
	 * units: rpm
	 * offset 296
	 */
	uint16_t etbRevLimitStart;
	/**
	 * This far above 'Soft limiter start', fully close the throttle. At the bottom of the range, throttle control is normal. At the top of the range, the throttle is fully closed.
	 * units: rpm
	 * offset 298
	 */
	uint16_t etbRevLimitRange;
	/**
	 * @see isMapAveragingEnabled
	 * offset 300
	 */
	MAP_sensor_config_s map;
	/**
	 * todo: merge with channel settings, use full-scale Thermistor here!
	 * offset 440
	 */
	ThermistorConf clt;
	/**
	 * offset 472
	 */
	ThermistorConf iat;
	/**
	 * The target absolute ignition timing value (e.g., -10 means -10 degrees, not 10 degrees of retard relative to base timing).
	 * units: deg
	 * offset 504
	 */
	float launchTimingRetard;
	/**
	 * Maximum commanded airmass for the idle controller.
	 * units: mg
	 * offset 508
	 */
	scaled_channel<uint8_t, 1, 2> idleMaximumAirmass;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 509
	 */
	uint8_t alignmentFill_at_509[1] = {};
	/**
	 * iTerm min value
	 * offset 510
	 */
	int16_t alternator_iTermMin;
	/**
	 * iTerm max value
	 * offset 512
	 */
	int16_t alternator_iTermMax;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 514
	 */
	uint8_t alignmentFill_at_514[2] = {};
	/**
	 * @@DISPLACEMENT_TOOLTIP@@
	 * units: L
	 * offset 516
	 */
	float displacement;
	/**
	 * units: RPM
	 * offset 520
	 */
	uint16_t triggerSimulatorRpm;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 522
	 */
	uint8_t alignmentFill_at_522[2] = {};
	/**
	 * Number of cylinder the engine has.
	 * offset 524
	 */
	uint32_t cylindersCount;
	/**
	 * offset 528
	 */
	firing_order_e firingOrder;
	/**
	 * offset 529
	 */
	uint8_t justATempTest;
	/**
	 * Delta kPa/psi for MAP sync
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 530
	 */
	uint8_t mapSyncThreshold;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 531
	 */
	uint8_t alignmentFill_at_531[1] = {};
	/**
	 * @@CYLINDER_BORE_TOOLTIP@@
	 * units: mm
	 * offset 532
	 */
	float cylinderBore;
	/**
	 * Determines the method used for calculating fuel delivery. The following options are available:
	 * Uses intake manifold pressure (MAP) and intake air temperature (IAT) to calculate air density and fuel requirements. This is a common strategy, especially for naturally aspirated or turbocharged engines.
	 * Alpha-N: Uses throttle position as the primary load input for fuel calculation. This strategy is generally used in engines with individual throttle bodies or those that lack a reliable MAP signal.
	 * MAF Air Charge: Relies on a Mass Air Flow (MAF) sensor to measure the amount of air entering the engine directly, making it effective for engines equipped with a MAF sensor.
	 * Lua: Allows for custom fuel calculations using Lua scripting, enabling highly specific tuning applications where the other strategies don't apply.
	 * offset 536
	 */
	engine_load_mode_e fuelAlgorithm;
	/**
	 * units: %
	 * offset 537
	 */
	uint8_t ALSMaxTPS;
	/**
	 * This is the injection strategy during engine start. See Fuel/Injection settings for more detail. It is suggested to use "Simultaneous".
	 * offset 538
	 */
	injection_mode_e crankingInjectionMode;
	/**
	 * This is where the fuel injection type is defined: "Simultaneous" means all injectors will fire together at once. "Sequential" fires the injectors on a per cylinder basis, which requires individually wired injectors. "Batched" will fire the injectors in groups.
	 * offset 539
	 */
	injection_mode_e injectionMode;
	/**
	 * Minimum RPM to enable boost control. Use this to avoid solenoid noise at idle, and help spool in some cases.
	 * offset 540
	 */
	uint16_t boostControlMinRpm;
	/**
	 * Minimum TPS to enable boost control. Use this to avoid solenoid noise at idle, and help spool in some cases.
	 * offset 542
	 */
	uint8_t boostControlMinTps;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 543
	 */
	uint8_t alignmentFill_at_543[1] = {};
	/**
	 * Minimum MAP to enable boost control. Use this to avoid solenoid noise at idle, and help spool in some cases.
	 * offset 544
	 */
	uint16_t boostControlMinMap;
	/**
	 * Wastegate control Solenoid, set to 'NONE' if you are using DC wastegate
	 * offset 546
	 */
	output_pin_e boostControlPin;
	/**
	 * offset 548
	 */
	pin_output_mode_e boostControlPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 549
	 */
	uint8_t alignmentFill_at_549[3] = {};
	/**
	 * Ignition advance angle used during engine cranking, 5-10 degrees will work as a base setting for most engines.
	 * There is tapering towards running timing advance
	 * units: deg
	 * offset 552
	 */
	angle_t crankingTimingAngle;
	/**
	 * Single coil = distributor
	 * Individual coils = one coil per cylinder (COP, coil-near-plug), requires sequential mode
	 * Wasted spark = Fires pairs of cylinders together, either one coil per pair of cylinders or one coil per cylinder
	 * Two distributors = A pair of distributors, found on some BMW, Toyota and other engines
	 * offset 556
	 */
	ignition_mode_e ignitionMode;
	/**
	 * How many consecutive gap rations have to match expected ranges for sync to happen
	 * units: count
	 * offset 557
	 */
	int8_t gapTrackingLengthOverride;
	/**
	 * Above this speed, disable closed loop idle control. Set to 0 to disable (allow closed loop idle at any speed).
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 558
	 */
	uint8_t maxIdleVss;
	/**
	 * Allowed range around detection position
	 * offset 559
	 */
	uint8_t camDecoder2jzPrecision;
	/**
	 * Expected oil pressure after starting the engine. If oil pressure does not reach this level within 5 seconds of engine start, fuel will be cut. Set to 0 to disable and always allow starting.
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 560
	 */
	uint16_t minOilPressureAfterStart;
	/**
	 * Dynamic uses the timing map to decide the ignition timing
	 * Static timing fixes the timing to the value set below (only use for checking static timing with a timing light).
	 * offset 562
	 */
	timing_mode_e timingMode;
	/**
	 * offset 563
	 */
	can_nbc_e canNbcType;
	/**
	 * This value is the ignition timing used when in 'fixed timing' mode, i.e. constant timing
	 * This mode is useful when adjusting distributor location.
	 * units: RPM
	 * offset 564
	 */
	angle_t fixedModeTiming;
	/**
	 * Angle between Top Dead Center (TDC) and the first trigger event.
	 * Positive value in case of synchronization point before TDC and negative in case of synchronization point after TDC
	 * .Knowing this angle allows us to control timing and other angles in reference to TDC.
	 * HOWTO:
	 * 1: Switch to fixed timing mode on 'ignition setting' dialog
	 * 2: use an actual timing light to calibrate
	 * 3: add/subtract until timing light confirms desired fixed timing value!'
	 * units: deg btdc
	 * offset 568
	 */
	angle_t globalTriggerAngleOffset;
	/**
	 * Ratio/coefficient of input voltage dividers on your PCB. For example, use '2' if your board divides 5v into 2.5v. Use '1.66' if your board divides 5v into 3v.
	 * units: coef
	 * offset 572
	 */
	float analogInputDividerCoefficient;
	/**
	 * This is the ratio of the resistors for the battery voltage, measure the voltage at the battery and then adjust this number until the gauge matches the reading.
	 * units: coef
	 * offset 576
	 */
	float vbattDividerCoeff;
	/**
	 * offset 580
	 */
	output_pin_e fanPin;
	/**
	 * offset 582
	 */
	pin_output_mode_e fanPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 583
	 */
	uint8_t alignmentFill_at_583[1] = {};
	/**
	 * Cooling fan turn-on temperature threshold, in Celsius. Only used by the on/off relay path - ignored when PWM mode is enabled, which uses the PWM curve's own bins instead.
	 * units: SPECIAL_CASE_TEMPERATURE
	 * offset 584
	 */
	int16_t fanOnTemperature;
	/**
	 * Cooling fan turn-off temperature threshold, in Celsius. Only used by the on/off relay path - ignored when PWM mode is enabled, which uses the PWM curve's own bins instead.
	 * units: SPECIAL_CASE_TEMPERATURE
	 * offset 586
	 */
	int16_t fanOffTemperature;
	/**
	 * offset 588
	 */
	output_pin_e fan2Pin;
	/**
	 * offset 590
	 */
	pin_output_mode_e fan2PinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 591
	 */
	uint8_t alignmentFill_at_591[1] = {};
	/**
	 * Cooling fan turn-on temperature threshold, in Celsius. Only used by the on/off relay path - ignored when PWM mode is enabled, which uses the PWM curve's own bins instead.
	 * units: SPECIAL_CASE_TEMPERATURE
	 * offset 592
	 */
	int16_t fan2OnTemperature;
	/**
	 * Cooling fan turn-off temperature threshold, in Celsius. Only used by the on/off relay path - ignored when PWM mode is enabled, which uses the PWM curve's own bins instead.
	 * units: SPECIAL_CASE_TEMPERATURE
	 * offset 594
	 */
	int16_t fan2OffTemperature;
	/**
	 * Inhibit the fan above this vehicle speed. Zero disables the check.
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 596
	 */
	int8_t disableFan1AtSpeed;
	/**
	 * Inhibit the fan above this vehicle speed. Zero disables the check.
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 597
	 */
	int8_t disableFan2AtSpeed;
	/**
	 * Hysteresis below the disable-at-speed threshold before the fan is allowed back on. Prevents rapid on/off cycling at the threshold speed.
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 598
	 */
	int8_t disableFan1AtSpeedHysteresis;
	/**
	 * Hysteresis below the disable-at-speed threshold before the fan is allowed back on. Prevents rapid on/off cycling at the threshold speed.
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 599
	 */
	int8_t disableFan2AtSpeedHysteresis;
	/**
	 * Inhibit operation of this fan while the engine is not running.
	offset 600 bit 0 */
	bool disableFan1WhenStopped : 1 {};
	/**
	 * Inhibit operation of this fan while the engine is not running.
	offset 600 bit 1 */
	bool disableFan2WhenStopped : 1 {};
	/**
	 * Enable PWM mode for Fan 1. When enabled, the fan output is driven by the PWM curve instead of on/off relay logic.
	offset 600 bit 2 */
	bool fan1PwmEnabled : 1 {};
	/**
	 * Enable PWM mode for Fan 2. When enabled, the fan output is driven by the PWM curve instead of on/off relay logic.
	offset 600 bit 3 */
	bool fan2PwmEnabled : 1 {};
	/**
	offset 600 bit 4 */
	bool unusedBit_173_4 : 1 {};
	/**
	offset 600 bit 5 */
	bool unusedBit_173_5 : 1 {};
	/**
	offset 600 bit 6 */
	bool unusedBit_173_6 : 1 {};
	/**
	offset 600 bit 7 */
	bool unusedBit_173_7 : 1 {};
	/**
	offset 600 bit 8 */
	bool unusedBit_173_8 : 1 {};
	/**
	offset 600 bit 9 */
	bool unusedBit_173_9 : 1 {};
	/**
	offset 600 bit 10 */
	bool unusedBit_173_10 : 1 {};
	/**
	offset 600 bit 11 */
	bool unusedBit_173_11 : 1 {};
	/**
	offset 600 bit 12 */
	bool unusedBit_173_12 : 1 {};
	/**
	offset 600 bit 13 */
	bool unusedBit_173_13 : 1 {};
	/**
	offset 600 bit 14 */
	bool unusedBit_173_14 : 1 {};
	/**
	offset 600 bit 15 */
	bool unusedBit_173_15 : 1 {};
	/**
	offset 600 bit 16 */
	bool unusedBit_173_16 : 1 {};
	/**
	offset 600 bit 17 */
	bool unusedBit_173_17 : 1 {};
	/**
	offset 600 bit 18 */
	bool unusedBit_173_18 : 1 {};
	/**
	offset 600 bit 19 */
	bool unusedBit_173_19 : 1 {};
	/**
	offset 600 bit 20 */
	bool unusedBit_173_20 : 1 {};
	/**
	offset 600 bit 21 */
	bool unusedBit_173_21 : 1 {};
	/**
	offset 600 bit 22 */
	bool unusedBit_173_22 : 1 {};
	/**
	offset 600 bit 23 */
	bool unusedBit_173_23 : 1 {};
	/**
	offset 600 bit 24 */
	bool unusedBit_173_24 : 1 {};
	/**
	offset 600 bit 25 */
	bool unusedBit_173_25 : 1 {};
	/**
	offset 600 bit 26 */
	bool unusedBit_173_26 : 1 {};
	/**
	offset 600 bit 27 */
	bool unusedBit_173_27 : 1 {};
	/**
	offset 600 bit 28 */
	bool unusedBit_173_28 : 1 {};
	/**
	offset 600 bit 29 */
	bool unusedBit_173_29 : 1 {};
	/**
	offset 600 bit 30 */
	bool unusedBit_173_30 : 1 {};
	/**
	offset 600 bit 31 */
	bool unusedBit_173_31 : 1 {};
	/**
	 * Fan 1 PWM frequency
	 * units: Hz
	 * offset 604
	 */
	uint16_t fan1PwmFrequency;
	/**
	 * Fan 2 PWM frequency
	 * units: Hz
	 * offset 606
	 */
	uint16_t fan2PwmFrequency;
	/**
	 * Fan 1 PWM curve temperature bins
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 608
	 */
	int16_t fan1TempBins[FAN_PWM_CURVE_SIZE] = {};
	/**
	 * Fan 1 speed demand (0% off, 100% full speed)
	 * units: %
	 * offset 624
	 */
	uint8_t fan1PwmValues[FAN_PWM_CURVE_SIZE] = {};
	/**
	 * Fan 2 PWM curve temperature bins
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 632
	 */
	int16_t fan2TempBins[FAN_PWM_CURVE_SIZE] = {};
	/**
	 * Fan 2 speed demand (0% off, 100% full speed)
	 * units: %
	 * offset 648
	 */
	uint8_t fan2PwmValues[FAN_PWM_CURVE_SIZE] = {};
	/**
	 * PWM duty cycle meaning "fan off" (0% demand). May be greater than the full-speed duty to describe hardware that drives the fan with an inverted PWM signal (e.g. NPN transistor + pull-up: high duty = off, low duty = full speed) (Fan 1)
	 * units: %
	 * offset 656
	 */
	uint8_t fan1MinPwm;
	/**
	 * PWM duty cycle meaning "fan full speed" (100% demand) (Fan 1)
	 * units: %
	 * offset 657
	 */
	uint8_t fan1MaxPwm;
	/**
	 * PWM duty cycle meaning "fan off" (0% demand). May be greater than the full-speed duty to describe hardware that drives the fan with an inverted PWM signal (e.g. NPN transistor + pull-up: high duty = off, low duty = full speed) (Fan 2)
	 * units: %
	 * offset 658
	 */
	uint8_t fan2MinPwm;
	/**
	 * PWM duty cycle meaning "fan full speed" (100% demand) (Fan 2)
	 * units: %
	 * offset 659
	 */
	uint8_t fan2MaxPwm;
	/**
	 * Time to ramp speed demand from 0 to 100% (Fan 1)
	 * units: s
	 * offset 660
	 */
	float fan1SoftStartSec;
	/**
	 * Time to ramp speed demand from 0 to 100% (Fan 2)
	 * units: s
	 * offset 664
	 */
	float fan2SoftStartSec;
	/**
	 * A/C assistance: Disabled, compressor Relay, or high-side Pressure independent of compressor state. Pressure mode requires an A/C pressure sensor.
	 * offset 668
	 */
	fan_ac_mode_e fan1AcMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 669
	 */
	uint8_t alignmentFill_at_669[1] = {};
	/**
	 * Pressure for relay fan turn-on or 100% PWM demand. Must exceed the off threshold.
	 * units: kPa
	 * offset 670
	 */
	uint16_t fan1AcPressureOn;
	/**
	 * Pressure below which relay assistance turns off, or at which PWM pressure demand reaches zero.
	 * units: kPa
	 * offset 672
	 */
	uint16_t fan1AcPressureOff;
	/**
	 * A/C assistance: Disabled, compressor Relay, or high-side Pressure independent of compressor state. Pressure mode requires an A/C pressure sensor.
	 * offset 674
	 */
	fan_ac_mode_e fan2AcMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 675
	 */
	uint8_t alignmentFill_at_675[1] = {};
	/**
	 * Pressure for relay fan turn-on or 100% PWM demand. Must exceed the off threshold.
	 * units: kPa
	 * offset 676
	 */
	uint16_t fan2AcPressureOn;
	/**
	 * Pressure below which relay assistance turns off, or at which PWM pressure demand reaches zero.
	 * units: kPa
	 * offset 678
	 */
	uint16_t fan2AcPressureOff;
	/**
	 * offset 680
	 */
	int wizardPanelToShow;
	/**
	 * offset 684
	 */
	output_pin_e acrPin;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 686
	 */
	uint8_t alignmentFill_at_686[2] = {};
	/**
	 * Number of revolutions per kilometer for the wheels your vehicle speed sensor is connected to. Use an online calculator to determine this based on your tire size.
	 * units: revs/km
	 * offset 688
	 */
	float driveWheelRevPerKm;
	/**
	 * CANbus thread period in ms
	 * units: ms
	 * offset 692
	 */
	int canSleepPeriodMs;
	/**
	 * units: index
	 * offset 696
	 */
	int byFirmwareVersion;
	/**
	 * First analog throttle body, first sensor. See also pedalPositionAdcChannel
	 * Analog TPS inputs have 200Hz low-pass cutoff.
	 * offset 700
	 */
	adc_channel_e tps1_1AdcChannel;
	/**
	 * This is the processor input pin that the battery voltage circuit is connected to, if you are unsure of what pin to use, check the schematic that corresponds to your PCB.
	 * offset 701
	 */
	adc_channel_e vbattAdcChannel;
	/**
	 * This is the processor pin that your fuel level sensor in connected to. This is a non standard input so will need to be user defined.
	 * offset 702
	 */
	adc_channel_e fuelLevelSensor;
	/**
	 * Second throttle body position sensor, single channel so far
	 * offset 703
	 */
	adc_channel_e tps2_1AdcChannel;
	/**
	 * 0.1 is a good default value
	 * units: x
	 * offset 704
	 */
	float idle_derivativeFilterLoss;
	/**
	 * offset 708
	 */
	trigger_config_s trigger;
	/**
	 * Extra air taper amount
	 * units: %
	 * offset 720
	 */
	float airByRpmTaper;
	/**
	 * Duty cycle to use in case of a sensor failure. This duty cycle should produce the minimum possible amount of boost. This duty is also used in case any of the minimum RPM/TPS/MAP conditions are not met.
	 * units: %
	 * offset 724
	 */
	uint8_t boostControlSafeDutyCycle;
	/**
	 * offset 725
	 */
	adc_channel_e mafAdcChannel;
	/**
	 * offset 726
	 */
	uint8_t acrRevolutions;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 727
	 */
	uint8_t alignmentFill_at_727[1] = {};
	/**
	 * offset 728
	 */
	int calibrationBirthday;
	/**
	 * units: volts
	 * offset 732
	 */
	float adcVcc;
	/**
	 * Magic engine phase: we compare instant MAP at X to instant MAP at x+360 angle in one complete cycle
	 * units: Deg
	 * offset 736
	 */
	float mapCamDetectionAnglePosition;
	/**
	 * Camshaft input could be used either just for engine phase detection if your trigger shape does not include cam sensor as 'primary' channel, or it could be used for Variable Valve timing on one of the camshafts.
	 * offset 740
	 */
	brain_input_pin_e camInputs[CAM_INPUTS_COUNT] = {};
	/**
	 * offset 748
	 */
	afr_sensor_s afr;
	/**
	 * Electronic throttle pedal position first channel
	 * See throttlePedalPositionSecondAdcChannel for second channel
	 * See also tps1_1AdcChannel
	 * See throttlePedalUpVoltage and throttlePedalWOTVoltage
	 * offset 768
	 */
	adc_channel_e throttlePedalPositionAdcChannel;
	/**
	 * TPS/PPS error threshold
	 * units: %
	 * offset 769
	 */
	scaled_channel<uint8_t, 10, 1> etbSplit;
	/**
	 * offset 770
	 */
	Gpio tle6240_cs;
	/**
	 * offset 772
	 */
	pin_output_mode_e tle6240_csPinMode;
	/**
	 * offset 773
	 */
	pin_output_mode_e mc33810_csPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 774
	 */
	uint8_t alignmentFill_at_774[2] = {};
	/**
	 * @see hasBaroSensor
	 * offset 776
	 */
	air_pressure_sensor_config_s baroSensor;
	/**
	 * offset 788
	 */
	idle_hardware_s idle;
	/**
	 * Ignition timing to remove when a knock event occurs. Advice: 5% (mild), 10% (turbo/high comp.), 15% (high knock, e.g. GDI), 20% (spicy lump),
	 * units: %
	 * offset 800
	 */
	scaled_channel<uint8_t, 10, 1> knockRetardAggression;
	/**
	 * After a knock event, reapply timing at this rate.
	 * units: deg/s
	 * offset 801
	 */
	scaled_channel<uint8_t, 10, 1> knockRetardReapplyRate;
	/**
	 * Select which cam is used for engine sync. Other cams will be used only for VVT measurement, but not engine sync.
	 * offset 802
	 */
	engineSyncCam_e engineSyncCam;
	/**
	 * offset 803
	 */
	pin_output_mode_e sdCardCsPinMode;
	/**
	 * Number of turns of your vehicle speed sensor per turn of the wheels. For example if your sensor is on the transmission output, enter your axle/differential ratio. If you are using a hub-mounted sensor, enter a value of 1.0.
	 * units: ratio
	 * offset 804
	 */
	scaled_channel<uint16_t, 1000, 1> vssGearRatio;
	/**
	 * Set this so your vehicle speed signal is responsive, but not noisy. Larger value give smoother but slower response.
	 * offset 806
	 */
	uint8_t vssFilterReciprocal;
	/**
	 * Number of pulses output per revolution of the shaft where your VSS is mounted. For example, GM applications of the T56 output 17 pulses per revolution of the transmission output shaft.
	 * units: count
	 * offset 807
	 */
	uint8_t vssToothCount;
	/**
	 * Allows you to change the default load axis used for the VE table, which is typically MAP (manifold absolute pressure).
	 * offset 808
	 */
	ve_override_e idleVeOverrideMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 809
	 */
	uint8_t alignmentFill_at_809[1] = {};
	/**
	 * offset 810
	 */
	Gpio l9779_cs;
	/**
	 * offset 812
	 */
	output_pin_e injectionPins[MAX_CYLINDER_COUNT] = {};
	/**
	 * offset 836
	 */
	output_pin_e ignitionPins[MAX_CYLINDER_COUNT] = {};
	/**
	 * offset 860
	 */
	pin_output_mode_e injectionPinMode;
	/**
	 * offset 861
	 */
	pin_output_mode_e ignitionPinMode;
	/**
	 * offset 862
	 */
	output_pin_e fuelPumpPin;
	/**
	 * offset 864
	 */
	pin_output_mode_e fuelPumpPinMode;
	/**
	 * How many consecutive VVT gap rations have to match expected ranges for sync to happen
	 * units: count
	 * offset 865
	 */
	int8_t gapVvtTrackingLengthOverride;
	/**
	 * Check engine light, also malfunction indicator light. Solid while ignition is on and the engine is stopped, blinks active error codes.
	 * offset 866
	 */
	output_pin_e malfunctionIndicatorPin;
	/**
	 * offset 868
	 */
	pin_output_mode_e malfunctionIndicatorPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 869
	 */
	uint8_t alignmentFill_at_869[1] = {};
	/**
	 * Some cars have a switch to indicate that clutch pedal is all the way down
	 * offset 870
	 */
	switch_input_pin_e clutchDownPin;
	/**
	 * offset 872
	 */
	output_pin_e alternatorControlPin;
	/**
	 * offset 874
	 */
	pin_output_mode_e alternatorControlPinMode;
	/**
	 * offset 875
	 */
	pin_input_mode_e clutchDownPinMode;
	/**
	 * offset 876
	 */
	Gpio digitalPotentiometerChipSelect[DIGIPOT_COUNT] = {};
	/**
	 * offset 884
	 */
	pin_output_mode_e electronicThrottlePin1Mode;
	/**
	 * offset 885
	 */
	spi_device_e max31855spiDevice;
	/**
	 * offset 886
	 */
	Gpio debugTriggerSync;
	/**
	 * offset 888
	 */
	Gpio debugTriggerState;
	/**
	 * Digital Potentiometer is used by stock ECU stimulation code
	 * offset 890
	 */
	spi_device_e digitalPotentiometerSpiDevice;
	/**
	 * offset 891
	 */
	pin_input_mode_e brakePedalPinMode;
	/**
	 * offset 892
	 */
	Gpio mc33972_cs;
	/**
	 * offset 894
	 */
	pin_output_mode_e mc33972_csPinMode;
	/**
	 * Useful in Research&Development phase
	 * offset 895
	 */
	adc_channel_e auxFastSensor1_adcChannel;
	/**
	 * First throttle body, second sensor.
	 * offset 896
	 */
	adc_channel_e tps1_2AdcChannel;
	/**
	 * Second throttle body, second sensor.
	 * offset 897
	 */
	adc_channel_e tps2_2AdcChannel;
	/**
	 * Electronic throttle pedal position input
	 * Second channel
	 * See also tps1_1AdcChannel
	 * See throttlePedalSecondaryUpVoltage and throttlePedalSecondaryWOTVoltage
	 * offset 898
	 */
	adc_channel_e throttlePedalPositionSecondAdcChannel;
	/**
	 * AFR, WBO, EGO - whatever you like to call it
	 * offset 899
	 */
	ego_sensor_e afr_type;
	/**
	 * offset 900
	 */
	Gpio mc33810_cs[C_MC33810_COUNT] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 902
	 */
	uint8_t alignmentFill_at_902[2] = {};
	/**
	 * 0.1 is a good default value
	 * units: x
	 * offset 904
	 */
	float idle_antiwindupFreq;
	/**
	 * offset 908
	 */
	brain_input_pin_e triggerInputPins[TRIGGER_INPUT_PIN_COUNT] = {};
	/**
	 * Minimum allowed time for the boost phase. If the boost target current is reached before this time elapses, it is assumed that the injector has failed short circuit.
	 * units: us
	 * offset 912
	 */
	uint16_t mc33_t_min_boost;
	/**
	 * Ratio between the wheels and your transmission output.
	 * units: ratio
	 * offset 914
	 */
	scaled_channel<uint16_t, 100, 1> finalGearRatio;
	/**
	 * offset 916
	 */
	brain_input_pin_e tcuInputSpeedSensorPin;
	/**
	 * offset 918
	 */
	uint8_t tcuInputSpeedSensorTeeth;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 919
	 */
	uint8_t alignmentFill_at_919[1] = {};
	/**
	 * Each rusEFI piece can provide synthetic trigger signal for external ECU. Sometimes these wires are routed back into trigger inputs of the same rusEFI board.
	 * See also directSelfStimulation which is different.
	 * offset 920
	 */
	Gpio triggerSimulatorPins[TRIGGER_SIMULATOR_PIN_COUNT] = {};
	/**
	 * units: g/s
	 * offset 924
	 */
	scaled_channel<uint16_t, 1000, 1> fordInjectorSmallPulseSlope;
	/**
	 * offset 926
	 */
	pin_output_mode_e triggerSimulatorPinModes[TRIGGER_SIMULATOR_PIN_COUNT] = {};
	/**
	 * offset 928
	 */
	adc_channel_e maf2AdcChannel;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 929
	 */
	uint8_t alignmentFill_at_929[1] = {};
	/**
	 * On-off O2 sensor heater control. 'ON' if engine is running, 'OFF' if stopped or cranking.
	 * offset 930
	 */
	output_pin_e o2heaterPin;
	/**
	 * offset 932
	 */
	pin_output_mode_e o2heaterPinModeTodO;
	/**
	 * units: RPM
	 * offset 933
	 */
	scaled_channel<uint8_t, 1, 100> lambdaProtectionMinRpm;
	/**
	 * units: %
	 * offset 934
	 */
	scaled_channel<uint8_t, 1, 10> lambdaProtectionMinLoad;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 935
	 */
	uint8_t alignmentFill_at_935[1] = {};
	/**
	offset 936 bit 0 */
	bool is_enabled_spi_1 : 1 {};
	/**
	offset 936 bit 1 */
	bool is_enabled_spi_2 : 1 {};
	/**
	offset 936 bit 2 */
	bool is_enabled_spi_3 : 1 {};
	/**
	offset 936 bit 3 */
	bool isSdCardEnabled : 1 {};
	/**
	 * Use 11 bit (standard) or 29 bit (extended) IDs for rusEFI verbose CAN format.
	offset 936 bit 4 */
	bool rusefiVerbose29b : 1 {};
	/**
	offset 936 bit 5 */
	bool rethrowHardFault : 1 {};
	/**
	offset 936 bit 6 */
	bool verboseQuad : 1 {};
	/**
	 * This setting should only be used if you have a stepper motor idle valve and a stepper motor driver installed.
	offset 936 bit 7 */
	bool useStepperIdle : 1 {};
	/**
	offset 936 bit 8 */
	bool lambdaProtectionEnable : 1 {};
	/**
	offset 936 bit 9 */
	bool verboseTLE8888 : 1 {};
	/**
	 * CAN broadcast using custom rusEFI protocol
	offset 936 bit 10 */
	bool enableVerboseCanTx : 1 {};
	/**
	offset 936 bit 11 */
	bool externalRusEfiGdiModule : 1 {};
	/**
	 * Sample MAP during only one cylinder's intake per engine cycle instead of every cylinder.
	 * Enable for individual throttle bodies, where the MAP sensor reads a single runner with its own pressure pulses. Leave disabled for a shared plenum or single throttle so every intake event is averaged together for a smoother reading.
	offset 936 bit 12 */
	bool measureMapOnlyInOneCylinder : 1 {};
	/**
	offset 936 bit 13 */
	bool stepperForceParkingEveryRestart : 1 {};
	/**
	 * If enabled, RPM is estimated from ~90 degrees of rotation using tooth timestamps collected even before trigger sync, and fuel/ignition scheduling starts as soon as the trigger syncs (sequential ignition temporarily runs as wasted spark until full phase sync). As soon as the trigger syncs plus 90 degrees rotation, fuel and ignition events will occur. If disabled, worst case may require up to 4 full crank rotations before any events are scheduled.
	offset 936 bit 14 */
	bool isFasterEngineSpinUpEnabled : 1 {};
	/**
	 * Enable fuel cutoff in the selected Overrun, Decel or Both mode. Coolant, MAP, tuning and Lua guards apply to every mode.
	offset 936 bit 15 */
	bool coastingFuelCutEnabled : 1 {};
	/**
	 * Override the IAC position during overrun conditions to help reduce engine breaking, this can be helpful for large engines in light weight cars or engines that have trouble returning to idle.
	offset 936 bit 16 */
	bool useIacTableForCoasting : 1 {};
	/**
	offset 936 bit 17 */
	bool useNoiselessTriggerDecoder : 1 {};
	/**
	offset 936 bit 18 */
	bool useIdleTimingPidControl : 1 {};
	/**
	 * Allows disabling the ETB when the engine is stopped. You may not like the power draw or PWM noise from the motor, so this lets you turn it off until it's necessary.
	offset 936 bit 19 */
	bool disableEtbWhenEngineStopped : 1 {};
	/**
	offset 936 bit 20 */
	bool is_enabled_spi_4 : 1 {};
	/**
	 * Disable the electronic throttle motor and DC idle motor for testing.
	 * This mode is for testing ETB/DC idle position sensors, etc without actually driving the throttle.
	offset 936 bit 21 */
	bool pauseEtbControl : 1 {};
	/**
	offset 936 bit 22 */
	bool verboseKLine : 1 {};
	/**
	offset 936 bit 23 */
	bool idleIncrementalPidCic : 1 {};
	/**
	 * AEM X-Series or rusEFI Wideband
	offset 936 bit 24 */
	bool enableAemXSeries : 1 {};
	/**
	offset 936 bit 25 */
	bool modeledFlowIdle : 1 {};
	/**
	offset 936 bit 26 */
	bool isTuningDetectorEnabled : 1 {};
	/**
	offset 936 bit 27 */
	bool useAbsolutePressureForLagTime : 1 {};
	/**
	 * When returning to idle from coasting, start the closed-loop RPM target at the RPM the engine has on entering idle (no higher than normal target + 'RPM upper limit'), then ramp it down to the normal target over the 'Ramp target duration'. Helps prevent RPM from dipping below the idle target on return to idle.
	offset 936 bit 28 */
	bool idleReturnTargetRamp : 1 {};
	/**
	offset 936 bit 29 */
	bool useInjectorFlowLinearizationTable : 1 {};
	/**
	 * If enabled we use two H-bridges to drive stepper idle air valve
	offset 936 bit 30 */
	bool useHbridgesToDriveIdleStepper : 1 {};
	/**
	offset 936 bit 31 */
	bool multisparkEnable : 1 {};
	/**
	 * Enables absolute ignition timing control during launch (sets timing to the "Absolute Timing at Launch" value).
	offset 940 bit 0 */
	bool enableLaunchRetard : 1 {};
	/**
	offset 940 bit 1 */
	bool canInputBCM : 1 {};
	/**
	 * This property is useful if using rusEFI as TCM or BCM only
	offset 940 bit 2 */
	bool consumeObdSensors : 1 {};
	/**
	 * Read VSS from OEM CAN bus according to selected CAN vehicle configuration.
	offset 940 bit 3 */
	bool enableCanVss : 1 {};
	/**
	 * If enabled, adjust at a constant rate instead of a rate proportional to the current lambda error. This mode may be easier to tune, and more tolerant of sensor noise.
	offset 940 bit 4 */
	bool stftIgnoreErrorMagnitude : 1 {};
	/**
	offset 940 bit 5 */
	bool vvtBooleanForVerySpecialCases : 1 {};
	/**
	offset 940 bit 6 */
	bool enableSoftwareKnock : 1 {};
	/**
	 * Verbose info in console below engineSnifferRpmThreshold
	offset 940 bit 7 */
	bool verboseVVTDecoding : 1 {};
	/**
	offset 940 bit 8 */
	bool invertCamVVTSignal : 1 {};
	/**
	 * When set to yes, it enables intake air temperature-based corrections for Alpha-N tuning strategies.
	offset 940 bit 9 */
	bool alphaNUseIat : 1 {};
	/**
	offset 940 bit 10 */
	bool knockBankCyl1 : 1 {};
	/**
	offset 940 bit 11 */
	bool knockBankCyl2 : 1 {};
	/**
	offset 940 bit 12 */
	bool knockBankCyl3 : 1 {};
	/**
	offset 940 bit 13 */
	bool knockBankCyl4 : 1 {};
	/**
	offset 940 bit 14 */
	bool knockBankCyl5 : 1 {};
	/**
	offset 940 bit 15 */
	bool knockBankCyl6 : 1 {};
	/**
	offset 940 bit 16 */
	bool knockBankCyl7 : 1 {};
	/**
	offset 940 bit 17 */
	bool knockBankCyl8 : 1 {};
	/**
	offset 940 bit 18 */
	bool knockBankCyl9 : 1 {};
	/**
	offset 940 bit 19 */
	bool knockBankCyl10 : 1 {};
	/**
	offset 940 bit 20 */
	bool knockBankCyl11 : 1 {};
	/**
	offset 940 bit 21 */
	bool knockBankCyl12 : 1 {};
	/**
	offset 940 bit 22 */
	bool tcuEnabled : 1 {};
	/**
	 * If enabled we use four Push-Pull outputs to directly drive stepper idle air valve coils
	offset 940 bit 23 */
	bool useRawOutputToDriveIdleStepper : 1 {};
	/**
	 * Print incoming and outgoing second bus CAN messages in rusEFI console
	offset 940 bit 24 */
	bool verboseCan2 : 1 {};
	/**
	offset 940 bit 25 */
	bool unusedBit_365_25 : 1 {};
	/**
	offset 940 bit 26 */
	bool unusedBit_365_26 : 1 {};
	/**
	offset 940 bit 27 */
	bool unusedBit_365_27 : 1 {};
	/**
	offset 940 bit 28 */
	bool unusedBit_365_28 : 1 {};
	/**
	offset 940 bit 29 */
	bool unusedBit_365_29 : 1 {};
	/**
	offset 940 bit 30 */
	bool unusedBit_365_30 : 1 {};
	/**
	offset 940 bit 31 */
	bool unusedBit_365_31 : 1 {};
	/**
	 * offset 944
	 */
	brain_input_pin_e logicAnalyzerPins[LOGIC_ANALYZER_CHANNEL_COUNT] = {};
	/**
	 * offset 952
	 */
	pin_output_mode_e mainRelayPinMode;
	/**
	 * Time after ignition turn-off before the main relay is disabled.
	 * units: s
	 * offset 953
	 */
	uint8_t mainRelayDisableTime;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 954
	 */
	uint8_t alignmentFill_at_954[2] = {};
	/**
	 * offset 956
	 */
	uint32_t verboseCanBaseAddress;
	/**
	 * Boost Voltage
	 * units: v
	 * offset 960
	 */
	uint8_t mc33_hvolt;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 961
	 */
	uint8_t alignmentFill_at_961[1] = {};
	/**
	 * Minimum MAP before closed loop boost is enabled. Use to prevent misbehavior upon entering boost.
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 962
	 */
	uint16_t minimumBoostClosedLoopMap;
	/**
	 * The percentage of ignition events to cut when entering the launch control window (e.g., at Launch RPM minus Launch Control Window).
	 * units: %
	 * offset 964
	 */
	int8_t initialIgnitionCutPercent;
	/**
	 * The percentage of ignition events to cut when the engine speed reaches the end of the corrections RPM (Launch RPM minus Launch Corrections End RPM). Between the start of the window and the end of corrections RPM, the cut percentage interpolates linearly from initial to final cut percentage.
	 * units: %
	 * offset 965
	 */
	int8_t finalIgnitionCutPercentBeforeLaunch;
	/**
	 * offset 966
	 */
	gppwm_channel_e boostOpenLoopYAxis;
	/**
	 * offset 967
	 */
	spi_device_e l9779spiDevice;
	/**
	 * offset 968
	 */
	imu_type_e imuType;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 969
	 */
	uint8_t alignmentFill_at_969[1] = {};
	/**
	 * How far above idle speed do we consider idling, i.e. coasting detection threshold.
	 * For example, if target = 800, this param = 200, then anything below 1000 RPM is considered idle.
	 * units: RPM
	 * offset 970
	 */
	int16_t idlePidRpmUpperLimit;
	/**
	 * Apply nonlinearity correction below a pulse of this duration. Pulses longer than this duration will receive no adjustment.
	 * units: ms
	 * offset 972
	 */
	scaled_channel<uint16_t, 1000, 1> applyNonlinearBelowPulse;
	/**
	 * offset 974
	 */
	Gpio lps25BaroSensorScl;
	/**
	 * offset 976
	 */
	Gpio lps25BaroSensorSda;
	/**
	 * offset 978
	 */
	brain_input_pin_e vehicleSpeedSensorInputPin;
	/**
	 * Some vehicles have a switch to indicate that clutch pedal is all the way up
	 * offset 980
	 */
	switch_input_pin_e clutchUpPin;
	/**
	 * offset 982
	 */
	InjectorNonlinearMode injectorNonlinearMode;
	/**
	 * offset 983
	 */
	pin_input_mode_e clutchUpPinMode;
	/**
	 * offset 984
	 */
	Gpio max31855_cs[EGT_CHANNEL_COUNT] = {};
	/**
	 * Continental/GM flex fuel sensor, 50-150hz type
	 * offset 1000
	 */
	brain_input_pin_e flexSensorPin;
	/**
	 * Since torque reduction pin is usually shared with launch control, most people have an RPM where behavior under that is Launch Control, over that is Flat Shift/Torque Reduction
	 * units: rpm
	 * offset 1002
	 */
	uint16_t torqueReductionArmingRpm;
	/**
	 * offset 1004
	 */
	pin_output_mode_e stepperDirectionPinMode;
	/**
	 * offset 1005
	 */
	spi_device_e mc33972spiDevice;
	/**
	 * Stoichiometric ratio for your secondary fuel. This value is used when the Flex Fuel sensor indicates E100, typically 9.0
	 * units: :1
	 * offset 1006
	 */
	scaled_channel<uint8_t, 10, 1> stoichRatioSecondary;
	/**
	 * Maximum allowed ETB position. Some throttles go past fully open, so this allows you to limit it to fully open.
	 * units: %
	 * offset 1007
	 */
	uint8_t etbMaximumPosition;
	/**
	 * Rate the ECU will log to the SD card, in hz (log lines per second).
	 * units: hz
	 * offset 1008
	 */
	uint16_t sdCardLogFrequency;
	/**
	 * offset 1010
	 */
	adc_channel_e idlePositionChannel;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1011
	 */
	uint8_t alignmentFill_at_1011[1] = {};
	/**
	 * The RPM difference below the Launch RPM at which corrections (timing retard interpolation and/or ignition cut ramp) reach their final/maximum target. For example, if Launch RPM is 4000, and this is 50, corrections reach their final target at 3950 RPM.
	 * units: RPM
	 * offset 1012
	 */
	uint16_t launchCorrectionsEndRpm;
	/**
	 * offset 1014
	 */
	output_pin_e starterRelayDisablePin;
	/**
	 * On some vehicles we can disable starter once engine is already running
	 * offset 1016
	 */
	pin_output_mode_e starterRelayDisablePinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1017
	 */
	uint8_t alignmentFill_at_1017[1] = {};
	/**
	 * Some Subaru and some Mazda use double-solenoid idle air valve
	 * offset 1018
	 */
	output_pin_e secondSolenoidPin;
	/**
	 * See also starterControlPin
	 * offset 1020
	 */
	switch_input_pin_e startStopButtonPin;
	/**
	 * units: RPM
	 * offset 1022
	 */
	scaled_channel<uint8_t, 1, 100> lambdaProtectionRestoreRpm;
	/**
	 * offset 1023
	 */
	pin_output_mode_e acRelayPinMode;
	/**
	 * This many MAP samples are used to estimate the current MAP. This many samples are considered, and the minimum taken. Recommended value is 1 for single-throttle engines, and your number of cylinders for individual throttle bodies.
	 * units: count
	 * offset 1024
	 */
	int mapMinBufferLength;
	/**
	 * Below this throttle position, the engine is considered idling. If you have an electronic throttle, this checks accelerator pedal position instead of throttle position, and should be set to 1-2%.
	 * units: %
	 * offset 1028
	 */
	int16_t idlePidDeactivationTpsThreshold;
	/**
	 * units: %
	 * offset 1030
	 */
	int16_t stepperParkingExtraSteps;
	/**
	 * Closed voltage for secondary throttle position sensor
	 * offset 1032
	 */
	tps_limit_t tps1SecondaryMin;
	/**
	 * Fully opened voltage for secondary throttle position sensor
	 * offset 1034
	 */
	tps_limit_t tps1SecondaryMax;
	/**
	 * Maximum time to crank starter when start/stop button is pressed
	 * units: Seconds
	 * offset 1036
	 */
	uint16_t startCrankingDuration;
	/**
	 * This pin is used for debugging - snap a logic analyzer on it and see if it's ever high
	 * offset 1038
	 */
	Gpio triggerErrorPin;
	/**
	 * offset 1040
	 */
	pin_output_mode_e triggerErrorPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1041
	 */
	uint8_t alignmentFill_at_1041[1] = {};
	/**
	 * offset 1042
	 */
	output_pin_e acRelayPin;
	/**
	 * units: %
	 * offset 1044
	 */
	uint8_t lambdaProtectionMinTps;
	/**
	 * Only respond once lambda is out of range for this period of time. Use to avoid transients triggering lambda protection when not needed
	 * units: s
	 * offset 1045
	 */
	scaled_channel<uint8_t, 10, 1> lambdaProtectionTimeout;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1046
	 */
	uint8_t alignmentFill_at_1046[2] = {};
	/**
	 * offset 1048
	 */
	script_setting_t scriptSetting[SCRIPT_SETTING_COUNT] = {};
	/**
	 * offset 1080
	 */
	Gpio spi1mosiPin;
	/**
	 * offset 1082
	 */
	Gpio spi1misoPin;
	/**
	 * offset 1084
	 */
	Gpio spi1sckPin;
	/**
	 * offset 1086
	 */
	Gpio spi2mosiPin;
	/**
	 * offset 1088
	 */
	Gpio spi2misoPin;
	/**
	 * offset 1090
	 */
	Gpio spi2sckPin;
	/**
	 * offset 1092
	 */
	Gpio spi3mosiPin;
	/**
	 * offset 1094
	 */
	Gpio spi3misoPin;
	/**
	 * offset 1096
	 */
	Gpio spi3sckPin;
	/**
	 * UNUSED
	 * Will remove in 2026 for sure
	 * Saab Combustion Detection Module knock signal input pin
	 * also known as Saab Ion Sensing Module
	 * offset 1098
	 */
	Gpio cdmInputPin;
	/**
	 * offset 1100
	 */
	uart_device_e consoleUartDevice;
	/**
	 * offset 1101
	 */
	can_broadcast_channel_e canBroadcastUseChannel;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1102
	 */
	uint8_t alignmentFill_at_1102[2] = {};
	/**
	 * offset 1104
	 */
	dc_io etbIo[ETB_COUNT] = {};
	/**
	 * offset 1120
	 */
	switch_input_pin_e ALSActivatePin;
	/**
	 * offset 1122
	 */
	switch_input_pin_e launchActivatePin;
	/**
	 * offset 1124
	 */
	pid_s boostPid;
	/**
	 * offset 1144
	 */
	boostType_e boostType;
	/**
	 * offset 1145
	 */
	pin_input_mode_e ignitionKeyDigitalPinMode;
	/**
	 * offset 1146
	 */
	switch_input_pin_e ignitionKeyDigitalPin;
	/**
	 * units: Hz
	 * offset 1148
	 */
	int boostPwmFrequency;
	/**
	 * offset 1152
	 */
	launchActivationMode_e launchActivationMode;
	/**
	 * offset 1153
	 */
	antiLagActivationMode_e antiLagActivationMode;
	/**
	 * offset 1154
	 */
	cranking_condition_e crankingCondition;
	/**
	 * TPS history window for additive AE. The detector selects an adjacent-sample step within this window. A longer window keeps an older step eligible longer. Zero disables additive AE. MAP Prediction derives its history from the duration curve. Lua ignores this setting.
	 * units: sec
	 * offset 1155
	 */
	scaled_channel<uint8_t, 20, 1> tpsAccelLookback;
	/**
	 * Deceleration is detected when the largest signed TPS change between adjacent samples in the history is below the negative of this threshold. Units are TPS percentage points per sample (50 ms). A zero or positive change elsewhere in the history can mask a throttle-closing step.
	 * units: %/sample
	 * offset 1156
	 */
	float tpsDecelEnleanmentThreshold;
	/**
	 * Scale fuel reduction from the selected TPS closing step in additive modes. Larger values increase reduction. RPM and flex multipliers also apply. Fractional-pump processing can suppress the reduction. This setting is independent of DFCO and ignored by MAP Prediction and Lua.
	 * units: coeff
	 * offset 1160
	 */
	float tpsDecelEnleanmentMultiplier;
	/**
	 * Select transient enrichment strategy. MS Adder uses milliseconds. Percent Adder uses fractions. MAP Prediction corrects Speed Density MAP. Lua supplies extra g/cylinder/cycle with setAccelEnrichment(grams), refreshed before 200 ms. Wall wetting is independent.
	 * offset 1164
	 */
	accel_enrichment_mode_e accelEnrichmentMode;
	/**
	 * Pause closed loop fueling after deceleration fuel cut occurs. Set this to a little longer than however long is required for normal fueling behavior to resume after fuel cut.
	 * units: sec
	 * offset 1165
	 */
	scaled_channel<uint8_t, 10, 1> noFuelTrimAfterDfcoTime;
	/**
	 * Pause closed loop fueling after acceleration fuel occurs. Set this to a little longer than however long is required for normal fueling behavior to resume after fuel accel.
	 * units: sec
	 * offset 1166
	 */
	scaled_channel<uint8_t, 10, 1> noFuelTrimAfterAccelTime;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1167
	 */
	uint8_t alignmentFill_at_1167[1] = {};
	/**
	 * Launch disabled above this speed if setting is above zero
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 1168
	 */
	int launchSpeedThreshold;
	/**
	 * The RPM window before the Launch RPM where launch control strategies (like retard/cut) begin to activate. For example, if Launch RPM is 4000 and Window is 500, activation starts at 3500 RPM.
	 * units: RPM
	 * offset 1172
	 */
	int launchRpmWindow;
	/**
	 * units: ms
	 * offset 1176
	 */
	float triggerEventsTimeoutMs;
	/**
	 * A higher alpha (closer to 1) means the EMA reacts more quickly to changes in the data.
	 * '100%' means no filtering, 98% would be some filtering.
	 * units: percent
	 * offset 1180
	 */
	float ppsExpAverageAlpha;
	/**
	 * A higher alpha (closer to 1) means the EMA reacts more quickly to changes in the data.
	 * '1' means no filtering, 0.98 would be some filtering.
	 * offset 1184
	 */
	float mapExpAverageAlpha;
	/**
	 * offset 1188
	 */
	float magicNumberAvailableForDevTricks;
	/**
	 * offset 1192
	 */
	float turbochargerFilter;
	/**
	 * offset 1196
	 */
	int launchTpsThreshold;
	/**
	 * offset 1200
	 */
	float launchActivateDelay;
	/**
	 * offset 1204
	 */
	stft_s stft;
	/**
	 * offset 1232
	 */
	ltft_s ltft;
	/**
	 * offset 1248
	 */
	dc_io stepperDcIo[DC_PER_STEPPER] = {};
	/**
	 * For example, BMW, GM or Chevrolet
	 * REQUIRED for rusEFI Online
	 * offset 1264
	 */
	vehicle_info_t engineMake;
	/**
	 * For example, LS1 or NB2
	 * REQUIRED for rusEFI Online
	 * offset 1296
	 */
	vehicle_info_t engineCode;
	/**
	 * For example, Hunchback or Orange Miata
	 * Vehicle name has to be unique between your vehicles.
	 * REQUIRED for rusEFI Online
	 * offset 1328
	 */
	vehicle_info_t vehicleName;
	/**
	 * offset 1360
	 */
	output_pin_e tcu_solenoid[TCU_SOLENOID_COUNT] = {};
	/**
	 * offset 1372
	 */
	dc_function_e etbFunctions[ETB_COUNT] = {};
	/**
	 * offset 1374
	 */
	spi_device_e drv8860spiDevice;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1375
	 */
	uint8_t alignmentFill_at_1375[1] = {};
	/**
	 * offset 1376
	 */
	Gpio drv8860_cs;
	/**
	 * offset 1378
	 */
	pin_output_mode_e drv8860_csPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1379
	 */
	uint8_t alignmentFill_at_1379[1] = {};
	/**
	 * offset 1380
	 */
	Gpio drv8860_miso;
	/**
	 * offset 1382
	 */
	output_pin_e luaOutputPins[LUA_PWM_COUNT] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1398
	 */
	uint8_t alignmentFill_at_1398[2] = {};
	/**
	 * Angle between cam sensor and VVT zero position
	 * units: value
	 * offset 1400
	 */
	float vvtOffsets[CAM_INPUTS_COUNT] = {};
	/**
	 * offset 1416
	 */
	vr_threshold_s vrThreshold[VR_THRESHOLD_COUNT] = {};
	/**
	 * Closed voltage for secondary throttle position sensor
	 * offset 1464
	 */
	tps_limit_t tps2SecondaryMin;
	/**
	 * Fully opened voltage for secondary throttle position sensor
	 * offset 1466
	 */
	tps_limit_t tps2SecondaryMax;
	/**
	 * Select which bus the wideband controller is attached to.
	offset 1468 bit 0 */
	bool widebandOnSecondBus : 1 {};
	/**
	 * Enables lambda sensor closed loop feedback for fuelling.
	offset 1468 bit 1 */
	bool fuelClosedLoopCorrectionEnabled : 1 {};
	/**
	 * Write SD card log even when powered by USB
	offset 1468 bit 2 */
	bool alwaysWriteSdCard : 1 {};
	/**
	 * Second harmonic (aka double) is usually quieter background noise
	offset 1468 bit 3 */
	bool knockDetectionUseDoubleFrequency : 1 {};
	/**
	 * Unlocking only via rusEFI console. Use 'reset to default firmware' if pincode is lost.
	offset 1468 bit 4 */
	bool yesUnderstandLocking : 1 {};
	/**
	 * Sometimes we have a performance issue while printing error
	offset 1468 bit 5 */
	bool silentTriggerError : 1 {};
	/**
	offset 1468 bit 6 */
	bool useLinearCltSensor : 1 {};
	/**
	offset 1468 bit 7 */
	bool canReadEnabled : 1 {};
	/**
	 * See also can1ListenMode
	offset 1468 bit 8 */
	bool canWriteEnabled : 1 {};
	/**
	offset 1468 bit 9 */
	bool useLinearIatSensor : 1 {};
	/**
	offset 1468 bit 10 */
	bool enableOilPressureProtect : 1 {};
	/**
	 * Treat milliseconds value as duty cycle value, i.e. 0.5ms would become 50%
	offset 1468 bit 11 */
	bool tachPulseDurationAsDutyCycle : 1 {};
	/**
	 * This enables smart alternator control and activates the extra alternator settings.
	offset 1468 bit 12 */
	bool isAlternatorControlEnabled : 1 {};
	/**
	 * https://wiki.rusefi.com/Trigger-Configuration-Guide
	 * This setting flips the signal from the primary engine speed sensor.
	offset 1468 bit 13 */
	bool invertPrimaryTriggerSignal : 1 {};
	/**
	 * https://wiki.rusefi.com/Trigger-Configuration-Guide
	 * This setting flips the signal from the secondary engine speed sensor.
	offset 1468 bit 14 */
	bool invertSecondaryTriggerSignal : 1 {};
	/**
	 * When enabled, this option cuts the fuel supply when the RPM limit is reached. Cutting fuel provides a smoother limiting action; however, it may lead to slightly higher combustion chamber temperatures since unburned fuel is not present to cool the combustion process.
	offset 1468 bit 15 */
	bool cutFuelOnHardLimit : 1 {};
	/**
	 * When selected, this option cuts the spark to limit RPM. Cutting spark can produce flames from the exhaust due to unburned fuel igniting in the exhaust system. Additionally, this unburned fuel can help cool the combustion chamber, which may be beneficial in high-performance applications.
	 * Be careful enabling this: some engines are known to self-disassemble their valvetrain with a spark cut. Fuel cut is much safer.
	offset 1468 bit 16 */
	bool cutSparkOnHardLimit : 1 {};
	/**
	offset 1468 bit 17 */
	bool launchFuelCutEnable : 1 {};
	/**
	 * Enables or disables ignition/spark cut during launch control.
	offset 1468 bit 18 */
	bool launchSparkCutEnable : 1 {};
	/**
	offset 1468 bit 19 */
	bool torqueReductionEnabled : 1 {};
	/**
	 * When we sync cam sensor is that first or second full engine revolution of the four stroke cycle?
	offset 1468 bit 20 */
	bool camSyncOnSecondCrankRevolution : 1 {};
	/**
	offset 1468 bit 21 */
	bool limitTorqueReductionTime : 1 {};
	/**
	 * Are you a developer troubleshooting TS over CAN ISO/TP?
	offset 1468 bit 22 */
	bool verboseIsoTp : 1 {};
	/**
	 * In this mode only trigger events go into engine sniffer and not coils/injectors etc
	offset 1468 bit 23 */
	bool engineSnifferFocusOnInputs : 1 {};
	/**
	offset 1468 bit 24 */
	bool twoStroke : 1 {};
	/**
	 * Where is your primary skipped wheel located?
	offset 1468 bit 25 */
	bool skippedWheelOnCam : 1 {};
	/**
	offset 1468 bit 26 */
	bool unusedBit_512_26 : 1 {};
	/**
	offset 1468 bit 27 */
	bool unusedBit_512_27 : 1 {};
	/**
	offset 1468 bit 28 */
	bool unusedBit_512_28 : 1 {};
	/**
	offset 1468 bit 29 */
	bool unusedBit_512_29 : 1 {};
	/**
	offset 1468 bit 30 */
	bool unusedBit_512_30 : 1 {};
	/**
	offset 1468 bit 31 */
	bool unusedBit_512_31 : 1 {};
	/**
	 * A/C button input
	 * offset 1472
	 */
	switch_input_pin_e acSwitch;
	/**
	 * offset 1474
	 */
	adc_channel_e vRefAdcChannel;
	/**
	 * Expected neutral position
	 * units: %
	 * offset 1475
	 */
	uint8_t etbNeutralPosition;
	/**
	 * See also idleRpmPid
	 * offset 1476
	 */
	idle_mode_e idleMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1477
	 */
	uint8_t alignmentFill_at_1477[3] = {};
	/**
	offset 1480 bit 0 */
	bool isInjectionEnabled : 1 {};
	/**
	offset 1480 bit 1 */
	bool isIgnitionEnabled : 1 {};
	/**
	 * When enabled if TPS is held above 95% no fuel is injected while cranking to clear excess fuel from the cylinders.
	offset 1480 bit 2 */
	bool isCylinderCleanupEnabled : 1 {};
	/**
	 * Should we use tables to vary tau/beta based on CLT/MAP, or just with fixed values?
	offset 1480 bit 3 */
	bool complexWallModel : 1 {};
	/**
	 * RPM is measured based on last 720 degrees while instant RPM is measured based on the last 90 degrees of crank revolution
	offset 1480 bit 4 */
	bool alwaysInstantRpm : 1 {};
	/**
	offset 1480 bit 5 */
	bool isMapAveragingEnabled : 1 {};
	/**
	 * This activates a separate ignition timing table for idle conditions, this can help idle stability by using ignition retard and advance either side of the desired idle speed. Extra advance at low idle speeds will prevent stalling and extra retard at high idle speeds can help reduce engine power and slow the idle speed.
	offset 1480 bit 6 */
	bool useSeparateAdvanceForIdle : 1 {};
	/**
	offset 1480 bit 7 */
	bool isWaveAnalyzerEnabled : 1 {};
	/**
	 * This activates a separate fuel table for Idle, this allows fine tuning of the idle fuelling.
	offset 1480 bit 8 */
	bool useSeparateVeForIdle : 1 {};
	/**
	 * Verbose info in console below engineSnifferRpmThreshold
	offset 1480 bit 9 */
	bool verboseTriggerSynchDetails : 1 {};
	/**
	offset 1480 bit 10 */
	bool hondaK : 1 {};
	/**
	 * This is needed if your coils are individually wired (COP) and you wish to use batch ignition (Wasted Spark).
	offset 1480 bit 11 */
	bool twoWireBatchIgnition : 1 {};
	/**
	 * Read MAP sensor on ECU start-up to use as baro value.
	offset 1480 bit 12 */
	bool useFixedBaroCorrFromMap : 1 {};
	/**
	 * In Constant mode, timing is automatically tapered to running as RPM increases.
	 * In Table mode, the "Cranking ignition advance" table is used directly.
	offset 1480 bit 13 */
	bool useSeparateAdvanceForCranking : 1 {};
	/**
	 * This enables the various ignition corrections during cranking (IAT, CLT and PID idle).
	 * You probably don't need this.
	offset 1480 bit 14 */
	bool useAdvanceCorrectionsForCranking : 1 {};
	/**
	 * Enable flex-fuel compensation for engine start. When on (and a flex fuel sensor is present) the cranking coolant multiplier and the priming pulse mass each come from a 2D table over coolant and ethanol % (crankingFuelFlexTable / primeFlexTable, 4-row ethanol axis) instead of their 1D coolant curves. When off, the 1D curves (crankingFuelCoef / primeValues) are used.
	offset 1480 bit 15 */
	bool flexCranking : 1 {};
	/**
	 * Shared CLT/ethanol compensation for additive TPS AE and wall-film tau/beta. AE multiplier applies only to MS/Percent Adder. tau/beta apply in every AE strategy and Basic/Advanced. Requires a registered ethanol sensor. Does not control base stoichiometry, cranking or priming.
	offset 1480 bit 16 */
	bool flexFuelTransientComp : 1 {};
	/**
	 * This flag allows to use a special 'PID Multiplier' table (0.0-1.0) to compensate for nonlinear nature of IAC-RPM controller
	offset 1480 bit 17 */
	bool useIacPidMultTable : 1 {};
	/**
	offset 1480 bit 18 */
	bool isBoostControlEnabled : 1 {};
	/**
	 * Gradually interpolates the ignition timing from the base timing table value down to the target "Absolute Timing at Launch" value, starting from the beginning of the launch window.
	offset 1480 bit 19 */
	bool launchSmoothRetard : 1 {};
	/**
	 * Some engines are OK running semi-random sequential while other engine require phase synchronization
	offset 1480 bit 20 */
	bool isPhaseSyncRequiredForIgnition : 1 {};
	/**
	 * If enabled, use a curve for RPM limit (based on coolant temperature) instead of a constant value.
	offset 1480 bit 21 */
	bool useCltBasedRpmLimit : 1 {};
	/**
	 * If enabled, don't wait for engine start to heat O2 sensors.
	 * WARNING: this will reduce the life of your sensor, as condensation in the exhaust from a cold start can crack the sensing element.
	offset 1480 bit 22 */
	bool forceO2Heating : 1 {};
	/**
	 * If increased VVT duty cycle increases the indicated VVT angle, set this to 'advance'. If it decreases, set this to 'retard'. Most intake cams use 'advance', and most exhaust cams use 'retard'.
	offset 1480 bit 23 */
	bool invertVvtControlIntake : 1 {};
	/**
	 * If increased VVT duty cycle increases the indicated VVT angle, set this to 'advance'. If it decreases, set this to 'retard'. Most intake cams use 'advance', and most exhaust cams use 'retard'.
	offset 1480 bit 24 */
	bool invertVvtControlExhaust : 1 {};
	/**
	offset 1480 bit 25 */
	bool useBiQuadOnAuxSpeedSensors : 1 {};
	/**
	offset 1480 bit 26 */
	bool stepper_dc_use_two_wires : 1 {};
	/**
	offset 1480 bit 27 */
	bool watchOutForLinearTime : 1 {};
	/**
	 * Only write the SD log while trigger conditions are met (start/stop). Off = always log, the current behavior.
	offset 1480 bit 28 */
	bool sdCardConditionalLogging : 1 {};
	/**
	 * Compensated MAP: in Speed Density mode, normalize MAP by barometric pressure before it is used as a table load axis.
	 * MAP_ref = MAP / (baro / 101.325 kPa) feeds the VE lookup and the fuel/spark load axes, so the same table cells are hit regardless of altitude (WOT reads ~100 kPa at any elevation).
	 * The physical air mass calculation still uses actual MAP. Requires a barometric pressure sensor; without a valid baro reading no compensation is applied.
	 * Works together with the Barometric pressure correction table, which serves a different goal: this setting keeps table lookups stable across altitude, while the baro table multiplies fueling for exhaust-side scavenging effects. Either or both can be used.
	offset 1480 bit 29 */
	bool useCompensatedMap : 1 {};
	/**
	offset 1480 bit 30 */
	bool unusedBit_553_30 : 1 {};
	/**
	offset 1480 bit 31 */
	bool unusedBit_553_31 : 1 {};
	/**
	 * Start logging at/above this RPM
	 * units: rpm
	 * offset 1484
	 */
	uint16_t sdLogStartRpm;
	/**
	 * Stop logging below this RPM. Set below 'start' for hysteresis
	 * units: rpm
	 * offset 1486
	 */
	uint16_t sdLogStopRpm;
	/**
	 * Keep logging this many seconds after RPM drops below the stop threshold
	 * units: sec
	 * offset 1488
	 */
	uint8_t sdLogStopDelay;
	/**
	 * Also require TPS at/above this to start logging (0 = ignore)
	 * units: %
	 * offset 1489
	 */
	uint8_t sdLogMinTps;
	/**
	 * Also require MAP at/above this to start logging (0 = ignore)
	 * units: kPa
	 * offset 1490
	 */
	uint16_t sdLogMinMap;
	/**
	 * Also require vehicle speed at/above this to start logging (0 = ignore)
	 * units: kph
	 * offset 1492
	 */
	uint8_t sdLogMinVss;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1493
	 */
	uint8_t alignmentFill_at_1493[1] = {};
	/**
	 * Optional toggle button to start/stop logging (press on, press off)
	 * offset 1494
	 */
	switch_input_pin_e sdLogTriggerPin;
	/**
	 * offset 1496
	 */
	pin_input_mode_e sdLogTriggerPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1497
	 */
	uint8_t alignmentFill_at_1497[3] = {};
	/**
	 * units: count
	 * offset 1500
	 */
	uint32_t engineChartSize;
	/**
	 * units: mult
	 * offset 1504
	 */
	float turboSpeedSensorMultiplier;
	/**
	 * Idle target speed when A/C is enabled. Some cars need the extra speed to keep the AC efficient while idling.
	 * units: RPM
	 * offset 1508
	 */
	int16_t acIdleRpmTarget;
	/**
	 * units: seconds
	 * offset 1510
	 */
	int16_t warningPeriod;
	/**
	 * units: angle
	 * offset 1512
	 */
	float knockDetectionWindowStart;
	/**
	 * units: ms
	 * offset 1516
	 */
	float idleStepperReactionTime;
	/**
	 * units: count
	 * offset 1520
	 */
	int idleStepperTotalSteps;
	/**
	 * Pedal position to realize that we need to reduce torque when the trigger pin is triggered
	 * offset 1524
	 */
	int torqueReductionArmingApp;
	/**
	 * Reference Torque value
	 * units: Nm
	 * offset 1528
	 */
	float referenceTorqueForGenerator;
	/**
	 * kPa/psi value at which Reference Torque is archived
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 1532
	 */
	float referenceMapForGenerator;
	/**
	 * offset 1536
	 */
	float referenceVeForGenerator;
	/**
	 * Duration in ms or duty cycle depending on selected mode
	 * offset 1540
	 */
	float tachPulseDuractionMs;
	/**
	 * Evaporation time constant for the Basic fuel-film model, in seconds. Higher values make the film respond more slowly. This is an exponential time constant, not the time for all deposited fuel to evaporate. Effective values below 0.01 bypass compensation.
	 * units: Seconds
	 * offset 1544
	 */
	float wwaeTau;
	/**
	 * offset 1548
	 */
	pid_s alternatorControl;
	/**
	 * offset 1568
	 */
	pid_s etb;
	/**
	 * RPM range above upper limit for extra air taper
	 * units: RPM
	 * offset 1588
	 */
	int16_t airTaperRpmRange;
	/**
	 * offset 1590
	 */
	brain_input_pin_e turboSpeedSensorInputPin;
	/**
	 * Closed voltage for primary throttle position sensor
	 * offset 1592
	 */
	tps_limit_t tps2Min;
	/**
	 * Fully opened voltage for primary throttle position sensor
	 * offset 1594
	 */
	tps_limit_t tps2Max;
	/**
	 * See also startStopButtonPin
	 * offset 1596
	 */
	output_pin_e starterControlPin;
	/**
	 * offset 1598
	 */
	pin_input_mode_e startStopButtonMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1599
	 */
	uint8_t alignmentFill_at_1599[1] = {};
	/**
	 * offset 1600
	 */
	Gpio mc33816_flag0;
	/**
	 * offset 1602
	 */
	scaled_channel<uint16_t, 1000, 1> tachPulsePerRev;
	/**
	 * kPa/psi value which is too low to be true
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 1604
	 */
	float mapErrorDetectionTooLow;
	/**
	 * kPa/psi value which is too high to be true
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 1608
	 */
	float mapErrorDetectionTooHigh;
	/**
	 * How long to wait for the spark to fire before recharging the coil for another spark.
	 * units: ms
	 * offset 1612
	 */
	scaled_channel<uint16_t, 1000, 1> multisparkSparkDuration;
	/**
	 * This sets the dwell time for subsequent sparks. The main spark's dwell is set by the dwell table.
	 * units: ms
	 * offset 1614
	 */
	scaled_channel<uint16_t, 1000, 1> multisparkDwell;
	/**
	 * See cltIdleRpmBins
	 * offset 1616
	 */
	pid_s idleRpmPid;
	/**
	 * Fraction of injected fuel deposited on the wall in the Basic model. 0.20 represents 20%. Larger values increase modeled deposition. Effective values below 0.01 bypass compensation. Downstream controller limits still apply.
	 * units: Fraction
	 * offset 1636
	 */
	float wwaeBeta;
	/**
	 * See also EFI_CONSOLE_RX_BRAIN_PIN
	 * offset 1640
	 */
	Gpio binarySerialTxPin;
	/**
	 * offset 1642
	 */
	Gpio binarySerialRxPin;
	/**
	 * offset 1644
	 */
	Gpio auxValves[AUX_DIGITAL_VALVE_COUNT] = {};
	/**
	 * offset 1648
	 */
	switch_input_pin_e tcuUpshiftButtonPin;
	/**
	 * offset 1650
	 */
	switch_input_pin_e tcuDownshiftButtonPin;
	/**
	 * units: volts
	 * offset 1652
	 */
	float throttlePedalUpVoltage;
	/**
	 * Pedal in the floor
	 * units: volts
	 * offset 1656
	 */
	float throttlePedalWOTVoltage;
	/**
	 * on IGN voltage detection turn fuel pump on to build fuel pressure
	 * units: seconds
	 * offset 1660
	 */
	int16_t startUpFuelPumpDuration;
	/**
	 * larger value = larger intake manifold volume
	 * offset 1662
	 */
	uint16_t mafFilterParameter;
	/**
	 * If the RPM closer to target than this value, disable closed loop idle correction to prevent oscillation
	 * units: RPM
	 * offset 1664
	 */
	int16_t idlePidRpmDeadZone;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1666
	 */
	uint8_t alignmentFill_at_1666[2] = {};
	/**
	 * See Over/Undervoltage Shutdown/Retry bit in documentation
	offset 1668 bit 0 */
	bool mc33810DisableRecoveryMode : 1 {};
	/**
	offset 1668 bit 1 */
	bool mc33810Gpgd0Mode : 1 {};
	/**
	offset 1668 bit 2 */
	bool mc33810Gpgd1Mode : 1 {};
	/**
	offset 1668 bit 3 */
	bool mc33810Gpgd2Mode : 1 {};
	/**
	offset 1668 bit 4 */
	bool mc33810Gpgd3Mode : 1 {};
	/**
	 * Send out board statistics
	offset 1668 bit 5 */
	bool enableExtendedCanBroadcast : 1 {};
	/**
	 * global_can_data performance hack
	offset 1668 bit 6 */
	bool luaCanRxWorkaround : 1 {};
	/**
	offset 1668 bit 7 */
	bool flexSensorInverted : 1 {};
	/**
	offset 1668 bit 8 */
	bool useHardSkipInTraction : 1 {};
	/**
	 * Use Aux Speed 1 as one of speeds for wheel slip ratio?
	offset 1668 bit 9 */
	bool useAuxSpeedForSlipRatio : 1 {};
	/**
	 * VSS and Aux Speed 1 or Aux Speed 1 with Aux Speed 2?
	offset 1668 bit 10 */
	bool useVssAsSecondWheelSpeed : 1 {};
	/**
	offset 1668 bit 11 */
	bool is_enabled_spi_5 : 1 {};
	/**
	offset 1668 bit 12 */
	bool is_enabled_spi_6 : 1 {};
	/**
	 * AEM X-Series EGT gauge kit or rusEFI EGT sensor from Wideband controller
	offset 1668 bit 13 */
	bool enableAemXSeriesEgt : 1 {};
	/**
	offset 1668 bit 14 */
	bool startRequestPinInverted : 1 {};
	/**
	offset 1668 bit 15 */
	bool tcu_rangeSensorPulldown : 1 {};
	/**
	offset 1668 bit 16 */
	bool devBit01 : 1 {};
	/**
	offset 1668 bit 17 */
	bool devBit0 : 1 {};
	/**
	offset 1668 bit 18 */
	bool devBit1 : 1 {};
	/**
	offset 1668 bit 19 */
	bool devBit2 : 1 {};
	/**
	offset 1668 bit 20 */
	bool devBit3 : 1 {};
	/**
	offset 1668 bit 21 */
	bool devBit4 : 1 {};
	/**
	offset 1668 bit 22 */
	bool devBit5 : 1 {};
	/**
	offset 1668 bit 23 */
	bool devBit6 : 1 {};
	/**
	offset 1668 bit 24 */
	bool devBit7 : 1 {};
	/**
	offset 1668 bit 25 */
	bool invertExhaustCamVVTSignal : 1 {};
	/**
	 * "Available via TS Plugin see https://rusefi.com/s/knock"
	offset 1668 bit 26 */
	bool enableKnockSpectrogram : 1 {};
	/**
	offset 1668 bit 27 */
	bool enableKnockSpectrogramFilter : 1 {};
	/**
	offset 1668 bit 28 */
	bool unusedBit_634_28 : 1 {};
	/**
	offset 1668 bit 29 */
	bool unusedBit_634_29 : 1 {};
	/**
	offset 1668 bit 30 */
	bool unusedBit_634_30 : 1 {};
	/**
	offset 1668 bit 31 */
	bool unusedBit_634_31 : 1 {};
	/**
	 * This value is an added for base idle value. Idle Value added when coasting and transitioning into idle.
	 * units: percent
	 * offset 1672
	 */
	int16_t iacByTpsTaper;
	/**
	 * offset 1674
	 */
	Gpio accelerometerCsPin;
	/**
	 * Below this speed, disable DFCO. Use this to prevent jerkiness from fuel enable/disable in low gears.
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 1676
	 */
	uint8_t coastingFuelCutVssLow;
	/**
	 * Above this speed, allow DFCO. Use this to prevent jerkiness from fuel enable/disable in low gears.
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 1677
	 */
	uint8_t coastingFuelCutVssHigh;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1678
	 */
	uint8_t alignmentFill_at_1678[2] = {};
	/**
	 * Acceleration is detected when the largest signed TPS change between adjacent samples in the history exceeds this threshold. Units are TPS percentage points per sample (50 ms), not percent per second or total change over the lookback window. A change from 10% to 20% is 10 percentage points.
	 * units: %/sample
	 * offset 1680
	 */
	float tpsAccelEnrichmentThreshold;
	/**
	 * offset 1684
	 */
	brain_input_pin_e auxSpeedSensorInputPin[AUX_SPEED_SENSOR_COUNT] = {};
	/**
	 * offset 1688
	 */
	uint8_t totalGearsCount;
	/**
	 * Selects which point of the nominal injector pulse follows the Injection Timing table: End, Start, or Center.
	 * Table angles are crank degrees relative to each cylinder's compression TDC. Negative = before TDC, positive = after TDC.
	 * End/Center modes advance the start by the full/half pulse duration. See Injection Timing table help for examples.
	 * offset 1689
	 */
	InjectionTimingMode injectionTimingMode;
	/**
	 * See http://rusefi.com/s/debugmode
	 * offset 1690
	 */
	debug_mode_e debugMode;
	/**
	 * Additional idle % when fan #1 is active
	 * units: %
	 * offset 1691
	 */
	uint8_t fan1ExtraIdle;
	/**
	 * Band rate for primary TTL
	 * units: BPs
	 * offset 1692
	 */
	uint32_t uartConsoleSerialSpeed;
	/**
	 * units: volts
	 * offset 1696
	 */
	float throttlePedalSecondaryUpVoltage;
	/**
	 * Pedal in the floor
	 * units: volts
	 * offset 1700
	 */
	float throttlePedalSecondaryWOTVoltage;
	/**
	 * offset 1704
	 */
	can_baudrate_e canBaudRate;
	/**
	 * Override the Y axis (load) value used for the VE table.
	 * Advanced users only: If you aren't sure you need this, you probably don't need this.
	 * offset 1705
	 */
	ve_override_e veOverrideMode;
	/**
	 * offset 1706
	 */
	can_baudrate_e can2BaudRate;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1707
	 */
	uint8_t alignmentFill_at_1707[1] = {};
	/**
	 * Allow OpenBLT on Primary CAN
	offset 1708 bit 0 */
	bool canOpenBLT : 1 {};
	/**
	offset 1708 bit 1 */
	bool unusedBit_657_1 : 1 {};
	/**
	offset 1708 bit 2 */
	bool unusedBit_657_2 : 1 {};
	/**
	offset 1708 bit 3 */
	bool unusedBit_657_3 : 1 {};
	/**
	offset 1708 bit 4 */
	bool unusedBit_657_4 : 1 {};
	/**
	offset 1708 bit 5 */
	bool unusedBit_657_5 : 1 {};
	/**
	offset 1708 bit 6 */
	bool unusedBit_657_6 : 1 {};
	/**
	offset 1708 bit 7 */
	bool unusedBit_657_7 : 1 {};
	/**
	offset 1708 bit 8 */
	bool unusedBit_657_8 : 1 {};
	/**
	offset 1708 bit 9 */
	bool unusedBit_657_9 : 1 {};
	/**
	offset 1708 bit 10 */
	bool unusedBit_657_10 : 1 {};
	/**
	offset 1708 bit 11 */
	bool unusedBit_657_11 : 1 {};
	/**
	offset 1708 bit 12 */
	bool unusedBit_657_12 : 1 {};
	/**
	offset 1708 bit 13 */
	bool unusedBit_657_13 : 1 {};
	/**
	offset 1708 bit 14 */
	bool unusedBit_657_14 : 1 {};
	/**
	offset 1708 bit 15 */
	bool unusedBit_657_15 : 1 {};
	/**
	offset 1708 bit 16 */
	bool unusedBit_657_16 : 1 {};
	/**
	offset 1708 bit 17 */
	bool unusedBit_657_17 : 1 {};
	/**
	offset 1708 bit 18 */
	bool unusedBit_657_18 : 1 {};
	/**
	offset 1708 bit 19 */
	bool unusedBit_657_19 : 1 {};
	/**
	offset 1708 bit 20 */
	bool unusedBit_657_20 : 1 {};
	/**
	offset 1708 bit 21 */
	bool unusedBit_657_21 : 1 {};
	/**
	offset 1708 bit 22 */
	bool unusedBit_657_22 : 1 {};
	/**
	offset 1708 bit 23 */
	bool unusedBit_657_23 : 1 {};
	/**
	offset 1708 bit 24 */
	bool unusedBit_657_24 : 1 {};
	/**
	offset 1708 bit 25 */
	bool unusedBit_657_25 : 1 {};
	/**
	offset 1708 bit 26 */
	bool unusedBit_657_26 : 1 {};
	/**
	offset 1708 bit 27 */
	bool unusedBit_657_27 : 1 {};
	/**
	offset 1708 bit 28 */
	bool unusedBit_657_28 : 1 {};
	/**
	offset 1708 bit 29 */
	bool unusedBit_657_29 : 1 {};
	/**
	offset 1708 bit 30 */
	bool unusedBit_657_30 : 1 {};
	/**
	offset 1708 bit 31 */
	bool unusedBit_657_31 : 1 {};
	/**
	 * Override the Y axis (load) value used for the AFR table.
	 * Advanced users only: If you aren't sure you need this, you probably don't need this.
	 * offset 1712
	 */
	load_override_e afrOverrideMode;
	/**
	 * units: A
	 * offset 1713
	 */
	scaled_channel<uint8_t, 10, 1> mc33_hpfp_i_peak;
	/**
	 * units: A
	 * offset 1714
	 */
	scaled_channel<uint8_t, 10, 1> mc33_hpfp_i_hold;
	/**
	 * How long to deactivate power when hold current is reached before applying power again
	 * units: us
	 * offset 1715
	 */
	uint8_t mc33_hpfp_i_hold_off;
	/**
	 * Maximum amount of time the solenoid can be active before assuming a programming error
	 * units: ms
	 * offset 1716
	 */
	uint8_t mc33_hpfp_max_hold;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1717
	 */
	uint8_t alignmentFill_at_1717[3] = {};
	/**
	 * Enable if DC-motor driver (H-bridge) inverts the signals (eg. RZ7899 on Hellen boards)
	offset 1720 bit 0 */
	bool stepperDcInvertedPins : 1 {};
	/**
	 * Select whether to configure injector flow in volumetric flow (default, cc/min) or mass flow (g/s).
	offset 1720 bit 1 */
	bool injectorFlowAsMassFlow : 1 {};
	/**
	offset 1720 bit 2 */
	bool kLineDoHondaSend : 1 {};
	/**
	 * ListenMode is about acknowledging CAN traffic on the protocol level. Different from canWriteEnabled
	offset 1720 bit 3 */
	bool can1ListenMode : 1 {};
	/**
	offset 1720 bit 4 */
	bool can2ListenMode : 1 {};
	/**
	offset 1720 bit 5 */
	bool unusedBit_699_5 : 1 {};
	/**
	offset 1720 bit 6 */
	bool unusedBit_699_6 : 1 {};
	/**
	offset 1720 bit 7 */
	bool unusedBit_699_7 : 1 {};
	/**
	offset 1720 bit 8 */
	bool unusedBit_699_8 : 1 {};
	/**
	offset 1720 bit 9 */
	bool unusedBit_699_9 : 1 {};
	/**
	offset 1720 bit 10 */
	bool unusedBit_699_10 : 1 {};
	/**
	offset 1720 bit 11 */
	bool unusedBit_699_11 : 1 {};
	/**
	offset 1720 bit 12 */
	bool unusedBit_699_12 : 1 {};
	/**
	offset 1720 bit 13 */
	bool unusedBit_699_13 : 1 {};
	/**
	offset 1720 bit 14 */
	bool unusedBit_699_14 : 1 {};
	/**
	offset 1720 bit 15 */
	bool unusedBit_699_15 : 1 {};
	/**
	offset 1720 bit 16 */
	bool unusedBit_699_16 : 1 {};
	/**
	offset 1720 bit 17 */
	bool unusedBit_699_17 : 1 {};
	/**
	offset 1720 bit 18 */
	bool unusedBit_699_18 : 1 {};
	/**
	offset 1720 bit 19 */
	bool unusedBit_699_19 : 1 {};
	/**
	offset 1720 bit 20 */
	bool unusedBit_699_20 : 1 {};
	/**
	offset 1720 bit 21 */
	bool unusedBit_699_21 : 1 {};
	/**
	offset 1720 bit 22 */
	bool unusedBit_699_22 : 1 {};
	/**
	offset 1720 bit 23 */
	bool unusedBit_699_23 : 1 {};
	/**
	offset 1720 bit 24 */
	bool unusedBit_699_24 : 1 {};
	/**
	offset 1720 bit 25 */
	bool unusedBit_699_25 : 1 {};
	/**
	offset 1720 bit 26 */
	bool unusedBit_699_26 : 1 {};
	/**
	offset 1720 bit 27 */
	bool unusedBit_699_27 : 1 {};
	/**
	offset 1720 bit 28 */
	bool unusedBit_699_28 : 1 {};
	/**
	offset 1720 bit 29 */
	bool unusedBit_699_29 : 1 {};
	/**
	offset 1720 bit 30 */
	bool unusedBit_699_30 : 1 {};
	/**
	offset 1720 bit 31 */
	bool unusedBit_699_31 : 1 {};
	/**
	 * Angle of tooth detection within engine phase cycle
	 * units: angle
	 * offset 1724
	 */
	uint16_t camDecoder2jzPosition;
	/**
	 * offset 1726
	 */
	mc33810maxDwellTimer_e mc33810maxDwellTimer;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1727
	 */
	uint8_t alignmentFill_at_1727[1] = {};
	/**
	 * Duration of each test pulse
	 * units: ms
	 * offset 1728
	 */
	scaled_channel<uint16_t, 100, 1> benchTestOnTime;
	/**
	 * units: %
	 * offset 1730
	 */
	uint8_t lambdaProtectionRestoreTps;
	/**
	 * units: %
	 * offset 1731
	 */
	scaled_channel<uint8_t, 1, 10> lambdaProtectionRestoreLoad;
	/**
	 * offset 1732
	 */
	pin_input_mode_e launchActivatePinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1733
	 */
	uint8_t alignmentFill_at_1733[1] = {};
	/**
	 * offset 1734
	 */
	Gpio can2TxPin;
	/**
	 * offset 1736
	 */
	Gpio can2RxPin;
	/**
	 * offset 1738
	 */
	pin_output_mode_e starterControlPinMode;
	/**
	 * offset 1739
	 */
	adc_channel_e wastegatePositionSensor;
	/**
	 * Override the Y axis (load) value used for the ignition table.
	 * Advanced users only: If you aren't sure you need this, you probably don't need this.
	 * offset 1740
	 */
	load_override_e ignOverrideMode;
	/**
	 * Select which fuel pressure sensor measures the pressure of the fuel at your injectors.
	 * offset 1741
	 */
	injector_pressure_type_e injectorPressureType;
	/**
	 * offset 1742
	 */
	output_pin_e hpfpValvePin;
	/**
	 * offset 1744
	 */
	pin_output_mode_e hpfpValvePinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1745
	 */
	uint8_t alignmentFill_at_1745[3] = {};
	/**
	 * Specifies the boost pressure allowed before triggering a cut. Setting this to 0 will DISABLE overboost cut.
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 1748
	 */
	float boostCutPressure;
	/**
	 * units: kg/h
	 * offset 1752
	 */
	scaled_channel<uint8_t, 1, 5> tchargeBins[16] = {};
	/**
	 * units: ratio
	 * offset 1768
	 */
	scaled_channel<uint8_t, 100, 1> tchargeValues[16] = {};
	/**
	 * Fixed timing, useful for TDC testing
	 * units: deg
	 * offset 1784
	 */
	float fixedTiming;
	/**
	 * MAP voltage for low point
	 * units: v
	 * offset 1788
	 */
	float mapLowValueVoltage;
	/**
	 * MAP voltage for low point
	 * units: v
	 * offset 1792
	 */
	float mapHighValueVoltage;
	/**
	 * EGO value correction
	 * units: value
	 * offset 1796
	 */
	float egoValueShift;
	/**
	 * VVT output solenoid pin for this cam
	 * offset 1800
	 */
	output_pin_e vvtPins[CAM_INPUTS_COUNT] = {};
	/**
	 * offset 1808
	 */
	scaled_channel<uint8_t, 200, 1> tChargeMinRpmMinTps;
	/**
	 * offset 1809
	 */
	scaled_channel<uint8_t, 200, 1> tChargeMinRpmMaxTps;
	/**
	 * offset 1810
	 */
	scaled_channel<uint8_t, 200, 1> tChargeMaxRpmMinTps;
	/**
	 * offset 1811
	 */
	scaled_channel<uint8_t, 200, 1> tChargeMaxRpmMaxTps;
	/**
	 * offset 1812
	 */
	pwm_freq_t vvtOutputFrequency;
	/**
	 * Minimim timing advance allowed. No spark on any cylinder will ever fire after this angle BTDC. For example, setting -10 here means no spark ever fires later than 10 deg ATDC. Note that this only concerns the primary spark: any trailing sparks or multispark may violate this constraint.
	 * units: deg BTDC
	 * offset 1814
	 */
	int8_t minimumIgnitionTiming;
	/**
	 * Maximum timing advance allowed. No spark on any cylinder will ever fire before this angle BTDC. For example, setting 45 here means no spark ever fires earlier than 45 deg BTDC
	 * units: deg BTDC
	 * offset 1815
	 */
	int8_t maximumIgnitionTiming;
	/**
	 * units: Hz
	 * offset 1816
	 */
	int alternatorPwmFrequency;
	/**
	 * offset 1820
	 */
	vvt_mode_e vvtMode[CAMS_PER_BANK] = {};
	/**
	 * Additional idle % when fan #2 is active
	 * units: %
	 * offset 1822
	 */
	uint8_t fan2ExtraIdle;
	/**
	 * Delay to allow fuel pressure to build before firing the priming pulse.
	 * units: sec
	 * offset 1823
	 */
	scaled_channel<uint8_t, 100, 1> primingDelay;
	/**
	 * offset 1824
	 */
	adc_channel_e auxAnalogInputs[LUA_ANALOG_INPUT_COUNT] = {};
	/**
	 * offset 1832
	 */
	output_pin_e trailingCoilPins[MAX_CYLINDER_COUNT] = {};
	/**
	 * offset 1856
	 */
	tle8888_mode_e tle8888mode;
	/**
	 * offset 1857
	 */
	pin_output_mode_e accelerometerCsPinMode;
	/**
	 * None = I have a MAP-referenced fuel pressure regulator
	 * Fixed rail pressure = I have an atmosphere-referenced fuel pressure regulator (returnless, typically)
	 * Sensed rail pressure = I have a fuel pressure sensor
	 *  HPFP fuel mass compensation = manual mode for GDI engines
	 * offset 1858
	 */
	injector_compensation_mode_e injectorCompensationMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 1859
	 */
	uint8_t alignmentFill_at_1859[1] = {};
	/**
	 * This is the pressure at which your injector flow is known.
	 * For example if your injectors flow 400cc/min at 3.5 bar, enter 350kpa/50.7psi here.
	 * This is gauge pressure/in reference to atmospheric.
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 1860
	 */
	float fuelReferencePressure;
	/**
	 * offset 1864
	 */
	ThermistorConf auxTempSensor1;
	/**
	 * offset 1896
	 */
	ThermistorConf auxTempSensor2;
	/**
	 * units: Deg
	 * offset 1928
	 */
	int16_t knockSamplingDuration;
	/**
	 * units: Hz
	 * offset 1930
	 */
	int16_t etbFreq;
	/**
	 * offset 1932
	 */
	pid_s etbWastegatePid;
	/**
	 * For micro-stepping, make sure that PWM frequency (etbFreq) is high enough
	 * offset 1952
	 */
	stepper_num_micro_steps_e stepperNumMicroSteps;
	/**
	 * Use to limit the current when the stepper motor is idle, not moving (100% = no limit)
	 * units: %
	 * offset 1953
	 */
	uint8_t stepperMinDutyCycle;
	/**
	 * Use to limit the max.current through the stepper motor (100% = no limit)
	 * units: %
	 * offset 1954
	 */
	uint8_t stepperMaxDutyCycle;
	/**
	 * offset 1955
	 */
	spi_device_e sdCardSpiDevice;
	/**
	 * per-cylinder ignition and fueling timing correction for uneven engines
	 * units: deg
	 * offset 1956
	 */
	angle_t timing_offset_cylinder[MAX_CYLINDER_COUNT] = {};
	/**
	 * units: seconds
	 * offset 2004
	 */
	float idlePidActivationTime;
	/**
	 * Minimum coolant temperature to activate VVT
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 2008
	 */
	int16_t vvtControlMinClt;
	/**
	 * offset 2010
	 */
	pin_mode_e spi1SckMode;
	/**
	 * Modes count be used for 3v<>5v integration using pull-ups/pull-downs etc.
	 * offset 2011
	 */
	pin_mode_e spi1MosiMode;
	/**
	 * offset 2012
	 */
	pin_mode_e spi1MisoMode;
	/**
	 * offset 2013
	 */
	pin_mode_e spi2SckMode;
	/**
	 * offset 2014
	 */
	pin_mode_e spi2MosiMode;
	/**
	 * offset 2015
	 */
	pin_mode_e spi2MisoMode;
	/**
	 * offset 2016
	 */
	pin_mode_e spi3SckMode;
	/**
	 * offset 2017
	 */
	pin_mode_e spi3MosiMode;
	/**
	 * offset 2018
	 */
	pin_mode_e spi3MisoMode;
	/**
	 * offset 2019
	 */
	pin_output_mode_e stepperEnablePinMode;
	/**
	 * ResetB
	 * offset 2020
	 */
	Gpio mc33816_rstb;
	/**
	 * offset 2022
	 */
	Gpio mc33816_driven;
	/**
	 * Brake pedal switch
	 * offset 2024
	 */
	switch_input_pin_e brakePedalPin;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2026
	 */
	uint8_t alignmentFill_at_2026[2] = {};
	/**
	 * VVT output PID
	 * TODO: rename to vvtPid
	 * offset 2028
	 */
	pid_s auxPid[CAMS_PER_BANK] = {};
	/**
	 * offset 2068
	 */
	float injectorCorrectionPolynomial[8] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 2100
	 */
	scaled_channel<int16_t, 1, 1> primeBins[PRIME_CURVE_COUNT] = {};
	/**
	 * offset 2116
	 */
	linear_sensor_s oilPressure;
	/**
	 * offset 2136
	 */
	spi_device_e accelerometerSpiDevice;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2137
	 */
	uint8_t alignmentFill_at_2137[1] = {};
	/**
	 * offset 2138
	 */
	Gpio stepperEnablePin;
	/**
	 * offset 2140
	 */
	Gpio tle8888_cs;
	/**
	 * offset 2142
	 */
	pin_output_mode_e tle8888_csPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2143
	 */
	uint8_t alignmentFill_at_2143[1] = {};
	/**
	 * offset 2144
	 */
	Gpio mc33816_cs;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2146
	 */
	uint8_t alignmentFill_at_2146[2] = {};
	/**
	 * units: hz
	 * offset 2148
	 */
	float auxFrequencyFilter;
	/**
	 * offset 2152
	 */
	sent_input_pin_e sentInputPins[SENT_INPUT_COUNT] = {};
	/**
	 * This sets the RPM above which fuel cut is active.
	 * units: rpm
	 * offset 2154
	 */
	int16_t coastingFuelCutRpmHigh;
	/**
	 * This sets the RPM below which fuel cut is deactivated, this prevents jerking or issues transitioning to idle
	 * units: rpm
	 * offset 2156
	 */
	int16_t coastingFuelCutRpmLow;
	/**
	 * Throttle position below which fuel cut is active. With an electronic throttle enabled, this checks against pedal position.
	 * units: %
	 * offset 2158
	 */
	int16_t coastingFuelCutTps;
	/**
	 * Fuel cutoff is disabled when the engine is cold.
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 2160
	 */
	int16_t coastingFuelCutClt;
	/**
	 * Increases PID reaction for RPM<target by adding extra percent to PID-error
	 * units: %
	 * offset 2162
	 */
	int16_t pidExtraForLowRpm;
	/**
	 * MAP value above which fuel injection is re-enabled.
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 2164
	 */
	int16_t coastingFuelCutMap;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2166
	 */
	uint8_t alignmentFill_at_2166[2] = {};
	/**
	 * offset 2168
	 */
	linear_sensor_s highPressureFuel;
	/**
	 * offset 2188
	 */
	linear_sensor_s lowPressureFuel;
	/**
	 * Heat transfer coefficient at zero flow.
	 * 0 means the air charge is fully heated to the same temperature as CLT.
	 * 1 means the air charge gains no heat, and enters the cylinder at the temperature measured by IAT.
	 * offset 2208
	 */
	float tChargeAirCoefMin;
	/**
	 * Heat transfer coefficient at high flow, as defined by "max air flow".
	 * 0 means the air charge is fully heated to the same temperature as CLT.
	 * 1 means the air charge gains no heat, and enters the cylinder at the temperature measured by IAT.
	 * offset 2212
	 */
	float tChargeAirCoefMax;
	/**
	 * High flow point for heat transfer estimation.
	 * Set this to perhaps 50-75% of your maximum airflow at wide open throttle.
	 * units: kg/h
	 * offset 2216
	 */
	float tChargeAirFlowMax;
	/**
	 * Maximum allowed rate of increase allowed for the estimated charge temperature
	 * units: deg/sec
	 * offset 2220
	 */
	float tChargeAirIncrLimit;
	/**
	 * Maximum allowed rate of decrease allowed for the estimated charge temperature
	 * units: deg/sec
	 * offset 2224
	 */
	float tChargeAirDecrLimit;
	/**
	 * iTerm min value
	 * offset 2228
	 */
	int16_t etb_iTermMin;
	/**
	 * iTerm max value
	 * offset 2230
	 */
	int16_t etb_iTermMax;
	/**
	 * See useIdleTimingPidControl
	 * offset 2232
	 */
	pid_s idleTimingPid;
	/**
	 * When entering idle, and the PID settings are aggressive, it's good to make a soft entry upon entering closed loop
	 * offset 2252
	 */
	float idleTimingSoftEntryTime;
	/**
	 * offset 2256
	 */
	pin_input_mode_e torqueReductionTriggerPinMode;
	/**
	 * offset 2257
	 */
	torqueReductionActivationMode_e torqueReductionActivationMode;
	/**
	 * Spread each additive enrichment portion evenly across this number of engine cycles. Higher values reduce delivery per cycle and spread it longer. Period 1 and divisor 1 disable fractional spreading. Ignored by MAP Prediction and Lua.
	 * units: cycles
	 * offset 2258
	 */
	int16_t tpsAccelFractionPeriod;
	/**
	 * Divide accumulated additive enrichment into diminishing portions. 1 delivers a full portion. Larger values reduce the initial delivery and extend the tail. With period 1 and divisor 2: 1/2, 1/4, 1/8. Ignored by MAP Prediction and Lua.
	 * units: coef
	 * offset 2260
	 */
	float tpsAccelFractionDivisor;
	/**
	 * offset 2264
	 */
	spi_device_e tle8888spiDevice;
	/**
	 * offset 2265
	 */
	spi_device_e mc33816spiDevice;
	/**
	 * iTerm min value
	 * offset 2266
	 */
	int16_t idlerpmpid_iTermMin;
	/**
	 * offset 2268
	 */
	spi_device_e tle6240spiDevice;
	/**
	 * Stoichiometric ratio for your primary fuel. When Flex Fuel is enabled, this value is used when the Flex Fuel sensor indicates E0.
	 * E0 = 14.7
	 * E10 = 14.1
	 * E85 = 9.9
	 * E100 = 9.0
	 * units: :1
	 * offset 2269
	 */
	scaled_channel<uint8_t, 10, 1> stoichRatioPrimary;
	/**
	 * iTerm max value
	 * offset 2270
	 */
	int16_t idlerpmpid_iTermMax;
	/**
	 * This sets the range of the idle control on the ETB. At 100% idle position, the value specified here sets the base ETB position. Can also be interpreted as the maximum allowed TPS% Opening for Idle Control.
	 * units: %
	 * offset 2272
	 */
	float etbIdleThrottleRange;
	/**
	 * Select which fuel correction bank this cylinder belongs to. Group cylinders that share the same O2 sensor
	 * offset 2276
	 */
	uint8_t cylinderBankSelect[MAX_CYLINDER_COUNT] = {};
	/**
	 * units: mg
	 * offset 2288
	 */
	scaled_channel<uint8_t, 1, 5> primeValues[PRIME_CURVE_COUNT] = {};
	/**
	 * Ethanol % axis (Y) for primeFlexTable.
	 * units: %
	 * offset 2296
	 */
	uint8_t primeFlexBins[PRIME_FLEX_SIZE] = {};
	/**
	 * Priming pulse fuel mass as a function of coolant (X axis, shared primeBins) and ethanol % (Y axis, primeFlexBins). Used instead of primeValues when flexCranking is enabled and a flex sensor is present.
	 * units: mg
	 * offset 2300
	 */
	scaled_channel<uint8_t, 1, 5> primeFlexTable[PRIME_FLEX_SIZE][PRIME_CURVE_COUNT] = {};
	/**
	 * Trigger comparator center point voltage
	 * units: V
	 * offset 2332
	 */
	scaled_channel<uint8_t, 50, 1> triggerCompCenterVolt;
	/**
	 * Trigger comparator hysteresis voltage (Min)
	 * units: V
	 * offset 2333
	 */
	scaled_channel<uint8_t, 50, 1> triggerCompHystMin;
	/**
	 * Trigger comparator hysteresis voltage (Max)
	 * units: V
	 * offset 2334
	 */
	scaled_channel<uint8_t, 50, 1> triggerCompHystMax;
	/**
	 * VR-sensor saturation RPM
	 * units: RPM
	 * offset 2335
	 */
	scaled_channel<uint8_t, 1, 50> triggerCompSensorSatRpm;
	/**
	 * units: ratio
	 * offset 2336
	 */
	scaled_channel<uint16_t, 100, 1> tractionControlSlipBins[TRACTION_CONTROL_ETB_DROP_SLIP_SIZE] = {};
	/**
	 * units: RPM
	 * offset 2348
	 */
	uint8_t tractionControlSpeedBins[TRACTION_CONTROL_ETB_DROP_SPEED_SIZE] = {};
	/**
	 * offset 2354
	 */
	can_vss_nbc_e canVssNbcType;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2355
	 */
	uint8_t alignmentFill_at_2355[1] = {};
	/**
	 * offset 2356
	 */
	gppwm_channel gppwm[GPPWM_CHANNELS] = {};
	/**
	 * Boost Current
	 * units: mA
	 * offset 2788
	 */
	uint16_t mc33_i_boost;
	/**
	 * Peak Current
	 * units: mA
	 * offset 2790
	 */
	uint16_t mc33_i_peak;
	/**
	 * Hold Current
	 * units: mA
	 * offset 2792
	 */
	uint16_t mc33_i_hold;
	/**
	 * Maximum allowed boost phase time. If the injector current doesn't reach the threshold before this time elapses, it is assumed that the injector is missing or has failed open circuit.
	 * units: us
	 * offset 2794
	 */
	uint16_t mc33_t_max_boost;
	/**
	 * units: us
	 * offset 2796
	 */
	uint16_t mc33_t_peak_off;
	/**
	 * Peak phase duration
	 * units: us
	 * offset 2798
	 */
	uint16_t mc33_t_peak_tot;
	/**
	 * units: us
	 * offset 2800
	 */
	uint16_t mc33_t_bypass;
	/**
	 * units: us
	 * offset 2802
	 */
	uint16_t mc33_t_hold_off;
	/**
	 * Hold phase duration
	 * units: us
	 * offset 2804
	 */
	uint16_t mc33_t_hold_tot;
	/**
	 * offset 2806
	 */
	pin_input_mode_e tcuUpshiftButtonPinMode;
	/**
	 * offset 2807
	 */
	pin_input_mode_e tcuDownshiftButtonPinMode;
	/**
	 * offset 2808
	 */
	pin_input_mode_e acSwitchMode;
	/**
	 * offset 2809
	 */
	pin_output_mode_e tcu_solenoid_mode[TCU_SOLENOID_COUNT] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2815
	 */
	uint8_t alignmentFill_at_2815[1] = {};
	/**
	 * units: ratio
	 * offset 2816
	 */
	float triggerGapOverrideFrom[GAP_TRACKING_LENGTH] = {};
	/**
	 * units: ratio
	 * offset 2888
	 */
	float triggerGapOverrideTo[GAP_TRACKING_LENGTH] = {};
	/**
	 * Below this RPM, use camshaft information to synchronize the crank's position for full sequential operation. Use this if your cam sensor does weird things at high RPM. Set to 0 to disable, and always use cam to help sync crank.
	 * units: rpm
	 * offset 2960
	 */
	scaled_channel<uint8_t, 1, 50> maxCamPhaseResolveRpm;
	/**
	 * Delay before cutting fuel. Set to 0 to cut immediately with no delay. May cause rumbles and pops out of your exhaust...
	 * units: sec
	 * offset 2961
	 */
	scaled_channel<uint8_t, 10, 1> dfcoDelay;
	/**
	 * Delay before engaging the AC compressor. Set to 0 to engage immediately with no delay. Use this to prevent bogging at idle when AC engages.
	 * units: sec
	 * offset 2962
	 */
	scaled_channel<uint8_t, 10, 1> acDelay;
	/**
	 * offset 2963
	 */
	tChargeMode_e tChargeMode;
	/**
	 * units: mg
	 * offset 2964
	 */
	scaled_channel<uint16_t, 1000, 1> fordInjectorSmallPulseBreakPoint;
	/**
	 * Threshold in ETB error (target vs. actual) above which the jam timer is started. If the timer reaches the time specified in the jam detection timeout period, the throttle is considered jammed, and engine operation limited.
	 * units: %
	 * offset 2966
	 */
	uint8_t etbJamDetectThreshold;
	/**
	 * units: lobes/cam
	 * offset 2967
	 */
	uint8_t hpfpCamLobes;
	/**
	 * offset 2968
	 */
	hpfp_cam_e hpfpCam;
	/**
	 * Low engine speed for A/C. Larger engines can survive lower values
	 * units: RPM
	 * offset 2969
	 */
	scaled_channel<int8_t, 1, 10> acLowRpmLimit;
	/**
	 * If the requested activation time is below this angle, don't bother running the pump
	 * units: deg
	 * offset 2970
	 */
	uint8_t hpfpMinAngle;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 2971
	 */
	uint8_t alignmentFill_at_2971[1] = {};
	/**
	 * Size of the pump chamber in cc. Typical Bosch HDP5 has a 9.0mm diameter, typical BMW N* stroke is 4.4mm.
	 * units: cc
	 * offset 2972
	 */
	scaled_channel<uint16_t, 1000, 1> hpfpPumpVolume;
	/**
	 * How long to keep the valve activated (in order to allow the pump to build pressure and keep the valve open on its own)
	 * https://rusefi.com/forum/viewtopic.php?t=2192
	 * units: deg
	 * offset 2974
	 */
	uint8_t hpfpActivationAngle;
	/**
	 * offset 2975
	 */
	uint8_t issFilterReciprocal;
	/**
	 * units: %/kPa
	 * offset 2976
	 */
	scaled_channel<uint16_t, 1000, 1> hpfpPidP;
	/**
	 * units: %/kPa/lobe
	 * offset 2978
	 */
	scaled_channel<uint16_t, 100000, 1> hpfpPidI;
	/**
	 * iTerm min value
	 * offset 2980
	 */
	int16_t hpfpPid_iTermMin;
	/**
	 * iTerm max value
	 * offset 2982
	 */
	int16_t hpfpPid_iTermMax;
	/**
	 * The fastest rate the target pressure can be reduced by. This is because HPFP have no way to bleed off pressure other than injecting fuel.
	 * units: kPa/s
	 * offset 2984
	 */
	uint16_t hpfpTargetDecay;
	/**
	 * offset 2986
	 */
	output_pin_e stepper_raw_output[4] = {};
	/**
	 * units: ratio
	 * offset 2994
	 */
	scaled_channel<uint16_t, 100, 1> gearRatio[TCU_GEAR_COUNT] = {};
	/**
	 * We need to give engine time to build oil pressure without diverting it to VVT
	 * units: ms
	 * offset 3014
	 */
	uint16_t vvtActivationDelayMs;
	/**
	 * offset 3016
	 */
	GearControllerMode gearControllerMode;
	/**
	 * offset 3017
	 */
	TransmissionControllerMode transmissionControllerMode;
	/**
	 * During revolution where ACR should be disabled at what specific angle to disengage
	 * units: deg
	 * offset 3018
	 */
	uint16_t acrDisablePhase;
	/**
	 * offset 3020
	 */
	linear_sensor_s auxLinear1;
	/**
	 * offset 3040
	 */
	linear_sensor_s auxLinear2;
	/**
	 * offset 3060
	 */
	output_pin_e tcu_tcc_onoff_solenoid;
	/**
	 * offset 3062
	 */
	pin_output_mode_e tcu_tcc_onoff_solenoid_mode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3063
	 */
	uint8_t alignmentFill_at_3063[1] = {};
	/**
	 * offset 3064
	 */
	output_pin_e tcu_tcc_pwm_solenoid;
	/**
	 * offset 3066
	 */
	pin_output_mode_e tcu_tcc_pwm_solenoid_mode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3067
	 */
	uint8_t alignmentFill_at_3067[1] = {};
	/**
	 * offset 3068
	 */
	pwm_freq_t tcu_tcc_pwm_solenoid_freq;
	/**
	 * offset 3070
	 */
	output_pin_e tcu_pc_solenoid_pin;
	/**
	 * offset 3072
	 */
	pin_output_mode_e tcu_pc_solenoid_pin_mode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3073
	 */
	uint8_t alignmentFill_at_3073[1] = {};
	/**
	 * offset 3074
	 */
	pwm_freq_t tcu_pc_solenoid_freq;
	/**
	 * offset 3076
	 */
	output_pin_e tcu_32_solenoid_pin;
	/**
	 * offset 3078
	 */
	pin_output_mode_e tcu_32_solenoid_pin_mode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3079
	 */
	uint8_t alignmentFill_at_3079[1] = {};
	/**
	 * offset 3080
	 */
	pwm_freq_t tcu_32_solenoid_freq;
	/**
	 * offset 3082
	 */
	output_pin_e acrPin2;
	/**
	 * Set a minimum allowed target position to avoid slamming/driving against the hard mechanical stop in the throttle.
	 * units: %
	 * offset 3084
	 */
	scaled_channel<uint8_t, 10, 1> etbMinimumPosition;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3085
	 */
	uint8_t alignmentFill_at_3085[1] = {};
	/**
	 * offset 3086
	 */
	uint16_t tuneHidingKey;
	/**
	 * Individual characters are accessible using vin(index) Lua function
	 * offset 3088
	 */
	vin_number_t vinNumber;
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 3105
	 */
	int8_t torqueReductionActivationTemperature;
	/**
	 * Absolute: Sensor reads ~100 kPa (14.7 psi) with engine off and no fuel pressure.
	 * Gauge: Sensor reads 0 with engine off and no fuel pressure (most common standard 0-10 bar / 0-150 psi sensors).
	 * Differential: Sensor is connected to intake manifold vacuum and measures pressure difference directly.
	 * offset 3106
	 */
	fuel_pressure_sensor_mode_e fuelPressureSensorMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3107
	 */
	uint8_t alignmentFill_at_3107[1] = {};
	/**
	 * offset 3108
	 */
	switch_input_pin_e luaDigitalInputPins[LUA_DIGITAL_INPUT_COUNT] = {};
	/**
	 * units: rpm
	 * offset 3124
	 */
	int16_t ALSMinRPM;
	/**
	 * units: rpm
	 * offset 3126
	 */
	int16_t ALSMaxRPM;
	/**
	 * Longest single anti-lag activation, counted from the moment all activation conditions are met. Releasing any condition re-arms it. 0 = no limit
	 * units: sec
	 * offset 3128
	 */
	int16_t ALSMaxDuration;
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 3130
	 */
	int8_t ALSMinCLT;
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 3131
	 */
	int8_t ALSMaxCLT;
	/**
	 * offset 3132
	 */
	uint8_t alsMinTimeBetween;
	/**
	 * offset 3133
	 */
	uint8_t alsEtbPosition;
	/**
	 * units: %
	 * offset 3134
	 */
	uint8_t acRelayAlternatorDutyAdder;
	/**
	 * If you have digital SENT TPS sensor please select type. For analog TPS leave None
	 * offset 3135
	 */
	SentEtbType sentEtbType;
	/**
	 * offset 3136
	 */
	uint16_t customSentTpsMin;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3138
	 */
	uint8_t alignmentFill_at_3138[2] = {};
	/**
	 * units: %
	 * offset 3140
	 */
	int ALSIdleAdd;
	/**
	 * units: %
	 * offset 3144
	 */
	int ALSEtbAdd;
	/**
	 * offset 3148
	 */
	float ALSSkipRatio;
	/**
	 * Hysterisis: if Pressure High Disable is 240kpa, and acPressureEnableHyst is 20, when the ECU sees 240kpa, A/C will be disabled, and stay disabled until 240-20=220kpa is reached
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 3152
	 */
	scaled_channel<uint8_t, 2, 1> acPressureEnableHyst;
	/**
	 * offset 3153
	 */
	pin_input_mode_e ALSActivatePinMode;
	/**
	 * For Ford TPS, use 53%. For Toyota ETCS-i, use ~65%
	 * units: %
	 * offset 3154
	 */
	scaled_channel<uint8_t, 2, 1> tpsSecondaryMaximum;
	/**
	 * For Toyota ETCS-i, use ~69%
	 * units: %
	 * offset 3155
	 */
	scaled_channel<uint8_t, 2, 1> ppsSecondaryMaximum;
	/**
	 * offset 3156
	 */
	pin_input_mode_e luaDigitalInputPinModes[LUA_DIGITAL_INPUT_COUNT] = {};
	/**
	 * offset 3164
	 */
	uint16_t customSentTpsMax;
	/**
	 * offset 3166
	 */
	uint16_t kLineBaudRate;
	/**
	 * offset 3168
	 */
	CanGpioType canGpioType;
	/**
	 * offset 3169
	 */
	UiMode uiMode;
	/**
	 * Crank angle ATDC of first lobe peak
	 * units: deg
	 * offset 3170
	 */
	int16_t hpfpPeakPos;
	/**
	 * units: us
	 * offset 3172
	 */
	int16_t kLinePeriodUs;
	/**
	 * Degrees of timing REMOVED from actual timing during soft RPM limit window
	 * units: deg
	 * offset 3174
	 */
	scaled_channel<uint8_t, 5, 1> rpmSoftLimitTimingRetard;
	/**
	 * % of fuel ADDED during window
	 * units: %
	 * offset 3175
	 */
	scaled_channel<uint8_t, 5, 1> rpmSoftLimitFuelAdded;
	/**
	 * Sets a buffer below the RPM hard limit, helping avoid rapid cycling of cut actions by defining a range within which RPM must drop before cut actions are re-enabled.
	 * Hysterisis: if the hard limit is 7200rpm and rpmHardLimitHyst is 200rpm, then when the ECU sees 7200rpm, fuel/ign will cut, and stay cut until 7000rpm (7200-200) is reached
	 * units: RPM
	 * offset 3176
	 */
	scaled_channel<uint8_t, 1, 10> rpmHardLimitHyst;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3177
	 */
	uint8_t alignmentFill_at_3177[1] = {};
	/**
	 * Time between bench test pulses
	 * units: ms
	 * offset 3178
	 */
	scaled_channel<uint16_t, 10, 1> benchTestOffTime;
	/**
	 * Defines a pressure range below the cut limit at which boost can resume, providing smoother control over boost cut actions.
	 * For example: if hard cut is 240kpa, and boost cut hysteresis is 20, when the ECU sees 240kpa, fuel/ign will cut, and stay cut until 240-20=220kpa is reached
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 3180
	 */
	scaled_channel<uint8_t, 2, 1> boostCutPressureHyst;
	/**
	 * Boost duty cycle modified by gear
	 * units: %
	 * offset 3181
	 */
	scaled_channel<int8_t, 2, 1> gearBasedOpenLoopBoostAdder[TCU_GEAR_COUNT] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3191
	 */
	uint8_t alignmentFill_at_3191[1] = {};
	/**
	 * How many test bench pulses do you want
	 * offset 3192
	 */
	uint32_t benchTestCount;
	/**
	 * How long initial idle adder is held before starting to decay.
	 * units: seconds
	 * offset 3196
	 */
	scaled_channel<uint8_t, 10, 1> iacByTpsHoldTime;
	/**
	 * How long it takes to remove initial IAC adder to return to normal idle.
	 * units: seconds
	 * offset 3197
	 */
	scaled_channel<uint8_t, 10, 1> iacByTpsDecayTime;
	/**
	 * offset 3198
	 */
	switch_input_pin_e tcu_rangeInput[RANGE_INPUT_COUNT] = {};
	/**
	 * offset 3210
	 */
	pin_input_mode_e tcu_rangeInputMode[RANGE_INPUT_COUNT] = {};
	/**
	 * Scale the reported vehicle speed value from CAN. Example: Parameter set to 1.1, CAN VSS reports 50kph, ECU will report 55kph instead.
	 * units: ratio
	 * offset 3216
	 */
	scaled_channel<uint16_t, 10000, 1> canVssScaling;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3218
	 */
	uint8_t alignmentFill_at_3218[2] = {};
	/**
	 * offset 3220
	 */
	ThermistorConf oilTempSensor;
	/**
	 * offset 3252
	 */
	ThermistorConf fuelTempSensor;
	/**
	 * offset 3284
	 */
	ThermistorConf ambientTempSensor;
	/**
	 * offset 3316
	 */
	ThermistorConf compressorDischargeTemperature;
	/**
	 * Place the sensor before the throttle, but after any turbocharger/supercharger and intercoolers if fitted. Uses the same calibration as the MAP sensor.
	 * offset 3348
	 */
	adc_channel_e throttleInletPressureChannel;
	/**
	 * Place the sensor after the turbocharger/supercharger, but before any intercoolers if fitted. Uses the same calibration as the MAP sensor.
	 * offset 3349
	 */
	adc_channel_e compressorDischargePressureChannel;
	/**
	 * offset 3350
	 */
	Gpio dacOutputPins[DAC_OUTPUT_COUNT] = {};
	/**
	 * offset 3354
	 */
	output_pin_e speedometerOutputPin;
	/**
	 * Number of speedometer pulses per kilometer travelled.
	 * offset 3356
	 */
	uint16_t speedometerPulsePerKm;
	/**
	 * Frequency used by the "Test Speedo" bench test button, pulsed for a fixed duration.
	 * units: Hz
	 * offset 3358
	 */
	uint16_t speedometerBenchTestFrequency;
	/**
	 * offset 3360
	 */
	uint8_t simulatorCamPosition[CAM_INPUTS_COUNT] = {};
	/**
	 * offset 3364
	 */
	adc_channel_e ignKeyAdcChannel;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3365
	 */
	uint8_t alignmentFill_at_3365[3] = {};
	/**
	 * This is the ratio of the resistors for the Ingition key input, measure the voltage at the terminal and then adjust this number until the gauge matches the reading.
	 * units: coef
	 * offset 3368
	 */
	float ignKeyAdcDivider;
	/**
	 * offset 3372
	 */
	pin_mode_e spi6MisoMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3373
	 */
	uint8_t alignmentFill_at_3373[3] = {};
	/**
	 * units: ratio
	 * offset 3376
	 */
	float triggerVVTGapOverrideFrom[VVT_TRACKING_LENGTH] = {};
	/**
	 * units: ratio
	 * offset 3392
	 */
	float triggerVVTGapOverrideTo[VVT_TRACKING_LENGTH] = {};
	/**
	 * units: %
	 * offset 3408
	 */
	int8_t tractionControlEtbDrop[TRACTION_CONTROL_ETB_DROP_SPEED_SIZE][TRACTION_CONTROL_ETB_DROP_SLIP_SIZE] = {};
	/**
	 * This sets an immediate limit on injector duty cycle. If this threshold is reached, the system will immediately cut the injectors.
	 * units: %
	 * offset 3444
	 */
	uint8_t maxInjectorDutyInstant;
	/**
	 * This limit allows injectors to operate up to the specified duty cycle percentage for a short period (as defined by the delay). After this delay, if the duty cycle remains above the limit, it will trigger a cut.
	 * units: %
	 * offset 3445
	 */
	uint8_t maxInjectorDutySustained;
	/**
	 * Timeout period for duty cycle over the sustained limit to trigger duty cycle protection.
	 * units: sec
	 * offset 3446
	 */
	scaled_channel<uint8_t, 10, 1> maxInjectorDutySustainedTimeout;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3447
	 */
	uint8_t alignmentFill_at_3447[1] = {};
	/**
	 * offset 3448
	 */
	output_pin_e injectionPinsStage2[MAX_CYLINDER_COUNT] = {};
	/**
	 * units: Deg
	 * offset 3472
	 */
	int8_t tractionControlTimingDrop[TRACTION_CONTROL_ETB_DROP_SPEED_SIZE][TRACTION_CONTROL_ETB_DROP_SLIP_SIZE] = {};
	/**
	 * units: %
	 * offset 3508
	 */
	int8_t tractionControlIgnitionSkip[TRACTION_CONTROL_ETB_DROP_SPEED_SIZE][TRACTION_CONTROL_ETB_DROP_SLIP_SIZE] = {};
	/**
	 * offset 3544
	 */
	float auxSpeed1Multiplier;
	/**
	 * offset 3548
	 */
	float brakeMeanEffectivePressureDifferential;
	/**
	 * offset 3552
	 */
	Gpio spi4mosiPin;
	/**
	 * offset 3554
	 */
	Gpio spi4misoPin;
	/**
	 * offset 3556
	 */
	Gpio spi4sckPin;
	/**
	 * offset 3558
	 */
	Gpio spi5mosiPin;
	/**
	 * offset 3560
	 */
	Gpio spi5misoPin;
	/**
	 * offset 3562
	 */
	Gpio spi5sckPin;
	/**
	 * offset 3564
	 */
	Gpio spi6mosiPin;
	/**
	 * offset 3566
	 */
	Gpio spi6misoPin;
	/**
	 * offset 3568
	 */
	Gpio spi6sckPin;
	/**
	 * offset 3570
	 */
	pin_mode_e spi4SckMode;
	/**
	 * offset 3571
	 */
	pin_mode_e spi4MosiMode;
	/**
	 * offset 3572
	 */
	pin_mode_e spi4MisoMode;
	/**
	 * offset 3573
	 */
	pin_mode_e spi5SckMode;
	/**
	 * offset 3574
	 */
	pin_mode_e spi5MosiMode;
	/**
	 * offset 3575
	 */
	pin_mode_e spi5MisoMode;
	/**
	 * offset 3576
	 */
	pin_mode_e spi6SckMode;
	/**
	 * offset 3577
	 */
	pin_mode_e spi6MosiMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3578
	 */
	uint8_t alignmentFill_at_3578[2] = {};
	/**
	 * Secondary TTL channel baud rate
	 * units: BPs
	 * offset 3580
	 */
	uint32_t tunerStudioSerialSpeed;
	/**
	 * offset 3584
	 */
	Gpio camSimulatorPin;
	/**
	 * offset 3586
	 */
	pin_output_mode_e camSimulatorPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3587
	 */
	uint8_t alignmentFill_at_3587[1] = {};
	/**
	 * offset 3588
	 */
	int anotherCiTest;
	/**
	 * offset 3592
	 */
	uint32_t device_uid[3] = {};
	/**
	 * offset 3604
	 */
	adc_channel_e tcu_rangeAnalogInput[RANGE_INPUT_COUNT] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3610
	 */
	uint8_t alignmentFill_at_3610[2] = {};
	/**
	 * units: Ohm
	 * offset 3612
	 */
	float tcu_rangeSensorBiasResistor;
	/**
	 * offset 3616
	 */
	MsIoBox_config_s msIoBox0;
	/**
	 * Nominal coil charge current, 0.25A step
	 * units: A
	 * offset 3620
	 */
	scaled_channel<uint8_t, 4, 1> mc33810Nomi;
	/**
	 * Maximum coil charge current, 1A step
	 * units: A
	 * offset 3621
	 */
	uint8_t mc33810Maxi;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3622
	 */
	uint8_t alignmentFill_at_3622[2] = {};
	/**
	 * offset 3624
	 */
	linear_sensor_s acPressure;
	/**
	 * value of A/C pressure in kPa/psi before that compressor is disengaged
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 3644
	 */
	uint16_t minAcPressure;
	/**
	 * value of A/C pressure in kPa/psi after that compressor is disengaged
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 3646
	 */
	uint16_t maxAcPressure;
	/**
	 * Delay before cutting fuel due to low oil pressure. Use this to ignore short pressure blips and sensor noise.
	 * units: sec
	 * offset 3648
	 */
	scaled_channel<uint8_t, 10, 1> minimumOilPressureTimeout;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3649
	 */
	uint8_t alignmentFill_at_3649[3] = {};
	/**
	 * offset 3652
	 */
	linear_sensor_s auxLinear3;
	/**
	 * offset 3672
	 */
	linear_sensor_s auxLinear4;
	/**
	 * offset 3692
	 */
	float engineShutDownPeriod;
	/**
	 * Below TPS value all knock suppression will be disabled.
	 * units: %
	 * offset 3696
	 */
	scaled_channel<uint8_t, 1, 1> knockSuppressMinTps;
	/**
	 * Fuel to odd when a knock event occurs. Advice: 5% (mild), 10% (turbo/high comp.), 15% (high knock, e.g. GDI), 20% (spicy lump),
	 * units: %
	 * offset 3697
	 */
	scaled_channel<uint8_t, 10, 1> knockFuelTrimAggression;
	/**
	 * After a knock event, reapply fuel at this rate.
	 * units: 1%/s
	 * offset 3698
	 */
	scaled_channel<uint8_t, 10, 1> knockFuelTrimReapplyRate;
	/**
	 * Maximum Amount of Fuel trim when knock
	 * units: %
	 * offset 3699
	 */
	scaled_channel<uint8_t, 1, 1> knockFuelTrim;
	/**
	 * units: sense
	 * offset 3700
	 */
	float knockSpectrumSensitivity;
	/**
	 * "Estimated knock frequency, ignore cylinderBore if this one > 0"
	 * units: Hz
	 * offset 3704
	 */
	float knockFrequency;
	/**
	 * None = I have a MAP-referenced fuel pressure regulator
	 * Fixed rail pressure = I have an atmosphere-referenced fuel pressure regulator (returnless, typically)
	 * Sensed rail pressure = I have a fuel pressure sensor
	 * offset 3708
	 */
	injector_compensation_mode_e secondaryInjectorCompensationMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3709
	 */
	uint8_t alignmentFill_at_3709[3] = {};
	/**
	 * This is the pressure at which your injector flow is known.
	 * For example if your injectors flow 400cc/min at 3.5 bar, enter 350kpa here.
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 3712
	 */
	float secondaryInjectorFuelReferencePressure;
	/**
	 * SENT input connected to ETB
	 * offset 3716
	 */
	SentInput EtbSentInput;
	/**
	 * SENT input used for high pressure fuel sensor
	 * offset 3717
	 */
	SentInput FuelHighPressureSentInput;
	/**
	 * If you have SENT High Pressure Fuel Sensor please select type. For analog TPS leave None
	 * offset 3718
	 */
	SentFuelHighPressureType FuelHighPressureSentType;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3719
	 */
	uint8_t alignmentFill_at_3719[1] = {};
	/**
	offset 3720 bit 0 */
	bool nitrousControlEnabled : 1 {};
	/**
	offset 3720 bit 1 */
	bool vvlControlEnabled : 1 {};
	/**
	 * By default the idle solenoid is switched off whenever the engine is not turning, to be quieter and save power. Enable this to keep driving it to the position the idle controller asks for, which at zero RPM is the cranking curve for the current coolant temperature - for valves which need to rest somewhere other than de-energized. The valve is only driven for a minute after the engine stops turning, then switched off anyway to protect the coil and the battery.
	offset 3720 bit 2 */
	bool keepIdleSolenoidWhenStopped : 1 {};
	/**
	 * Include CAN bus in trace using Elmue SLCAN prefixes (CAN1: none, CAN2: &, CAN3: $). Disable for standard SLCAN clients such as SavvyCAN or slcand. Reconnect the sniffer after changing this setting.
	offset 3720 bit 3 */
	bool canSnifferIncludeBus : 1 {};
	/**
	offset 3720 bit 4 */
	bool unusedBit_Fancy5 : 1 {};
	/**
	offset 3720 bit 5 */
	bool unusedBit_Fancy6 : 1 {};
	/**
	offset 3720 bit 6 */
	bool unusedBit_Fancy7 : 1 {};
	/**
	offset 3720 bit 7 */
	bool unusedBit_Fancy8 : 1 {};
	/**
	offset 3720 bit 8 */
	bool unusedBit_Fancy9 : 1 {};
	/**
	offset 3720 bit 9 */
	bool unusedBit_Fancy10 : 1 {};
	/**
	offset 3720 bit 10 */
	bool unusedBit_Fancy11 : 1 {};
	/**
	offset 3720 bit 11 */
	bool unusedBit_Fancy12 : 1 {};
	/**
	offset 3720 bit 12 */
	bool unusedBit_Fancy13 : 1 {};
	/**
	offset 3720 bit 13 */
	bool unusedBit_Fancy14 : 1 {};
	/**
	offset 3720 bit 14 */
	bool unusedBit_Fancy15 : 1 {};
	/**
	offset 3720 bit 15 */
	bool unusedBit_Fancy16 : 1 {};
	/**
	 * Driveshaft reference for gear detection. Main Vehicle Speed uses wheel revolutions/km and final drive ratio. Output Shaft Speed reads shaft RPM directly and requires an OSS provider.
	offset 3720 bit 16 */
	bool gearDetectionUseOutputShaftSpeed : 1 {};
	/**
	 * RPM source when Speed Source is Output Shaft Speed. Main Vehicle Speed retains automatic input-shaft selection when that sensor is registered.
	offset 3720 bit 17 */
	bool gearDetectionRpmSourceIsInputShaftSpeed : 1 {};
	/**
	offset 3720 bit 18 */
	bool unusedBit_Fancy19 : 1 {};
	/**
	offset 3720 bit 19 */
	bool unusedBit_Fancy20 : 1 {};
	/**
	offset 3720 bit 20 */
	bool unusedBit_Fancy21 : 1 {};
	/**
	 * Compare the selected Slip RPM Source with expected RPM for the detected gear. Requires Speed Source = Output Shaft Speed, a valid gear and the minimum vehicle speed. Wheel-based references cannot identify transmission slip.
	offset 3720 bit 21 */
	bool transmissionSlipDetectionEnabled : 1 {};
	/**
	 * Input Shaft Speed measures internal gearbox slip. Engine RPM also includes clutch or torque-converter slip. Accurate gear ratios are required.
	offset 3720 bit 22 */
	bool transmissionSlipRpmSourceIsInputShaftSpeed : 1 {};
	/**
	offset 3720 bit 23 */
	bool unusedBit_Fancy24 : 1 {};
	/**
	offset 3720 bit 24 */
	bool unusedBit_Fancy25 : 1 {};
	/**
	offset 3720 bit 25 */
	bool unusedBit_Fancy26 : 1 {};
	/**
	offset 3720 bit 26 */
	bool unusedBit_Fancy27 : 1 {};
	/**
	offset 3720 bit 27 */
	bool unusedBit_Fancy28 : 1 {};
	/**
	offset 3720 bit 28 */
	bool unusedBit_Fancy29 : 1 {};
	/**
	offset 3720 bit 29 */
	bool unusedBit_Fancy30 : 1 {};
	/**
	offset 3720 bit 30 */
	bool unusedBit_Fancy31 : 1 {};
	/**
	offset 3720 bit 31 */
	bool unusedBit_Fancy32 : 1 {};
	/**
	 * offset 3724
	 */
	nitrous_arming_method_e nitrousControlArmingMethod;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3725
	 */
	uint8_t alignmentFill_at_3725[1] = {};
	/**
	 * Pin that activates nitrous control
	 * offset 3726
	 */
	switch_input_pin_e nitrousControlTriggerPin;
	/**
	 * offset 3728
	 */
	pin_input_mode_e nitrousControlTriggerPinMode;
	/**
	 * offset 3729
	 */
	lua_gauge_e nitrousLuaGauge;
	/**
	 * offset 3730
	 */
	lua_gauge_meaning_e nitrousLuaGaugeMeaning;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3731
	 */
	uint8_t alignmentFill_at_3731[1] = {};
	/**
	 * offset 3732
	 */
	float nitrousLuaGaugeArmingValue;
	/**
	 * offset 3736
	 */
	int nitrousMinimumTps;
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 3740
	 */
	int16_t nitrousMinimumClt;
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 3742
	 */
	int16_t nitrousMaximumMap;
	/**
	 * units: afr
	 * offset 3744
	 */
	scaled_channel<uint8_t, 10, 1> nitrousMaximumAfr;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3745
	 */
	uint8_t alignmentFill_at_3745[1] = {};
	/**
	 * units: rpm
	 * offset 3746
	 */
	uint16_t nitrousActivationRpm;
	/**
	 * units: rpm
	 * offset 3748
	 */
	uint16_t nitrousDeactivationRpm;
	/**
	 * units: rpm
	 * offset 3750
	 */
	uint16_t nitrousDeactivationRpmWindow;
	/**
	 * Retard timing by this amount during DFCO. Smooths the transition back from fuel cut. After fuel is restored, ramp timing back in over the period specified.
	 * units: deg
	 * offset 3752
	 */
	uint8_t dfcoRetardDeg;
	/**
	 * Smooths the transition back from fuel cut. After fuel is restored, ramp timing back in over the period specified.
	 * units: s
	 * offset 3753
	 */
	scaled_channel<uint8_t, 10, 1> dfcoRetardRampInTime;
	/**
	 * offset 3754
	 */
	output_pin_e nitrousRelayPin;
	/**
	 * offset 3756
	 */
	pin_output_mode_e nitrousRelayPinMode;
	/**
	 * units: %
	 * offset 3757
	 */
	int8_t nitrousFuelAdderPercent;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3758
	 */
	uint8_t alignmentFill_at_3758[2] = {};
	/**
	 * Retard timing to remove from actual final timing (after all corrections) due to additional air.
	 * units: deg
	 * offset 3760
	 */
	float nitrousIgnitionRetard;
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 3764
	 */
	uint16_t nitrousMinimumVehicleSpeed;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3766
	 */
	uint8_t alignmentFill_at_3766[2] = {};
	/**
	 * Exponential Average Alpha filtering parameter
	 * offset 3768
	 */
	float fuelLevelAveragingAlpha;
	/**
	 * How often do we update fuel level gauge
	 * units: seconds
	 * offset 3772
	 */
	float fuelLevelUpdatePeriodSec;
	/**
	 * Error below specified value
	 * units: v
	 * offset 3776
	 */
	float fuelLevelLowThresholdVoltage;
	/**
	 * Error above specified value
	 * units: v
	 * offset 3780
	 */
	float fuelLevelHighThresholdVoltage;
	/**
	 * A higher alpha (closer to 1) means the EMA reacts more quickly to changes in the data.
	 * '1' means no filtering, 0.98 would be some filtering.
	 * offset 3784
	 */
	float afrExpAverageAlpha;
	/**
	 * Compensates for trigger delay due to belt stretch, or other electromechanical issues. beware that raising this value advances ignition timing!
	 * units: uS
	 * offset 3788
	 */
	scaled_channel<uint8_t, 1, 1> sparkHardwareLatencyCorrection;
	/**
	 * Delay before cutting fuel due to extra high oil pressure. Use this to ignore short pressure blips and sensor noise.
	 * units: sec
	 * offset 3789
	 */
	scaled_channel<uint8_t, 10, 1> maxOilPressureTimeout;
	/**
	 * units: kg/h
	 * offset 3790
	 */
	scaled_channel<uint16_t, 100, 1> idleFlowEstimateFlow[8] = {};
	/**
	 * units: %
	 * offset 3806
	 */
	scaled_channel<uint8_t, 2, 1> idleFlowEstimatePosition[8] = {};
	/**
	 * units: mg
	 * offset 3814
	 */
	int8_t airmassToTimingBins[8] = {};
	/**
	 * units: deg
	 * offset 3822
	 */
	int8_t airmassToTimingValues[8] = {};
	/**
	 * Time for the idle RPM target to ramp down from the elevated return-to-idle value (the RPM on entering idle, at most normal target + 'RPM upper limit') to the normal target. Longer duration gives a gentler, slower settle to idle. Only used when 'Ramp target on return to idle' is enabled.
	 * units: seconds
	 * offset 3830
	 */
	scaled_channel<uint8_t, 10, 1> idleReturnTargetRampDuration;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3831
	 */
	uint8_t alignmentFill_at_3831[1] = {};
	/**
	 * Voltage when the wastegate is fully open
	 * units: v
	 * offset 3832
	 */
	float wastegatePositionOpenedVoltage;
	/**
	 * Voltage when the wastegate is closed
	 * units: v
	 * offset 3836
	 */
	float wastegatePositionClosedVoltage;
	/**
	 * offset 3840
	 */
	wbo_s canWbo[CAN_WBO_COUNT] = {};
	/**
	 * offset 3856
	 */
	output_pin_e vvlRelayPin;
	/**
	 * offset 3858
	 */
	pin_output_mode_e vvlRelayPinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3859
	 */
	uint8_t alignmentFill_at_3859[1] = {};
	/**
	 * offset 3860
	 */
	vvl_s vvlController;
	/**
	 * offset 3884
	 */
	rotational_idle_s rotationalIdleController;
	/**
	 * Launch RPM Threshold: when above 0, launch only engages if the activation switch (button/clutch) is pressed at or below this RPM, and stays latched while held - even past this RPM. This lets a standing launch (switch pressed low, revved up) coexist with flat shift / torque reduction (switch blipped high during an upshift). 0 disables the gate (legacy behavior).
	 * units: rpm
	 * offset 3920
	 */
	uint16_t launchRpmThreshold;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3922
	 */
	uint8_t alignmentFill_at_3922[2] = {};
	/**
	 * Misfire Detection: master enable. Active at idle only. Latches check-engine light (P0300) once the count threshold is reached.
	offset 3924 bit 0 */
	bool misfireDetectionEnabled : 1 {};
	/**
	offset 3924 bit 1 */
	bool unusedBit_1119_1 : 1 {};
	/**
	offset 3924 bit 2 */
	bool unusedBit_1119_2 : 1 {};
	/**
	offset 3924 bit 3 */
	bool unusedBit_1119_3 : 1 {};
	/**
	offset 3924 bit 4 */
	bool unusedBit_1119_4 : 1 {};
	/**
	offset 3924 bit 5 */
	bool unusedBit_1119_5 : 1 {};
	/**
	offset 3924 bit 6 */
	bool unusedBit_1119_6 : 1 {};
	/**
	offset 3924 bit 7 */
	bool unusedBit_1119_7 : 1 {};
	/**
	offset 3924 bit 8 */
	bool unusedBit_1119_8 : 1 {};
	/**
	offset 3924 bit 9 */
	bool unusedBit_1119_9 : 1 {};
	/**
	offset 3924 bit 10 */
	bool unusedBit_1119_10 : 1 {};
	/**
	offset 3924 bit 11 */
	bool unusedBit_1119_11 : 1 {};
	/**
	offset 3924 bit 12 */
	bool unusedBit_1119_12 : 1 {};
	/**
	offset 3924 bit 13 */
	bool unusedBit_1119_13 : 1 {};
	/**
	offset 3924 bit 14 */
	bool unusedBit_1119_14 : 1 {};
	/**
	offset 3924 bit 15 */
	bool unusedBit_1119_15 : 1 {};
	/**
	offset 3924 bit 16 */
	bool unusedBit_1119_16 : 1 {};
	/**
	offset 3924 bit 17 */
	bool unusedBit_1119_17 : 1 {};
	/**
	offset 3924 bit 18 */
	bool unusedBit_1119_18 : 1 {};
	/**
	offset 3924 bit 19 */
	bool unusedBit_1119_19 : 1 {};
	/**
	offset 3924 bit 20 */
	bool unusedBit_1119_20 : 1 {};
	/**
	offset 3924 bit 21 */
	bool unusedBit_1119_21 : 1 {};
	/**
	offset 3924 bit 22 */
	bool unusedBit_1119_22 : 1 {};
	/**
	offset 3924 bit 23 */
	bool unusedBit_1119_23 : 1 {};
	/**
	offset 3924 bit 24 */
	bool unusedBit_1119_24 : 1 {};
	/**
	offset 3924 bit 25 */
	bool unusedBit_1119_25 : 1 {};
	/**
	offset 3924 bit 26 */
	bool unusedBit_1119_26 : 1 {};
	/**
	offset 3924 bit 27 */
	bool unusedBit_1119_27 : 1 {};
	/**
	offset 3924 bit 28 */
	bool unusedBit_1119_28 : 1 {};
	/**
	offset 3924 bit 29 */
	bool unusedBit_1119_29 : 1 {};
	/**
	offset 3924 bit 30 */
	bool unusedBit_1119_30 : 1 {};
	/**
	offset 3924 bit 31 */
	bool unusedBit_1119_31 : 1 {};
	/**
	 * Misfire Detection: minimum flagged firings within the recent-firings window before a misfire is counted.
	 * units: events
	 * offset 3928
	 */
	uint8_t misfireConsecutiveCount;
	/**
	 * Misfire Detection: sliding window size in firings across all cylinders.
	 * units: firings
	 * offset 3929
	 */
	uint8_t misfireWindowFirings;
	/**
	 * Misfire Detection: total counted misfires before the MIL latches. 0 = monitor-only.
	 * units: events
	 * offset 3930
	 */
	uint16_t misfireCountThreshold;
	/**
	 * Misfire Detection: threshold multiplier (baseline + K * wobble). Default 3.0.
	 * offset 3932
	 */
	float misfireK;
	/**
	 * Misfire Detection: window start, degrees after each cylinder's TDC.
	 * units: deg
	 * offset 3936
	 */
	float misfireWindowStart;
	/**
	 * Misfire Detection: window end, degrees after each cylinder's TDC.
	 * units: deg
	 * offset 3940
	 */
	float misfireWindowEnd;
	/**
	 * Misfire Detection: EMA alpha when segment is slowing (above baseline).
	 * offset 3944
	 */
	float misfireEmaAlphaDecel;
	/**
	 * Misfire Detection: EMA alpha when segment is recovering (below baseline).
	 * offset 3948
	 */
	float misfireEmaAlphaAccel;
	/**
	 * Misfire Detection: wobble EMA alpha when spread is increasing.
	 * offset 3952
	 */
	float misfireWobbleAlphaRise;
	/**
	 * Misfire Detection: wobble EMA alpha when spread is decreasing.
	 * offset 3956
	 */
	float misfireWobbleAlphaFall;
	/**
	 * Misfire Detection: firings to wait after entering idle before flagging starts. 0 = immediate.
	 * units: cycles
	 * offset 3960
	 */
	uint16_t misfireSettleCycles;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 3962
	 */
	uint8_t alignmentFill_at_3962[2] = {};
	/**
	 * offset 3964
	 */
	i2c_config_s i2c[I2C_BUS_TOTAL_COUNT] = {};
	/**
	 * offset 4012
	 */
	pca9685_config_s pca9685[PCA9685_COUNT] = {};
	/**
	 * offset 4020
	 */
	can_sniffer_channel_s canSniffer[EFI_CAN_BUS_COUNT] = {};
	/**
	 * Bus for Tx
	 * offset 4028
	 */
	can_bus_channel_e canSnifferTxBus;
	/**
	 * 'Trigger' mode will write a high speed log of trigger events (warning: uses lots of space!). 'Full MLG' mode will write a standard MLG of sensors, engine function, etc. similar to the one captured in TunerStudio. 'DTC Freeze Frame' will write one frame MLG log and short CSV trigger log on every DTC
	 * offset 4029
	 */
	SDLoggerMode sdLoggerMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4030
	 */
	uint8_t alignmentFill_at_4030[2] = {};
	/**
	 * Dwell Duty Mode: when enabled, ignores the RPM/voltage dwell tables and computes dwell as a fixed percentage of the time between consecutive ignition pulses. Required for Ford TFI modules that expect a 50% duty cycle square wave.
	offset 4032 bit 0 */
	bool dwellDutyModeEnabled : 1 {};
	/**
	offset 4032 bit 1 */
	bool unusedBit_1169_1 : 1 {};
	/**
	offset 4032 bit 2 */
	bool unusedBit_1169_2 : 1 {};
	/**
	offset 4032 bit 3 */
	bool unusedBit_1169_3 : 1 {};
	/**
	offset 4032 bit 4 */
	bool unusedBit_1169_4 : 1 {};
	/**
	offset 4032 bit 5 */
	bool unusedBit_1169_5 : 1 {};
	/**
	offset 4032 bit 6 */
	bool unusedBit_1169_6 : 1 {};
	/**
	offset 4032 bit 7 */
	bool unusedBit_1169_7 : 1 {};
	/**
	offset 4032 bit 8 */
	bool unusedBit_1169_8 : 1 {};
	/**
	offset 4032 bit 9 */
	bool unusedBit_1169_9 : 1 {};
	/**
	offset 4032 bit 10 */
	bool unusedBit_1169_10 : 1 {};
	/**
	offset 4032 bit 11 */
	bool unusedBit_1169_11 : 1 {};
	/**
	offset 4032 bit 12 */
	bool unusedBit_1169_12 : 1 {};
	/**
	offset 4032 bit 13 */
	bool unusedBit_1169_13 : 1 {};
	/**
	offset 4032 bit 14 */
	bool unusedBit_1169_14 : 1 {};
	/**
	offset 4032 bit 15 */
	bool unusedBit_1169_15 : 1 {};
	/**
	offset 4032 bit 16 */
	bool unusedBit_1169_16 : 1 {};
	/**
	offset 4032 bit 17 */
	bool unusedBit_1169_17 : 1 {};
	/**
	offset 4032 bit 18 */
	bool unusedBit_1169_18 : 1 {};
	/**
	offset 4032 bit 19 */
	bool unusedBit_1169_19 : 1 {};
	/**
	offset 4032 bit 20 */
	bool unusedBit_1169_20 : 1 {};
	/**
	offset 4032 bit 21 */
	bool unusedBit_1169_21 : 1 {};
	/**
	offset 4032 bit 22 */
	bool unusedBit_1169_22 : 1 {};
	/**
	offset 4032 bit 23 */
	bool unusedBit_1169_23 : 1 {};
	/**
	offset 4032 bit 24 */
	bool unusedBit_1169_24 : 1 {};
	/**
	offset 4032 bit 25 */
	bool unusedBit_1169_25 : 1 {};
	/**
	offset 4032 bit 26 */
	bool unusedBit_1169_26 : 1 {};
	/**
	offset 4032 bit 27 */
	bool unusedBit_1169_27 : 1 {};
	/**
	offset 4032 bit 28 */
	bool unusedBit_1169_28 : 1 {};
	/**
	offset 4032 bit 29 */
	bool unusedBit_1169_29 : 1 {};
	/**
	offset 4032 bit 30 */
	bool unusedBit_1169_30 : 1 {};
	/**
	offset 4032 bit 31 */
	bool unusedBit_1169_31 : 1 {};
	/**
	 * Dwell Duty Mode: percentage of the inter-spark interval used as coil dwell time. 50 = half the interval between pulses (standard TFI target).
	 * units: %
	 * offset 4036
	 */
	uint8_t dwellDutyPercent;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4037
	 */
	uint8_t alignmentFill_at_4037[3] = {};
	/**
	 * Signed idle position offset when Lua reports Park or Neutral via setParkNeutral(boolean). Negative values reduce opening, positive values increase it. Added to running open-loop idle, not target RPM. Zero disables the correction.
	 * units: %
	 * offset 4040
	 */
	float idleParkNeutralOffset;
	/**
	 * Below this vehicle speed, transmission slip is invalid. Zero is reset to the 5 km/h default.
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 4044
	 */
	uint8_t transmissionSlipMinVss;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4045
	 */
	uint8_t alignmentFill_at_4045[1] = {};
	/**
	 * Output-shaft pulse input. Leave unassigned for a Lua/CAN provider using Sensor.new("OutputShaftSpeed") in RPM. Use a separate input from the main vehicle speed sensor.
	 * offset 4046
	 */
	brain_input_pin_e outputShaftSpeedSensorPin;
	/**
	 * Pulses per output-shaft revolution.
	 * units: count
	 * offset 4048
	 */
	uint8_t outputShaftSpeedSensorTeeth;
	/**
	 * Output-shaft low-pass filter reciprocal. Higher values average more teeth.
	 * offset 4049
	 */
	uint8_t ossFilterReciprocal;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4050
	 */
	uint8_t alignmentFill_at_4050[2] = {};
	/**
	 * Hold a captured RPM window while moving with the activation switch or Lua trigger held.
	offset 4052 bit 0 */
	bool rollingLaunchEnabled : 1 {};
	/**
	offset 4052 bit 1 */
	bool unusedBit_1210_1 : 1 {};
	/**
	offset 4052 bit 2 */
	bool unusedBit_1210_2 : 1 {};
	/**
	offset 4052 bit 3 */
	bool unusedBit_1210_3 : 1 {};
	/**
	offset 4052 bit 4 */
	bool unusedBit_1210_4 : 1 {};
	/**
	offset 4052 bit 5 */
	bool unusedBit_1210_5 : 1 {};
	/**
	offset 4052 bit 6 */
	bool unusedBit_1210_6 : 1 {};
	/**
	offset 4052 bit 7 */
	bool unusedBit_1210_7 : 1 {};
	/**
	offset 4052 bit 8 */
	bool unusedBit_1210_8 : 1 {};
	/**
	offset 4052 bit 9 */
	bool unusedBit_1210_9 : 1 {};
	/**
	offset 4052 bit 10 */
	bool unusedBit_1210_10 : 1 {};
	/**
	offset 4052 bit 11 */
	bool unusedBit_1210_11 : 1 {};
	/**
	offset 4052 bit 12 */
	bool unusedBit_1210_12 : 1 {};
	/**
	offset 4052 bit 13 */
	bool unusedBit_1210_13 : 1 {};
	/**
	offset 4052 bit 14 */
	bool unusedBit_1210_14 : 1 {};
	/**
	offset 4052 bit 15 */
	bool unusedBit_1210_15 : 1 {};
	/**
	offset 4052 bit 16 */
	bool unusedBit_1210_16 : 1 {};
	/**
	offset 4052 bit 17 */
	bool unusedBit_1210_17 : 1 {};
	/**
	offset 4052 bit 18 */
	bool unusedBit_1210_18 : 1 {};
	/**
	offset 4052 bit 19 */
	bool unusedBit_1210_19 : 1 {};
	/**
	offset 4052 bit 20 */
	bool unusedBit_1210_20 : 1 {};
	/**
	offset 4052 bit 21 */
	bool unusedBit_1210_21 : 1 {};
	/**
	offset 4052 bit 22 */
	bool unusedBit_1210_22 : 1 {};
	/**
	offset 4052 bit 23 */
	bool unusedBit_1210_23 : 1 {};
	/**
	offset 4052 bit 24 */
	bool unusedBit_1210_24 : 1 {};
	/**
	offset 4052 bit 25 */
	bool unusedBit_1210_25 : 1 {};
	/**
	offset 4052 bit 26 */
	bool unusedBit_1210_26 : 1 {};
	/**
	offset 4052 bit 27 */
	bool unusedBit_1210_27 : 1 {};
	/**
	offset 4052 bit 28 */
	bool unusedBit_1210_28 : 1 {};
	/**
	offset 4052 bit 29 */
	bool unusedBit_1210_29 : 1 {};
	/**
	offset 4052 bit 30 */
	bool unusedBit_1210_30 : 1 {};
	/**
	offset 4052 bit 31 */
	bool unusedBit_1210_31 : 1 {};
	/**
	 * Hardware activation switch, OR-ed with setRollingLaunchTrigger(1). Unassigned allows Lua-only activation.
	 * offset 4056
	 */
	switch_input_pin_e rollingLaunchActivatePin;
	/**
	 * offset 4058
	 */
	pin_input_mode_e rollingLaunchActivatePinMode;
	/**
	 * Ignition timing removed while armed. This is relative retard, not an absolute timing target.
	 * units: deg
	 * offset 4059
	 */
	uint8_t rollingLaunchTimingRetard;
	/**
	 * Additional fuel while armed. Removed immediately when disarmed.
	 * units: %
	 * offset 4060
	 */
	uint8_t rollingLaunchFuelAdderPercent;
	/**
	 * Time for the timing retard to decay to zero after release or loss of an arming gate. Zero removes retard immediately.
	 * units: s
	 * offset 4061
	 */
	scaled_channel<uint8_t, 10, 1> rollingLaunchRampOutTime;
	/**
	 * RPM above the captured arming RPM where spark skip reaches 100%. Zero requests a hard cut at the captured RPM.
	 * units: rpm
	 * offset 4062
	 */
	uint16_t rollingLaunchRpmWindow;
	/**
	 * Minimum RPM while the trigger is held. Crossing this gate can arm without another button press.
	 * units: rpm
	 * offset 4064
	 */
	uint16_t rollingLaunchMinArmRpm;
	/**
	 * Maximum captured target RPM. The normal rev limiter remains independent.
	 * units: rpm
	 * offset 4066
	 */
	uint16_t rollingLaunchMaxRpm;
	/**
	 * Minimum vehicle speed while the trigger is held. Requires valid vehicle speed.
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 4068
	 */
	uint16_t rollingLaunchMinVss;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4070
	 */
	uint8_t alignmentFill_at_4070[2] = {};
	/**
	 * Exponential smoothing applied independently to TPS1 and TPS2 on each resolved sensor read.
	 * 1 passes readings through. Lower values add smoothing and feedback delay. This is not a fixed-rate filter.
	 * offset 4072
	 */
	float tpsExpAverageAlpha;
	/**
	 * If TPS changes by at least this much within tpsExpAverageResetTimeMs, the ExpAverage filter resets and jumps straight to the new raw value instead of smoothing into it. Set to 0 to disable.
	 * units: %
	 * offset 4076
	 */
	float tpsExpAverageResetThreshold;
	/**
	 * Time window for tpsExpAverageResetThreshold - a change of that size within this many milliseconds triggers an immediate ExpAverage reset. Set to 0 to disable.
	 * units: ms
	 * offset 4080
	 */
	float tpsExpAverageResetTimeMs;
	/**
	 * Pull ignition timing while the TPS acceleration-enrichment threshold is exceeded, then decay the retard to zero. This uses the TPS delta and lookback, not acoustic knock detection.
	offset 4084 bit 0 */
	bool burstKnockEnabled : 1 {};
	/**
	offset 4084 bit 1 */
	bool unusedBit_1255_1 : 1 {};
	/**
	offset 4084 bit 2 */
	bool unusedBit_1255_2 : 1 {};
	/**
	offset 4084 bit 3 */
	bool unusedBit_1255_3 : 1 {};
	/**
	offset 4084 bit 4 */
	bool unusedBit_1255_4 : 1 {};
	/**
	offset 4084 bit 5 */
	bool unusedBit_1255_5 : 1 {};
	/**
	offset 4084 bit 6 */
	bool unusedBit_1255_6 : 1 {};
	/**
	offset 4084 bit 7 */
	bool unusedBit_1255_7 : 1 {};
	/**
	offset 4084 bit 8 */
	bool unusedBit_1255_8 : 1 {};
	/**
	offset 4084 bit 9 */
	bool unusedBit_1255_9 : 1 {};
	/**
	offset 4084 bit 10 */
	bool unusedBit_1255_10 : 1 {};
	/**
	offset 4084 bit 11 */
	bool unusedBit_1255_11 : 1 {};
	/**
	offset 4084 bit 12 */
	bool unusedBit_1255_12 : 1 {};
	/**
	offset 4084 bit 13 */
	bool unusedBit_1255_13 : 1 {};
	/**
	offset 4084 bit 14 */
	bool unusedBit_1255_14 : 1 {};
	/**
	offset 4084 bit 15 */
	bool unusedBit_1255_15 : 1 {};
	/**
	offset 4084 bit 16 */
	bool unusedBit_1255_16 : 1 {};
	/**
	offset 4084 bit 17 */
	bool unusedBit_1255_17 : 1 {};
	/**
	offset 4084 bit 18 */
	bool unusedBit_1255_18 : 1 {};
	/**
	offset 4084 bit 19 */
	bool unusedBit_1255_19 : 1 {};
	/**
	offset 4084 bit 20 */
	bool unusedBit_1255_20 : 1 {};
	/**
	offset 4084 bit 21 */
	bool unusedBit_1255_21 : 1 {};
	/**
	offset 4084 bit 22 */
	bool unusedBit_1255_22 : 1 {};
	/**
	offset 4084 bit 23 */
	bool unusedBit_1255_23 : 1 {};
	/**
	offset 4084 bit 24 */
	bool unusedBit_1255_24 : 1 {};
	/**
	offset 4084 bit 25 */
	bool unusedBit_1255_25 : 1 {};
	/**
	offset 4084 bit 26 */
	bool unusedBit_1255_26 : 1 {};
	/**
	offset 4084 bit 27 */
	bool unusedBit_1255_27 : 1 {};
	/**
	offset 4084 bit 28 */
	bool unusedBit_1255_28 : 1 {};
	/**
	offset 4084 bit 29 */
	bool unusedBit_1255_29 : 1 {};
	/**
	offset 4084 bit 30 */
	bool unusedBit_1255_30 : 1 {};
	/**
	offset 4084 bit 31 */
	bool unusedBit_1255_31 : 1 {};
	/**
	 * Linear decay time measured from the last above-threshold TPS sample. Zero removes retard as soon as the transient ends.
	 * units: s
	 * offset 4088
	 */
	scaled_channel<uint8_t, 10, 1> burstKnockDecayTime;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4089
	 */
	uint8_t alignmentFill_at_4089[3] = {};
	/**
	 * Classify engine operating state and recognize shifts. State-based STFT is separately enabled below.
	offset 4092 bit 0 */
	bool useEngineStateMachine : 1 {};
	/**
	offset 4092 bit 1 */
	bool unusedBit_1289_1 : 1 {};
	/**
	offset 4092 bit 2 */
	bool unusedBit_1289_2 : 1 {};
	/**
	offset 4092 bit 3 */
	bool unusedBit_1289_3 : 1 {};
	/**
	offset 4092 bit 4 */
	bool unusedBit_1289_4 : 1 {};
	/**
	offset 4092 bit 5 */
	bool unusedBit_1289_5 : 1 {};
	/**
	offset 4092 bit 6 */
	bool unusedBit_1289_6 : 1 {};
	/**
	offset 4092 bit 7 */
	bool unusedBit_1289_7 : 1 {};
	/**
	offset 4092 bit 8 */
	bool unusedBit_1289_8 : 1 {};
	/**
	offset 4092 bit 9 */
	bool unusedBit_1289_9 : 1 {};
	/**
	offset 4092 bit 10 */
	bool unusedBit_1289_10 : 1 {};
	/**
	offset 4092 bit 11 */
	bool unusedBit_1289_11 : 1 {};
	/**
	offset 4092 bit 12 */
	bool unusedBit_1289_12 : 1 {};
	/**
	offset 4092 bit 13 */
	bool unusedBit_1289_13 : 1 {};
	/**
	offset 4092 bit 14 */
	bool unusedBit_1289_14 : 1 {};
	/**
	offset 4092 bit 15 */
	bool unusedBit_1289_15 : 1 {};
	/**
	offset 4092 bit 16 */
	bool unusedBit_1289_16 : 1 {};
	/**
	offset 4092 bit 17 */
	bool unusedBit_1289_17 : 1 {};
	/**
	offset 4092 bit 18 */
	bool unusedBit_1289_18 : 1 {};
	/**
	offset 4092 bit 19 */
	bool unusedBit_1289_19 : 1 {};
	/**
	offset 4092 bit 20 */
	bool unusedBit_1289_20 : 1 {};
	/**
	offset 4092 bit 21 */
	bool unusedBit_1289_21 : 1 {};
	/**
	offset 4092 bit 22 */
	bool unusedBit_1289_22 : 1 {};
	/**
	offset 4092 bit 23 */
	bool unusedBit_1289_23 : 1 {};
	/**
	offset 4092 bit 24 */
	bool unusedBit_1289_24 : 1 {};
	/**
	offset 4092 bit 25 */
	bool unusedBit_1289_25 : 1 {};
	/**
	offset 4092 bit 26 */
	bool unusedBit_1289_26 : 1 {};
	/**
	offset 4092 bit 27 */
	bool unusedBit_1289_27 : 1 {};
	/**
	offset 4092 bit 28 */
	bool unusedBit_1289_28 : 1 {};
	/**
	offset 4092 bit 29 */
	bool unusedBit_1289_29 : 1 {};
	/**
	offset 4092 bit 30 */
	bool unusedBit_1289_30 : 1 {};
	/**
	offset 4092 bit 31 */
	bool unusedBit_1289_31 : 1 {};
	/**
	 * Engine SM: TPS threshold above which the engine is at Wide Open Throttle.
	 * units: %
	 * offset 4096
	 */
	uint8_t smWotTpsThreshold;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4097
	 */
	uint8_t alignmentFill_at_4097[3] = {};
	/**
	 * Engine SM: drive STFT region selection from the live SM state (Idle/Overrun/WOT/Cruise) instead of the RPM/load region thresholds. The per-region STFT settings (time constant, max add/remove) are reused unchanged.
	offset 4100 bit 0 */
	bool stateBasedStft : 1 {};
	/**
	 * Engine SM: a second clutch switch is also wired (e.g. both Clutch-Up and Clutch-Down, not just whichever is selected below). Lets shift detection open the window on the earliest available press edge and close it on the earliest available release edge, instead of relying solely on the configured switch's own edges.
	offset 4100 bit 1 */
	bool smSecondClutchSwitchAvailable : 1 {};
	/**
	 * Engine SM: while the shift latch (smShiftLatchTimeMs) is active, a fresh Clutch-Down full-press resets it back to the full duration instead of letting it expire -- keeps Upshifting/Downshifting asserted through a flurry of quick consecutive shifts. Requires smSecondClutchSwitchAvailable (both Clutch-Up and Clutch-Down wired).
	offset 4100 bit 2 */
	bool smRelatchOnClutchDown : 1 {};
	/**
	offset 4100 bit 3 */
	bool unusedBit_1325_3 : 1 {};
	/**
	offset 4100 bit 4 */
	bool unusedBit_1325_4 : 1 {};
	/**
	offset 4100 bit 5 */
	bool unusedBit_1325_5 : 1 {};
	/**
	offset 4100 bit 6 */
	bool unusedBit_1325_6 : 1 {};
	/**
	offset 4100 bit 7 */
	bool unusedBit_1325_7 : 1 {};
	/**
	offset 4100 bit 8 */
	bool unusedBit_1325_8 : 1 {};
	/**
	offset 4100 bit 9 */
	bool unusedBit_1325_9 : 1 {};
	/**
	offset 4100 bit 10 */
	bool unusedBit_1325_10 : 1 {};
	/**
	offset 4100 bit 11 */
	bool unusedBit_1325_11 : 1 {};
	/**
	offset 4100 bit 12 */
	bool unusedBit_1325_12 : 1 {};
	/**
	offset 4100 bit 13 */
	bool unusedBit_1325_13 : 1 {};
	/**
	offset 4100 bit 14 */
	bool unusedBit_1325_14 : 1 {};
	/**
	offset 4100 bit 15 */
	bool unusedBit_1325_15 : 1 {};
	/**
	offset 4100 bit 16 */
	bool unusedBit_1325_16 : 1 {};
	/**
	offset 4100 bit 17 */
	bool unusedBit_1325_17 : 1 {};
	/**
	offset 4100 bit 18 */
	bool unusedBit_1325_18 : 1 {};
	/**
	offset 4100 bit 19 */
	bool unusedBit_1325_19 : 1 {};
	/**
	offset 4100 bit 20 */
	bool unusedBit_1325_20 : 1 {};
	/**
	offset 4100 bit 21 */
	bool unusedBit_1325_21 : 1 {};
	/**
	offset 4100 bit 22 */
	bool unusedBit_1325_22 : 1 {};
	/**
	offset 4100 bit 23 */
	bool unusedBit_1325_23 : 1 {};
	/**
	offset 4100 bit 24 */
	bool unusedBit_1325_24 : 1 {};
	/**
	offset 4100 bit 25 */
	bool unusedBit_1325_25 : 1 {};
	/**
	offset 4100 bit 26 */
	bool unusedBit_1325_26 : 1 {};
	/**
	offset 4100 bit 27 */
	bool unusedBit_1325_27 : 1 {};
	/**
	offset 4100 bit 28 */
	bool unusedBit_1325_28 : 1 {};
	/**
	offset 4100 bit 29 */
	bool unusedBit_1325_29 : 1 {};
	/**
	offset 4100 bit 30 */
	bool unusedBit_1325_30 : 1 {};
	/**
	offset 4100 bit 31 */
	bool unusedBit_1325_31 : 1 {};
	/**
	 * Engine SM: Clutch switch that signals an upshift. 'Clutch Up' opens the shift window when the pedal leaves rest (falling edge, drivetrain still locked) and closes it when the pedal returns to rest
	 * units: 'Clutch Down' opens the window on full press and closes it on release. Flat-shift torque reduction always overrides this.
	 * offset 4104
	 */
	sm_clutch_switch_e smUpshiftClutchSwitch;
	/**
	 * Engine SM: Clutch switch that signals a downshift.
	 * offset 4105
	 */
	sm_clutch_switch_e smDownshiftClutchSwitch;
	/**
	 * Engine SM: Signal source for the shift-direction accumulator. RPM Rate: accumulates positive/negative based on engine RPM rate of change. VSS Rate: accumulates based on vehicle speed rate of change (needs VSS sensor).
	 * offset 4106
	 */
	sm_shift_detection_mode_e smShiftDetectionMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4107
	 */
	uint8_t alignmentFill_at_4107[1] = {};
	/**
	 * Engine SM: RPM/s rate threshold to enter the Accelerating state. Also the accumulator gain normalizer while accelerating -- at exactly this rate the accumulator climbs at smAccumulatorGain pct/s, faster rates climb proportionally faster. 0 disables the Accelerating state. In VSS Rate mode this numeric value also normalizes the accumulator signal in km/h/s.
	 * units: RPM/s
	 * offset 4108
	 */
	int16_t smAccelRateThreshold;
	/**
	 * Engine SM: RPM/s rate threshold to enter the Decelerating state (RPM falling faster than this). Also the accumulator normalizer in Overrun. 0 disables the Decelerating state. In VSS Rate mode this numeric value also normalizes the accumulator signal in km/h/s.
	 * units: RPM/s
	 * offset 4110
	 */
	int16_t smDecelRateThreshold;
	/**
	 * Engine SM: Time window used to compute RPM rate of change (RPM/s, "RPM/t") for Accelerating/Decelerating state detection and the RPM-rate shift-accumulator signal. Larger values smooth out sensor/tooth noise at the cost of slower response, smaller values track faster but are noisier. Internally floored to one slow-callback tick (50 ms). smAccelRateThreshold/smDecelRateThreshold stay in RPM/s regardless of this setting and do not need re-tuning when it changes.
	 * units: ms
	 * offset 4112
	 */
	uint16_t smRpmRateWindowMs;
	/**
	 * Engine SM: once shift direction is confirmed, hold Upshifting/Downshifting true for at least this long. 0 = no latch.
	 * units: ms
	 * offset 4114
	 */
	uint16_t smShiftLatchTimeMs;
	/**
	 * Engine SM: time to hold the Transient state after the accel-enrichment threshold drops. 0 = no hold.
	 * units: ms
	 * offset 4116
	 */
	uint16_t smTransientHoldTimeMs;
	/**
	 * Engine SM: VSS Rate mode only -- minimum vehicle speed. Below this the accumulator decays instead of accumulating. 0 = no minimum.
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 4118
	 */
	uint16_t smShiftMinVss;
	/**
	 * Engine SM: Accumulator must reach or exceed this value (0..100) to confirm an upshift. The accumulator runs from -100 to +100.
	 * offset 4120
	 */
	int8_t smAccumulatorUpshiftThreshold;
	/**
	 * Engine SM: Accumulator must reach or fall below the negative of this value (0..100) to confirm a downshift.
	 * offset 4121
	 */
	int8_t smAccumulatorDownshiftThreshold;
	/**
	 * Engine SM: once the Accelerating rate threshold is met, hold the Accelerating state for at least this long after the rate drops back below threshold. A fresh threshold crossing during the hold resets it back to the full duration. Broken immediately by a lift into the Coasting/Overrun phase, so a stale hold can never mask Overrun/DFCO. 0 = no hold (raw signal, legacy behavior).
	 * units: ms
	 * offset 4122
	 */
	uint16_t smAccelHoldMs;
	/**
	 * Engine SM: Accumulator climb rate in %/s per 1x threshold ratio. At exactly the threshold rate, the accumulator changes by this many %/s. Larger = faster response.
	 * units: %/s
	 * offset 4124
	 */
	float smAccumulatorGain;
	/**
	 * Engine SM: Rate at which the accumulator decays toward 0 (%/s) when the signal is within the �threshold dead-band. Larger = faster decay.
	 * units: %/s
	 * offset 4128
	 */
	float smAccumulatorDecayRate;
	/**
	 * Engine SM: once continuously in the Accelerating state for this long, a still-negative accumulator (left over from a prior decel run) is forced to 0 instead of waiting for it to decay/climb across zero on its own. Symmetrically, once continuously in Decelerating or Overrun for this long, a still-positive accumulator is forced to 0. Lets a same-gear direction reversal (e.g. a long overrun immediately followed by acceleration) shed a large stale opposite-sign accumulator quickly, rather than needing an equally long run the other way to null it out and risking a stale shift-direction call (e.g. a spurious downshift blip on clutch-in right after tipping back into the throttle). 0 = disabled (legacy decay/cross-only behavior).
	 * units: ms
	 * offset 4132
	 */
	uint16_t smAccumulatorSnapTimeMs;
	/**
	 * Engine Temperature Overlay: CLT below this is Cold engine. Between this and smHotTempThreshold is Operating temperature.
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 4134
	 */
	int16_t smColdTempThreshold;
	/**
	 * Engine Temperature Overlay: CLT above this is Hot engine. Below smColdTempThreshold is Cold, between both is Operating temperature.
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 4136
	 */
	int16_t smHotTempThreshold;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4138
	 */
	uint8_t alignmentFill_at_4138[2] = {};
	/**
	 * Add an AFR offset according to continuous time in the Engine State Machine WOT state. Requires Enable Engine State Machine. Negative values richen; positive values lean. Leaving WOT resets the timer and offset.
	offset 4140 bit 0 */
	bool wotEnrichmentEnabled : 1 {};
	/**
	offset 4140 bit 1 */
	bool unusedBit_1374_1 : 1 {};
	/**
	offset 4140 bit 2 */
	bool unusedBit_1374_2 : 1 {};
	/**
	offset 4140 bit 3 */
	bool unusedBit_1374_3 : 1 {};
	/**
	offset 4140 bit 4 */
	bool unusedBit_1374_4 : 1 {};
	/**
	offset 4140 bit 5 */
	bool unusedBit_1374_5 : 1 {};
	/**
	offset 4140 bit 6 */
	bool unusedBit_1374_6 : 1 {};
	/**
	offset 4140 bit 7 */
	bool unusedBit_1374_7 : 1 {};
	/**
	offset 4140 bit 8 */
	bool unusedBit_1374_8 : 1 {};
	/**
	offset 4140 bit 9 */
	bool unusedBit_1374_9 : 1 {};
	/**
	offset 4140 bit 10 */
	bool unusedBit_1374_10 : 1 {};
	/**
	offset 4140 bit 11 */
	bool unusedBit_1374_11 : 1 {};
	/**
	offset 4140 bit 12 */
	bool unusedBit_1374_12 : 1 {};
	/**
	offset 4140 bit 13 */
	bool unusedBit_1374_13 : 1 {};
	/**
	offset 4140 bit 14 */
	bool unusedBit_1374_14 : 1 {};
	/**
	offset 4140 bit 15 */
	bool unusedBit_1374_15 : 1 {};
	/**
	offset 4140 bit 16 */
	bool unusedBit_1374_16 : 1 {};
	/**
	offset 4140 bit 17 */
	bool unusedBit_1374_17 : 1 {};
	/**
	offset 4140 bit 18 */
	bool unusedBit_1374_18 : 1 {};
	/**
	offset 4140 bit 19 */
	bool unusedBit_1374_19 : 1 {};
	/**
	offset 4140 bit 20 */
	bool unusedBit_1374_20 : 1 {};
	/**
	offset 4140 bit 21 */
	bool unusedBit_1374_21 : 1 {};
	/**
	offset 4140 bit 22 */
	bool unusedBit_1374_22 : 1 {};
	/**
	offset 4140 bit 23 */
	bool unusedBit_1374_23 : 1 {};
	/**
	offset 4140 bit 24 */
	bool unusedBit_1374_24 : 1 {};
	/**
	offset 4140 bit 25 */
	bool unusedBit_1374_25 : 1 {};
	/**
	offset 4140 bit 26 */
	bool unusedBit_1374_26 : 1 {};
	/**
	offset 4140 bit 27 */
	bool unusedBit_1374_27 : 1 {};
	/**
	offset 4140 bit 28 */
	bool unusedBit_1374_28 : 1 {};
	/**
	offset 4140 bit 29 */
	bool unusedBit_1374_29 : 1 {};
	/**
	offset 4140 bit 30 */
	bool unusedBit_1374_30 : 1 {};
	/**
	offset 4140 bit 31 */
	bool unusedBit_1374_31 : 1 {};
	/**
	 * Continuous time in WOT, capped at 30 seconds.
	 * units: s
	 * offset 4144
	 */
	float wotEnrichmentTimeBins[WOT_ENRICHMENT_SIZE] = {};
	/**
	 * Offset added to the target AFR after the fuel-dependent stoichiometric conversion. This is an AFR change, not a fuel percentage.
	 * units: afr
	 * offset 4176
	 */
	float wotEnrichmentAfrAdder[WOT_ENRICHMENT_SIZE] = {};
	/**
	 * VVT Advanced Mode: master enable. Replaces the fixed PID offset (Hold Duty) with an oil-pressure-based base duty curve, and the fixed PID P factor with a distance-from-target P factor curve.
	offset 4208 bit 0 */
	bool vvtAdvancedModeEnabled : 1 {};
	/**
	offset 4208 bit 1 */
	bool unusedBit_1408_1 : 1 {};
	/**
	offset 4208 bit 2 */
	bool unusedBit_1408_2 : 1 {};
	/**
	offset 4208 bit 3 */
	bool unusedBit_1408_3 : 1 {};
	/**
	offset 4208 bit 4 */
	bool unusedBit_1408_4 : 1 {};
	/**
	offset 4208 bit 5 */
	bool unusedBit_1408_5 : 1 {};
	/**
	offset 4208 bit 6 */
	bool unusedBit_1408_6 : 1 {};
	/**
	offset 4208 bit 7 */
	bool unusedBit_1408_7 : 1 {};
	/**
	offset 4208 bit 8 */
	bool unusedBit_1408_8 : 1 {};
	/**
	offset 4208 bit 9 */
	bool unusedBit_1408_9 : 1 {};
	/**
	offset 4208 bit 10 */
	bool unusedBit_1408_10 : 1 {};
	/**
	offset 4208 bit 11 */
	bool unusedBit_1408_11 : 1 {};
	/**
	offset 4208 bit 12 */
	bool unusedBit_1408_12 : 1 {};
	/**
	offset 4208 bit 13 */
	bool unusedBit_1408_13 : 1 {};
	/**
	offset 4208 bit 14 */
	bool unusedBit_1408_14 : 1 {};
	/**
	offset 4208 bit 15 */
	bool unusedBit_1408_15 : 1 {};
	/**
	offset 4208 bit 16 */
	bool unusedBit_1408_16 : 1 {};
	/**
	offset 4208 bit 17 */
	bool unusedBit_1408_17 : 1 {};
	/**
	offset 4208 bit 18 */
	bool unusedBit_1408_18 : 1 {};
	/**
	offset 4208 bit 19 */
	bool unusedBit_1408_19 : 1 {};
	/**
	offset 4208 bit 20 */
	bool unusedBit_1408_20 : 1 {};
	/**
	offset 4208 bit 21 */
	bool unusedBit_1408_21 : 1 {};
	/**
	offset 4208 bit 22 */
	bool unusedBit_1408_22 : 1 {};
	/**
	offset 4208 bit 23 */
	bool unusedBit_1408_23 : 1 {};
	/**
	offset 4208 bit 24 */
	bool unusedBit_1408_24 : 1 {};
	/**
	offset 4208 bit 25 */
	bool unusedBit_1408_25 : 1 {};
	/**
	offset 4208 bit 26 */
	bool unusedBit_1408_26 : 1 {};
	/**
	offset 4208 bit 27 */
	bool unusedBit_1408_27 : 1 {};
	/**
	offset 4208 bit 28 */
	bool unusedBit_1408_28 : 1 {};
	/**
	offset 4208 bit 29 */
	bool unusedBit_1408_29 : 1 {};
	/**
	offset 4208 bit 30 */
	bool unusedBit_1408_30 : 1 {};
	/**
	offset 4208 bit 31 */
	bool unusedBit_1408_31 : 1 {};
	/**
	 * Intake VVT integral minimum. Both integral limits zero restore defaults of -1000 and 1000.
	 * units: %
	 * offset 4212
	 */
	int16_t vvtIntake_iTermMin;
	/**
	 * Intake VVT integral maximum. Applies in both basic and advanced modes.
	 * units: %
	 * offset 4214
	 */
	int16_t vvtIntake_iTermMax;
	/**
	 * Exhaust VVT integral minimum. Both integral limits zero restore defaults of -1000 and 1000.
	 * units: %
	 * offset 4216
	 */
	int16_t vvtExhaust_iTermMin;
	/**
	 * Exhaust VVT integral maximum. Applies in both basic and advanced modes.
	 * units: %
	 * offset 4218
	 */
	int16_t vvtExhaust_iTermMax;
	/**
	 * Overrun uses the TPS, RPM and vehicle-speed thresholds below. Decel requires Enable Engine State Machine and its Decelerating state, or RPM falling faster than the Decel RPM rate threshold when no vehicle-speed sensor is configured. Decel does not use the overrun TPS/RPM/speed/gear gates. Both accepts either path. Coolant, MAP, tuning and Lua guards apply in all modes. Active state-machine shifts suppress fuel cut.
	 * offset 4220
	 */
	dfco_fuel_cut_mode_e dfcoFuelCutMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4221
	 */
	uint8_t alignmentFill_at_4221[3] = {};
	/**
	 * Require a valid DetectedGear greater than zero for the Overrun path. Neutral, unknown or invalid gear prevents overrun fuel cut. Configure gear detection before enabling. Does not restrict the Decel path.
	offset 4224 bit 0 */
	bool coastingFuelCutRequiresGear : 1 {};
	/**
	offset 4224 bit 1 */
	bool unusedBit_1446_1 : 1 {};
	/**
	offset 4224 bit 2 */
	bool unusedBit_1446_2 : 1 {};
	/**
	offset 4224 bit 3 */
	bool unusedBit_1446_3 : 1 {};
	/**
	offset 4224 bit 4 */
	bool unusedBit_1446_4 : 1 {};
	/**
	offset 4224 bit 5 */
	bool unusedBit_1446_5 : 1 {};
	/**
	offset 4224 bit 6 */
	bool unusedBit_1446_6 : 1 {};
	/**
	offset 4224 bit 7 */
	bool unusedBit_1446_7 : 1 {};
	/**
	offset 4224 bit 8 */
	bool unusedBit_1446_8 : 1 {};
	/**
	offset 4224 bit 9 */
	bool unusedBit_1446_9 : 1 {};
	/**
	offset 4224 bit 10 */
	bool unusedBit_1446_10 : 1 {};
	/**
	offset 4224 bit 11 */
	bool unusedBit_1446_11 : 1 {};
	/**
	offset 4224 bit 12 */
	bool unusedBit_1446_12 : 1 {};
	/**
	offset 4224 bit 13 */
	bool unusedBit_1446_13 : 1 {};
	/**
	offset 4224 bit 14 */
	bool unusedBit_1446_14 : 1 {};
	/**
	offset 4224 bit 15 */
	bool unusedBit_1446_15 : 1 {};
	/**
	offset 4224 bit 16 */
	bool unusedBit_1446_16 : 1 {};
	/**
	offset 4224 bit 17 */
	bool unusedBit_1446_17 : 1 {};
	/**
	offset 4224 bit 18 */
	bool unusedBit_1446_18 : 1 {};
	/**
	offset 4224 bit 19 */
	bool unusedBit_1446_19 : 1 {};
	/**
	offset 4224 bit 20 */
	bool unusedBit_1446_20 : 1 {};
	/**
	offset 4224 bit 21 */
	bool unusedBit_1446_21 : 1 {};
	/**
	offset 4224 bit 22 */
	bool unusedBit_1446_22 : 1 {};
	/**
	offset 4224 bit 23 */
	bool unusedBit_1446_23 : 1 {};
	/**
	offset 4224 bit 24 */
	bool unusedBit_1446_24 : 1 {};
	/**
	offset 4224 bit 25 */
	bool unusedBit_1446_25 : 1 {};
	/**
	offset 4224 bit 26 */
	bool unusedBit_1446_26 : 1 {};
	/**
	offset 4224 bit 27 */
	bool unusedBit_1446_27 : 1 {};
	/**
	offset 4224 bit 28 */
	bool unusedBit_1446_28 : 1 {};
	/**
	offset 4224 bit 29 */
	bool unusedBit_1446_29 : 1 {};
	/**
	offset 4224 bit 30 */
	bool unusedBit_1446_30 : 1 {};
	/**
	offset 4224 bit 31 */
	bool unusedBit_1446_31 : 1 {};
	/**
	 * Single relay preserves normal priming and engine-motion control. Dual stages a second relay. PWM regulates low fuel pressure. Burn changes to mode, pins or PWM frequency before use.
	 * offset 4228
	 */
	fuel_pump_mode_e fuelPumpMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4229
	 */
	uint8_t alignmentFill_at_4229[1] = {};
	/**
	 * Secondary pump relay output, used in Dual relay mode.
	 * offset 4230
	 */
	output_pin_e fuelPump2Pin;
	/**
	 * Secondary pump output polarity.
	 * offset 4232
	 */
	pin_output_mode_e fuelPump2PinMode;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4233
	 */
	uint8_t alignmentFill_at_4233[1] = {};
	/**
	 * Secondary pump engages only when RPM, fueling load and TPS all exceed their thresholds.
	 * units: rpm
	 * offset 4234
	 */
	uint16_t secondaryFpActivationRpm;
	/**
	 * Fueling-load threshold for the secondary pump. Speed Density uses MAP in kPa, other fueling algorithms use their own load scale.
	 * units: load
	 * offset 4236
	 */
	uint16_t secondaryFpActivationLoad;
	/**
	 * TPS threshold for the secondary pump.
	 * units: %
	 * offset 4238
	 */
	uint8_t secondaryFpActivationTps;
	/**
	 * Secondary pump releases when any input falls below its activation threshold minus hysteresis.
	 * units: %
	 * offset 4239
	 */
	uint8_t secondaryFpTpsHysteresis;
	/**
	 * RPM release hysteresis for the secondary pump.
	 * units: rpm
	 * offset 4240
	 */
	uint16_t secondaryFpRpmHysteresis;
	/**
	 * Fueling-load release hysteresis for the secondary pump.
	 * units: load
	 * offset 4242
	 */
	uint16_t secondaryFpLoadHysteresis;
	/**
	 * PWM command frequency. Use a compatible pump controller or power driver and its specified frequency. Burn frequency changes.
	 * units: Hz
	 * offset 4244
	 */
	uint16_t fuelPumpPwmFrequency;
	/**
	 * Minimum duty while pressure control is active, including relief or an invalid control result. An inactive pump always receives zero duty.
	 * units: %
	 * offset 4246
	 */
	uint8_t fuelPumpMinDuty;
	/**
	 * Maximum running duty and key-on prime duty.
	 * units: %
	 * offset 4247
	 */
	uint8_t fuelPumpMaxDuty;
	/**
	 * Fuel-pressure PID correction added to the base-duty map. Output limits are signed duty corrections, not total pump duty.
	 * offset 4248
	 */
	pid_s fuelPumpControl;
	/**
	 * Minimum integral correction.
	 * units: %
	 * offset 4268
	 */
	int16_t fuelPump_iTermMin;
	/**
	 * Maximum integral correction.
	 * units: %
	 * offset 4270
	 */
	int16_t fuelPump_iTermMax;
	/**
	 * Hold minimum active duty during low-demand overpressure. Intended for returnless systems. Feedback resumes below the recovery threshold or when fuel demand increases.
	offset 4272 bit 0 */
	bool fuelPumpAggressiveRelief : 1 {};
	/**
	offset 4272 bit 1 */
	bool unusedBit_1495_1 : 1 {};
	/**
	offset 4272 bit 2 */
	bool unusedBit_1495_2 : 1 {};
	/**
	offset 4272 bit 3 */
	bool unusedBit_1495_3 : 1 {};
	/**
	offset 4272 bit 4 */
	bool unusedBit_1495_4 : 1 {};
	/**
	offset 4272 bit 5 */
	bool unusedBit_1495_5 : 1 {};
	/**
	offset 4272 bit 6 */
	bool unusedBit_1495_6 : 1 {};
	/**
	offset 4272 bit 7 */
	bool unusedBit_1495_7 : 1 {};
	/**
	offset 4272 bit 8 */
	bool unusedBit_1495_8 : 1 {};
	/**
	offset 4272 bit 9 */
	bool unusedBit_1495_9 : 1 {};
	/**
	offset 4272 bit 10 */
	bool unusedBit_1495_10 : 1 {};
	/**
	offset 4272 bit 11 */
	bool unusedBit_1495_11 : 1 {};
	/**
	offset 4272 bit 12 */
	bool unusedBit_1495_12 : 1 {};
	/**
	offset 4272 bit 13 */
	bool unusedBit_1495_13 : 1 {};
	/**
	offset 4272 bit 14 */
	bool unusedBit_1495_14 : 1 {};
	/**
	offset 4272 bit 15 */
	bool unusedBit_1495_15 : 1 {};
	/**
	offset 4272 bit 16 */
	bool unusedBit_1495_16 : 1 {};
	/**
	offset 4272 bit 17 */
	bool unusedBit_1495_17 : 1 {};
	/**
	offset 4272 bit 18 */
	bool unusedBit_1495_18 : 1 {};
	/**
	offset 4272 bit 19 */
	bool unusedBit_1495_19 : 1 {};
	/**
	offset 4272 bit 20 */
	bool unusedBit_1495_20 : 1 {};
	/**
	offset 4272 bit 21 */
	bool unusedBit_1495_21 : 1 {};
	/**
	offset 4272 bit 22 */
	bool unusedBit_1495_22 : 1 {};
	/**
	offset 4272 bit 23 */
	bool unusedBit_1495_23 : 1 {};
	/**
	offset 4272 bit 24 */
	bool unusedBit_1495_24 : 1 {};
	/**
	offset 4272 bit 25 */
	bool unusedBit_1495_25 : 1 {};
	/**
	offset 4272 bit 26 */
	bool unusedBit_1495_26 : 1 {};
	/**
	offset 4272 bit 27 */
	bool unusedBit_1495_27 : 1 {};
	/**
	offset 4272 bit 28 */
	bool unusedBit_1495_28 : 1 {};
	/**
	offset 4272 bit 29 */
	bool unusedBit_1495_29 : 1 {};
	/**
	offset 4272 bit 30 */
	bool unusedBit_1495_30 : 1 {};
	/**
	offset 4272 bit 31 */
	bool unusedBit_1495_31 : 1 {};
	/**
	 * Relief is eligible below this injected mass per cycle.
	 * units: mg
	 * offset 4276
	 */
	uint16_t fuelPumpReliefMaxInjectedMass;
	/**
	 * Engage relief above target pressure plus this value.
	 * units: kPa
	 * offset 4278
	 */
	uint16_t fuelPumpReliefEngageOverpressure;
	/**
	 * Release relief at or below target plus this value. Set below the engagement threshold.
	 * units: kPa
	 * offset 4280
	 */
	uint16_t fuelPumpReliefRecoverOverpressure;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 4282
	 */
	uint8_t alignmentFill_at_4282[2] = {};
};
static_assert(sizeof(engine_configuration_s) == 4284);

// start of ign_cyl_trim_s
struct ign_cyl_trim_s {
	/**
	 * offset 0
	 */
	scaled_channel<int8_t, 5, 1> table[IGN_TRIM_SIZE][IGN_TRIM_SIZE] = {};
};
static_assert(sizeof(ign_cyl_trim_s) == 16);

// start of fuel_cyl_trim_s
struct fuel_cyl_trim_s {
	/**
	 * offset 0
	 */
	scaled_channel<int8_t, 5, 1> table[FUEL_TRIM_SIZE][FUEL_TRIM_SIZE] = {};
};
static_assert(sizeof(fuel_cyl_trim_s) == 16);

// start of blend_table_s
struct blend_table_s {
	/**
	 * offset 0
	 */
	scaled_channel<int16_t, 1, 1> table[BLEND_TABLE_COUNT][BLEND_TABLE_COUNT] = {};
	/**
	 * units: Load
	 * offset 128
	 */
	uint16_t loadBins[BLEND_TABLE_COUNT] = {};
	/**
	 * units: RPM
	 * offset 144
	 */
	uint16_t rpmBins[BLEND_TABLE_COUNT] = {};
	/**
	 * offset 160
	 */
	gppwm_channel_e blendParameter;
	/**
	 * offset 161
	 */
	gppwm_channel_e yAxisOverride;
	/**
	 * offset 162
	 */
	scaled_channel<int16_t, 10, 1> blendBins[BLEND_FACTOR_SIZE] = {};
	/**
	 * units: %
	 * offset 178
	 */
	scaled_channel<uint8_t, 2, 1> blendValues[BLEND_FACTOR_SIZE] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 186
	 */
	uint8_t alignmentFill_at_186[2] = {};
};
static_assert(sizeof(blend_table_s) == 188);

// start of blend_table_s_BLEND_PRECISION
struct blend_table_s_BLEND_PRECISION {
	/**
	 * offset 0
	 */
	scaled_channel<int16_t, 10, 1> table[BLEND_TABLE_COUNT][BLEND_TABLE_COUNT] = {};
	/**
	 * units: Load
	 * offset 128
	 */
	uint16_t loadBins[BLEND_TABLE_COUNT] = {};
	/**
	 * units: RPM
	 * offset 144
	 */
	uint16_t rpmBins[BLEND_TABLE_COUNT] = {};
	/**
	 * offset 160
	 */
	gppwm_channel_e blendParameter;
	/**
	 * offset 161
	 */
	gppwm_channel_e yAxisOverride;
	/**
	 * offset 162
	 */
	scaled_channel<int16_t, 10, 1> blendBins[BLEND_FACTOR_SIZE] = {};
	/**
	 * units: %
	 * offset 178
	 */
	scaled_channel<uint8_t, 2, 1> blendValues[BLEND_FACTOR_SIZE] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 186
	 */
	uint8_t alignmentFill_at_186[2] = {};
};
static_assert(sizeof(blend_table_s_BLEND_PRECISION) == 188);

// start of blend_table_s_TARGET_AFR_BLEND_PRECISION
struct blend_table_s_TARGET_AFR_BLEND_PRECISION {
	/**
	 * offset 0
	 */
	scaled_channel<int16_t, 100, 1> table[BLEND_TABLE_COUNT][BLEND_TABLE_COUNT] = {};
	/**
	 * units: Load
	 * offset 128
	 */
	uint16_t loadBins[BLEND_TABLE_COUNT] = {};
	/**
	 * units: RPM
	 * offset 144
	 */
	uint16_t rpmBins[BLEND_TABLE_COUNT] = {};
	/**
	 * offset 160
	 */
	gppwm_channel_e blendParameter;
	/**
	 * offset 161
	 */
	gppwm_channel_e yAxisOverride;
	/**
	 * offset 162
	 */
	scaled_channel<int16_t, 10, 1> blendBins[BLEND_FACTOR_SIZE] = {};
	/**
	 * units: %
	 * offset 178
	 */
	scaled_channel<uint8_t, 2, 1> blendValues[BLEND_FACTOR_SIZE] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 186
	 */
	uint8_t alignmentFill_at_186[2] = {};
};
static_assert(sizeof(blend_table_s_TARGET_AFR_BLEND_PRECISION) == 188);

// start of KnockGain
struct KnockGain {
	/**
	 * units: dB
	 * offset 0
	 */
	int8_t table[6][6] = {};
};
static_assert(sizeof(KnockGain) == 36);

// start of persistent_config_s
struct persistent_config_s {
	/**
	 * offset 0
	 */
	engine_configuration_s engineConfiguration;
	/**
	 * offset 4284
	 */
	float tmfTable[TMF_RATIO_SIZE][TMF_SIZE] = {};
	/**
	 * offset 4300
	 */
	float tmfRatioBins[TMF_RATIO_SIZE] = {};
	/**
	 * offset 4308
	 */
	float tmfOpeningBins[TMF_SIZE] = {};
	/**
	 * units: mult
	 * offset 4316
	 */
	float postCrankingFactor[CRANKING_ENRICH_CLT_COUNT][CRANKING_ENRICH_COUNT] = {};
	/**
	 * units: count
	 * offset 4460
	 */
	uint16_t postCrankingDurationBins[CRANKING_ENRICH_COUNT] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 4472
	 */
	int16_t postCrankingCLTBins[CRANKING_ENRICH_CLT_COUNT] = {};
	/**
	 * target TPS value, 0 to 100%
	 * TODO: use int8 data date once we template interpolation method
	 * units: target TPS position
	 * offset 4484
	 */
	float etbBiasBins[ETB_BIAS_CURVE_LENGTH] = {};
	/**
	 * PWM bias, open loop component of PID closed loop control
	 * units: ETB duty cycle bias
	 * offset 4516
	 */
	float etbBiasValues[ETB_BIAS_CURVE_LENGTH] = {};
	/**
	 * Use stock M74.9 position regulator instead of the classic PID
	offset 4548 bit 0 */
	bool etbUseStockRegulator : 1 {};
	/**
	offset 4548 bit 1 */
	bool unusedBit_10_1 : 1 {};
	/**
	offset 4548 bit 2 */
	bool unusedBit_10_2 : 1 {};
	/**
	offset 4548 bit 3 */
	bool unusedBit_10_3 : 1 {};
	/**
	offset 4548 bit 4 */
	bool unusedBit_10_4 : 1 {};
	/**
	offset 4548 bit 5 */
	bool unusedBit_10_5 : 1 {};
	/**
	offset 4548 bit 6 */
	bool unusedBit_10_6 : 1 {};
	/**
	offset 4548 bit 7 */
	bool unusedBit_10_7 : 1 {};
	/**
	offset 4548 bit 8 */
	bool unusedBit_10_8 : 1 {};
	/**
	offset 4548 bit 9 */
	bool unusedBit_10_9 : 1 {};
	/**
	offset 4548 bit 10 */
	bool unusedBit_10_10 : 1 {};
	/**
	offset 4548 bit 11 */
	bool unusedBit_10_11 : 1 {};
	/**
	offset 4548 bit 12 */
	bool unusedBit_10_12 : 1 {};
	/**
	offset 4548 bit 13 */
	bool unusedBit_10_13 : 1 {};
	/**
	offset 4548 bit 14 */
	bool unusedBit_10_14 : 1 {};
	/**
	offset 4548 bit 15 */
	bool unusedBit_10_15 : 1 {};
	/**
	offset 4548 bit 16 */
	bool unusedBit_10_16 : 1 {};
	/**
	offset 4548 bit 17 */
	bool unusedBit_10_17 : 1 {};
	/**
	offset 4548 bit 18 */
	bool unusedBit_10_18 : 1 {};
	/**
	offset 4548 bit 19 */
	bool unusedBit_10_19 : 1 {};
	/**
	offset 4548 bit 20 */
	bool unusedBit_10_20 : 1 {};
	/**
	offset 4548 bit 21 */
	bool unusedBit_10_21 : 1 {};
	/**
	offset 4548 bit 22 */
	bool unusedBit_10_22 : 1 {};
	/**
	offset 4548 bit 23 */
	bool unusedBit_10_23 : 1 {};
	/**
	offset 4548 bit 24 */
	bool unusedBit_10_24 : 1 {};
	/**
	offset 4548 bit 25 */
	bool unusedBit_10_25 : 1 {};
	/**
	offset 4548 bit 26 */
	bool unusedBit_10_26 : 1 {};
	/**
	offset 4548 bit 27 */
	bool unusedBit_10_27 : 1 {};
	/**
	offset 4548 bit 28 */
	bool unusedBit_10_28 : 1 {};
	/**
	offset 4548 bit 29 */
	bool unusedBit_10_29 : 1 {};
	/**
	offset 4548 bit 30 */
	bool unusedBit_10_30 : 1 {};
	/**
	offset 4548 bit 31 */
	bool unusedBit_10_31 : 1 {};
	/**
	 * stock ETB P-curve bins
	 * units: %
	 * offset 4552
	 */
	float etbStockPBins[ETB_STOCK_P_CURVE_SIZE] = {};
	/**
	 * stock ETB P-curve values
	 * offset 4600
	 */
	float etbStockPValues[ETB_STOCK_P_CURVE_SIZE] = {};
	/**
	 * stock ETB I-curve bins
	 * units: %
	 * offset 4648
	 */
	float etbStockIBins[ETB_STOCK_I_CURVE_SIZE] = {};
	/**
	 * stock ETB I-curve values
	 * offset 4712
	 */
	float etbStockIValues[ETB_STOCK_I_CURVE_SIZE] = {};
	/**
	 * stock ETB I-curve filter gain
	 * offset 4776
	 */
	float etbStockIFilterGain;
	/**
	 * stock ETB feed-forward 1 bins
	 * units: %
	 * offset 4780
	 */
	float etbStockFf1Bins[ETB_STOCK_FF1_CURVE_SIZE] = {};
	/**
	 * stock ETB feed-forward 1 values
	 * offset 4820
	 */
	float etbStockFf1Values[ETB_STOCK_FF1_CURVE_SIZE] = {};
	/**
	 * stock ETB feed-forward 2 bins
	 * units: %
	 * offset 4860
	 */
	float etbStockFf2Bins[ETB_STOCK_FF2_CURVE_SIZE] = {};
	/**
	 * stock ETB feed-forward 2 values
	 * offset 4876
	 */
	float etbStockFf2Values[ETB_STOCK_FF2_CURVE_SIZE] = {};
	/**
	 * stock ETB feed-forward negative scale
	 * offset 4892
	 */
	float etbStockFfScaleNeg[ETB_STOCK_I_CURVE_SIZE] = {};
	/**
	 * stock ETB feed-forward positive scale
	 * offset 4956
	 */
	float etbStockFfScalePos[ETB_STOCK_I_CURVE_SIZE] = {};
	/**
	 * stock ETB I2-curve bins
	 * units: %
	 * offset 5020
	 */
	float etbStockI2Bins[ETB_STOCK_I2_CURVE_SIZE] = {};
	/**
	 * stock ETB I2-curve values
	 * offset 5068
	 */
	float etbStockI2Values[ETB_STOCK_I2_CURVE_SIZE] = {};
	/**
	 * stock ETB I2 clamp-curve bins
	 * units: %
	 * offset 5116
	 */
	float etbStockI2ClampBins[ETB_STOCK_I2_CURVE_SIZE] = {};
	/**
	 * stock ETB I2 clamp-curve values
	 * offset 5164
	 */
	float etbStockI2ClampValues[ETB_STOCK_I2_CURVE_SIZE] = {};
	/**
	 * stock ETB I2 lower limit
	 * offset 5212
	 */
	float etbStockI2LimitMin;
	/**
	 * stock ETB I2 upper limit
	 * offset 5216
	 */
	float etbStockI2LimitMax;
	/**
	 * stock ETB D-curve bins
	 * units: %
	 * offset 5220
	 */
	float etbStockDBins[ETB_STOCK_I2_CURVE_SIZE] = {};
	/**
	 * stock ETB D-curve values
	 * offset 5268
	 */
	float etbStockDValues[ETB_STOCK_I2_CURVE_SIZE] = {};
	/**
	 * stock ETB D-scale bins
	 * units: %
	 * offset 5316
	 */
	float etbStockDScaleBins[ETB_STOCK_I2_CURVE_SIZE] = {};
	/**
	 * stock ETB D-scale values
	 * offset 5364
	 */
	float etbStockDScaleValues[ETB_STOCK_I2_CURVE_SIZE] = {};
	/**
	 * stock ETB battery-voltage gain bins
	 * units: V
	 * offset 5412
	 */
	float etbStockUbatGainBins[ETB_STOCK_UBAT_GAIN_CURVE_SIZE] = {};
	/**
	 * stock ETB battery-voltage gain values
	 * offset 5468
	 */
	float etbStockUbatGainValues[ETB_STOCK_UBAT_GAIN_CURVE_SIZE] = {};
	/**
	 * stock ETB maximum duty cycle
	 * offset 5524
	 */
	float etbStockDutyMax;
	/**
	 * stock ETB minimum duty cycle
	 * offset 5528
	 */
	float etbStockDutyMin;
	/**
	 * target Wastegate value, 0 to 100%
	 * units: target DC position
	 * offset 5532
	 */
	int8_t dcWastegateBiasBins[ETB_BIAS_CURVE_LENGTH] = {};
	/**
	 * PWM bias, open loop component of PID closed loop control
	 * units: DC wastegate duty cycle bias
	 * offset 5540
	 */
	scaled_channel<int16_t, 100, 1> dcWastegateBiasValues[ETB_BIAS_CURVE_LENGTH] = {};
	/**
	 * units: %
	 * offset 5556
	 */
	scaled_channel<uint8_t, 20, 1> iacPidMultTable[IAC_PID_MULT_SIZE][IAC_PID_MULT_SIZE] = {};
	/**
	 * units: Load
	 * offset 5620
	 */
	uint8_t iacPidMultLoadBins[IAC_PID_MULT_SIZE] = {};
	/**
	 * units: RPM
	 * offset 5628
	 */
	scaled_channel<uint8_t, 1, 10> iacPidMultRpmBins[IAC_PID_MULT_RPM_SIZE] = {};
	/**
	 * On Single Coil or Wasted Spark setups you have to lower dwell at high RPM
	 * units: RPM
	 * offset 5636
	 */
	uint16_t sparkDwellRpmBins[DWELL_CURVE_SIZE] = {};
	/**
	 * units: ms
	 * offset 5652
	 */
	scaled_channel<uint16_t, 100, 1> sparkDwellValues[DWELL_CURVE_SIZE] = {};
	/**
	 * CLT-based target RPM for automatic idle controller
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 5668
	 */
	scaled_channel<int16_t, 1, 1> cltIdleRpmBins[CLT_CURVE_SIZE] = {};
	/**
	 * See idleRpmPid
	 * units: RPM
	 * offset 5700
	 */
	scaled_channel<uint8_t, 1, 20> cltIdleRpm[CLT_CURVE_SIZE] = {};
	/**
	 * units: deg
	 * offset 5716
	 */
	scaled_channel<int16_t, 10, 1> ignitionCltCorrTable[CLT_TIMING_LOAD_AXIS_SIZE][CLT_TIMING_TEMP_AXIS_SIZE] = {};
	/**
	 * CLT-based timing correction
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 5766
	 */
	scaled_channel<int16_t, 1, 1> ignitionCltCorrTempBins[CLT_TIMING_TEMP_AXIS_SIZE] = {};
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 5776
	 */
	scaled_channel<uint8_t, 1, 5> ignitionCltCorrLoadBins[CLT_TIMING_LOAD_AXIS_SIZE] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 5781
	 */
	uint8_t alignmentFill_at_5781[3] = {};
	/**
	 * units: x
	 * offset 5784
	 */
	float scriptCurve1Bins[SCRIPT_CURVE_16] = {};
	/**
	 * units: y
	 * offset 5848
	 */
	float scriptCurve1[SCRIPT_CURVE_16] = {};
	/**
	 * units: x
	 * offset 5912
	 */
	float scriptCurve2Bins[SCRIPT_CURVE_16] = {};
	/**
	 * units: y
	 * offset 5976
	 */
	float scriptCurve2[SCRIPT_CURVE_16] = {};
	/**
	 * units: x
	 * offset 6040
	 */
	float scriptCurve3Bins[SCRIPT_CURVE_8] = {};
	/**
	 * units: y
	 * offset 6072
	 */
	float scriptCurve3[SCRIPT_CURVE_8] = {};
	/**
	 * units: x
	 * offset 6104
	 */
	float scriptCurve4Bins[SCRIPT_CURVE_8] = {};
	/**
	 * units: y
	 * offset 6136
	 */
	float scriptCurve4[SCRIPT_CURVE_8] = {};
	/**
	 * units: x
	 * offset 6168
	 */
	float scriptCurve5Bins[SCRIPT_CURVE_8] = {};
	/**
	 * units: y
	 * offset 6200
	 */
	float scriptCurve5[SCRIPT_CURVE_8] = {};
	/**
	 * units: x
	 * offset 6232
	 */
	float scriptCurve6Bins[SCRIPT_CURVE_8] = {};
	/**
	 * units: y
	 * offset 6264
	 */
	float scriptCurve6[SCRIPT_CURVE_8] = {};
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 6296
	 */
	float baroCorrPressureBins[BARO_CORR_SIZE] = {};
	/**
	 * units: RPM
	 * offset 6312
	 */
	float baroCorrRpmBins[BARO_CORR_SIZE] = {};
	/**
	 * units: ratio
	 * offset 6328
	 */
	float baroCorrTable[BARO_CORR_SIZE][BARO_CORR_SIZE] = {};
	/**
	 * Cranking fuel correction coefficient based on TPS
	 * units: Ratio
	 * offset 6392
	 */
	float crankingTpsCoef[CRANKING_CURVE_SIZE] = {};
	/**
	 * units: %
	 * offset 6424
	 */
	float crankingTpsBins[CRANKING_CURVE_SIZE] = {};
	/**
	 * Optional timing advance table for Cranking (see useSeparateAdvanceForCranking)
	 * units: RPM
	 * offset 6456
	 */
	uint16_t crankingAdvanceBins[CRANKING_ADVANCE_CURVE_SIZE] = {};
	/**
	 * Optional timing advance table for Cranking (see useSeparateAdvanceForCranking)
	 * units: deg
	 * offset 6464
	 */
	scaled_channel<int16_t, 100, 1> crankingAdvance[CRANKING_ADVANCE_CURVE_SIZE] = {};
	/**
	 * RPM-based idle position for coasting
	 * units: RPM
	 * offset 6472
	 */
	scaled_channel<uint8_t, 1, 100> iacCoastingRpmBins[CLT_CURVE_SIZE] = {};
	/**
	 * RPM-based idle position for coasting
	 * units: %
	 * offset 6488
	 */
	scaled_channel<uint8_t, 2, 1> iacCoasting[CLT_CURVE_SIZE] = {};
	/**
	 * offset 6504
	 */
	scaled_channel<uint8_t, 2, 1> boostTableOpenLoop[BOOST_LOAD_COUNT][BOOST_RPM_COUNT] = {};
	/**
	 * units: RPM
	 * offset 6568
	 */
	scaled_channel<uint8_t, 1, 100> boostRpmBins[BOOST_RPM_COUNT] = {};
	/**
	 * offset 6576
	 */
	uint16_t boostOpenLoopLoadBins[BOOST_LOAD_COUNT] = {};
	/**
	 * offset 6592
	 */
	scaled_channel<uint8_t, 1, 2> boostTableClosedLoop[BOOST_LOAD_COUNT][BOOST_RPM_COUNT] = {};
	/**
	 * offset 6656
	 */
	uint16_t boostClosedLoopLoadBins[BOOST_LOAD_COUNT] = {};
	/**
	 * units: %
	 * offset 6672
	 */
	uint8_t pedalToTpsTable[PEDAL_TO_TPS_SIZE][PEDAL_TO_TPS_RPM_SIZE] = {};
	/**
	 * units: %
	 * offset 6736
	 */
	uint8_t pedalToTpsPedalBins[PEDAL_TO_TPS_SIZE] = {};
	/**
	 * units: RPM
	 * offset 6744
	 */
	scaled_channel<uint8_t, 1, 100> pedalToTpsRpmBins[PEDAL_TO_TPS_RPM_SIZE] = {};
	/**
	 * CLT-based cranking position %. The values in this curve represent a percentage of the ETB Maximum angle. e.g. If "ETB Idle Maximum Angle" is 10, a value of 70 means 7% ETB Position.
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 6752
	 */
	float cltCrankingCorrBins[CLT_CRANKING_CURVE_SIZE] = {};
	/**
	 * CLT-based cranking position %. The values in this curve represent a percentage of the ETB Maximum angle. e.g. If "ETB Idle Maximum Angle" is 10, a value of 70 means 7% ETB Position.
	 * units: percent
	 * offset 6784
	 */
	float cltCrankingCorr[CLT_CRANKING_CURVE_SIZE] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 6816
	 */
	float afterCrankingIACtaperDurationBins[CLT_CRANKING_TAPER_CURVE_SIZE] = {};
	/**
	 * This is the duration in cycles that the IAC will take to reach its normal idle position, it can be used to hold the idle higher for a few seconds after cranking to improve startup.
	 * Should be 100 once tune is better
	 * units: cycles
	 * offset 6840
	 */
	uint16_t afterCrankingIACtaperDuration[CLT_CRANKING_TAPER_CURVE_SIZE] = {};
	/**
	 * Optional timing advance table for Idle (see useSeparateAdvanceForIdle)
	 * units: RPM
	 * offset 6852
	 */
	scaled_channel<uint8_t, 1, 50> idleAdvanceBins[IDLE_ADVANCE_CURVE_SIZE] = {};
	/**
	 * Optional timing advance table for Idle (see useSeparateAdvanceForIdle)
	 * units: deg
	 * offset 6860
	 */
	float idleAdvance[IDLE_ADVANCE_CURVE_SIZE] = {};
	/**
	 * units: RPM
	 * offset 6892
	 */
	scaled_channel<uint8_t, 1, 10> idleVeRpmBins[IDLE_VE_SIZE_RPM] = {};
	/**
	 * units: load
	 * offset 6896
	 */
	uint8_t idleVeLoadBins[IDLE_VE_SIZE] = {};
	/**
	 * units: %
	 * offset 6900
	 */
	scaled_channel<uint16_t, 10, 1> idleVeTable[IDLE_VE_SIZE][IDLE_VE_SIZE_RPM] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 6932
	 */
	float cltFuelCorrBins[CLT_FUEL_CURVE_SIZE] = {};
	/**
	 * units: ratio
	 * offset 6996
	 */
	float cltFuelCorr[CLT_FUEL_CURVE_SIZE] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 7060
	 */
	float iatFuelCorrBins[IAT_CURVE_SIZE] = {};
	/**
	 * units: ratio
	 * offset 7124
	 */
	float iatFuelCorr[IAT_CURVE_SIZE] = {};
	/**
	 * units: ratio
	 * offset 7188
	 */
	float crankingFuelCoef[CRANKING_CURVE_SIZE] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 7220
	 */
	float crankingFuelBins[CRANKING_CURVE_SIZE] = {};
	/**
	 * units: counter
	 * offset 7252
	 */
	float crankingCycleBins[CRANKING_CURVE_SIZE] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 7284
	 */
	int16_t crankingCycleFuelCltBins[CRANKING_CYCLE_CLT_SIZE] = {};
	/**
	 * Base mass of the per-cylinder fuel injected during cranking. This is then modified by the multipliers for IAT, TPS ect, to give the final cranking pulse width.
	 * A reasonable starting point is 60mg per liter per cylinder.
	 * ex: 2 liter 4 cyl = 500cc/cyl, so 30mg cranking fuel.
	 * units: mg
	 * offset 7292
	 */
	float crankingCycleBaseFuel[CRANKING_CYCLE_CLT_SIZE][CRANKING_CURVE_SIZE] = {};
	/**
	 * CLT-based idle position for simple manual idle controller
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 7420
	 */
	float cltIdleCorrBins[CLT_IDLE_TABLE_CLT_SIZE] = {};
	/**
	 * CLT-based idle position for simple manual idle controller
	 * units: %
	 * offset 7444
	 */
	float cltIdleCorrTable[CLT_IDLE_TABLE_RPM_SIZE][CLT_IDLE_TABLE_CLT_SIZE] = {};
	/**
	 * units: Target RPM
	 * offset 7540
	 */
	scaled_channel<uint8_t, 1, 100> rpmIdleCorrBins[CLT_IDLE_TABLE_RPM_SIZE] = {};
	/**
	 * Long Term Idle Trim (LTIT) multiplicativo para idle open loop
	 * units: %
	 * offset 7544
	 */
	scaled_channel<uint16_t, 10, 1> ltitTable[CLT_IDLE_TABLE_CLT_SIZE] = {};
	/**
	 * Also known as MAF transfer function.
	 * kg/hour value.
	 * By the way 2.081989116 kg/h = 1 ft3/m
	 * units: kg/hour
	 * offset 7556
	 */
	float mafDecoding[MAF_DECODING_COUNT] = {};
	/**
	 * units: V
	 * offset 7684
	 */
	float mafDecodingBins[MAF_DECODING_COUNT] = {};
	/**
	 * units: deg
	 * offset 7812
	 */
	scaled_channel<int16_t, 10, 1> ignitionIatCorrTable[IAT_IGN_CORR_LOAD_COUNT][IAT_IGN_CORR_TEMP_COUNT] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 7940
	 */
	int8_t ignitionIatCorrTempBins[IAT_IGN_CORR_TEMP_COUNT] = {};
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 7948
	 */
	scaled_channel<uint8_t, 1, 5> ignitionIatCorrLoadBins[IAT_IGN_CORR_LOAD_COUNT] = {};
	/**
	 * Crank degrees relative to each cylinder's compression TDC: 0 = TDC, negative = before, positive = after.
	 * Injection timing control mode selects End, Start, or Center of the nominal pulse.
	 * On a four-stroke engine angles wrap every 720 degrees: -400 = +320, -250 = +470, +400 = -320. Valve timing depends on the camshaft and VVT.
	 * units: deg
	 * offset 7956
	 */
	int16_t injectionPhase[INJ_PHASE_LOAD_COUNT][INJ_PHASE_RPM_COUNT] = {};
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 8468
	 */
	uint16_t injPhaseLoadBins[INJ_PHASE_LOAD_COUNT] = {};
	/**
	 * units: RPM
	 * offset 8500
	 */
	uint16_t injPhaseRpmBins[INJ_PHASE_RPM_COUNT] = {};
	/**
	 * units: onoff
	 * offset 8532
	 */
	uint8_t tcuSolenoidTable[TCU_SOLENOID_COUNT][TCU_GEAR_COUNT] = {};
	/**
	 * This table represents MAP at a given TPS vs RPM, which we use if our MAP sensor has failed, or if we are using MAP Prediciton. 
	 *  This table should be a direct representation of MAP, you can tune it manually by disconnecting MAP sensor, and filling out the table with values that match an external gauge that shows MAP.
	 * Additionally, you can also use MLV to get the map values and/or generate the table for you
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 8592
	 */
	scaled_channel<uint16_t, 100, 1> mapEstimateTable[MAP_EST_LOAD_COUNT][MAP_EST_RPM_COUNT] = {};
	/**
	 * units: % TPS
	 * offset 9104
	 */
	scaled_channel<uint16_t, 100, 1> mapEstimateTpsBins[MAP_EST_LOAD_COUNT] = {};
	/**
	 * units: RPM
	 * offset 9136
	 */
	uint16_t mapEstimateRpmBins[MAP_EST_RPM_COUNT] = {};
	/**
	 * units: value
	 * offset 9168
	 */
	int8_t vvtTable1[VVT_TABLE_SIZE][VVT_TABLE_RPM_SIZE] = {};
	/**
	 * units: L
	 * offset 9232
	 */
	uint16_t vvtTable1LoadBins[VVT_TABLE_SIZE] = {};
	/**
	 * units: RPM
	 * offset 9248
	 */
	uint16_t vvtTable1RpmBins[VVT_TABLE_RPM_SIZE] = {};
	/**
	 * units: value
	 * offset 9264
	 */
	int8_t vvtTable2[VVT_TABLE_SIZE][VVT_TABLE_RPM_SIZE] = {};
	/**
	 * units: L
	 * offset 9328
	 */
	uint16_t vvtTable2LoadBins[VVT_TABLE_SIZE] = {};
	/**
	 * units: RPM
	 * offset 9344
	 */
	uint16_t vvtTable2RpmBins[VVT_TABLE_RPM_SIZE] = {};
	/**
	 * units: deg
	 * offset 9360
	 */
	scaled_channel<int16_t, 10, 1> ignitionTable[IGN_LOAD_COUNT][IGN_RPM_COUNT] = {};
	/**
	 * units: {bitStringValue(ignLoadUnitLabels, ignLoadUnitIdx)}
	 * offset 9872
	 */
	uint16_t ignitionLoadBins[IGN_LOAD_COUNT] = {};
	/**
	 * units: RPM
	 * offset 9904
	 */
	uint16_t ignitionRpmBins[IGN_RPM_COUNT] = {};
	/**
	 * units: %
	 * offset 9936
	 */
	scaled_channel<uint16_t, 10, 1> veTable[VE_LOAD_COUNT][VE_RPM_COUNT] = {};
	/**
	 * units: {bitStringValue(veLoadUnitLabels, veLoadUnitIdx)}
	 * offset 10448
	 */
	uint16_t veLoadBins[VE_LOAD_COUNT] = {};
	/**
	 * units: RPM
	 * offset 10480
	 */
	uint16_t veRpmBins[VE_RPM_COUNT] = {};
	/**
	 * units: {useLambdaOnInterface ? "lambda" : "afr"}
	 * offset 10512
	 */
	scaled_channel<uint8_t, 147, 1> lambdaTable[FUEL_LOAD_COUNT][FUEL_RPM_COUNT] = {};
	/**
	 * units: {bitStringValue(afrLoadUnitLabels, afrLoadUnitIdx)}
	 * offset 10768
	 */
	uint16_t lambdaLoadBins[FUEL_LOAD_COUNT] = {};
	/**
	 * units: RPM
	 * offset 10800
	 */
	uint16_t lambdaRpmBins[FUEL_RPM_COUNT] = {};
	/**
	 * X: previous TPS. Y: new TPS. MS Adder values are milliseconds. Percent Adder values are fractions: 0.20 adds 20% in sequential injection with neutral corrections. Injection-mode scaling also applies. MAP Prediction and Lua ignore this table. Changing modes reinterprets existing values.
	 * units: ms/frac
	 * offset 10832
	 */
	float tpsTpsAccelTable[TPS_TPS_ACCEL_TABLE][TPS_TPS_ACCEL_TABLE] = {};
	/**
	 * units: %
	 * offset 11088
	 */
	float tpsTpsAccelFromRpmBins[TPS_TPS_ACCEL_TABLE] = {};
	/**
	 * units: %
	 * offset 11120
	 */
	float tpsTpsAccelToRpmBins[TPS_TPS_ACCEL_TABLE] = {};
	/**
	 * units: value
	 * offset 11152
	 */
	float scriptTable1[SCRIPT_TABLE_8][SCRIPT_TABLE_8] = {};
	/**
	 * units: L
	 * offset 11408
	 */
	int16_t scriptTable1LoadBins[SCRIPT_TABLE_8] = {};
	/**
	 * units: RPM
	 * offset 11424
	 */
	int16_t scriptTable1RpmBins[SCRIPT_TABLE_8] = {};
	/**
	 * units: value
	 * offset 11440
	 */
	float scriptTable2[TABLE_2_LOAD_SIZE][TABLE_2_RPM_SIZE] = {};
	/**
	 * units: L
	 * offset 11696
	 */
	int16_t scriptTable2LoadBins[TABLE_2_LOAD_SIZE] = {};
	/**
	 * units: RPM
	 * offset 11712
	 */
	int16_t scriptTable2RpmBins[TABLE_2_RPM_SIZE] = {};
	/**
	 * units: value
	 * offset 11728
	 */
	uint8_t scriptTable3[TABLE_3_LOAD_SIZE][TABLE_3_RPM_SIZE] = {};
	/**
	 * units: L
	 * offset 11792
	 */
	int16_t scriptTable3LoadBins[TABLE_3_LOAD_SIZE] = {};
	/**
	 * units: RPM
	 * offset 11808
	 */
	int16_t scriptTable3RpmBins[TABLE_3_RPM_SIZE] = {};
	/**
	 * units: value
	 * offset 11824
	 */
	uint8_t scriptTable4[TABLE_4_LOAD_SIZE][TABLE_4_RPM_SIZE] = {};
	/**
	 * units: L
	 * offset 11904
	 */
	int16_t scriptTable4LoadBins[TABLE_4_LOAD_SIZE] = {};
	/**
	 * units: RPM
	 * offset 11920
	 */
	int16_t scriptTable4RpmBins[TABLE_4_RPM_SIZE] = {};
	/**
	 * units: {bitStringValue(ignLoadUnitLabels, ignLoadUnitIdx)}
	 * offset 11940
	 */
	uint16_t ignTrimLoadBins[IGN_TRIM_SIZE] = {};
	/**
	 * units: rpm
	 * offset 11948
	 */
	uint16_t ignTrimRpmBins[IGN_TRIM_SIZE] = {};
	/**
	 * offset 11956
	 */
	ign_cyl_trim_s ignTrims[MAX_CYLINDER_COUNT] = {};
	/**
	 * units: {bitStringValue(veLoadUnitLabels, veLoadUnitIdx)}
	 * offset 12148
	 */
	uint16_t fuelTrimLoadBins[FUEL_TRIM_SIZE] = {};
	/**
	 * units: rpm
	 * offset 12156
	 */
	uint16_t fuelTrimRpmBins[FUEL_TRIM_SIZE] = {};
	/**
	 * offset 12164
	 */
	fuel_cyl_trim_s fuelTrims[MAX_CYLINDER_COUNT] = {};
	/**
	 * units: ratio
	 * offset 12356
	 */
	scaled_channel<uint16_t, 100, 1> unusedCrankingFuelCoefE100[CRANKING_CURVE_SIZE] = {};
	/**
	 * Ethanol % axis (Y) for crankingFuelFlexTable.
	 * units: %
	 * offset 12372
	 */
	uint8_t crankingFuelFlexBins[CRANKING_FLEX_SIZE] = {};
	/**
	 * Cranking coolant multiplier as a function of coolant (X axis, shared crankingFuelBins) and ethanol % (Y axis, crankingFuelFlexBins). Used instead of crankingFuelCoef when flexCranking is enabled and a flex sensor is present.
	 * units: mult
	 * offset 12376
	 */
	scaled_channel<uint8_t, 50, 1> crankingFuelFlexTable[CRANKING_FLEX_SIZE][CRANKING_CURVE_SIZE] = {};
	/**
	 * units: Airmass
	 * offset 12408
	 */
	scaled_channel<uint8_t, 1, 5> tcu_pcAirmassBins[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12416
	 */
	uint8_t tcu_pcValsR[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12424
	 */
	uint8_t tcu_pcValsN[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12432
	 */
	uint8_t tcu_pcVals1[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12440
	 */
	uint8_t tcu_pcVals2[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12448
	 */
	uint8_t tcu_pcVals3[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12456
	 */
	uint8_t tcu_pcVals4[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12464
	 */
	uint8_t tcu_pcVals12[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12472
	 */
	uint8_t tcu_pcVals23[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12480
	 */
	uint8_t tcu_pcVals34[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12488
	 */
	uint8_t tcu_pcVals21[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12496
	 */
	uint8_t tcu_pcVals32[TCU_TABLE_WIDTH] = {};
	/**
	 * units: %
	 * offset 12504
	 */
	uint8_t tcu_pcVals43[TCU_TABLE_WIDTH] = {};
	/**
	 * units: TPS
	 * offset 12512
	 */
	uint8_t tcu_tccTpsBins[8] = {};
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 12520
	 */
	uint8_t tcu_tccLockSpeed[8] = {};
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 12528
	 */
	uint8_t tcu_tccUnlockSpeed[8] = {};
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 12536
	 */
	uint8_t tcu_32SpeedBins[8] = {};
	/**
	 * units: %
	 * offset 12544
	 */
	uint8_t tcu_32Vals[8] = {};
	/**
	 * units: %
	 * offset 12552
	 */
	scaled_channel<int8_t, 10, 1> throttle2TrimTable[ETB2_TRIM_SIZE][ETB2_TRIM_RPM_SIZE] = {};
	/**
	 * units: %
	 * offset 12588
	 */
	uint8_t throttle2TrimTpsBins[ETB2_TRIM_SIZE] = {};
	/**
	 * units: RPM
	 * offset 12594
	 */
	scaled_channel<uint8_t, 1, 100> throttle2TrimRpmBins[ETB2_TRIM_RPM_SIZE] = {};
	/**
	 * units: deg
	 * offset 12600
	 */
	scaled_channel<uint8_t, 4, 1> maxKnockRetardTable[KNOCK_TABLE_SIZE][KNOCK_TABLE_RPM_SIZE] = {};
	/**
	 * units: %
	 * offset 12636
	 */
	uint8_t maxKnockRetardLoadBins[KNOCK_TABLE_SIZE] = {};
	/**
	 * units: RPM
	 * offset 12642
	 */
	scaled_channel<uint8_t, 1, 100> maxKnockRetardRpmBins[KNOCK_TABLE_RPM_SIZE] = {};
	/**
	 * units: deg
	 * offset 12648
	 */
	scaled_channel<int16_t, 10, 1> ALSTimingRetardTable[ALS_SIZE][ALS_RPM_SIZE] = {};
	/**
	 * units: TPS
	 * offset 12680
	 */
	uint16_t alsIgnRetardLoadBins[ALS_SIZE] = {};
	/**
	 * units: RPM
	 * offset 12688
	 */
	uint16_t alsIgnRetardrpmBins[ALS_RPM_SIZE] = {};
	/**
	 * units: percent
	 * offset 12696
	 */
	scaled_channel<int16_t, 10, 1> ALSFuelAdjustment[ALS_SIZE][ALS_RPM_SIZE] = {};
	/**
	 * units: TPS
	 * offset 12728
	 */
	uint16_t alsFuelAdjustmentLoadBins[ALS_SIZE] = {};
	/**
	 * units: RPM
	 * offset 12736
	 */
	uint16_t alsFuelAdjustmentrpmBins[ALS_RPM_SIZE] = {};
	/**
	 * units: ratio
	 * offset 12744
	 */
	scaled_channel<int16_t, 1, 10> ALSIgnSkipTable[ALS_SIZE][ALS_RPM_SIZE] = {};
	/**
	 * units: TPS
	 * offset 12776
	 */
	uint16_t alsIgnSkipLoadBins[ALS_SIZE] = {};
	/**
	 * units: RPM
	 * offset 12784
	 */
	uint16_t alsIgnSkiprpmBins[ALS_RPM_SIZE] = {};
	/**
	 * offset 12792
	 */
	blend_table_s_BLEND_PRECISION ignBlends[IGN_BLEND_COUNT] = {};
	/**
	 * offset 13544
	 */
	blend_table_s_BLEND_PRECISION veBlends[VE_BLEND_COUNT] = {};
	/**
	 * units: %
	 * offset 14296
	 */
	scaled_channel<uint16_t, 10, 1> throttleEstimateEffectiveAreaBins[THR_EST_SIZE] = {};
	/**
	 * In units of g/s normalized to choked flow conditions
	 * units: g/s
	 * offset 14320
	 */
	scaled_channel<uint16_t, 10, 1> throttleEstimateEffectiveAreaValues[THR_EST_SIZE] = {};
	/**
	 * offset 14344
	 */
	blend_table_s_BLEND_PRECISION boostOpenLoopBlends[BOOST_BLEND_COUNT] = {};
	/**
	 * offset 14720
	 */
	blend_table_s_BLEND_PRECISION boostClosedLoopBlends[BOOST_BLEND_COUNT] = {};
	/**
	 * units: level
	 * offset 15096
	 */
	float tcu_rangeP[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15120
	 */
	float tcu_rangeR[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15144
	 */
	float tcu_rangeN[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15168
	 */
	float tcu_rangeD[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15192
	 */
	float tcu_rangeM[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15216
	 */
	float tcu_rangeM3[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15240
	 */
	float tcu_rangeM2[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15264
	 */
	float tcu_rangeM1[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15288
	 */
	float tcu_rangePlus[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15312
	 */
	float tcu_rangeMinus[RANGE_INPUT_COUNT] = {};
	/**
	 * units: level
	 * offset 15336
	 */
	float tcu_rangeLow[RANGE_INPUT_COUNT] = {};
	/**
	 * units: lambda
	 * offset 15360
	 */
	scaled_channel<uint8_t, 100, 1> lambdaMaxDeviationTable[LAM_SIZE][LAM_RPM_SIZE] = {};
	/**
	 * units: {bitStringValue(afrLoadUnitLabels, afrLoadUnitIdx)}
	 * offset 15376
	 */
	uint16_t lambdaMaxDeviationLoadBins[LAM_SIZE] = {};
	/**
	 * units: RPM
	 * offset 15384
	 */
	uint16_t lambdaMaxDeviationRpmBins[LAM_RPM_SIZE] = {};
	/**
	 * units: %
	 * offset 15392
	 */
	uint8_t injectorStagingTable[INJ_STAGING_COUNT][INJ_STAGING_RPM_SIZE] = {};
	/**
	 * units: {bitStringValue(afrLoadUnitLabels, afrLoadUnitIdx)}
	 * offset 15428
	 */
	uint16_t injectorStagingLoadBins[INJ_STAGING_COUNT] = {};
	/**
	 * units: RPM
	 * offset 15440
	 */
	uint16_t injectorStagingRpmBins[INJ_STAGING_RPM_SIZE] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 15452
	 */
	int16_t wwCltBins[WWAE_TABLE_SIZE] = {};
	/**
	 * offset 15468
	 */
	scaled_channel<uint8_t, 100, 1> wwTauCltValues[WWAE_TABLE_SIZE] = {};
	/**
	 * offset 15476
	 */
	scaled_channel<uint8_t, 100, 1> wwBetaCltValues[WWAE_TABLE_SIZE] = {};
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 15484
	 */
	uint8_t wwMapBins[WWAE_TABLE_SIZE] = {};
	/**
	 * offset 15492
	 */
	scaled_channel<uint8_t, 100, 1> wwTauMapValues[WWAE_TABLE_SIZE] = {};
	/**
	 * offset 15500
	 */
	scaled_channel<uint8_t, 100, 1> wwBetaMapValues[WWAE_TABLE_SIZE] = {};
	/**
	 * units: %
	 * offset 15508
	 */
	scaled_channel<uint8_t, 2, 1> hpfpLobeProfileQuantityBins[HPFP_LOBE_PROFILE_SIZE] = {};
	/**
	 * units: deg
	 * offset 15524
	 */
	scaled_channel<uint8_t, 2, 1> hpfpLobeProfileAngle[HPFP_LOBE_PROFILE_SIZE] = {};
	/**
	 * units: volts
	 * offset 15540
	 */
	uint8_t hpfpDeadtimeVoltsBins[HPFP_DEADTIME_SIZE] = {};
	/**
	 * units: ms
	 * offset 15548
	 */
	scaled_channel<uint16_t, 1000, 1> hpfpDeadtimeMS[HPFP_DEADTIME_SIZE] = {};
	/**
	 * units: kPa
	 * offset 15564
	 */
	uint16_t hpfpTarget[HPFP_TARGET_SIZE][HPFP_TARGET_SIZE] = {};
	/**
	 * units: load
	 * offset 15764
	 */
	scaled_channel<uint16_t, 10, 1> hpfpTargetLoadBins[HPFP_TARGET_SIZE] = {};
	/**
	 * units: RPM
	 * offset 15784
	 */
	scaled_channel<uint8_t, 1, 50> hpfpTargetRpmBins[HPFP_TARGET_SIZE] = {};
	/**
	 * units: %
	 * offset 15794
	 */
	int8_t hpfpCompensation[HPFP_COMPENSATION_SIZE][HPFP_COMPENSATION_RPM_SIZE] = {};
	/**
	 * units: cc/lobe
	 * offset 15894
	 */
	scaled_channel<uint16_t, 1000, 1> hpfpCompensationLoadBins[HPFP_COMPENSATION_SIZE] = {};
	/**
	 * units: RPM
	 * offset 15914
	 */
	scaled_channel<uint8_t, 1, 50> hpfpCompensationRpmBins[HPFP_COMPENSATION_RPM_SIZE] = {};
	/**
	 * units: %
	 * offset 15924
	 */
	scaled_channel<uint16_t, 100, 1> hpfpFuelMassCompensation[HPFP_FUEL_MASS_COMPENSATION_SIZE][HPFP_FUEL_MASS_COMPENSATION_SIZE] = {};
	/**
	 * units: fuel mass/mg
	 * offset 16052
	 */
	scaled_channel<uint16_t, 100, 1> hpfpFuelMassCompensationFuelMass[HPFP_FUEL_MASS_COMPENSATION_SIZE] = {};
	/**
	 * units: bar
	 * offset 16068
	 */
	scaled_channel<uint16_t, 10, 1> hpfpFuelMassCompensationFuelPressure[HPFP_FUEL_MASS_COMPENSATION_SIZE] = {};
	/**
	 * units: ms
	 * offset 16084
	 */
	scaled_channel<uint16_t, 100, 1> injectorFlowLinearization[FLOW_LINEARIZATION_PRESSURE_SIZE][FLOW_LINEARIZATION_MASS_SIZE] = {};
	/**
	 * units: fuel mass/mg
	 * offset 16596
	 */
	scaled_channel<uint16_t, 100, 1> injectorFlowLinearizationFuelMassBins[FLOW_LINEARIZATION_MASS_SIZE] = {};
	/**
	 * units: bar
	 * offset 16628
	 */
	scaled_channel<uint16_t, 10, 1> injectorFlowLinearizationPressureBins[FLOW_LINEARIZATION_PRESSURE_SIZE] = {};
	/**
	 * units: RPM
	 * offset 16660
	 */
	uint16_t knockNoiseRpmBins[ENGINE_NOISE_CURVE_SIZE] = {};
	/**
	 * Knock sensor output knock detection threshold depending on current RPM.
	 * units: dB
	 * offset 16692
	 */
	scaled_channel<int8_t, 2, 1> knockBaseNoise[ENGINE_NOISE_CURVE_SIZE] = {};
	/**
	 * units: RPM
	 * offset 16708
	 */
	scaled_channel<uint8_t, 1, 50> tpsTspCorrValuesBins[TPS_TPS_ACCEL_CLT_CORR_TABLE] = {};
	/**
	 * Multiplier applied to additive TPS enrichment at each RPM. 1.00 is neutral, 0.50 halves and 2.00 doubles. Ignored by MAP Prediction and Lua.
	 * units: multiplier
	 * offset 16712
	 */
	scaled_channel<uint8_t, 50, 1> tpsTspCorrValues[TPS_TPS_ACCEL_CLT_CORR_TABLE] = {};
	/**
	 * units: RPM
	 * offset 16716
	 */
	scaled_channel<uint8_t, 1, 50> predictiveMapBlendDurationBins[TPS_TPS_ACCEL_CLT_CORR_TABLE] = {};
	/**
	 * Transition duration and total event time limit from estimated MAP toward current measured MAP, interpolated at current RPM. Rising estimated MAP restarts blending without extending the event time limit. Prediction may exit earlier. The largest duration in this curve also sizes TPS history. Used only by MAP Prediction.
	 * units: second
	 * offset 16720
	 */
	scaled_channel<uint8_t, 50, 1> predictiveMapBlendDurationValues[TPS_TPS_ACCEL_CLT_CORR_TABLE] = {};
	/**
	 * Coolant temperature axis for the flex-fuel transient compensation tables
	 * units: C
	 * offset 16724
	 */
	int16_t flexTransientCltBins[FLEX_TRANSIENT_CLT_SIZE] = {};
	/**
	 * Ethanol percentage axis for the flex-fuel transient compensation tables
	 * units: %
	 * offset 16740
	 */
	uint8_t flexTransientEthanolBins[FLEX_TRANSIENT_ETH_SIZE] = {};
	/**
	 * Additive TPS AE multiplier over CLT (X) and ethanol (Y), enabled by Flex fuel transient compensation. 1.00 is neutral. Ignored by MAP Prediction and Lua. CLT/ethanol bins are shared with both wall-film flex tables.
	 * units: mult
	 * offset 16748
	 */
	scaled_channel<uint8_t, 50, 1> flexAeMult[FLEX_TRANSIENT_ETH_SIZE][FLEX_TRANSIENT_CLT_SIZE] = {};
	/**
	 * Multiplier of wall-film evaporation time constant over CLT (X) and ethanol (Y). Above 1 makes evaporation slower. Applies with every AE strategy and Basic/Advanced. CLT/ethanol bins are shared with the other flex transient tables.
	 * units: mult
	 * offset 16812
	 */
	scaled_channel<uint8_t, 50, 1> flexWwTauMult[FLEX_TRANSIENT_ETH_SIZE][FLEX_TRANSIENT_CLT_SIZE] = {};
	/**
	 * Multiplier of wall-film deposition fraction over CLT (X) and ethanol (Y). Above 1 increases modeled deposition. Applies with every AE strategy and Basic/Advanced. CLT/ethanol bins are shared with the other flex transient tables.
	 * units: mult
	 * offset 16876
	 */
	scaled_channel<uint8_t, 50, 1> flexWwBetaMult[FLEX_TRANSIENT_ETH_SIZE][FLEX_TRANSIENT_CLT_SIZE] = {};
	/**
	 * units: {bitStringValue(unitsLabels, useMetricOnInterface)}
	 * offset 16940
	 */
	scaled_channel<int16_t, 1, 1> cltRevLimitRpmBins[CLT_LIMITER_CURVE_SIZE] = {};
	/**
	 * units: RPM
	 * offset 16948
	 */
	uint16_t cltRevLimitRpm[CLT_LIMITER_CURVE_SIZE] = {};
	/**
	 * units: volt
	 * offset 16956
	 */
	scaled_channel<uint16_t, 1000, 1> fuelLevelBins[FUEL_LEVEL_TABLE_COUNT] = {};
	/**
	 * units: %
	 * offset 16972
	 */
	uint8_t fuelLevelValues[FUEL_LEVEL_TABLE_COUNT] = {};
	/**
	 * units: volts
	 * offset 16980
	 */
	scaled_channel<uint8_t, 10, 1> dwellVoltageCorrVoltBins[DWELL_CURVE_SIZE] = {};
	/**
	 * units: multiplier
	 * offset 16988
	 */
	scaled_channel<uint8_t, 50, 1> dwellVoltageCorrValues[DWELL_CURVE_SIZE] = {};
	/**
	 * units: %
	 * offset 16996
	 */
	scaled_channel<uint8_t, 1, 1> tcu_shiftTpsBins[TCU_TABLE_WIDTH] = {};
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 17004
	 */
	uint8_t tcu_shiftSpeed12[TCU_TABLE_WIDTH] = {};
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 17012
	 */
	uint8_t tcu_shiftSpeed23[TCU_TABLE_WIDTH] = {};
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 17020
	 */
	uint8_t tcu_shiftSpeed34[TCU_TABLE_WIDTH] = {};
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 17028
	 */
	uint8_t tcu_shiftSpeed21[TCU_TABLE_WIDTH] = {};
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 17036
	 */
	uint8_t tcu_shiftSpeed32[TCU_TABLE_WIDTH] = {};
	/**
	 * units: {bitStringValue(velocityUnitsLabels, useMetricOnInterface)}
	 * offset 17044
	 */
	uint8_t tcu_shiftSpeed43[TCU_TABLE_WIDTH] = {};
	/**
	 * units: ms
	 * offset 17052
	 */
	float tcu_shiftTime;
	/**
	 * units: volts
	 * offset 17056
	 */
	scaled_channel<int16_t, 10, 1> alternatorVoltageTargetTable[ALTERNATOR_VOLTAGE_TARGET_SIZE][ALTERNATOR_VOLTAGE_RPM_SIZE] = {};
	/**
	 * units: Load
	 * offset 17088
	 */
	uint16_t alternatorVoltageTargetLoadBins[ALTERNATOR_VOLTAGE_TARGET_SIZE] = {};
	/**
	 * units: RPM
	 * offset 17096
	 */
	uint16_t alternatorVoltageTargetRpmBins[ALTERNATOR_VOLTAGE_RPM_SIZE] = {};
	/**
	 * units: C
	 * offset 17104
	 */
	float cltBoostCorrBins[BOOST_CURVE_SIZE] = {};
	/**
	 * units: ratio
	 * offset 17124
	 */
	float cltBoostCorr[BOOST_CURVE_SIZE] = {};
	/**
	 * units: C
	 * offset 17144
	 */
	float iatBoostCorrBins[BOOST_CURVE_SIZE] = {};
	/**
	 * units: ratio
	 * offset 17164
	 */
	float iatBoostCorr[BOOST_CURVE_SIZE] = {};
	/**
	 * units: C
	 * offset 17184
	 */
	float cltBoostAdderBins[BOOST_CURVE_SIZE] = {};
	/**
	 * offset 17204
	 */
	float cltBoostAdder[BOOST_CURVE_SIZE] = {};
	/**
	 * units: C
	 * offset 17224
	 */
	float iatBoostAdderBins[BOOST_CURVE_SIZE] = {};
	/**
	 * offset 17244
	 */
	float iatBoostAdder[BOOST_CURVE_SIZE] = {};
	/**
	 * "Minimum Battery Voltage"
	 * units: V
	 * offset 17264
	 */
	scaled_channel<uint8_t, 10, 1> cel_battery_min_v;
	/**
	 * "Maximum Battery Voltage"
	 * units: V
	 * offset 17265
	 */
	scaled_channel<uint8_t, 10, 1> cel_battery_max_v;
	/**
	 * "Minimum MAP V"
	 * units: V
	 * offset 17266
	 */
	scaled_channel<uint8_t, 50, 1> cel_map_min_v;
	/**
	 * "Maximum MAP V"
	 * units: V
	 * offset 17267
	 */
	scaled_channel<uint8_t, 50, 1> cel_map_max_v;
	/**
	 * "Minimum IAT V"
	 * units: V
	 * offset 17268
	 */
	scaled_channel<uint8_t, 50, 1> cel_iat_min_v;
	/**
	 * "Maximum IAT V"
	 * units: V
	 * offset 17269
	 */
	scaled_channel<uint8_t, 50, 1> cel_iat_max_v;
	/**
	 * "Minimum TPS V"
	 * units: V
	 * offset 17270
	 */
	scaled_channel<uint8_t, 50, 1> cel_tps_min_v;
	/**
	 * "Maximum TPS V"
	 * units: V
	 * offset 17271
	 */
	scaled_channel<uint8_t, 50, 1> cel_tps_max_v;
	/**
	 * units: RPM
	 * offset 17272
	 */
	scaled_channel<uint8_t, 1, 100> minimumOilPressureBins[8] = {};
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 17280
	 */
	scaled_channel<uint8_t, 1, 10> minimumOilPressureValues[8] = {};
	/**
	 * offset 17288
	 */
	blend_table_s_TARGET_AFR_BLEND_PRECISION targetAfrBlends[TARGET_AFR_BLEND_COUNT] = {};
	/**
	 * @@DYNO_RPM_STEP_TOOLTIP@@
	 * units: Rpm
	 * offset 17664
	 */
	scaled_channel<uint8_t, 1, 1> dynoRpmStep;
	/**
	 * @@DYNO_SAE_TEMPERATURE_C_TOOLTIP@@
	 * units: C
	 * offset 17665
	 */
	scaled_channel<int8_t, 1, 1> dynoSaeTemperatureC;
	/**
	 * @@DYNO_SAE_RELATIVE_HUMIDITY_TOOLTIP@@
	 * units: %
	 * offset 17666
	 */
	scaled_channel<uint8_t, 1, 1> dynoSaeRelativeHumidity;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 17667
	 */
	uint8_t alignmentFill_at_17667[1] = {};
	/**
	 * @@DYNO_SAE_BARO_TOOLTIP@@
	 * units: KPa
	 * offset 17668
	 */
	scaled_channel<float, 1, 1> dynoSaeBaro;
	/**
	 * @@DYNO_CAR_WHEEL_DIA_INCH_TOOLTIP@@
	 * units: Inch
	 * offset 17672
	 */
	scaled_channel<int8_t, 1, 1> dynoCarWheelDiaInch;
	/**
	 * @@DYNO_CAR_WHEEL_ASPECT_RATIO_TOOLTIP@@
	 * units: Aspect Ratio (height)
	 * offset 17673
	 */
	scaled_channel<int8_t, 1, 1> dynoCarWheelAspectRatio;
	/**
	 * @@DYNO_CAR_WHEEL_TIRE_WIDTH_TOOLTIP@@
	 * units: Width mm
	 * offset 17674
	 */
	scaled_channel<int16_t, 1, 1> dynoCarWheelTireWidthMm;
	/**
	 * @@DYNO_CAR_GEAR_PRIMARY_REDUCTION_TOOLTIP@@
	 * units: Units
	 * offset 17676
	 */
	scaled_channel<float, 1, 1> dynoCarGearPrimaryReduction;
	/**
	 * @@DYNO_CAR_GEAR_RATIO_TOOLTIP@@
	 * units: Units
	 * offset 17680
	 */
	scaled_channel<float, 1, 1> dynoCarGearRatio;
	/**
	 * @@DYNO_CAR_GEAR_FINAL_DRIVE_TOOLTIP@@
	 * units: Units
	 * offset 17684
	 */
	scaled_channel<float, 1, 1> dynoCarGearFinalDrive;
	/**
	 * @@DYNO_CAR_CAR_MASS_TOOLTIP@@
	 * units: Kg
	 * offset 17688
	 */
	scaled_channel<int16_t, 1, 1> dynoCarCarMassKg;
	/**
	 * @@DYNO_CAR_CARGO_MASS_TOOLTIP@@
	 * units: Kg
	 * offset 17690
	 */
	scaled_channel<int16_t, 1, 1> dynoCarCargoMassKg;
	/**
	 * @@DYNO_CAR_COEFF_OF_DRAG_TOOLTIP@@
	 * units: Coeff
	 * offset 17692
	 */
	scaled_channel<float, 1, 1> dynoCarCoeffOfDrag;
	/**
	 * @@DYNO_CAR_FRONTAL_AREA_TOOLTIP@@
	 * units: m2
	 * offset 17696
	 */
	scaled_channel<float, 1, 1> dynoCarFrontalAreaM2;
	/**
	 * units: deg
	 * offset 17700
	 */
	scaled_channel<int8_t, 10, 1> trailingSparkTable[TRAILING_SPARK_SIZE][TRAILING_SPARK_RPM_SIZE] = {};
	/**
	 * units: rpm
	 * offset 17716
	 */
	scaled_channel<uint8_t, 1, 50> trailingSparkRpmBins[TRAILING_SPARK_RPM_SIZE] = {};
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 17720
	 */
	scaled_channel<uint8_t, 1, 5> trailingSparkLoadBins[TRAILING_SPARK_SIZE] = {};
	/**
	 * units: RPM
	 * offset 17724
	 */
	scaled_channel<uint8_t, 1, 100> maximumOilPressureBins[4] = {};
	/**
	 * units: {bitStringValue(pressureUnitsLabels, useMetricOnInterface)}
	 * offset 17728
	 */
	scaled_channel<uint8_t, 1, 10> maximumOilPressureValues[4] = {};
	/**
	 * Selects the X axis to use for the table.
	 * offset 17732
	 */
	gppwm_channel_e torqueReductionCutXaxis;
	/**
	 * How many % of ignition events will be cut
	 * units: %
	 * offset 17733
	 */
	int8_t torqueReductionIgnitionCutTable[TORQUE_TABLE_Y_SIZE][TORQUE_TABLE_X_SIZE] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 17745
	 */
	uint8_t alignmentFill_at_17745[1] = {};
	/**
	 * offset 17746
	 */
	int16_t torqueReductionCutXBins[TORQUE_TABLE_X_SIZE] = {};
	/**
	 * units: gear N°
	 * offset 17758
	 */
	int8_t torqueReductionCutGearBins[TORQUE_TABLE_Y_SIZE] = {};
	/**
	 * Selects the X axis to use for the table.
	 * offset 17760
	 */
	gppwm_channel_e torqueReductionTimeXaxis;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 17761
	 */
	uint8_t alignmentFill_at_17761[3] = {};
	/**
	 * For how long after the pin has been triggered will the cut/reduction stay active. After that, even if the pin is still triggered, torque is re-introduced
	 * units: ms
	 * offset 17764
	 */
	float torqueReductionTimeTable[TORQUE_TABLE_Y_SIZE][TORQUE_TABLE_X_SIZE] = {};
	/**
	 * offset 17812
	 */
	int16_t torqueReductionTimeXBins[TORQUE_TABLE_X_SIZE] = {};
	/**
	 * units: gear N°
	 * offset 17824
	 */
	int8_t torqueReductionTimeGearBins[TORQUE_TABLE_Y_SIZE] = {};
	/**
	 * Selects the X axis to use for the table.
	 * offset 17826
	 */
	gppwm_channel_e torqueReductionIgnitionRetardXaxis;
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 17827
	 */
	uint8_t alignmentFill_at_17827[1] = {};
	/**
	 * How many degrees of timing advance will be reduced during the Torque Reduction Time
	 * units: deg
	 * offset 17828
	 */
	float torqueReductionIgnitionRetardTable[TORQUE_TABLE_Y_SIZE][TORQUE_TABLE_X_SIZE] = {};
	/**
	 * offset 17876
	 */
	int16_t torqueReductionIgnitionRetardXBins[TORQUE_TABLE_X_SIZE] = {};
	/**
	 * units: gear N°
	 * offset 17888
	 */
	int8_t torqueReductionIgnitionRetardGearBins[TORQUE_TABLE_Y_SIZE] = {};
	/**
	 * need 4 byte alignment
	 * units: units
	 * offset 17890
	 */
	uint8_t alignmentFill_at_17890[2] = {};
	/**
	offset 17892 bit 0 */
	bool wizardNumberOfCylinders : 1 {};
	/**
	offset 17892 bit 1 */
	bool wizardFiringOrder : 1 {};
	/**
	offset 17892 bit 2 */
	bool wizardMapSensorType : 1 {};
	/**
	offset 17892 bit 3 */
	bool wizardCrankTrigger : 1 {};
	/**
	offset 17892 bit 4 */
	bool wizardCamTrigger : 1 {};
	/**
	offset 17892 bit 5 */
	bool wizardInjectorFlow : 1 {};
	/**
	offset 17892 bit 6 */
	bool wizardDisplacement : 1 {};
	/**
	offset 17892 bit 7 */
	bool wizardCltSensor : 1 {};
	/**
	offset 17892 bit 8 */
	bool wizardTps : 1 {};
	/**
	offset 17892 bit 9 */
	bool wizardIgnitionOutputs : 1 {};
	/**
	offset 17892 bit 10 */
	bool wizardInjectorOutputs : 1 {};
	/**
	offset 17892 bit 11 */
	bool wizardVeTable : 1 {};
	/**
	 * Enable m74_9 BCM immobilizer challenge-response (requires working computeImmoResponse).
	offset 17892 bit 12 */
	bool m74_9ImmoEnabled : 1 {};
	/**
	 * Force-disable m74_9 immobilizer (use when physical bypass is installed).
	offset 17892 bit 13 */
	bool m74_9ImmoOff : 1 {};
	/**
	offset 17892 bit 14 */
	bool boardUseTempPullUp : 1 {};
	/**
	offset 17892 bit 15 */
	bool boardUse2stepPullDown : 1 {};
	/**
	offset 17892 bit 16 */
	bool boardUseD2PullDown : 1 {};
	/**
	offset 17892 bit 17 */
	bool boardUseD3PullDown : 1 {};
	/**
	offset 17892 bit 18 */
	bool boardUseCrankPullUp : 1 {};
	/**
	offset 17892 bit 19 */
	bool boardUseH1PullDown : 1 {};
	/**
	offset 17892 bit 20 */
	bool boardUseH2PullDown : 1 {};
	/**
	offset 17892 bit 21 */
	bool boardUseH3PullDown : 1 {};
	/**
	offset 17892 bit 22 */
	bool boardUseH4PullDown : 1 {};
	/**
	offset 17892 bit 23 */
	bool boardUseH5PullDown : 1 {};
	/**
	offset 17892 bit 24 */
	bool boardUseFlexPullDown : 1 {};
	/**
	offset 17892 bit 25 */
	bool unusedBit_367_25 : 1 {};
	/**
	offset 17892 bit 26 */
	bool unusedBit_367_26 : 1 {};
	/**
	offset 17892 bit 27 */
	bool unusedBit_367_27 : 1 {};
	/**
	offset 17892 bit 28 */
	bool unusedBit_367_28 : 1 {};
	/**
	offset 17892 bit 29 */
	bool unusedBit_367_29 : 1 {};
	/**
	offset 17892 bit 30 */
	bool unusedBit_367_30 : 1 {};
	/**
	offset 17892 bit 31 */
	bool unusedBit_367_31 : 1 {};
	/**
	 * offset 17896
	 */
	scaled_channel<uint8_t, 1, 10> knockGainLoadBins[6] = {};
	/**
	 * units: RPM
	 * offset 17902
	 */
	scaled_channel<uint8_t, 1, 100> knockGainRpmBins[6] = {};
	/**
	 * offset 17908
	 */
	KnockGain knockGains[MAX_CYLINDER_COUNT] = {};
	/**
	 * Low fuel pressure target using the same pressure reference as the low-pressure sensor.
	 * units: kPa
	 * offset 18340
	 */
	scaled_channel<uint16_t, 10, 1> fuelPressureTargetTable[FP_PRESSURE_TABLE_SIZE][FP_PRESSURE_RPM_SIZE] = {};
	/**
	 * Fueling-load axis. Speed Density uses MAP in kPa.
	 * units: load
	 * offset 18372
	 */
	uint16_t fuelPressureTargetLoadBins[FP_PRESSURE_TABLE_SIZE] = {};
	/**
	 * units: rpm
	 * offset 18380
	 */
	uint16_t fuelPressureTargetRpmBins[FP_PRESSURE_RPM_SIZE] = {};
	/**
	 * Base duty before PID correction. Also used without pressure feedback when the sensor is absent or invalid.
	 * units: %
	 * offset 18388
	 */
	scaled_channel<uint16_t, 10, 1> fuelPumpBaseDutyTable[FP_DUTY_TABLE_SIZE][FP_DUTY_RPM_SIZE] = {};
	/**
	 * Target-pressure axis for the base-duty map.
	 * units: kPa
	 * offset 18420
	 */
	uint16_t fuelPumpBaseDutyFpBins[FP_DUTY_TABLE_SIZE] = {};
	/**
	 * units: rpm
	 * offset 18428
	 */
	uint16_t fuelPumpBaseDutyRpmBins[FP_DUTY_RPM_SIZE] = {};
	/**
	 * offset 18436
	 */
	gppwm_note_t gpPwmNote[GPPWM_CHANNELS] = {};
	/**
	 * offset 18500
	 */
	gppwm_note_t scriptCurveName[SCRIPT_CURVE_COUNT] = {};
	/**
	 * offset 18596
	 */
	gppwm_note_t scriptTableName[SCRIPT_TABLE_COUNT] = {};
	/**
	 * offset 18660
	 */
	gppwm_note_t scriptSettingName[SCRIPT_SETTING_COUNT] = {};
	/**
	 * units: rpm
	 * offset 18788
	 */
	float burstKnockRpmBins[BURST_KNOCK_RPM_SIZE] = {};
	/**
	 * TPS acceleration-enrichment delta divided by its configured lookback (minimum 0.001 seconds).
	 * units: %/s
	 * offset 18820
	 */
	float burstKnockTpsRateBins[BURST_KNOCK_TPS_RATE_SIZE] = {};
	/**
	 * Ignition timing to remove during the transient. Zero disables retard for that cell.
	 * units: deg
	 * offset 18852
	 */
	float burstKnockRetardTable[BURST_KNOCK_TPS_RATE_SIZE][BURST_KNOCK_RPM_SIZE] = {};
	/**
	 * VVT Advanced Mode: intake signed target-minus-position axis after control-direction inversion, shared by the P factor curve below.
	 * units: deg
	 * offset 19108
	 */
	float vvtAdvDistanceBinsIntake[VVT_ADV_DISTANCE_SIZE] = {};
	/**
	 * VVT Advanced Mode: intake PID P factor at each distance from target (curve Y). Replaces the fixed Intake PID "P factor" field. Entered/displayed x100 for friendlier decimal precision (e.g. 100 = 1.000 actual P factor, 0.1 = 0.001 actual).
	 * units: x100
	 * offset 19144
	 */
	float vvtAdvPFactorIntake[VVT_ADV_DISTANCE_SIZE] = {};
	/**
	 * VVT Advanced Mode: intake oil pressure axis (curve X), shared by the base duty curve below.
	 * units: kPa
	 * offset 19180
	 */
	float vvtAdvOilPressureBinsIntake[VVT_ADV_OILP_SIZE] = {};
	/**
	 * VVT Advanced Mode: intake base duty cycle at each oil pressure (curve Y). Evaluated at 0 kPa if oil pressure is unavailable.
	 * units: %
	 * offset 19204
	 */
	float vvtAdvDutyIntake[VVT_ADV_OILP_SIZE] = {};
	/**
	 * VVT Advanced Mode: exhaust signed target-minus-position axis after control-direction inversion, shared by the P factor curve below.
	 * units: deg
	 * offset 19228
	 */
	float vvtAdvDistanceBinsExhaust[VVT_ADV_DISTANCE_SIZE] = {};
	/**
	 * VVT Advanced Mode: exhaust PID P factor at each distance from target (curve Y). Replaces the fixed Exhaust PID "P factor" field. Entered/displayed x100 for friendlier decimal precision (e.g. 100 = 1.000 actual P factor, 0.1 = 0.001 actual).
	 * units: x100
	 * offset 19264
	 */
	float vvtAdvPFactorExhaust[VVT_ADV_DISTANCE_SIZE] = {};
	/**
	 * VVT Advanced Mode: exhaust oil pressure axis (curve X), shared by the base duty curve below.
	 * units: kPa
	 * offset 19300
	 */
	float vvtAdvOilPressureBinsExhaust[VVT_ADV_OILP_SIZE] = {};
	/**
	 * VVT Advanced Mode: exhaust base duty cycle at each oil pressure (curve Y). Evaluated at 0 kPa if oil pressure is unavailable.
	 * units: %
	 * offset 19324
	 */
	float vvtAdvDutyExhaust[VVT_ADV_OILP_SIZE] = {};
};
static_assert(sizeof(persistent_config_s) == 19348);

// end
// this section was generated automatically by rusEFI tool config_definition-all.jar based on (unknown script) integration/rusefi_config.txt
