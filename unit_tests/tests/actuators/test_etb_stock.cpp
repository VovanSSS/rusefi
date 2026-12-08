/**
 * @file test_etb_stock.cpp
 *
 * Unit tests for the stock M74.9 ETB position regulator
 * (EtbStockRegulator, firmware/controllers/actuators/electronic_throttle_stock.cpp).
 *
 * The regulator reads its curves from the global `config`; every test therefore
 * calls setDefaultEtbStockParameters() after EngineTestHelper has installed `config`.
 * State is kept entirely inside the regulator object (m_prevError / m_iState /
 * m_i2Accum), so the tests are deterministic and never touch sensors or timers.
 */

#include "pch.h"

#include "electronic_throttle_stock.h"
#include "electronic_throttle_impl.h"
#include "mocks.h"

using ::testing::_;
using ::testing::Invoke;
using ::testing::StrictMock;

namespace {

// Set the Ubat gain table to a flat value so the raw (sum * 64) is directly
// observable in the output, without the battery-voltage interpolation.
void setFlatUbatGain(float gain = 1.0f) {
	for (auto& v : config->etbStockUbatGainValues) {
		v = gain;
	}
}

// Keep only the error-indexed feed-forward curves; zero P / I / I2 / D.
void isolateFeedForward() {
	for (auto& v : config->etbStockPValues) v = 0.0f;
	for (auto& v : config->etbStockIValues) v = 0.0f;
	config->etbStockIFilterGain = 0.0f;
	for (auto& v : config->etbStockI2Values) v = 0.0f;
	for (auto& v : config->etbStockDValues) v = 0.0f;
	setFlatUbatGain();
}

// Keep only the I (first-order low-pass filter) term; zero P / I2 / D / FF.
void isolateIntegral() {
	for (auto& v : config->etbStockPValues) v = 0.0f;
	for (auto& v : config->etbStockI2Values) v = 0.0f;
	for (auto& v : config->etbStockDValues) v = 0.0f;
	for (auto& v : config->etbStockFf1Values) v = 0.0f;
	for (auto& v : config->etbStockFf2Values) v = 0.0f;
	setFlatUbatGain();
}

// Keep only the I2 (error-integrating accumulator) term; zero P / I / D / FF.
void isolateI2() {
	for (auto& v : config->etbStockPValues) v = 0.0f;
	for (auto& v : config->etbStockIValues) v = 0.0f;
	config->etbStockIFilterGain = 0.0f;
	for (auto& v : config->etbStockDValues) v = 0.0f;
	for (auto& v : config->etbStockFf1Values) v = 0.0f;
	for (auto& v : config->etbStockFf2Values) v = 0.0f;
	setFlatUbatGain();
}

} // namespace

// The sign of the output is the OPEN direction: target > actual must yield a
// positive duty (open), target < actual a negative duty (close).
TEST(EtbStockRegulator, DirectionSignFlips) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	EtbStockRegulator opening;
	float open = opening.getOutput(22, 20, 20, 14);

	EtbStockRegulator closing;
	float close = closing.getOutput(18, 20, 20, 14);

	EXPECT_GT(open, 1.0f);
	EXPECT_LT(close, -1.0f);
}

// FF is indexed by error (target - actual): it is zero at steady state and its
// sign tracks the error otherwise. Isolated from P/I/I2/D and with a flat Ubat
// gain of 1.0, at actual == reference == 0 the FF scale is exactly 1.0, so the
// output is exactly FF(e) * -64.
TEST(EtbStockRegulator, FeedForwardErrorIndexedAndZeroAtSteadyState) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateFeedForward();

	// Steady state: e = 0 -> FF1(0) == 0 and FF2(0) == 0.
	EtbStockRegulator steady;
	EXPECT_NEAR(0.0f, steady.getOutput(0, 0, 0, 14), 1e-6f);

	// Opening error e = +4, with target == reference == 0 so the FF-scale column
	// (target - reference) is 0 -> scale = 1.0: FF1(4) = -0.1875, FF2(4) = -0.15625
	// -> FF = -0.34375 -> output +22% duty.
	EtbStockRegulator opening;
	EXPECT_NEAR(22.0f, opening.getOutput(0, -4, 0, 14), 0.01f);

	// Closing error e = -4: FF = +0.34375 -> output -22% duty.
	EtbStockRegulator closing;
	EXPECT_NEAR(-22.0f, closing.getOutput(0, 4, 0, 14), 0.01f);
}

