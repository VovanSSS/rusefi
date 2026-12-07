#pragma once

#include "sensor_converter_func.h"
#include "generated_lookup_meta.h"
#include <rusefi/interpolation.h>

// [tag:m749_stock_temp_scale] The complete stock input chain is
// (4096/6212) * (4096/1636) * (1023/2560) * (6221/4096).
// Its result is X ~= 1.0019385 * ADC10, not 1.5188 * ADC10.
constexpr float M749_STOCK_ADC_CHAIN_SCALE = 6364083.0f / 6351770.0f;
constexpr float M749_STOCK_SHORT_RATIO = M749_STOCK_ADC_CHAIN_SCALE * 0.05f / 3.3f;

template<int TSize>
class StockRatioTempFunc final : public SensorConverter {
public:
	StockRatioTempFunc(const float (&ratioBins)[TSize],
	                   const float (&tempValues)[TSize],
	                   float shortRatio = M749_STOCK_SHORT_RATIO)
		: m_bins(ratioBins), m_values(tempValues), m_shortRatio(shortRatio) {}

	SensorResult convert(float ratio) const override {
		if (ratio < m_shortRatio) {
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
	const float m_shortRatio;
};

void setDefaultCltIatStockTables();
