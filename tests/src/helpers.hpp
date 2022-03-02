#pragma once

/*
 * eForce UFSEL - Utility FSE Library
 *
 * Written by Vojtech Michal
 *
 * Copyright (c) 2020 eForce FEE Prague Formula
 *
 * =====================================================
 *
 * This header file contains tests for bit operations functionality of UFSEL library
 */

#include <numeric>
#include <functional>
#include <array>
#include <algorithm>

#include <ufsel/bit.hpp>

namespace ufsel {

	namespace impl {
		template<std::integral Int, Int i>
		struct print_compile_time_int { };
	}

#define PRINT_COMPILE_TIME_INT(integer) { ::ufsel::impl::print_compile_time_int<decltype(integer), integer> _; _.kill(); }



} // end namespace ufsel

