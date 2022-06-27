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
#include <ranges>
#include <array>
#include <algorithm>

#include <ufsel/itertools.hpp>

namespace ufsel::itertools::tests {

	constexpr bool test_wrapping_works() {
		std::array<int, 6> source {4, 5, 0, 1, 2, 3};
		std::array<int, 6> dest{{0}};

		auto iter = iterate_with_wraparound(source, source.begin() + 2);
		for (int & d : dest) {
			d = *iter;
			++iter;
		}

		return std::ranges::equal(std::views::iota(0, 6), dest);
	}

	static_assert(test_wrapping_works());

	constexpr bool test_enumerate_gives_values() {
		std::array<int, 4> array{ 3,3,3,3 };

		int result = 0;
		for (auto [index, val] : itertools::enumerate(array))
			result += index * val;

		return result == 3 * (0 + 1 + 2 + 3);
	}

	constexpr bool enumerate_gives_values_in_correct_order() {
		std::array array { 123,654,987987,6542 };

		auto array_iter = array.begin();
		auto iota_iter = std::views::iota(std::size_t{0}).begin();
		for (auto [index, val] : enumerate(array)) {
			if (*iota_iter != index || *array_iter != val)
				return false;
			++array_iter;
			++iota_iter;
		}
		return array_iter == array.end() && *iota_iter == array.size();
	}

	constexpr bool enumerate_allows_mutation() {
		std::array<int, 4> array{ 15687486,867,68461,67484 };

		for (auto [index, val] : itertools::enumerate(array))
			val = index;
		using ret_type = decltype(*itertools::enumerate(array).begin());

		static_assert(std::same_as<std::tuple<std::size_t, int&>, decltype(*itertools::enumerate(array).begin())>);

		auto const iterable = itertools::enumerate(array);
		auto const pair_is_same = [](std::tuple<std::size_t, int&> const pair) { auto const [first, second] = pair; return static_cast<int>(first) == second; };
		return std::ranges::all_of(iterable, pair_is_same);
	}

	constexpr bool zip_gives_values() {
		std::array<int, 4> a{2,2,2,2};
		std::array<int, 4> b{4,4,4,4};

		int result = 0;
		for (auto [elem_a, elem_b] : itertools::zip(a, b))
			result += elem_a * elem_b;

		return result == 4 * (4 * 2);
	}

	constexpr bool zip_allows_mutation() {
		std::array<int, 4> a{2,2,2,2};
		std::array<int, 4> b{4,4,4,4};

		for (auto [elem_a, elem_b] : itertools::zip(a, b)) {
			++elem_a;
			--elem_b;
		}

		auto const iterable = itertools::zip(b, a);
		return std::ranges::all_of(iterable,
				[](auto const& tuple) { auto const [first, second] = tuple;  return first == second  && first == 3; });
	}

	constexpr bool test_zip_uses_references() {
		std::array<int, 4> arr {0,1,1,2};

		{
			auto iterable = itertools::zip(arr);
			auto begin = iterable.begin();
			auto end [[maybe_unused]] = iterable.end();

			static_assert(std::same_as<std::tuple<int&>, decltype(begin)::value_type>);
			static_assert(std::same_as<std::tuple<int&>, decltype(*begin)>);
		}
		{
			auto iterable = itertools::zip(arr, arr, arr);
			auto begin = iterable.begin();
			auto end [[maybe_unused]] = iterable.end();

			static_assert(std::same_as<std::tuple<int&, int&, int&>, decltype(begin)::value_type>);
			static_assert(std::same_as<std::tuple<int&, int&, int&>, decltype(*begin)>);
		}
		{
			auto iterable = itertools::zip(std::views::iota(15), arr, std::views::iota(15));
			auto begin = iterable.begin();
			auto end [[maybe_unused]] = iterable.end();

			static_assert(std::same_as<std::tuple<int, int&, int>, decltype(begin)::value_type>);
			static_assert(std::same_as<std::tuple<int, int&, int>, decltype(*begin)>);
		}
		return true;
	}

	constexpr bool zip_handles_different_lengths() {
		char str[] = "hello, this is a very long stringggggggggggggggggggggggggggggggggggggggggggg";
		std::array vec {0,1,2,3,5,4,8,6,8};

		auto iterable = itertools::zip(str, vec);
		static_assert(std::same_as<std::tuple<char &, int &>, decltype(*iterable.begin())>);

		std::size_t length = 0;
		for (auto && _ [[maybe_unused]] : iterable)
			++length;

		return length == std::min(std::size(str), vec.size());
	}


	static_assert(test_zip_uses_references());
	static_assert(zip_handles_different_lengths());
	static_assert(zip_gives_values());
	static_assert(zip_allows_mutation());

	static_assert(test_enumerate_gives_values());
	static_assert(enumerate_gives_values_in_correct_order());
	static_assert(enumerate_allows_mutation());

