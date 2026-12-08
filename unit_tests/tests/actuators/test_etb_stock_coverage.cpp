/**
 * @file test_etb_stock_coverage.cpp
 *
 * Complementary coverage for the stock M74.9 ETB position regulator
 * (EtbStockRegulator, firmware/controllers/actuators/electronic_throttle_stock.cpp).
 *
 * While test_etb_stock.cpp exercises the high-level contract (direction, FF/I/I2
 * isolation, saturation, reset), this file pins down the *exact stock numeric
 * behaviour* of each term with hand-computed expected values, so that any
 * divergence in the port (wrong curve input, sign, interpolation, operation
 * order, scale) fails a test rather than slipping through.
 *
 * Each test isolates a single term (or a known pair) by zeroing the others via
 * the config curves, mirroring the style of test_etb_stock.cpp. Internal state
 * (B/A/scalarC/iState/i2Accum/dTerm) is read back through the TS output channels,
 * which are enabled for unit tests (EFI_TUNER_STUDIO == TRUE).
 */

#include "pch.h"

#include "electronic_throttle_stock.h"

namespace {

void setFlatUbatGain(float gain = 1.0f) {
	for (auto& v : config->etbStockUbatGainValues) v = gain;
}

void zeroP()  { for (auto& v : config->etbStockPValues) v = 0.0f; }
void zeroI()  { for (auto& v : config->etbStockIValues) v = 0.0f; config->etbStockIFilterGain = 0.0f; }
void zeroI2() { for (auto& v : config->etbStockI2Values) v = 0.0f; }
void zeroD()  { for (auto& v : config->etbStockDValues) v = 0.0f; }
void zeroFF() {
	for (auto& v : config->etbStockFf1Values) v = 0.0f;
	for (auto& v : config->etbStockFf2Values) v = 0.0f;
}

// Keep only the P term; zero I / I2 / D / FF, flat Ubat gain so output = -P * 64.
void isolateP() {
	zeroI(); zeroI2(); zeroD(); zeroFF(); setFlatUbatGain();
}

// Keep only the I (first-order LPF) term; zero P / I2 / D / FF.
void isolateI() {
	zeroP(); zeroI2(); zeroD(); zeroFF(); setFlatUbatGain();
}

// Keep only the I2 (error-integrating accumulator) term; zero P / I / D / FF.
void isolateI2() {
	zeroP(); zeroI(); zeroD(); zeroFF(); setFlatUbatGain();
}

// Keep only the D term; zero P / I / I2 / FF.
void isolateD() {
	zeroP(); zeroI(); zeroI2(); zeroFF(); setFlatUbatGain();
}

void expectPositionAxis(const float* actual, const int* raw, size_t size, float countsPerPercent) {
	for (size_t i = 0; i < size; i++) {
		EXPECT_FLOAT_EQ(raw[i] / countsPerPercent, actual[i]) << "axis index " << i;
	}
}

} // namespace

// The P curve is indexed by de = (A - actual) - prevError (the *change* of the
// fine-target error), NOT by the raw error e = rawTarget - actual.
TEST(EtbStockRegulator, PTermUsesDeltaOfFineTargetError) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateP();

	// Steady state: de = (10 - 10) - 0 = 0 -> P(0) = 0 -> output 0.
	EtbStockRegulator steady;
	EXPECT_NEAR(0.0f, steady.getOutput(10, 10, 10, 14), 1e-6f);

	// Call 1: target=24, actual=20 -> A=24, de=(24-20)-0=4.
	// P(4) interpolates between bin 3.125(-0.421875) and 7.125(-0.546875) at
	// frac=(4-3.125)/4=0.21875 -> -0.44921875 -> output +28.75.
	EtbStockRegulator deltaVsE;
	EXPECT_NEAR(28.75f, deltaVsE.getOutput(24, 20, 20, 14), 0.001f);

	// Call 2: e is STILL 24-20=4, but de=(24-20)-4=0 -> P=0 -> output 0.
	// If P were indexed by e (or by (A-actual) without the prevError subtraction)
	// this call would be non-zero.
	EXPECT_NEAR(0.0f, deltaVsE.getOutput(24, 20, 20, 14), 1e-6f);
}

