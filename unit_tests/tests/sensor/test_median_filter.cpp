/**
 * @file test_median_filter.cpp
 *
 * Unit tests for MedianFilter<N> (firmware/controllers/sensors/median_filter.h).
 */

#include "pch.h"

#include "median_filter.h"

// A single-sample outlier must be fully rejected (median of 5) with no phase shift:
// after five stable samples the output is the consensus, and the outlier does not
// move it at all.
TEST(MedianFilter, RejectsSingleOutlier) {
	MedianFilter<5> filter;

	for (int i = 0; i < 5; i++) {
		filter.add(10.0f);
	}
	EXPECT_FLOAT_EQ(10.0f, filter.get());

	filter.add(1000.0f);   // outlier
	EXPECT_FLOAT_EQ(10.0f, filter.get());

	filter.add(10.0f);
	filter.add(10.0f);
	EXPECT_FLOAT_EQ(10.0f, filter.get());
}

// The filter builds up to N samples before it can report the median: partial windows
// use whatever is buffered so far (odd -> middle, even -> mean of the two middle).
TEST(MedianFilter, PartialWindows) {
	MedianFilter<5> filter;

	EXPECT_FLOAT_EQ(0.0f, filter.get());   // empty

	filter.add(3.0f);
	EXPECT_FLOAT_EQ(3.0f, filter.get());

	filter.add(7.0f);
	EXPECT_FLOAT_EQ(5.0f, filter.get());   // even: (3+7)/2
}

// Even N returns the mean of the two middle values.
TEST(MedianFilter, EvenWindowAveragesMiddleTwo) {
	MedianFilter<4> filter;

	filter.add(1.0f);
	filter.add(2.0f);
	filter.add(10.0f);
	filter.add(20.0f);
	// sorted = [1, 2, 10, 20], middle two = (2 + 10) / 2 = 6.
	EXPECT_FLOAT_EQ(6.0f, filter.get());
}

// reset() clears the history so the next sample starts a fresh window.
TEST(MedianFilter, ResetClearsHistory) {
	MedianFilter<5> filter;

	for (int i = 0; i < 5; i++) {
		filter.add(10.0f);
	}
	EXPECT_FLOAT_EQ(10.0f, filter.get());

	filter.reset();
	EXPECT_FLOAT_EQ(0.0f, filter.get());

	filter.add(42.0f);
	EXPECT_FLOAT_EQ(42.0f, filter.get());
}
