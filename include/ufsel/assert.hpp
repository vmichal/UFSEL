#pragma once

/*
 * eForce UFSEL - Utility FSE Library
 *
 * Written by Vojtech Michal
 *
 * Copyright (c) 2021 eForce FEE Prague Formula
 *
 * =====================================================
 *
 * This header defines a portable assertion mechanism for use within the rest of this library as well
 * as in other projects using the UFSEL library.
 */

#if !defined(UFSEL_ASSERT)
#error You must not include this file without including the Assert cmake module.
#endif


/*
 * Library configuration
 *
 * If you don't provide any file via the UFSEL_CONFIGURATION_FILE macro, library falls back to default configuration.
 */
#if !defined(UFSEL_CONFIGURATION_FILE)
#pragma message "You did not supply configuration file to UFSEL. Using default configuration."

namespace ufsel::assertion {
	constexpr bool enableAssert = true;
	constexpr bool breakInFailedAssert = false;

	// Exposition only: The expected function signature for "assertion failed" and "unreachable code reached" callbacks
	using assertionHandlerFun = void(*)(char const * const file, char const * const function, int line);

	[[noreturn]] inline void assertionFailedHandler(char const * const file, char const * const function, int line) {
		for (;;);
	}

	[[noreturn]] inline void unreachableCodeHandler(char const * const file, char const * const function, int line) {
		for (;;);
	}
}

#else
//This line includes your configuration file.
//It must contain namespace ::ufsel::assertion wrapping all functions, types and constants required by this library (listed above)
#include UFSEL_CONFIGURATION_FILE

#endif

namespace ufsel::assertion {

	inline void assert_fun(const bool condition, const char *const file, const char *const func, int line) {
		if constexpr (enableAssert) {
			if (!condition) {
				if constexpr (breakInFailedAssert)
					__asm("BKPT");
				assertionFailedHandler(file, func, line);
			}
		}
	}


	[[noreturn]]
	inline void assert_unreachable_fun(const char *const file, const char *const func, int line) {
		if constexpr (enableAssert) {
			if constexpr (breakInFailedAssert)
				__asm("BKPT");
			unreachableCodeHandler(file, func, line);
		}
	}
}

#define UFSEL_ASSERT_INTERNAL(cond) ufsel::assertion::assert_fun(cond, __FILE__, __func__, __LINE__)

//Bring assert to the global namespace if the user asked us to.
#if defined UFSEL_USING_ASSERT
	#define assert_unreachable() ufsel::assertion::assert_unreachable_fun(__FILE__, __func__, __LINE__)
	#define assert(cond) ufsel::assertion::assert_fun(cond, __FILE__, __func__, __LINE__)
#elif defined UFSEL_USING_CHEAP_ASSERT
	// A cheaper alternative that does not use path and function name (significantly reduces memory footprint
	// when additional information is not required (e.g. for units w/o stdout such as BL).
	#define assert_unreachable() ufsel::assertion::assert_unreachable_fun("", "", __LINE__)
	#define assert(cond) ufsel::assertion::assert_fun(cond, "", "", __LINE__)
#endif


