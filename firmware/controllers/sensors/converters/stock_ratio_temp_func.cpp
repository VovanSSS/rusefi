#include "pch.h"

#include "stock_ratio_temp_func.h"

void setDefaultCltIatStockTables() {
	// CLT (ДТОЖ), stock calibration id 0x12A. bins = X/1023, values = °C.
	const float cltRatio[CLT_STOCK_TABLE_SIZE] = {
		0.041056f, 0.056696f, 0.072336f, 0.103617f, 0.134897f, 0.166178f, 0.228739f,
		0.291300f, 0.416422f, 0.541544f, 0.666667f, 0.791789f, 0.854350f, 0.916911f,
		0.948192f, 0.963832f, 0.979472f
	};
	const float cltDegC[CLT_STOCK_TABLE_SIZE] = {
		123.68f, 107.85f, 100.38f, 87.98f, 79.23f, 72.08f, 60.69f, 52.27f, 38.37f,
		27.35f, 15.21f, 2.80f, -5.88f, -17.13f, -26.70f, -31.17f, -41.52f
	};

	// IAT (ДТВ), stock calibration id 0x106.
	const float iatRatio[IAT_STOCK_TABLE_SIZE] = {
		0.043011f, 0.074291f, 0.105572f, 0.136852f, 0.168133f, 0.199413f, 0.230694f,
		0.293255f, 0.355816f, 0.480938f, 0.606061f, 0.731183f, 0.793744f, 0.856305f,
		0.887585f, 0.918866f, 0.950146f
	};
	const float iatDegC[IAT_STOCK_TABLE_SIZE] = {
		121.38f, 101.61f, 86.80f, 77.98f, 69.97f, 62.52f, 57.09f, 47.14f, 38.67f,
		25.30f, 11.59f, -1.29f, -8.77f, -17.83f, -24.63f, -31.05f, -41.44f
	};

	copyArray(engineConfiguration->cltStockRatioBins,  cltRatio);
	copyArray(engineConfiguration->cltStockTempValues, cltDegC);
	copyArray(engineConfiguration->iatStockRatioBins,  iatRatio);
	copyArray(engineConfiguration->iatStockTempValues, iatDegC);
}
