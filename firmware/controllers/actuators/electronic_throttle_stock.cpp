/**
 * @file electronic_throttle_stock.cpp
 * @brief Faithful port of the stock M74.9 ETB position regulator FUN_08021920.
 */

#include "pch.h"

#include "electronic_throttle_stock.h"

float EtbStockRegulator::getOutput(percent_t target, percent_t actual, percent_t reference, float ub) {
	float r = reference;
	float e  = target - actual;
	float de = e - m_prevError;
	m_prevError = e;

	float P = interpolate2d(de, config->etbStockPBins, config->etbStockPValues);

	float iIn = interpolate2d(target - r, config->etbStockIBins, config->etbStockIValues);
	m_iState += config->etbStockIFilterGain * (iIn - m_iState);
	float I = m_iState;

	float i2in = interpolate2d(r - actual, config->etbStockI2Bins, config->etbStockI2Values);
	float i2cl = interpolate2d(actual - r, config->etbStockI2ClampBins, config->etbStockI2ClampValues);
	m_i2Accum = clampF(config->etbStockI2LimitMin, m_i2Accum + i2in * i2cl, config->etbStockI2LimitMax);
	float I2 = m_i2Accum;

	float D = interpolate2d(r - actual, config->etbStockDBins, config->etbStockDValues)
	        * interpolate2d(actual - r, config->etbStockDScaleBins, config->etbStockDScaleValues);

	float ff = interpolate2d(e, config->etbStockFf1Bins, config->etbStockFf1Values)
	         + interpolate2d(e, config->etbStockFf2Bins, config->etbStockFf2Values);
	// FF-scale table: row selected by sign(e), column axis = etbStockIBins (over `actual`).
	if (e >= 0) {
		ff *= interpolate2d(actual, config->etbStockIBins, config->etbStockFfScalePos);
	} else {
		ff *= interpolate2d(actual, config->etbStockIBins, config->etbStockFfScaleNeg);
	}

	float sum = clampF(-1.5625f, P + I + I2 + D + ff, 1.5625f);
	float out = sum * interpolate2d(ub, config->etbStockUbatGainBins, config->etbStockUbatGainValues);
	// two signed min/max clamps (stock 0x49f/0x49e, anti-stiction floor + saturation)
	if (out > 0)      out = clampF(config->etbStockDutyMin, out, config->etbStockDutyMax);
	else if (out < 0) out = clampF(-config->etbStockDutyMax, out, -config->etbStockDutyMin);
	else              out = 0;
	return -out * 64.0f;   // sign flip (positive=OPEN) + stock 1.0 -> 64% rusEFI duty
}

void EtbStockRegulator::reset(const char*) {
	m_prevError = 0;
	m_iState = 0;
	m_i2Accum = 0;
}