// The P input uses the *fine* target A (rate-limited by the slew limiter), not the
// raw target. After a large step raw target is 100 but fine A is only 5.0.
TEST(EtbStockRegulator, PTermUsesFineTargetANotRawTarget) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateP();

	EtbStockRegulator ramp;
	ramp.getOutput(0, 0, 0, 14);            // prime A = B = 0

	// Step to 100: A ramps to 5.0, de=(5.0-0)-0=5.0.
	// P(5.0): frac=(5.0-3.125)/4=0.46875 -> -0.48046875 -> output +30.75.
	// (Indexed by raw target 100, P would be off-scale -0.546875 -> +35.0.)
	EXPECT_NEAR(30.75f, ramp.getOutput(100, 0, 0, 14), 0.001f);
}

// P deadband (|de| <= 0.125 -> 0) and sign symmetry across several de values.
TEST(EtbStockRegulator, PTermDeadbandAndSign) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateP();

	// de = +0.1 is inside the deadband -> P = 0.
	EtbStockRegulator inDb;
	EXPECT_NEAR(0.0f, inDb.getOutput(10.1f, 10, 10, 14), 1e-6f);

	// de = +0.625 is an exact P bin (0.625 -> -0.0625) -> output +4.0.
	EtbStockRegulator openDb;
	EXPECT_NEAR(4.0f, openDb.getOutput(10.625f, 10, 10, 14), 0.001f);

	// de = -0.625 is an exact P bin (-0.625 -> +0.0625) -> output -4.0.
	EtbStockRegulator closeDb;
	EXPECT_NEAR(-4.0f, closeDb.getOutput(9.375f, 10, 10, 14), 0.001f);

	// de = +4.0 -> P = -0.44921875 -> output +28.75.
	EtbStockRegulator open;
	EXPECT_NEAR(28.75f, open.getOutput(24, 20, 20, 14), 0.001f);

	// de = -4.0 -> P = +0.44921875 -> output -28.75.
	EtbStockRegulator close;
	EXPECT_NEAR(-28.75f, close.getOutput(16, 20, 20, 14), 0.001f);
}

// FF-scale (0x13c) picks its row by sign(B - actual) and its column by (B - r),
// using the I-bins as the column axis. With ff1 := 1.0 and ff2 := 0 the output is
// exactly -(scale * 64), so the nontrivial scale values become directly observable.
TEST(EtbStockRegulator, FFScaleSelectsRowAndColumnBySign) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	zeroP(); zeroI(); zeroI2(); zeroD();
	for (auto& v : config->etbStockFf1Values) v = 1.0f;
	for (auto& v : config->etbStockFf2Values) v = 0.0f;
	setFlatUbatGain();

	// Column = B - r = target - reference; row = sign(target - actual).
	// Neg row, column -9.5 -> scale 1.19995 -> -76.7968.
	EtbStockRegulator negLow;
	EXPECT_NEAR(-76.7968f, negLow.getOutput(-9.5f, 0, 0, 14), 0.001f);

	// Pos row (B-actual = +0.25), column -1.75 -> scale 1.09998 -> -70.39872.
	EtbStockRegulator posNeg0875;
	EXPECT_NEAR(-70.39872f, posNeg0875.getOutput(-1.75f, -2.0f, 0, 14), 0.001f);

	// Boundary: B-actual = 0 falls into the Pos row (>= 0), column -1.75 -> 1.09998.
	// (Neg row would be 1.0 -> -64.0.)
	EtbStockRegulator zeroSign;
	EXPECT_NEAR(-70.39872f, zeroSign.getOutput(-1.75f, -1.75f, 0, 14), 0.001f);

	// Pos row, column -0.75 -> scale 1.05005 -> -67.2032.
	EtbStockRegulator posNeg0375;
	EXPECT_NEAR(-67.2032f, posNeg0375.getOutput(-0.75f, -1.0f, 0, 14), 0.001f);

	// Pos row, column +12.0 -> scale 0.94995 -> -60.7968.
	EtbStockRegulator pos6;
	EXPECT_NEAR(-60.7968f, pos6.getOutput(12.0f, 10.0f, 0, 14), 0.001f);

	// Neg row (B-actual = -0.25), column +21.75 -> scale 0.89734 -> -57.42976.
	EtbStockRegulator neg10875;
	EXPECT_NEAR(-57.42976f, neg10875.getOutput(21.75f, 22.0f, 0, 14), 0.001f);

	// Neg row, column +39.75 -> scale 0.80005 -> -51.2032.
	EtbStockRegulator neg19875;
	EXPECT_NEAR(-51.2032f, neg19875.getOutput(39.75f, 40.0f, 0, 14), 0.001f);
}

