#pragma once

#include "sensor_converter_func.h"
#include "generated_lookup_meta.h"
#include <rusefi/interpolation.h>

// Faithful port of the stock M74.9 lookup-table «ratio X/1023 → temperature».
// The input is already a dimensionless ratio X/1023 (0..1), derived from raw_12bit:
//   X/1023 = 1.5188 * raw_12bit / 4095
// Neither bias_resistor nor supply voltage is used for the conversion.
// Short-to-ground threshold: 0.05 V of the node expressed as a ratio (see design §8).
constexpr float SHORT_RATIO = 0.05f * 6221.0f / 4096.0f / (2.0f * 3.3f); // ≈ 0.0115

template<int TSize>
class StockRatioTempFunc final : public SensorConverter {
public:
	StockRatioTempFunc(const float (&ratioBins)[TSize],
	                   const float (&tempValues)[TSize])
		: m_bins(ratioBins), m_values(tempValues) {}

	SensorResult convert(float ratio) const override {
		// Open/short in ratio terms. Short-to-ground threshold ≈ 0.0115, open > 0.98.
		if (ratio < SHORT_RATIO) {
			return UnexpectedCode::Low;    // short to ground
		}
		if (ratio > 0.98f) {
			return UnexpectedCode::High;   // open: node floated to the rail, X→1023
		}

		// Clamps outside the bins, exactly like the stock FUN_08004a8c.
		float celsius = interpolate2d(ratio, m_bins, m_values);

		// Validity bounds (as in ThermistorFunc).
		if (celsius < -50.0f) {
			return UnexpectedCode::Low;
		}
		if (celsius > CLT_UPPER_VALIDATION_LIMIT) {
			return UnexpectedCode::High;
		}
		return celsius;
	}

	void showInfo(float /*ratio*/) const override { }

private:
	const float (&m_bins)[TSize];
	const float (&m_values)[TSize];
};

void setDefaultCltIatStockTables();
