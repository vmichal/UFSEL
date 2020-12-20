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
 * This header file contains tests for itertools functionality of UFSEL library
 */

#include <numeric>
#include <functional>
#include <array>
#include <algorithm>

#include <ufsel/itertools.hpp>

namespace ufsel::itertools::tests {

	constexpr bool test1() {
		std::array<int, 4> array{ 3,3,3,3 };

		int result = 0;
		for (auto&& [index, val] : ufsel::itertools::enumerate(array))
			result += index * val;

		return result == 3 * (0 + 1 + 2 + 3);
	}

	constexpr bool test2() {
		std::array<int, 4> array{ 3,3,3,3 };
		auto const iterable = ufsel::itertools::enumerate(array);

		int const result = std::transform_reduce(iterable.begin(), iterable.end(), 0u,
			std::plus<>{}, [](auto const pair) { return pair.first * pair.second; });

		return result == 3 * (0 + 1 + 2 + 3);
	}

	constexpr bool test3() {
		return true;
	}

	constexpr bool test4() {
		return true;

	}

	constexpr bool test5() {
		return true;

	}

	constexpr bool test6() {
		return true;

	}

	static_assert(test1());
	static_assert(test2());
	static_assert(test3());
	static_assert(test4());
	static_assert(test5());
	static_assert(test6());

} //end namespace ufsel::bit::tests
