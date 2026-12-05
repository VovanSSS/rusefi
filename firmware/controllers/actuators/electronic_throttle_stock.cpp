/**
 * @file electronic_throttle_stock.cpp
 * @brief Faithful port of the stock M74.9 ETB position regulator FUN_08021920.
 */

#include "pch.h"

#include <cmath>

#include "electronic_throttle_stock.h"

void EtbStockRegulator::filterPosition(float ch1, float ch2, float& actual, float& reference) {
	// Non-finite channels (or NaN) must not advance the filters — skip the cycle so
	// a single bad sample can't poison the median/MA2 history.
	if (!std::isfinite(ch1) || !std::isfinite(ch2)) {
		return;
	}

	m_actualCh1.add(ch1);
	m_actualCh2.add(ch2);

	// actual = consensus of the per-channel 5-sample medians (outlier-rejecting).
	actual = 0.5f * (m_actualCh1.get() + m_actualCh2.get());

	// reference = consensus of the per-channel 2-sample moving averages
	// (current + previous), i.e. a lightly-smoothed version of the same signal.
	const float r1 = 0.5f * (ch1 + m_prevCh1);
	const float r2 = 0.5f * (ch2 + m_prevCh2);
	reference = 0.5f * (r1 + r2);

	m_prevCh1 = ch1;
	m_prevCh2 = ch2;
}

float EtbStockRegulator::getOutput(percent_t target, percent_t actual, percent_t reference, float ub) {
	float r = reference;

	// ---- Reference generator: shape the raw target into coarse B and fine A ----
	float rawTarget = target;
	float stepCoarse   = config->etbStockSlewStepCoarse;
	float stepFine     = config->etbStockSlewStepFine;
	float threshClosed = config->etbStockSlewClosedThresh;
	float threshOpen   = config->etbStockSlewOpenThresh;

	// Stock init FUN_08020f2c seeds A = B = ref2 = rawTarget once.
	if (!m_slewInitialized) {
		m_targetB = m_targetA = m_ref2 = m_prevRawTarget = rawTarget;
		m_slewInitialized = true;
	}
	float prevB = m_targetB;
	float prevA = m_targetA;

	// Coarse stage B: per-cycle step; fine (0.125%) toward the stop, coarse (2.5%) otherwise.
	float stepUpper = (prevB >= threshOpen)   ? stepFine : stepCoarse;
	float stepLower = (prevB <= threshClosed) ? stepFine : stepCoarse;
	float candB = clampF(prevB - stepLower, rawTarget, prevB + stepUpper);
	// Band-edge crossing (FUN_080216a0): clamp so a cycle can't overshoot the band by > stepFine.
	bool cross = (candB <= threshClosed && prevB > threshClosed) || (candB >= threshOpen && prevB < threshOpen);
	float B = cross ? clampF(threshClosed - stepFine, candB, threshOpen + stepFine) : candB;

	// Fine stage A: velocity-matched step min(0x149, C). C = max(3, |Δraw|/2 + 3) counts
	// = |Δ%|/2 + 0.01171875 % (floor 0.01171875 %).
	float deltaRaw = fabsf(rawTarget - m_prevRawTarget);
	float C = maxF(0.01171875f, deltaRaw * 0.5f + 0.01171875f);
	float stepAUpper = minF((prevA >= threshOpen) ? stepFine : stepCoarse, C);
	float stepALower = minF((prevA <= threshClosed) ? stepFine : stepCoarse, C);
	float A = clampF(prevA - stepALower, B, prevA + stepAUpper);

	float e  = rawTarget - actual;   // FF error = raw target
	float de = (A - actual) - m_prevError;
	m_prevError = A - actual;        // P uses fine A

	float P = interpolate2d(de, config->etbStockPBins, config->etbStockPValues);

	float iIn = interpolate2d(B - r, config->etbStockIBins, config->etbStockIValues);
	m_iState += config->etbStockIFilterGain * (iIn - m_iState);
	float I = m_iState;

	// I2 integrates the ERROR: stock axis 0x14 = (ref2 - actual) where ref2 is the
	// previous-cycle target (0x20001CBC), NOT the redundancy split (reference - actual).
	// This gives a real (weak) error integrator that both cancels offset and damps the
	// slow limit cycle. The clamp (0x140) is symmetric ±0.3125, not one-sided.
	float i2in = interpolate2d(m_ref2 - actual, config->etbStockI2Bins, config->etbStockI2Values);
	float i2cl = interpolate2d(actual - r, config->etbStockI2ClampBins, config->etbStockI2ClampValues);
	m_i2Accum = clampF(config->etbStockI2LimitMin, m_i2Accum + i2in * i2cl, config->etbStockI2LimitMax);

	// Stock I2 deadband reset (FUN_08021920 @ 0x08021BF2..0x08021C12): when the coarse
	// target B sweeps across the reference consensus r within one cycle (r between the
	// one-cycle-delayed ref2 and B) AND the per-cycle step |B - ref2| exceeds 0x25 =
	// 0.14453125 % (editable as config->etbStockI2Deadband), zero the I2 accumulator.
	// This is anti-windup for target steps; it runs after the symmetric clamp (0x140),
	// exactly as in stock.
	float bStep = fabsf(B - m_ref2);
	bool i2Crossed = (m_ref2 <= r && r <= B) || (B <= r && r <= m_ref2);
	if (i2Crossed && bStep > config->etbStockI2Deadband) {
		m_i2Accum = 0;
	}
	float I2 = m_i2Accum;

	// D (0x142) is also indexed by (ref2 - actual) × (actual - r); data all-zero here.
	float D = interpolate2d(m_ref2 - actual, config->etbStockDBins, config->etbStockDValues)
	        * interpolate2d(actual - r, config->etbStockDScaleBins, config->etbStockDScaleValues);

	float ff = interpolate2d(e, config->etbStockFf1Bins, config->etbStockFf1Values)
	         + interpolate2d(e, config->etbStockFf2Bins, config->etbStockFf2Values);
	// FF-scale (0x13c): row by sign(B - actual), column = (B - reference) — the SAME axis
	// as the I-input (stock 0x16 = B - r), NOT `actual` (absolute position).
	if (B - actual >= 0) {
		ff *= interpolate2d(B - r, config->etbStockIBins, config->etbStockFfScalePos);
	} else {
		ff *= interpolate2d(B - r, config->etbStockIBins, config->etbStockFfScaleNeg);
	}

	float sum = clampF(-1.5625f, P + I + I2 + D + ff, 1.5625f);
	float out = sum * interpolate2d(ub, config->etbStockUbatGainBins, config->etbStockUbatGainValues);
	// two signed min/max clamps (stock 0x49f/0x49e, anti-stiction floor + saturation)
	if (out > 0)      out = clampF(config->etbStockDutyMin, out, config->etbStockDutyMax);
	else if (out < 0) out = clampF(-config->etbStockDutyMax, out, -config->etbStockDutyMin);
	else              out = 0;

#if EFI_TUNER_STUDIO
	// Expose the stock regulator's internal state as output channels for tuning/diagnostics.
	auto& st = engine->outputChannels.etbStock;
	st.pTerm = P;
	st.iTerm = I;
	st.i2Term = I2;
	st.dTerm = D;
	st.ffTerm = ff;
	st.sum = sum;
	st.duty = -out * 64.0f;
	st.rawTarget = rawTarget;
	st.actual = actual;
	st.reference = r;
	st.error = e;
	st.delta = de;
	st.bTarget = B;
	st.aTarget = A;
	st.ref2 = m_ref2;
	st.scalarC = C;
	st.iState = m_iState;
	st.i2Accum = m_i2Accum;
	st.prevError = m_prevError;
#endif // EFI_TUNER_STUDIO

	m_targetB = B;
	m_targetA = A;
	m_ref2 = B;             // one-cycle-delayed B for I2/D (stock ref2 = B)
	m_prevRawTarget = rawTarget;
	return -out * 64.0f;   // sign flip (positive=OPEN) + stock 1.0 -> 64% rusEFI duty
}

