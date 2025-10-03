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
 * This header file contains tests for type traits functionality of UFSEL library
 */

#include <ufsel/traits.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace ufsel::traits::tests {

	using vec = std::vector<int>;
	static_assert(is_specialization_of<vec, std::vector>::value);
	static_assert(!is_specialization_of<vec, std::basic_string>::value);

	// Test that traits::is_integer_sequence works properly...
	// That it recognizes valid specializations of std::integer_sequence
	static_assert(is_integer_sequence_v<std::make_integer_sequence<int, 13>>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<short, 17>>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<int, 1300>>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<std::uint64_t, 1300000>>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<char, 103>>);
	static_assert(is_integer_sequence_v<std::make_index_sequence<13>>);
	static_assert(is_integer_sequence_v<std::make_index_sequence<0>>);

	// qualified by any combination of cv and references
	static_assert(is_integer_sequence_v<const std::make_integer_sequence<int, 13>>);
	static_assert(is_integer_sequence_v<const std::make_integer_sequence<short, 17>>);
	static_assert(is_integer_sequence_v<const std::make_integer_sequence<int, 1300>>);
	static_assert(is_integer_sequence_v<const std::make_integer_sequence<std::uint64_t, 1300000>>);
	static_assert(is_integer_sequence_v<const std::make_integer_sequence<char, 103>>);
	static_assert(is_integer_sequence_v<const std::make_index_sequence<13>>);
	static_assert(is_integer_sequence_v<const std::make_index_sequence<0>>);

	static_assert(is_integer_sequence_v<volatile std::make_integer_sequence<int, 13>>);
	static_assert(is_integer_sequence_v<volatile std::make_integer_sequence<short, 17>>);
	static_assert(is_integer_sequence_v<volatile std::make_integer_sequence<int, 1300>>);
	static_assert(is_integer_sequence_v<volatile std::make_integer_sequence<std::uint64_t, 1300000>>);
	static_assert(is_integer_sequence_v<volatile std::make_integer_sequence<char, 103>>);
	static_assert(is_integer_sequence_v<volatile std::make_index_sequence<13>>);
	static_assert(is_integer_sequence_v<volatile std::make_index_sequence<0>>);

	static_assert(is_integer_sequence_v<const volatile std::make_integer_sequence<int, 13>>);
	static_assert(is_integer_sequence_v<const volatile std::make_integer_sequence<short, 17>>);
	static_assert(is_integer_sequence_v<const volatile std::make_integer_sequence<int, 1300>>);
	static_assert(is_integer_sequence_v<const volatile std::make_integer_sequence<std::uint64_t, 1300000>>);
	static_assert(is_integer_sequence_v<const volatile std::make_integer_sequence<char, 103>>);
	static_assert(is_integer_sequence_v<const volatile std::make_index_sequence<13>>);
	static_assert(is_integer_sequence_v<const volatile std::make_index_sequence<0>>);


	static_assert(is_integer_sequence_v<std::make_integer_sequence<int,   13>&&>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<short, 17>&&>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<int, 1300>&&>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<std::uint64_t, 1300000>&&>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<char, 103>&&>);
	static_assert(is_integer_sequence_v<std::make_index_sequence<13>&&>);
	static_assert(is_integer_sequence_v<std::make_index_sequence<0>&&>);


	static_assert(is_integer_sequence_v<std::make_integer_sequence<int, 13>&&>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<short, 17>&&>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<int, 1300>&&>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<std::uint64_t, 1300000>&&>);
	static_assert(is_integer_sequence_v<std::make_integer_sequence<char, 103>&&>);
	static_assert(is_integer_sequence_v<std::make_index_sequence<13>&&>);
	static_assert(is_integer_sequence_v<std::make_index_sequence<0>&&>);

	// and that it rejects other types, including user defined type derived from std::integer_sequence
	static_assert(not is_integer_sequence_v<int>);
	static_assert(not is_integer_sequence_v<std::size_t>);
	static_assert(not is_integer_sequence_v<std::array<int, 13>>);

	struct A : std::index_sequence<13> {};
	static_assert(not is_integer_sequence_v<A>);

	// Test traits::integer_sequence_size
	template<typename T>
	concept contains_value = requires { T::value; };

	// That it actually contains the constexpr static member 'value' only when it should
	static_assert(contains_value<integer_sequence_size<std::make_index_sequence<13>>>);
	static_assert(contains_value<integer_sequence_size<std::make_index_sequence<0>>>);
	static_assert(contains_value<integer_sequence_size<std::make_index_sequence<150>>>);
	static_assert(not contains_value<std::vector<int>>);
	static_assert(not contains_value<int>);
	static_assert(not contains_value<std::void_t<std::make_index_sequence<13>>>);

	// That it deduces correct values for sequence size.
	static_assert(integer_sequence_size_v<std::make_index_sequence<13>> == 13);
	static_assert(integer_sequence_size_v<std::make_index_sequence<0>> == 0);
	static_assert(integer_sequence_size_v<std::make_index_sequence<150>> == 150);

	// Test traits::can_use_index_sequence and traits::index_sequence_for_tuple
	template<typename T>
	concept has_type = requires {typename T::type; };

	static_assert(has_type<index_sequence_for_tuple<std::tuple<int, char, void*>>>);
	static_assert(has_type<index_sequence_for_tuple<const std::tuple<int, std::vector<std::tuple<>>>&>>);

	// That it deduces the correct tuple size
	static_assert(integer_sequence_size_v<index_sequence_for_tuple_t<std::tuple<int, char, void*>>> == 3);
	static_assert(integer_sequence_size_v<index_sequence_for_tuple_t<const std::tuple<int, std::vector<std::tuple<>>>&>> == 2);

	// Test variadic_list_head_type_t
	static_assert(std::same_as<variadic_list_head_type_t<int, double, double, char, void*>, int>);
	static_assert(std::same_as<variadic_list_head_type_t<float, double, double, char, void*>, float>);

} //end namespace ufsel::traits::tests