// I is a first-order LPF of curve(target - reference) with gain 0.60. With
// target - reference = +0.25 (an exact I-curve bin), curve = -0.15625, so the
// internal state steps toward it as 0.60 * (curve - state).
TEST(EtbStockRegulator, IntegralLowPassFilterConverges) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateIntegral();

	EtbStockRegulator reg;

	// Step 1: state = 0.60 * (-0.15625) = -0.09375 -> output +6.0.
	float step1 = reg.getOutput(0.25f, 0, 0, 14);
	EXPECT_NEAR(6.0f, step1, 0.01f);

	// Step 2: state = -0.09375 + 0.60 * (-0.0625) = -0.13125 -> output +8.4.
	float step2 = reg.getOutput(0.25f, 0, 0, 14);
	EXPECT_NEAR(8.4f, step2, 0.01f);

	// Converged toward curve(target - reference) = -0.15625 -> output +10.0.
	float out = 0;
	for (int i = 0; i < 50; i++) {
		out = reg.getOutput(0.25f, 0, 0, 14);
	}
	EXPECT_NEAR(10.0f, out, 0.01f);
}

// I2 integrates the ERROR (previous target - actual), NOT the redundancy split, and
// is clamped symmetrically to [etbStockI2LimitMin, etbStockI2LimitMax] = [-0.3125, +0.3125].
TEST(EtbStockRegulator, I2IntegratesErrorWithSymmetricClamp) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateI2();

	// Blade below target (target=22, actual=20): I2in = C(22 - 20) = C(2.0) = -0.002686
	// per step -> winds negative -> clamps at etbStockI2LimitMin = -0.3125 -> output +20.
	EtbStockRegulator opening;
	float out = 0;
	for (int i = 0; i < 200; i++) {
		out = opening.getOutput(22, 20, 20, 14);
	}
	EXPECT_NEAR(20.0f, out, 0.001f);

	// Blade above target (target=18, actual=20): I2in = C(18 - 20) = C(-2.0) = +0.002686
	// -> winds positive -> clamps at +0.3125 -> output -20.
	EtbStockRegulator closing;
	for (int i = 0; i < 200; i++) {
		out = closing.getOutput(18, 20, 20, 14);
	}
	EXPECT_NEAR(-20.0f, out, 0.001f);
}

// The stock reference generator shapes the raw target into a coarse B (rate-limited
// toward the target) and keeps a one-cycle-delayed ref2 = B. With only the I2 term
// active, I2 integrates C(ref2 - actual), so we can observe the slew limiter's
// one-cycle delay directly through the I2 winding direction.
TEST(EtbStockRegulator, SlewLimiterRampsCoarseTarget) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateI2();

	// One-cycle delay: prime at target=9.9 (blade above target -> closing), then step to
	// 10.1 (blade below target -> opening). The step crosses the reference (=10) but stays
	// within the I2 deadband (0.2 < 0.2890625), so the deadband reset does NOT fire; I2 is
	// still fed by the DELAYED ref2 (=9.9 -> C(-0.1) = +0.000488, closing) rather than the
	// instantaneous target (=10.1 -> C(+0.1) = -0.000488, opening). Output stays closing.
	EtbStockRegulator delayed;
	delayed.getOutput(9.9f, 10, 10, 14);
	float stillClosing = delayed.getOutput(10.1f, 10, 10, 14);
	EXPECT_LT(stillClosing, 0.0f);

	// A large step must not pass through the slew limiter instantly: seed at target=0
	// (B = A = ref2 = 0), then step to 100. On the first post-step call ref2 is still 0,
	// so C(0 - 0) = 0 and the output stays exactly 0 — B is ramping, not jumping.
	EtbStockRegulator ramp;
	EXPECT_NEAR(0.0f, ramp.getOutput(0, 0, 0, 14), 1e-6f);
	float firstStep = ramp.getOutput(100, 0, 0, 14);
	EXPECT_NEAR(0.0f, firstStep, 1e-6f);
}

