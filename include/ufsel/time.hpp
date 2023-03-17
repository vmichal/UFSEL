#pragma once

/*
 * eForce UFSEL - Utility FSE Library
 *
 * Written by Vojtech Michal
 *
 * Copyright (c) 2022 eForce FEE Prague Formula
 *
 * =====================================================
 *
 * This header contains time keeping machinery for the firmware
 */

#if !defined(UFSEL_TIME)
#error You must not include this file without including the Time cmake module.
#endif

/*
 * Library configuration
 *
 * If you don't provide any file via the UFSEL_CONFIGURATION_FILE macro, library falls back to default configuration.
 */
#if !defined(UFSEL_CONFIGURATION_FILE)
#pragma message "You did not supply configuration file to UFSEL. Using default configuration."

namespace ufsel::time {
	//Initial value of the SystemTicks variable which stores value for Timestamp:now()
	constexpr std::uint32_t systemStartTick = 0xcafe'babe;
}

#else
//This line includes your configuration file.
//It must contain namespace ::ufsel::assertion wrapping all functions, types and constants required by this library (listed above)
#include UFSEL_CONFIGURATION_FILE
#endif


#include "units.hpp"
#include <compare>

namespace ufsel::time {

	// Identifies a unique point in time with millisecond resolution. Compatible with ufsel::units::Duration
	struct Timestamp {

		constexpr explicit Timestamp(std::uint32_t tick) : tick(tick) {}

		[[nodiscard]]
		bool TimeElapsed(Duration const duration) const {
			return TimeElapsed() > duration;
		}
		[[nodiscard]]
		Duration TimeElapsed() const {
			return Timestamp::Now() - *this;
		}

		[[nodiscard]]
		static Timestamp Now();

		[[nodiscard]]
		constexpr Duration operator-(Timestamp other) const {
			return Duration{tick - other.tick};
		}

		friend constexpr std::strong_ordering operator<=>(Timestamp a, Timestamp b) = default;
		friend constexpr bool operator==(Timestamp a, Timestamp b) = default;
	private:
		std::uint32_t tick;
	};

	// Timestamp wrapper capable of restarting
	class SysTickTimer {
	public:

		SysTickTimer() : startTime{ Timestamp::Now() } {}

		void Restart() {
			startTime = Timestamp::Now();
		}

		[[nodiscard]]
		Duration GetTimeElapsed() const {
			return startTime.TimeElapsed();
		}

		[[nodiscard]]
		bool TimeElapsed(Duration const interval) const {
			return startTime.TimeElapsed(interval);
		}

		bool RestartIfTimeElapsed(Duration const interval) {
			if (TimeElapsed(interval)) {
				this->Restart();
				return true;
			}
			else {
				return false;
			}
		}

	private:
		Timestamp startTime;
	};

	constexpr Timestamp systemStartupTime{systemStartTick};

	inline void BlockingDelay(Duration const time) {
		Timestamp const start = Timestamp::Now();
		while (Timestamp::Now() - start < time);
	}
}

#ifdef UFSEL_USING_TIME
using namespace ufsel::time;
#endif
