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
 * This header contains various simple logic blocks such as deglitch filter or threshold comparator
 */

#if !defined(UFSEL_LOGIC)
#error You must not include this file without including the Logic cmake module.
#endif

/*
 * Library configuration
 *
 * If you don't provide any file via the UFSEL_CONFIGURATION_FILE macro, library falls back to default configuration.
 */
#if !defined(UFSEL_CONFIGURATION_FILE)
#pragma message "You did not supply configuration file to UFSEL. Using default configuration."

namespace ufsel::logic {
	// ufsel::math requires no configuration
} // end namespace ufsel::math

#else
//This line includes your configuration file.
//It must contain namespace ::ufsel::logic wrapping all functions, types and constants required by this library (listed above)
#include UFSEL_CONFIGURATION_FILE
#endif

#include <numbers>
#include <utility>
#include <optional>

#include "units.hpp"
#include "time.hpp"

namespace ufsel::logic {

	// Identifies a transition of logic value between low and high states (or vice versa)
	enum class edge {
		none, // no edge occured, value constant
		rising, // transition false -> true (0 -> 1)
		falling // transition true -> false (1 -> 0)
	};

	class error_latchable {
		bool error_latched_ = false, error_persists_ = false;
	public:

		void latch_error() {
			error_latched_ = true;
			error_persists_ = true;
		}

		void set_clearable() {
			error_persists_ = false;
		}

		bool clear_latched_error() {
			bool const can_clear = can_be_cleared();
			if (can_clear)
				error_latched_ = false;
			return can_clear;
		}
		[[nodiscard]]
		bool error_latched() const { return error_latched_; }
		[[nodiscard]]
		bool can_be_cleared() const { return !error_persists_; }
	};

	class edge_detector {

		bool value_;
		edge edge_ = edge::none;

	public:

		explicit edge_detector(bool initial_value) : value_{initial_value} {}
		[[nodiscard]]
		edge consume_edge() { return std::exchange(edge_, edge::none); }

		[[nodiscard]]
		bool consume_edge_if(edge e) {
			bool const match = edge_ == e;
			if (match)
				edge_ = edge::none;
			return match;
		}

		void update(bool new_value) {
			if (new_value != value_) {
				value_ = new_value;
				edge_ = value_ ? edge::rising : edge::falling;
			}
		}

		[[nodiscard]]
		edge update_and_consume_edge(bool new_value) {
			update(new_value);
			return consume_edge();
		}

		[[nodiscard]]
		bool get_value() const { return value_; }
		[[nodiscard]]
		constexpr operator bool() const { return get_value(); }

	};

	// Wraps a deglitch (debouncing) algorithm for two-state boolean values. The filter must be periodically
	// updated with the new value. The filtered output follows the raw input in delayed manner specified by deglitch_delays
	// that are separate for the rising (false to true) and falling (true to false) transition.
	struct deglitch_filter : public error_latchable {

	private:
		bool filtered_value_, current_value_;
		ufsel::time::SysTickTimer last_change_;
		Duration deglitch_delay_rising_, deglitch_delay_falling_;
		edge filtered_edge_ = edge::none;
		bool is_stable_ = false;

	public:
		// When only one deglitch delay is given, it is used for both rising and falling transitions
		deglitch_filter(bool initial_value, Duration deglitch_delay_rising, std::optional<Duration> deglitch_delay_falling = std::nullopt)
				: filtered_value_{initial_value}, current_value_{initial_value}, deglitch_delay_rising_{deglitch_delay_rising}, deglitch_delay_falling_{deglitch_delay_falling.value_or(deglitch_delay_rising)} {}

	private:
		[[nodiscard]]
		bool is_stable() const { return is_stable_; }

	public:
		[[nodiscard]]
		edge consume_edge() { return std::exchange(filtered_edge_, edge::none); }

		[[nodiscard]]
		bool consume_edge_if(edge e) {
			bool const match = filtered_edge_ == e;
			if (match)
				filtered_edge_ = edge::none;
			return match;
		}

		void update(bool new_value) {
			if (new_value != current_value_) {
				current_value_ = new_value;
				last_change_.Restart();
				is_stable_ = false;
			}
			if (current_value_ == filtered_value_)
				return; // Value is stable

			Duration const deglitch_delay = filtered_value_ ? deglitch_delay_falling_ : deglitch_delay_rising_;
			if (!last_change_.TimeElapsed(deglitch_delay))
				return; // Not enough time elapsed for stabilization

			// enough time elapsed and there was some edge
			filtered_edge_ = current_value_ ? edge::rising : edge::falling;
			filtered_value_ = current_value_;
		}

		[[nodiscard]]
		edge update_and_consume_edge(bool new_value) {
			update(new_value);
			return consume_edge();
		}

		[[nodiscard]]
		bool get_filtered_value() const { return filtered_value_; }
		[[nodiscard]]
		bool get_raw_value() const { return current_value_; }

		// Exposition of underlying members, primarily for CANEPP-style access to software parameters
		[[nodiscard]]
		Duration& deglitch_delay_rising() { return deglitch_delay_rising_; }
		[[nodiscard]]
		Duration& deglitch_delay_falling() { return deglitch_delay_falling_; }
	};

	template<typename T>
	class threshold_comparator : public error_latchable {
		deglitch_filter filter_;
		T rising_threshold_, falling_threshold_;

	public:
		threshold_comparator(T falling_threshold, T rising_threshold, Duration deglitch_delay_rising, std::optional<Duration> deglitch_delay_falling = std::nullopt)
				: filter_{false, deglitch_delay_rising, deglitch_delay_falling}, rising_threshold_{rising_threshold}, falling_threshold_{falling_threshold} {}

		void update(T const new_value) {
			bool const high_exceeded = filter_.get_filtered_value();
			bool const critical = new_value >= (high_exceeded ? falling_threshold_ : rising_threshold_);

			filter_.update(critical);
		}

		[[nodiscard]]
		edge consume_edge() {
			return filter_.consume_edge();
		}

		[[nodiscard]]
		edge update_and_consume_edge(T new_value) {
			update(new_value);
			return consume_edge();
		}

		[[nodiscard]]
		bool error_pending() const { return filter_.get_raw_value(); }

		[[nodiscard]]
		bool get_filtered_value() const { return filter_.get_filtered_value(); }

		// Exposition of underlying members, primarily for CANEPP-style access to software parameters
		T & rising_threshold() { return rising_threshold_; }
		T const & rising_threshold() const { return rising_threshold_; }
		T & falling_threshold() { return falling_threshold_; }
		T const & falling_threshold() const { return falling_threshold_; }
		[[nodiscard]]
		Duration& deglitch_delay_rising() { return filter_.deglitch_delay_rising(); }
		[[nodiscard]]
		Duration& deglitch_delay_falling() { return filter_.deglitch_delay_rising(); }
	};

} // end namespace ufsel::logic