// The stock "I2 deadband reset" (FUN_08021920 @ 0x08021BF2..0x08021C12): when the coarse
// target B crosses the reference consensus r within one cycle AND the per-cycle target step
// |B - ref2| exceeds 0x25 = 37 counts = 0.2890625 %, the I2 accumulator is zeroed
// (anti-windup on target steps). With only I2 active, a large crossing step yields exactly 0.
TEST(EtbStockRegulator, I2DeadbandResetOnTargetStepCrossingReference) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateI2();

	// Wind I2 up at a stationary closing error (target below actual): ref2 = 8,
	// C(8 - 10) = C(-2.0) = +0.002686 accumulates.
	EtbStockRegulator resetReg;
	resetReg.getOutput(8, 10, 10, 14);

	// Step to 12: B jumps 8 -> 12, r = 10 lies between ref2 (8) and B (12), and
	// |B - ref2| = 4 > 0.2890625 -> I2 is reset to 0 -> output exactly 0.
	float afterBigStep = resetReg.getOutput(12, 10, 10, 14);
	EXPECT_NEAR(0.0f, afterBigStep, 1e-6f);

	// A sub-deadband crossing step must NOT reset: prime at 9.9, then step to 10.1
	// (crosses 10, but |10.1 - 9.9| = 0.2 <= 0.2890625). I2 survives (still closing),
	// so the output is non-zero (anti-stiction floor -3), not 0.
	EtbStockRegulator noReset;
	noReset.getOutput(9.9f, 10, 10, 14);
	float afterSmallStep = noReset.getOutput(10.1f, 10, 10, 14);
	EXPECT_NEAR(-3.0f, afterSmallStep, 0.01f);
}

// For a saturated input the magnitude is capped by the duty clamp at
// etbStockDutyMax = 1.25 -> 1.25 * 64 = 80 (never exceeding it).
TEST(EtbStockRegulator, OutputSaturatesAtDutyMax) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	EtbStockRegulator opening;
	float open = opening.getOutput(100, 0, 0, 14);
	EXPECT_NEAR(80.0f, open, 0.01f);
	EXPECT_LE(open, 80.0f);

	EtbStockRegulator closing;
	float close = closing.getOutput(0, 100, 100, 14);
	EXPECT_NEAR(-80.0f, close, 0.01f);
	EXPECT_GE(close, -80.0f);
}

// The summed P+I+I2+D+FF is clamped to +/-1.5625 before the Ubat gain is applied.
// With a flat Ubat gain of 0.5 the duty clamp (1.25) does not bind, so a saturated
// input yields exactly 1.5625 * 0.5 * 64 = 50 rather than the larger un-clamped sum.
TEST(EtbStockRegulator, SumClampedTo15625BeforeUbatGain) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	setFlatUbatGain(0.5f);

	EtbStockRegulator opening;
	float open = opening.getOutput(100, 0, 0, 14);
	EXPECT_NEAR(50.0f, open, 0.01f);

	EtbStockRegulator closing;
	float close = closing.getOutput(0, 100, 100, 14);
	EXPECT_NEAR(-50.0f, close, 0.01f);
}

// The final signed clamp imposes a minimum magnitude (anti-stiction floor)
// etbStockDutyMin = 0.046875 -> 0.046875 * 64 = 3 for any nonzero output, while an
// exactly-zero output stays 0.
TEST(EtbStockRegulator, DutyMinFloorAndExactZero) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateFeedForward();

	// Tiny opening error -> natural |output| < 3, floored to +3.
	EtbStockRegulator opening;
	float open = opening.getOutput(10.02f, 10, 10, 14);
	EXPECT_NEAR(3.0f, open, 0.01f);

	// Tiny closing error -> floored to -3.
	EtbStockRegulator closing;
	float close = closing.getOutput(9.98f, 10, 10, 14);
	EXPECT_NEAR(-3.0f, close, 0.01f);

	// Exact zero (e = 0 and no other terms) -> 0, not floored.
	EtbStockRegulator zero;
	EXPECT_NEAR(0.0f, zero.getOutput(10, 10, 10, 14), 1e-6f);
}

// reset() clears all internal state, so the next call matches a freshly-constructed
// regulator. Uses a small (non-saturating) error so the state history is observable.
TEST(EtbStockRegulator, ResetRestoresFreshState) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	EtbStockRegulator warmed;
	float firstFresh = warmed.getOutput(22, 20, 20, 14);
	float warmedOut = warmed.getOutput(22, 20, 20, 14); // carries history

	EtbStockRegulator fresh;
	float freshOut = fresh.getOutput(22, 20, 20, 14);

	// Sanity: the warmed regulator has diverged from a fresh one.
	EXPECT_NE(warmedOut, freshOut);

	warmed.reset("unit test");
	float afterReset = warmed.getOutput(22, 20, 20, 14);

	EXPECT_FLOAT_EQ(freshOut, afterReset);
	EXPECT_FLOAT_EQ(firstFresh, afterReset);
}

