#pragma once

/*
 * eForce UFSEL - Utility FSE Library
 *
 * Written by Vojtech Michal
 *
 * Copyright (c) 2024 eForce FEE Prague Formula
 *
 * =====================================================
 *
 * This header contains various mathematical functionality
 */

#if !defined(UFSEL_MATH)
#error You must not include this file without including the Math cmake module.
#endif

/*
 * Library configuration
 *
 * If you don't provide any file via the UFSEL_CONFIGURATION_FILE macro, library falls back to default configuration.
 */
#if !defined(UFSEL_CONFIGURATION_FILE)
#pragma message "You did not supply configuration file to UFSEL. Using default configuration."

namespace ufsel::math {
	// ufsel::math requires no configuration
} // end namespace ufsel::math

#else
//This line includes your configuration file.
//It must contain namespace ::ufsel::math wrapping all functions, types and constants required by this library (listed above)
#include UFSEL_CONFIGURATION_FILE
#endif

#include <numbers>
#include <array>
#include <algorithm>

#include "units.hpp"

namespace ufsel::math {

	// Implements a linear interpolation of value f(x) at x that is located between two neighbouring
	// lookup table breakpoints a and b with associated values fa and fb, respectivelly.
	template<typename BreakpointT, typename ValueT>
	constexpr ValueT linear_interpolation(BreakpointT a, ValueT fa, BreakpointT x, BreakpointT b, ValueT fb) {
		return (fb - fa) * ((x - a) / (b - a));
	}

	// A simple first-order infinite-impulse-response (IIR) digital lowpass filter.
	// Once constructed, the update function shall be called regularly at the sampling frequency fs (the inverse
	// of the sampling period Ts). Note that the filter time constant tau is not 1 / fs but rather 1 / (2 * pi * fs)
	// Mind the difference between frequency and angular frequency.
	class lowpass_IIR_1st_order {
		float Ts_; // Sampling period [s]; the update function must be called at this interval
		float tau_; // Time constant [s] of the filter
		float alpha_; // Coefficient of the filter, alpha = Ts_ / tau, where tau = 1 / (fc * 2 * pi)
		float state_ = 0.0f; // Filtered output
		float last_input_ = 0.0f; // Last value the update function was called with

	public:
		// Constructor taking the sampling frequency and the cutoff frequency. The initial state may be omitted (default is 0)
		constexpr lowpass_IIR_1st_order(Frequency fs, Frequency fc, float initial_state = 0.0f)
			: Ts_(1.0f / fs.toHertz()), tau_(1.0f / (fc.toHertz() * 2 * std::numbers::pi_v<float>)), alpha_{Ts_ / tau_}, state_{initial_state} {}


		constexpr void update(float input) {
			state_ = (1.0f - alpha_) * state_ + alpha_ * input;
			last_input_ = input;
		}

		// Overrides the system state, useful e.g. to set initial conditions
		constexpr void set_state(float new_state) {
			state_ = new_state;
		}

		[[nodiscard]]
		constexpr float get_output() const { return state_; }
		[[nodiscard]]
		constexpr float get_last_input() const { return last_input_; }
	};

	// Implements a moving averga buffer with O(1) push and sum/average calculation complexity
	template<typename T, std::size_t N>
	class moving_average {
		static_assert(N > 0, "To calculate an average, at least one element must be included.");

		std::array<T, N> data_;
		std::size_t write_index_ = 0;
		T sum_ = T{};
	public:

		constexpr moving_average(T const initial_state = T{}) {
			fill_array(initial_state);
		}

		constexpr void fill_array(T const state) {
			std::ranges::fill(data_, state);
		}

		[[nodiscard]]
		constexpr T sum() const { return sum_; }

		constexpr void update(T const new_val) {
			sum_ = sum_ - data_[write_index_] + new_val;
			data_[write_index_] = new_val;
			if (++write_index_ == N)
				write_index_ = 0;
		}

		[[nodiscard]]
		constexpr T get_output() const {
			return sum() / N;
		}

	};

} // end namespace ufsel::math