	constexpr bool chain_gives_values() {
		int arr[] = {0,1,2,3,4,5,6,7};
		auto iota = std::views::iota(8,14);
		std::array big_array{0,0,0,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30};
		auto counted = std::views::counted(big_array.begin() + 3, 6);
		std::array arr2{20,21,22,23,24,25};

		auto index_iter = std::views::iota(0).begin();

		for (int elem : itertools::chain(arr, iota, counted, arr2)) {
			if (elem != *index_iter)
				return false;
			++index_iter;
		}
		return true;
	}

	constexpr bool chain_useable_by_standard_algorithms() {

		int arr[] = {0,1,2,3,4,5,6,7};
		auto iota = std::views::iota(8,14);
		std::array big_array{0,0,0,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30};
		auto counted = std::views::counted(big_array.begin() + 3, 6);
		std::array arr2{20,21,22,23,24,25};

		auto chained = itertools::chain(arr, iota, counted, arr2);
		bool all_non_neg = std::ranges::all_of(chained, [](int elem) { return elem >= 0;});

		auto const all_nums = std::views::iota(0,26);
		int const expected = std::reduce(all_nums.begin(), all_nums.end());

		// Cannot use reduce or similar, since they do not support iterator+sentinel pairs.
		// Cannot use std::views::common, because it cannot be used in constant expression
		int sum = 0;
		for (int i : chained)
			sum += i;

		return expected == sum && all_non_neg;
	}

	constexpr bool chain_uses_values() {
		std::array a {0,1,2,3}, b{0,1,2,3};

		auto iterable = itertools::chain(a, b);
		auto begin = iterable.begin();
		static_assert(std::same_as<int, decltype(*begin)>);

		return true;
	}

	constexpr bool chain_uses_references() {
		std::array a {0,1,2,3}, b{0,1,2,3};

		auto iterable = itertools::chain_ref(a, b);
		auto begin = iterable.begin();
		static_assert(std::same_as<int&, decltype(*begin)>);

		return true;
	}

	// Verify that the library is able to distinguish between ranges that support references and the others.
	static_assert(impl::can_form_chain_while_preserving_references<std::array<int, 10>>);
	static_assert(impl::can_form_chain_while_preserving_references<std::vector<int>>);
	static_assert(impl::can_form_chain_while_preserving_references<std::string>);
	static_assert(impl::can_form_chain_while_preserving_references<int [15]>);

	// Test on some range that does not support references, e.g. a generator like iota_view.
	// For iota_view<int, int>, the range_reference_t is int. All concepts handle this case gracefully.
	static_assert(!std::is_lvalue_reference_v<std::ranges::range_reference_t<std::ranges::iota_view<int, int>>>);
	static_assert(std::same_as<int, std::ranges::range_reference_t<std::ranges::iota_view<int, int>>>);
	static_assert(!itertools::impl::ranges_use_reference<std::ranges::iota_view<int, int>>);
	// As soon as some generator is present, it has "poisoned" the whole set of ranges.
	static_assert(!impl::can_form_chain_while_preserving_references<std::ranges::iota_view<int, int>>);
	static_assert(!impl::can_form_chain_while_preserving_references<std::array<int, 10>, std::ranges::iota_view<int, int>>);
	static_assert(!impl::can_form_chain_while_preserving_references<std::array<int, 10>, std::vector<int>, std::string, std::ranges::iota_view<int, int>>);

	constexpr bool flatten_gives_correct_types() {
		std::array<int, 2> vec {4,1};
		std::array<int, 15> arr{3,1,2,3,4,5,6,7,8,9,10,11,12,13,14};
		char str [] = "mjuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuuu";

		auto zip1 = itertools::zip(vec, arr);
		auto zip2 = itertools::zip(zip1, str);

		auto enumerated = itertools::enumerate(zip2);

		auto flattened = itertools::flatten_ranges(enumerated);
		auto begin = flattened.begin();
		auto end = flattened.end();

		auto [index, v, a, s] = *begin;
		static_assert(std::same_as<std::size_t, decltype(index)>);
		static_assert(std::same_as<int&, decltype(a)>);
		static_assert(std::same_as<int&, decltype(v)>);
		static_assert(std::same_as<char&, decltype(s)>);

		return index == 0 && v == 4 && a == 3 && s == 'm';
	}

	constexpr bool flatten_preserves_references() {
		int int_array[] = { 0, 1, 2, 3, 4 };
		char char_array[] = "abcde";

		for (auto [index, i, c] : itertools::flatten_ranges(itertools::enumerate(itertools::zip(int_array, char_array)))) {
			if (index != i)
				return false;
			i = c;
			++c;
		}
		return int_array[0] == 'a' && int_array[1] == 'b' && int_array[2] == 'c' && int_array[3] == 'd' && int_array[4] == 'e';
	}

	static_assert(chain_gives_values());
	static_assert(chain_useable_by_standard_algorithms());
	static_assert(chain_uses_values());
	static_assert(chain_uses_references());
	static_assert(flatten_gives_correct_types());
	static_assert(flatten_preserves_references());


} //end namespace ufsel::bit::tests