// filterPosition() implements the stock input shaping: actual is the consensus of
// per-channel 5-sample medians (rejects a single outlier with no phase shift), while
// reference is the consensus of per-channel 2-sample moving averages (current +
// previous). A one-cycle ch1 outlier therefore leaves actual unchanged but moves
// reference, so actual != reference in that cycle.
TEST(EtbStockRegulator, FilterPositionMedianRejectsOutlierMa2Moves) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	EtbStockRegulator reg;
	float actual = 0;
	float reference = 0;

	// Prime both channels with five stable samples (10% position).
	for (int i = 0; i < 5; i++) {
		reg.filterPosition(10.0f, 10.0f, actual, reference);
	}
	EXPECT_FLOAT_EQ(10.0f, actual);
	EXPECT_FLOAT_EQ(10.0f, reference);

	// Single-sample outlier on ch1: the median rejects it (actual stays 10), but
	// the MA2 reference moves toward the outlier, so the two diverge.
	reg.filterPosition(100.0f, 10.0f, actual, reference);
	EXPECT_FLOAT_EQ(10.0f, actual);
	EXPECT_NEAR(32.5f, reference, 1e-6f);
	EXPECT_NE(actual, reference);
}

// Non-finite channel inputs must not advance the filters: the previous valid state
// (both the medians and the MA2 "previous" samples) survives a NaN cycle.
TEST(EtbStockRegulator, FilterPositionSkipsNonFinite) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	EtbStockRegulator reg;
	float actual = -1;
	float reference = -1;

	// First valid sample: actual is the (single-sample) median = 10, while the
	// MA2 reference uses the reset "previous" = 0, so (10 + 0) / 2 = 5.
	reg.filterPosition(10.0f, 10.0f, actual, reference);
	EXPECT_FLOAT_EQ(10.0f, actual);
	EXPECT_FLOAT_EQ(5.0f, reference);

	// NaN must be skipped; actual/reference are left untouched.
	reg.filterPosition(NAN, 10.0f, actual, reference);
	EXPECT_FLOAT_EQ(10.0f, actual);
	EXPECT_FLOAT_EQ(5.0f, reference);

	// The MA2 "previous" sample is still 10, so recovery is seamless: (10 + 10) / 2 = 10.
	reg.filterPosition(10.0f, 10.0f, actual, reference);
	EXPECT_FLOAT_EQ(10.0f, actual);
	EXPECT_FLOAT_EQ(10.0f, reference);
}

// [tag:m749_etb_cadence] Five fast samples feed one stock control update. On the
// other four calls ref2/I2 and every published/output value stay held, including duty.
TEST(EtbStockRegulator, PositionFilterUsesFiveSamplesPerControlOutput) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateI2();
	config->etbUseStockRegulator = true;

	Sensor::setMockValue(SensorType::Tps1, 20.0f, true);
	Sensor::setMockValue(SensorType::AcceleratorPedal, 50.0f, true);
	Sensor::setMockValue(SensorType::BatteryVoltage, 14.0f);

	StrictMock<MockVp3d> pedalMap;
	EXPECT_CALL(pedalMap, getValue(_, _))
		.WillRepeatedly([](float, float pedal) { return pedal; });

	StrictMock<MockMotor> motor;
	int dutyWrites = 0;
	EXPECT_CALL(motor, enable()).Times(4);
	EXPECT_CALL(motor, disable(_)).Times(0);
	EXPECT_CALL(motor, set(_)).Times(4).WillRepeatedly(Invoke([&dutyWrites](float) {
		dutyWrites++;
		return false;
	}));

	EtbController etb{5};
	ASSERT_TRUE(etb.init(DC_Throttle1, &motor, &engineConfiguration->etb, &pedalMap));

	const float expectedActual[] = { 0, 0, 0, 0, 20, 20, 20, 20, 20, 40, 40, 40, 40, 40, 40 };
	const float expectedReference[] = { 0, 0, 0, 0, 35, 35, 35, 35, 35, 40, 40, 40, 40, 40, 40 };
	const float expectedRef2[] = { 0, 0, 0, 0, 54, 54, 54, 54, 54, 54, 54, 54, 54, 54, 59 };
	const int expectedDutyWrites[] = { 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3 };
	for (int i = 0; i < 15; i++) {
		const float position = 10.0f * std::min(i, 4);
		Sensor::setMockValue(SensorType::Tps1Primary, position);
		Sensor::setMockValue(SensorType::Tps1Secondary, position);
		Sensor::setMockValue(SensorType::AcceleratorPedal, 50.0f + i, true);

		etb.update();

		const auto& stock = engine->outputChannels.etbStock;
		EXPECT_EQ(expectedDutyWrites[i], dutyWrites) << "update " << i;
		EXPECT_FLOAT_EQ(expectedActual[i], stock.actual) << "update " << i;
		EXPECT_FLOAT_EQ(expectedReference[i], stock.reference) << "update " << i;
		EXPECT_FLOAT_EQ(expectedRef2[i], stock.ref2) << "update " << i;
		EXPECT_NEAR(-0.000488f * expectedDutyWrites[i], stock.i2Accum, 1e-6f) << "update " << i;
		EXPECT_NEAR(expectedDutyWrites[i] == 0 ? 0.0f : 3.0f, stock.duty, 1e-5f) << "update " << i;
	}

	etb.reset("cadence test");
	for (int i = 15; i < 20; i++) {
		Sensor::setMockValue(SensorType::Tps1Primary, 40.0f);
		Sensor::setMockValue(SensorType::Tps1Secondary, 40.0f);
		Sensor::setMockValue(SensorType::AcceleratorPedal, 50.0f + i, true);
		etb.update();

		const auto& stock = engine->outputChannels.etbStock;
		const bool controlUpdate = i == 19;
		EXPECT_EQ(controlUpdate ? 4 : 3, dutyWrites) << "post-reset update " << i;
		EXPECT_FLOAT_EQ(40.0f, stock.actual) << "post-reset update " << i;
		EXPECT_FLOAT_EQ(40.0f, stock.reference) << "post-reset update " << i;
		EXPECT_FLOAT_EQ(controlUpdate ? 69.0f : 59.0f, stock.ref2) << "post-reset update " << i;
		EXPECT_NEAR(controlUpdate ? -0.000488f : -0.001464f, stock.i2Accum, 1e-6f)
			<< "post-reset update " << i;
		EXPECT_NEAR(3.0f, stock.duty, 1e-5f) << "post-reset update " << i;
	}
}