void EtbStockRegulator::reset(const char*) {
	m_prevError = 0;
	m_iState = 0;
	m_i2Accum = 0;
	m_ref2 = 0;
	m_targetB = 0;
	m_targetA = 0;
	m_prevRawTarget = 0;
	m_slewInitialized = false;

	m_actualCh1.reset();
	m_actualCh2.reset();
	m_prevCh1 = 0;
	m_prevCh2 = 0;
}

void setDefaultEtbStockParameters() {
	const float pBins[12] = {
		-3.5625f, -1.5625f, -0.8125f, -0.5625f, -0.3125f, -0.0625f,
		0.0625f, 0.3125f, 0.5625f, 0.8125f, 1.5625f, 3.5625f
	};
	// Stock P (0x141) has a true deadband at |Δe| ≤ 0.0625% (data 0.0).
	const float pValues[12] = {
		0.546875f, 0.421875f, 0.265625f, 0.15625f, 0.0625f, 0.0f,
		0.0f, -0.0625f, -0.15625f, -0.265625f, -0.421875f, -0.546875f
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
		1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.94995f, 0.89734f, 0.80005f
	};
	const float ffScalePos[16] = {
		1.19995f, 1.19995f, 1.19995f, 1.19995f, 1.09998f, 1.05005f, 1.0f, 1.0f,
		1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.94995f, 0.89734f, 0.80005f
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
	config->etbStockI2LimitMin = -0.3125f;
	config->etbStockI2LimitMax = 0.3125f;
	// Stock I2 deadband reset threshold: 0x25 = 37 raw counts = 0.14453125 %.
	config->etbStockI2Deadband = 37.0f / 256.0f;

	copyArray(config->etbStockDBins, i2Bins);
	copyArray(config->etbStockDValues, dValues);
	copyArray(config->etbStockDScaleBins, i2ClampBins);
	copyArray(config->etbStockDScaleValues, dScaleValues);

	copyArray(config->etbStockUbatGainBins, ubatGainBins);
	copyArray(config->etbStockUbatGainValues, ubatGainValues);
	config->etbStockDutyMax = 1.25f;
	config->etbStockDutyMin = 0.046875f;

	config->etbStockSlewStepCoarse   = 2.5f;
	config->etbStockSlewStepFine     = 0.125f;
	config->etbStockSlewClosedThresh = 2.0f;
	config->etbStockSlewOpenThresh   = 45.0f;
}