void setDefaultEtbStockParameters() {
	const float pBins[12] = {
		-3.5625f, -1.5625f, -0.8125f, -0.5625f, -0.3125f, -0.0625f,
		0.0625f, 0.3125f, 0.5625f, 0.8125f, 1.5625f, 3.5625f
	};
	const float pValues[12] = {
		0.546875f, 0.421875f, 0.265625f, 0.15625f, 0.0625f, 0.015625f,
		-0.015625f, -0.0625f, -0.15625f, -0.265625f, -0.421875f, -0.546875f
	};

	const float iBins[16] = {
		-4.75f, -3.75f, -2.375f, -1.5f, -0.875f, -0.375f, -0.125f, 0.0f,
		0.125f, 0.375f, 0.875f, 1.875f, 3.625f, 6.0f, 10.875f, 19.875f
	};
	const float iValues[16] = {
		0.375f, 0.359375f, 0.3125f, 0.296875f, 0.28125f, 0.265625f, 0.1875f, -0.03125f,
		-0.15625f, -0.3125f, -0.296875f, -0.328125f, -0.328125f, -0.34375f, -0.359375f, -0.359375f
	};

	const float ff1Bins[10] = { -10.0f, -7.5f, -5.0f, -2.5f, -1.25f, 1.25f, 2.5f, 5.0f, 7.5f, 10.0f };
	const float ff1Values[10] = {
		1.015625f, 0.5859375f, 0.46875f, 0.234375f, 0.1171875f,
		-0.1171875f, -0.234375f, -0.46875f, -0.5859375f, -0.9375f
	};

	const float ff2Bins[4] = { -1.0f, -0.0625f, 0.0625f, 1.0f };
	const float ff2Values[4] = { 0.15625f, 0.0234375f, -0.0234375f, -0.15625f };

	const float ffScaleNeg[16] = {
		1.19995f, 1.19995f, 1.19995f, 1.19995f, 1.0f, 1.0f, 1.0f, 1.0f,
		1.0f, 1.0f, 1.0f, 1.0f, 0.94995f, 0.89734f, 0.80005f, 0.80005f
	};
	const float ffScalePos[16] = {
		1.19995f, 1.19995f, 1.19995f, 1.19995f, 1.09998f, 1.05005f, 1.0f, 1.0f,
		1.0f, 1.0f, 1.0f, 0.94995f, 0.89734f, 0.80005f, 0.80005f, 0.80005f
	};

	const float i2Bins[12] = {
		-3.0f, -2.0f, -1.0f, -0.4375f, -0.125f, -0.0625f,
		0.0625f, 0.125f, 0.4375f, 1.0f, 2.0f, 3.0f
	};
	const float i2Values[12] = {
		0.000488f, 0.002686f, 0.002686f, 0.003174f, 0.001343f, 0.000610f,
		-0.000610f, -0.001343f, -0.003174f, -0.002686f, -0.002686f, -0.000488f
	};

	const float i2ClampBins[12] = {
		-1.5f, -1.0f, -0.5f, -0.25f, -0.125f, -0.0625f,
		0.0625f, 0.125f, 0.25f, 0.5f, 1.0f, 1.5f
	};
	const float i2ClampValues[12] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };

	const float dValues[12] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	const float dScaleValues[12] = {
		0.5f, 0.69995f, 0.69995f, 0.69995f, 0.69995f, 0.69995f,
		0.69995f, 0.69995f, 0.69995f, 0.69995f, 0.69995f, 0.5f
	};

	const float ubatGainBins[14] = {
		5.99f, 6.99f, 7.99f, 8.99f, 9.99f, 10.99f, 11.99f, 12.99f, 13.99f, 14.99f, 15.99f, 16.99f, 17.99f, 18.99f
	};
	const float ubatGainValues[14] = {
		1.19995f, 1.19995f, 1.19995f, 1.15002f, 1.15002f, 1.11999f, 1.08997f,
		1.06006f, 1.04138f, 0.94995f, 0.94995f, 0.94995f, 0.94995f, 0.94995f
	};

	copyArray(config->etbStockPBins, pBins);
	copyArray(config->etbStockPValues, pValues);

	copyArray(config->etbStockIBins, iBins);
	copyArray(config->etbStockIValues, iValues);
	config->etbStockIFilterGain = 0.60f;

	copyArray(config->etbStockFf1Bins, ff1Bins);
	copyArray(config->etbStockFf1Values, ff1Values);
	copyArray(config->etbStockFf2Bins, ff2Bins);
	copyArray(config->etbStockFf2Values, ff2Values);
	copyArray(config->etbStockFfScaleNeg, ffScaleNeg);
	copyArray(config->etbStockFfScalePos, ffScalePos);

	copyArray(config->etbStockI2Bins, i2Bins);
	copyArray(config->etbStockI2Values, i2Values);
	copyArray(config->etbStockI2ClampBins, i2ClampBins);
	copyArray(config->etbStockI2ClampValues, i2ClampValues);
	config->etbStockI2LimitMin = -0.15625f;
	config->etbStockI2LimitMax = 0.0f;

	copyArray(config->etbStockDBins, i2Bins);
	copyArray(config->etbStockDValues, dValues);
	copyArray(config->etbStockDScaleBins, i2ClampBins);
	copyArray(config->etbStockDScaleValues, dScaleValues);

	copyArray(config->etbStockUbatGainBins, ubatGainBins);
	copyArray(config->etbStockUbatGainValues, ubatGainValues);
	config->etbStockDutyMax = 1.25f;
	config->etbStockDutyMin = 0.046875f;
}
