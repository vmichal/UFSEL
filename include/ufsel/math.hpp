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
	using readout_reference_t = std::uint32_t volatile&;
} // end namespace ufsel::math

#else
//This line includes your configuration file.
//It must contain namespace ::ufsel::math wrapping all functions, types and constants required by this library (listed above)
#include UFSEL_CONFIGURATION_FILE
#endif

#include <numbers>
#include <array>
#include <algorithm>
#include <concepts>
#include <functional>
#include <bit>

#include "units.hpp"

namespace ufsel::math {

	// Takes a numeric 'value' and rounds it up to the next multiple of 'alignment'
	template<std::size_t alignment>
	requires (std::has_single_bit(alignment))
	auto align_up(std::integral auto value) {
		return (value + alignment - 1) & ~(alignment - 1);
	}

	// Implements a linear interpolation of value f(x) at x that is located between two neighbouring
	// lookup table breakpoints a and b with associated values fa and fb, respectivelly.
	template<typename BreakpointT, typename ValueT>
	constexpr ValueT linear_interpolation(BreakpointT a, ValueT fa, BreakpointT x, BreakpointT b, ValueT fb) {
		return fa + (fb - fa) * ((x - a) / (b - a));
	}

	// Sign-extends the source value that is represented by a signed int of source_bit_count bits
	// to the full range of Tresult
	template<typename Tresult, std::size_t source_bit_count, typename Targ>
	constexpr Tresult sign_extend(Targ const arg) {
		Targ const clamped_to_range = arg & ((1 << source_bit_count) - 1);
		bool const is_negative = clamped_to_range & (1 << (source_bit_count - 1));
		//TODO need to provide static tests for this
		return is_negative ? (1 << source_bit_count) - static_cast<Tresult>(clamped_to_range) : clamped_to_range;
	}

	constexpr float tau_to_fc(float const tau) {
		//TODO currently can't use Duration and Frequency since they use ms and Hz internally
		// That would make a frequency corresponding e.g. to 8 s period completely useless
		return 1.0f / (tau * 2 * std::numbers::pi_v<float>);
	}

	constexpr float fc_to_tau(float const fc) {
		return tau_to_fc(fc); // Same mathematical expression (inverse relationship)
	}

	// A simple first-order infinite-impulse-response (IIR) digital lowpass filter.
	// Once constructed, the update function shall be called regularly at the sampling frequency fs (the inverse
	// of the sampling period Ts). Note that the filter time constant tau is not 1 / fs but rather 1 / (2 * pi * fs)
	// Mind the difference between frequency and angular frequency.
	template<typename T = float>
	class lowpass_IIR_1st_order {
		float Ts_; // Sampling period [s]; the update function must be called at this interval
		float tau_; // Time constant [s] of the filter
		float alpha_; // Coefficient of the filter, alpha = Ts_ / tau, where tau = 1 / (fc * 2 * pi)
		T state_ = T{}; // Filtered output
		T last_input_ = T{}; // Last value the update function was called with

	public:
		// Constructor taking the sampling frequency and the cutoff frequency. The initial state may be omitted (default is 0)
		constexpr lowpass_IIR_1st_order(Frequency fs, Frequency fc, T initial_state = T{})
			: Ts_(1.0f / fs.toHertz()), tau_(0), alpha_{0}, state_{initial_state} { set_fc(fc.toHertz()); }
		// Constructor taking the sampling frequency and the time constant (inverse of cutoff angular frequency). The initial state may be omitted (default is 0)
		constexpr lowpass_IIR_1st_order(Frequency fs, Duration tau, T initial_state = T{})
			: Ts_(1.0f / fs.toHertz()), tau_{0}, alpha_{0}, state_{initial_state} { set_tau(tau.toSeconds()); }


		constexpr void update(T input) {
			state_ = (1.0f - alpha_) * state_ + alpha_ * input;
			last_input_ = input;
		}

		// Overrides the system state, useful e.g. to set initial conditions
		constexpr void set_state(T new_state) {
			state_ = new_state;
		}

		[[nodiscard]]
		constexpr T get_output() const { return state_; }
		[[nodiscard]]
		constexpr T get_last_input() const { return last_input_; }

		// Getters for CANEPP-style modifications
		[[nodiscard]]
		constexpr float Ts() { return Ts_; }
		[[nodiscard]]
		constexpr float tau() { return tau_; }
		[[nodiscard]]
		constexpr float fc() { return tau_to_fc(tau_); }
		[[nodiscard]]
		constexpr float alpha() { return alpha_; }

		void set_fc(float const fc_Hz) {
			tau_ = fc_to_tau(fc_Hz);
			alpha_ = Ts_ / tau_;
		}

		void set_tau(float const tau_s) {
			tau_ = tau_s;
			alpha_ = Ts_ / tau_;
		}
	};

	// Combines a readout reference (typically to ADC reading) with a low pass filter
	class filtered_measurement {
		readout_reference_t readout_ref_;
		lowpass_IIR_1st_order<float> filter_;

	public:
		filtered_measurement(readout_reference_t readout_ref, Frequency fs, Frequency fc) : readout_ref_{readout_ref},
			filter_{fs, fc, 0.0f} {}

		[[nodiscard]]
		std::int16_t filtered_reading() const {return filter_.get_output(); }
		[[nodiscard]]
		std::int16_t unfiltered_reading() const {return readout_ref_; }

		void new_sample() {
			filter_.update(readout_ref_);
		}

		// For CANEPP-style parameterization
		ufsel::math::lowpass_IIR_1st_order<float> &filter() { return filter_; }
	};

	// Combines a readout reference (typically to ADC reading) with a low pass filter and a conversion function on top.
	// Includes a correction gain and offset intended for use with CANEPP common objects CANEPP_ADC_CALIB
	template<typename T>
	class converted_filtered_measurement : public filtered_measurement {
		using conv_fun_t = T (*)(std::int16_t);

		conv_fun_t conversion_;
	public: // Constants accessible via CANEPP
		float corr_gain_;
		T corr_offset_;
	public:
		converted_filtered_measurement(readout_reference_t readout_ref, Frequency fs, Frequency fc, conv_fun_t conversion, float correction_gain = 1.0f, T correction_offset = T{})
			:filtered_measurement{readout_ref, fs, fc}, conversion_{conversion}, corr_gain_{correction_gain}, corr_offset_{correction_offset} {}

		[[nodiscard]]
		auto filtered() const { return corr_offset_ + corr_gain_ * std::invoke(conversion_, filtered_reading()); }
		[[nodiscard]]
		auto unfiltered() const { return corr_offset_ + corr_gain_ * std::invoke(conversion_, unfiltered_reading()); }

		// For CANEPP access
		void set_conversion_function(conv_fun_t conv) {
			conversion_ = conv;
		}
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
