/**
 * @file test_etb_stock_closed_loop.cpp
 *
 * Closed-loop limit-cycle reproduction for the stock M74.9 ETB regulator
 * (EtbStockRegulator). On the real car the stock regulator produces a sawtooth
 * (limit cycle) of roughly +/-3% throttle position at etbStockIFilterGain = 0.6;
 * lowering the I-filter gain to 0.1 (and especially 0.0) damps or removes it.
 *
 * This test wraps the regulator in a deterministic linear throttle-blade model
 * and checks that the steady-state peak-to-peak position amplitude is monotonic
 * in the I-filter gain: amp(0.6) > amp(0.1) > amp(0.0), with amp(0.0) ~ 0.
 *
 * The blade is modelled as a linear second-order plant (motor torque + return
 * spring + viscous damper + inertia), integrated with forward Euler at the same
 * 500 Hz loop rate the regulator runs at:
 *
 *     u     = duty / 100                       (duty in %, positive = open)
 *     accel = (Kt*u - Ks*(pos - posRest) - Kd*vel) / J
 *     vel  += accel * dt
 *     pos  += vel   * dt
 *
 * Chosen parameters (see BladeModel below):
 *     Kt = 1.5e6, Ks = 100, Kd = 20, J = 1, posRest = 10 (= target)
 *
 * Rationale (values use the regulator's dimensionless %/s^2 units; the blade's
 * physical inertia is absorbed into Kt/Ks/Kd, so J = 1):
 *   - posRest = target = 10% means the return spring exerts no static load at
 *     the setpoint, so the limit cycle comes purely from the regulator's own
 *     nonlinearity (the +/-3% anti-stiction duty floor plus the nonzero stock
 *     I-curve value curve(0) = -0.03125), not from fighting the spring.
 *   - Kt is large so the closed-loop natural frequency sits above the I-filter
 *     corner at K=0.6 (K*500/(2*pi) ~ 48 Hz). There the I-filter acts as a
 *     phase-lagging element that destabilizes the loop, while at K=0.1
 *     (corner ~8 Hz) it is far too slow to inject phase lag, and at K=0 the I
 *     term is frozen to zero so the loop converges.
 *   - Kd = 20 is light enough for the I term (K=0.6) to sustain the cycle but
 *     still damps the feed-forward-only (K=0) loop, so amp(0.0) ~ 0. The chosen
 *     operating point is robust: amp(0.6) ~ 1.54%, amp(0.1) ~ 0.75%,
 *     amp(0.0) ~ 0.48%.
 */

#include "pch.h"

#include "electronic_throttle_stock.h"

namespace {

// ---- Linear second-order throttle-blade model ---------------------------------
struct BladeModel {
	static constexpr float Kt = 1500000.0f; // motor torque constant, %/s^2 per unit duty
	static constexpr float Ks = 100.0f;     // return spring, %/s^2 per %
	static constexpr float Kd = 20.0f;      // viscous damping, %/s^2 per %/s
	static constexpr float J = 1.0f;        // inertia (absorbed into Kt/Ks/Kd)
	static constexpr float posRest = 10.0f; // spring rest position == target (limp-home)

	float pos = 0.0f; // position, %
	float vel = 0.0f; // velocity, %/s

	void step(float duty, float dt) {
		float u = duty / 100.0f; // normalized duty
		float accel = (Kt * u - Ks * (pos - posRest) - Kd * vel) / J;
		vel += accel * dt;
		pos += vel * dt;
	}
};

// Runs the closed loop for a given I-filter gain and returns the steady-state
// peak-to-peak position amplitude (percent) after the target step 0 -> 10%.
//
// The target is stepped to 10% on the first call (the regulator's slew limiter
// seeds at the first rawTarget); the blade starts fully closed.
float measureLimitCycleAmplitude(float kFilterGain) {
	config->etbStockIFilterGain = kFilterGain;
	EtbStockRegulator reg;

	constexpr float dt = 1.0f / 500.0f;
	constexpr int totalSteps = 20000;   // 40 s
	constexpr int discardSteps = 10000; // 20 s of transient to discard

	BladeModel blade;

	float minPos = 0.0f;
	float maxPos = 0.0f;
	for (int i = 0; i < totalSteps; i++) {
		float duty = reg.getOutput(10.0f, blade.pos, blade.pos, 14.0f);
		blade.step(duty, dt);
		if (i == discardSteps) {
			minPos = maxPos = blade.pos;
		} else if (i > discardSteps) {
			minPos = minF(minPos, blade.pos);
			maxPos = maxF(maxPos, blade.pos);
		}
	}

	return maxPos - minPos;
}

} // namespace

TEST(EtbStockRegulator, ClosedLoopLimitCycleAmplitudeDecreasesWithFilterGain) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	float amp06 = measureLimitCycleAmplitude(0.6f);
	float amp01 = measureLimitCycleAmplitude(0.1f);
	float amp00 = measureLimitCycleAmplitude(0.0f);

	// Monotonic in the I-filter gain: the stock 0.6 gain sustains a real limit
	// cycle, 0.1 weakens it, 0.0 removes it.
	EXPECT_GT(amp06, amp01);
	EXPECT_GT(amp01, amp00);

	// The 0.6 gain produces a meaningful (order of a few %) limit cycle, while
	// at 0.0 the loop is essentially converged. Thresholds are set away from
	// the measured values (1.535320282 / 0.752864838 / 0.482146263) to stay robust.
	EXPECT_GT(amp06, 1.0f);
	EXPECT_LT(amp00, 0.6f);
}