// The coarse B target ramps by stepCoarse=5.0/cycle, clamps at the band edges
// (4.0 / 90.0) to at most stepFine past the edge, then continues with stepFine=0.25.
TEST(EtbStockRegulator, SlewLimiterCoarseFineAndBandEdgeCrossing) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateP();

	// Open-threshold (90.0) crossing: prime at 84, step to 92.
	EtbStockRegulator up;
	up.getOutput(84, 0, 0, 14);
	up.getOutput(92, 0, 0, 14);                        // coarse 84 -> 89
	EXPECT_NEAR(89.0f, engine->outputChannels.etbStock.bTarget, 1e-5f);
	up.getOutput(92, 0, 0, 14);                        // crossing clamps to 90 + 0.25
	EXPECT_NEAR(90.25f, engine->outputChannels.etbStock.bTarget, 1e-5f);
	up.getOutput(92, 0, 0, 14);                        // fine step 90.25 -> 90.5
	EXPECT_NEAR(90.5f, engine->outputChannels.etbStock.bTarget, 1e-5f);

	// Closed-threshold (4.0) crossing: prime at 6, step to 0.
	EtbStockRegulator down;
	down.getOutput(6, 0, 0, 14);
	down.getOutput(0, 0, 0, 14);                       // crossing clamps to 4 - 0.25
	EXPECT_NEAR(3.75f, engine->outputChannels.etbStock.bTarget, 1e-5f);
	down.getOutput(0, 0, 0, 14);                       // fine step 3.75 -> 3.5
	EXPECT_NEAR(3.5f, engine->outputChannels.etbStock.bTarget, 1e-5f);
	down.getOutput(0, 0, 0, 14);                       // fine step 3.5 -> 3.25
	EXPECT_NEAR(3.25f, engine->outputChannels.etbStock.bTarget, 1e-5f);
}

// The fine target A is velocity-limited by the scalar C = |Δraw|/2 + 0.0234375
// (floored at 0.0234375). A two-percent target step yields C = 1.0234375, so A
// moves 1.0234375 while B jumps straight to the target.
TEST(EtbStockRegulator, SlewLimiterScalarCLimitsFineTarget) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateP();

	EtbStockRegulator reg;
	reg.getOutput(0, 0, 0, 14);          // prime A = B = 0
	reg.getOutput(2.0f, 0, 0, 14);       // target step 0 -> 2.0

	EXPECT_NEAR(2.0f, engine->outputChannels.etbStock.bTarget, 1e-5f);
	EXPECT_NEAR(1.0234375f, engine->outputChannels.etbStock.aTarget, 1e-5f);
	EXPECT_NEAR(1.0234375f, engine->outputChannels.etbStock.scalarC, 1e-5f);
}

// The I term is a first-order LPF: iState += 0.60 * (iIn - iState). Starting from a
// non-zero state, a target change makes I chase the new curve value from where it was.
TEST(EtbStockRegulator, IntegralChasesFromNonzeroState) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateI();

	EtbStockRegulator reg;
	// Step 1: B-r = 0.25 (exact I bin) -> iIn = -0.15625; iState = 0.60*(-0.15625) = -0.09375 -> +6.0.
	float step1 = reg.getOutput(0.25f, 0, 0, 14);
	EXPECT_NEAR(6.0f, step1, 0.001f);
	EXPECT_NEAR(-0.09375f, engine->outputChannels.etbStock.iState, 1e-4f);

	// Step 2: change target -> B-r = 0.75 (exact I bin) -> iIn = -0.3125;
	// iState = -0.09375 + 0.60*(-0.3125 + 0.09375) = -0.225 -> +14.4.
	float step2 = reg.getOutput(0.75f, 0, 0, 14);
	EXPECT_NEAR(14.4f, step2, 0.001f);
	EXPECT_NEAR(-0.225f, engine->outputChannels.etbStock.iState, 1e-4f);
}

