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
 * This header file contains tests for module ufsel::functional
 */

#include <ufsel/functional.hpp>

#include <tuple>
#include <utility>
#include <array>

namespace ufsel::functional::tests {

	using nested = std::tuple<int, int&, std::tuple<int&, char *, void const*>, int, std::pair<int, long>>;
	using flattened = std::tuple<int, int&, int&, char*, void const *, int, int, long>;
	static_assert(std::same_as<flattened, decltype(flatten(std::declval<nested>()))>);

	constexpr bool test_flatten_does_not_discard_types() {
		int int_for_ref = 0;
		std::pair<std::tuple<int, int&>, std::array<char,2>> obj = std::make_pair(std::tuple<int, int&>(10, int_for_ref), std::to_array({'a', 'd'}));

		auto [a, ref, arr1, arr2] = flatten(obj);

		++int_for_ref;
		if (a != 10 || ref != int_for_ref || arr1 != 'a' || arr2 != 'd')
			return false;

		static_assert(std::same_as<decltype(a), int>);
		static_assert(std::same_as<decltype(ref), int&>);
		static_assert(std::same_as<decltype(arr1), char>);
		static_assert(std::same_as<decltype(arr2), char>);
		return true;
	}

	static_assert(test_flatten_does_not_discard_types());

} //end namespace ufsel::bit::tests
