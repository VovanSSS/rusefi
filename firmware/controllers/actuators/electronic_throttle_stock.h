/**
 * @file electronic_throttle_stock.h
 * @brief Faithful port of the stock M74.9 ETB position regulator FUN_08021920.
 */

#pragma once

#include "electronic_throttle.h"   // for percent_t

// Faithful port of the stock M74.9 ETB position regulator FUN_08021920.
class EtbStockRegulator {
public:
	void reset(const char* reason);
	// target/actual/reference are percent; batteryVoltageV is volts.
	// reference = redundant TPS consensus 0.5*(primary+secondary), passed by the caller.
	// Returns percent duty (positive = OPEN), stock normalized duty 1.0 -> 64%.
	float getOutput(percent_t target, percent_t actual, percent_t reference, float batteryVoltageV);

private:
	float m_prevError = 0;   // previous error (P-by-Δe)
	float m_iState = 0;      // I = first-order LPF of curve(t - r)
	float m_i2Accum = 0;     // I2 accumulator: integrates (ref2 - actual), symmetric clamp
	float m_ref2 = 0;        // one-cycle-delayed target (stock ref2, RAM 0x20001CBC)

	// Stock target slew-rate limiter (0x149/0x14a reference generator) state.
	float m_targetB = 0;         // coarse rate-limited target B
	float m_targetA = 0;         // fine rate-limited target A
	float m_prevRawTarget = 0;   // previous raw target (for the C scalar)
	bool  m_slewInitialized = false; // first-call init
};

void setDefaultEtbStockParameters();