// The full output is -(sum * UbatGain * 64) with the *real* (non-flat) battery
// gain table. e = -4 gives a clean FF sum of +0.34375 (FF-scale column B-r = 0 -> 1.0).
TEST(EtbStockRegulator, UbatGainTimesSumTimes64) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	zeroP(); zeroI(); zeroI2(); zeroD();   // keep FF + REAL Ubat gain table

	// ub = 9.0 lies inside the flat 1.15002 plateau (bins 8.99..9.99).
	// output = -(0.34375 * 1.15002) * 64 = -(22 * 1.15002) = -25.30044.
	EtbStockRegulator atNine;
	EXPECT_NEAR(-25.30044f, atNine.getOutput(0, 4, 0, 9.0f), 0.01f);

	// ub = 14.99 is an exact gain bin -> 0.94995.
	// output = -(0.34375 * 0.94995) * 64 = -(22 * 0.94995) = -20.89890.
	EtbStockRegulator atFourteen;
	EXPECT_NEAR(-20.89890f, atFourteen.getOutput(0, 4, 0, 14.99f), 0.01f);
}

// The I2 clamp multiplies the I2 increment by clamp(actual - r). With a non-degenerate
// step clamp (0.5 for actual-r < 0, 1.5 for actual-r > 0) the accumulator reveals the
// (actual - r) axis and sign: i2in = I2(ref2 - actual), i2cl = clamp(actual - r).
TEST(EtbStockRegulator, I2ClampUsesActualMinusReference) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateI2();

	for (int i = 0; i < 12; i++) {
		config->etbStockI2ClampValues[i] = (i < 6) ? 0.5f : 1.5f;
	}

	// target=20, actual=18, ref=20: ref2-actual = +2.0 -> i2in = -0.002686;
	// actual-r = -2.0 -> i2cl = 0.5; i2Accum = -0.002686 * 0.5 = -0.001343.
	EtbStockRegulator opening;
	opening.getOutput(20, 18, 20, 14);
	EXPECT_NEAR(-0.001343f, engine->outputChannels.etbStock.i2Accum, 1e-5f);

	// target=20, actual=22, ref=20: ref2-actual = -2.0 -> i2in = +0.002686;
	// actual-r = +2.0 -> i2cl = 1.5; i2Accum = +0.002686 * 1.5 = +0.004029.
	EtbStockRegulator closing;
	closing.getOutput(20, 22, 20, 14);
	EXPECT_NEAR(0.004029f, engine->outputChannels.etbStock.i2Accum, 1e-5f);
}

// D = DCurve(ref2 - actual) * DScale(actual - r). With DCurve := 1.0 and an asymmetric
// D-scale the dTerm output proves the (actual - r) axis and its sign.
TEST(EtbStockRegulator, DScaleUsesActualMinusReference) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	isolateD();

	for (auto& v : config->etbStockDValues) v = 1.0f;
	for (int i = 0; i < 12; i++) {
		config->etbStockDScaleValues[i] = 0.1f * (i + 1);   // 0.1 .. 1.2
	}

	// actual - r = -3.0 (off-scale low) -> DScale = 0.1 -> dTerm = 0.1.
	EtbStockRegulator neg;
	neg.getOutput(7.0f, 7.0f, 10, 14);
	EXPECT_NEAR(0.1f, engine->outputChannels.etbStock.dTerm, 1e-5f);

	// actual - r = +3.0 (off-scale high) -> DScale = 1.2 -> dTerm = 1.2.
	EtbStockRegulator pos;
	pos.getOutput(13.0f, 13.0f, 10, 14);
	EXPECT_NEAR(1.2f, engine->outputChannels.etbStock.dTerm, 1e-5f);
}

// P + FF together in a non-saturated point: target=24, actual=20, ref=20.
TEST(EtbStockRegulator, PPlusFFInteraction) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	zeroI(); zeroI2(); zeroD(); setFlatUbatGain();   // keep P + FF

	// e = 4 -> ff1(4)=-0.1875, ff2(4)=-0.15625 -> ff=-0.34375 (FF-scale col B-r=4 -> 1.0).
	// de = 4 -> P(4) = -0.44921875.
	// sum = -0.79296875 -> output +50.75.
	EtbStockRegulator reg;
	EXPECT_NEAR(50.75f, reg.getOutput(24, 20, 20, 14), 0.001f);
}

