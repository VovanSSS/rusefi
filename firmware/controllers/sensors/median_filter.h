/**
 * @file    median_filter.h
 * @brief   Fixed-size median filter (ring buffer).
 *
 * Returns the median of the last N samples, which fully rejects a single-sample
 * outlier with no phase shift (for odd N). For even N the two middle values are
 * averaged, matching the stock M74.9 ETB position-consensus filtering.
 */

#pragma once

#include <cstddef>

template <size_t N>
class MedianFilter {
public:
	// Clear the buffer; the next N samples refill it.
	void reset() {
		m_count = 0;
		m_next = 0;
	}

	// Push one sample into the ring buffer.
	void add(float value) {
		m_buf[m_next] = value;
		m_next = (m_next + 1) % N;
		if (m_count < N) {
			m_count++;
		}
	}

	// Median of the buffered samples (0 while the buffer is still empty).
	float get() const {
		if (m_count == 0) {
			return 0;
		}

		float sorted[N];
		for (size_t i = 0; i < m_count; i++) {
			sorted[i] = m_buf[i];
		}

		// Insertion sort: N is tiny in practice (5), so O(N^2) is fine and keeps
		// this header free of <algorithm>.
		for (size_t i = 1; i < m_count; i++) {
			const float v = sorted[i];
			size_t j = i;
			while (j > 0 && sorted[j - 1] > v) {
				sorted[j] = sorted[j - 1];
				j--;
			}
			sorted[j] = v;
		}

		const size_t mid = m_count / 2;
		if (m_count % 2 == 1) {
			return sorted[mid];
		}

		// Even length: average the two middle values.
		return 0.5f * (sorted[mid - 1] + sorted[mid]);
	}

private:
	float m_buf[N] = {};
	size_t m_count = 0;
	size_t m_next = 0;
};