TEST(EtbStockRegulator, DefaultCadenceRemainsOneControlPerSample) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	config->etbUseStockRegulator = true;

	Sensor::setMockValue(SensorType::Tps1, 10.0f, true);
	Sensor::setMockValue(SensorType::Tps1Primary, 10.0f);
	Sensor::setMockValue(SensorType::Tps1Secondary, 10.0f);
	Sensor::setMockValue(SensorType::AcceleratorPedal, 50.0f, true);
	Sensor::setMockValue(SensorType::BatteryVoltage, 14.0f);

	StrictMock<MockVp3d> pedalMap;
	EXPECT_CALL(pedalMap, getValue(_, _)).Times(2)
		.WillRepeatedly([](float, float pedal) { return pedal; });
	StrictMock<MockMotor> motor;
	EXPECT_CALL(motor, enable()).Times(2);
	EXPECT_CALL(motor, set(_)).Times(2);

	EtbController etb;
	ASSERT_TRUE(etb.init(DC_Throttle1, &motor, &engineConfiguration->etb, &pedalMap));

	etb.update();
	EXPECT_FLOAT_EQ(10.0f, engine->outputChannels.etbStock.actual);
	EXPECT_FLOAT_EQ(5.0f, engine->outputChannels.etbStock.reference);
	etb.update();
	EXPECT_FLOAT_EQ(10.0f, engine->outputChannels.etbStock.actual);
	EXPECT_FLOAT_EQ(10.0f, engine->outputChannels.etbStock.reference);
}

// Live stock/classic selection changes must rescale subsequent accumulation without
// reinitializing the controller or clearing the already accumulated diagnostic error.
TEST(EtbStockRegulator, ErrorAccumulatorTracksLiveRegulatorToggles) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	config->etbUseStockRegulator = true;

	Sensor::setMockValue(SensorType::Tps1, 10.0f, true);
	Sensor::setMockValue(SensorType::AcceleratorPedal, 0.0f, true);
	Sensor::setMockValue(SensorType::BatteryVoltage, 14.0f);

	EtbController etb{5, 2};
	ASSERT_TRUE(etb.init(DC_Throttle1, nullptr, &engineConfiguration->etb, nullptr));

	// error=10, ignoreError=3: stock adds 7*0.010=0.07 per control update.
	etb.getClosedLoop(20.0f, 10.0f);
	EXPECT_NEAR(0.07f, etb.integralError, 1e-6f);

	// No reinit: classic adds 7*0.004=0.028, giving 0.07+0.028=0.098.
	config->etbUseStockRegulator = false;
	etb.getClosedLoop(20.0f, 10.0f);
	EXPECT_NEAR(0.098f, etb.integralError, 1e-6f);

	// Switching back adds another stock 0.07 without clearing the existing 0.098.
	config->etbUseStockRegulator = true;
	etb.getClosedLoop(20.0f, 10.0f);
	EXPECT_NEAR(0.168f, etb.integralError, 1e-6f);
}