// P + I together: the P term decays (delta error) while I accumulates (LPF).
TEST(EtbStockRegulator, PPlusIInteraction) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();
	zeroI2(); zeroD(); zeroFF(); setFlatUbatGain();   // keep P + I (K = 0.60)

	EtbStockRegulator reg;
	// Step 1: de=0.25 -> P(0.25)=-0.015625; iIn=I(0.25)=-0.15625; iState=-0.09375.
	// sum = -0.109375 -> output +7.0.
	EXPECT_NEAR(7.0f, reg.getOutput(0.25f, 0, 0, 14), 0.001f);

	// Step 2: de=0 -> P=0; iState=-0.13125 -> sum=-0.13125 -> output +8.4.
	EXPECT_NEAR(8.4f, reg.getOutput(0.25f, 0, 0, 14), 0.001f);
}

// OEM full scale is 0x3200 = 12800 counts = 100%, hence 128 counts/%.
TEST(EtbStockRegulator, DefaultPositionAxesMatchRawOemScale) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	constexpr float countsPerPercent = 128.0f;
	const int pRaw[] = { -912, -400, -208, -144, -80, -16, 16, 80, 144, 208, 400, 912 };
	const int iRaw[] = { -1216, -960, -608, -384, -224, -96, -32, 0, 32, 96, 224, 480, 928, 1536, 2784, 5088 };
	const int ff1Raw[] = { -2560, -1920, -1280, -640, -320, 320, 640, 1280, 1920, 2560 };
	const int ff2Raw[] = { -256, -16, 16, 256 };
	const int i2Raw[] = { -768, -512, -256, -112, -32, -16, 16, 32, 112, 256, 512, 768 };
	const int i2ClampRaw[] = { -384, -256, -128, -64, -32, -16, 16, 32, 64, 128, 256, 384 };

	expectPositionAxis(config->etbStockPBins, pRaw, std::size(pRaw), countsPerPercent);
	expectPositionAxis(config->etbStockIBins, iRaw, std::size(iRaw), countsPerPercent);
	expectPositionAxis(config->etbStockFf1Bins, ff1Raw, std::size(ff1Raw), countsPerPercent);
	expectPositionAxis(config->etbStockFf2Bins, ff2Raw, std::size(ff2Raw), countsPerPercent);
	expectPositionAxis(config->etbStockI2Bins, i2Raw, std::size(i2Raw), countsPerPercent);
	expectPositionAxis(config->etbStockI2ClampBins, i2ClampRaw, std::size(i2ClampRaw), countsPerPercent);
	expectPositionAxis(config->etbStockDBins, i2Raw, std::size(i2Raw), countsPerPercent);
	expectPositionAxis(config->etbStockDScaleBins, i2ClampRaw, std::size(i2ClampRaw), countsPerPercent);

	EXPECT_FLOAT_EQ(640.0f / countsPerPercent, config->etbStockSlewStepCoarse);
	EXPECT_FLOAT_EQ(32.0f / countsPerPercent, config->etbStockSlewStepFine);
	EXPECT_FLOAT_EQ(512.0f / countsPerPercent, config->etbStockSlewClosedThresh);
	EXPECT_FLOAT_EQ(11520.0f / countsPerPercent, config->etbStockSlewOpenThresh);
	EXPECT_FLOAT_EQ(37.0f / countsPerPercent, config->etbStockI2Deadband);

	EtbStockRegulator reg;
	reg.getOutput(0, 0, 0, 14);
	EXPECT_FLOAT_EQ(3.0f / countsPerPercent, engine->outputChannels.etbStock.scalarC);
	reg.getOutput(256.0f / countsPerPercent, 0, 0, 14);
	EXPECT_FLOAT_EQ(128.0f / countsPerPercent + 3.0f / countsPerPercent,
			engine->outputChannels.etbStock.scalarC);
}

TEST(EtbStockRegulator, DefaultUbatGainMatchesRawOemQ13) {
	EngineTestHelper eth(engine_type_e::TEST_ENGINE);
	setDefaultEtbStockParameters();

	const int raw[] = {
		9830, 9830, 9830, 9421, 9421, 9175, 8929,
		8684, 8531, 7782, 7782, 7782, 7782, 7782
	};
	for (size_t i = 0; i < std::size(raw); i++) {
		EXPECT_NEAR(raw[i] / 8192.0f, config->etbStockUbatGainValues[i], 6e-6f) << "Ubat index " << i;
	}
}
