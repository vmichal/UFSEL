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
 * This header file wraps various useful utility functions and types.
 */

#if !defined(UFSEL_TRAITS)
#error You must not include this file without including the Utility cmake module.
#endif

#include <type_traits>
#include <utility>
#include <tuple>

namespace ufsel::traits {

	namespace detail {
		template<typename T>
		struct is_integer_sequence : std::false_type {};
		template<typename T, T ... ints>
		struct is_integer_sequence<std::integer_sequence<T, ints...>> : std::true_type {};
	}

	// Detects, whether the single template argument is specialization of std::integer_sequence
	template<typename T>
	struct is_integer_sequence : detail::is_integer_sequence<std::remove_cvref_t<T>> {};
	template<typename T>
	constexpr bool is_integer_sequence_v = is_integer_sequence<T>::value;

	namespace detail {
		template<typename T>
		struct integer_sequence_size {};
		template<typename T, T ... ints>
		struct integer_sequence_size<std::integer_sequence<T, ints...>> : std::integral_constant<std::size_t, sizeof...(ints)> {};
	}

	// Deduces size of std::integer_sequence given as the first argument. If T is not std::integer_sequence,
	// no public field named value is defined.
	template<typename T>
	struct integer_sequence_size : detail::integer_sequence_size<std::remove_cvref_t<T>> {};
	template<typename T>
	constexpr std::size_t integer_sequence_size_v = integer_sequence_size<T>::value;

	// Satisfied iff the TupleT can be indexed using Sequence
	// That is, Sequence is some form of std::integer_sequence and they have the same size.
	template<typename TupleT, typename Sequence>
	concept can_use_index_sequence = is_integer_sequence_v<Sequence> && std::tuple_size_v<std::remove_cvref_t<TupleT>> == integer_sequence_size_v<Sequence>;

	namespace detail {
		template<typename TupleT>
		struct index_sequence_for_tuple { };
		template<typename ... Args>
		struct index_sequence_for_tuple<std::tuple<Args...>> { using type = std::index_sequence_for<Args...>; };
	}

	// Contains member typedef type equal to std::index_sequence<std::tuple_size_v<TupleT>>, iff TupleT is std::tuple.
	template<typename TupleT>
	struct index_sequence_for_tuple : detail::index_sequence_for_tuple<std::remove_cvref_t<TupleT>> {};
	template<typename T>
	using index_sequence_for_tuple_t = typename index_sequence_for_tuple<T>::type;

	template<typename T>
	concept has_tuple_size = requires { std::tuple_size<std::remove_cvref_t<T>>::value; };

	namespace detail {
		template<typename T, T value, T ... list>
		struct is_in_variadic_list : std::false_type { };

		template<typename T, T value, T head, T ... rest>
		struct is_in_variadic_list<T, value, head, rest...>
				: std::conditional_t<
						value == head,
						std::true_type,
						is_in_variadic_list<T, value, rest...>>
				{ };

	}

	// Returns true iff `value` is found in the `list`
	template<typename T, T value, T ... list>
	constexpr bool is_in_variadic_list() {
		//TODO add tests
		return detail::is_in_variadic_list<T, value, list...>::value;
	}

	// Returns the type of first element of variadic pack
	template<typename ... Args>
	// Fallback when the pack is empty
	struct variadic_list_head_type {};
	template<typename Head, typename ... Args>
	// Extracts the first type from variadic pack
	struct variadic_list_head_type<Head, Args...> : std::type_identity<Head> {};

	template<typename ... Args>
	using variadic_list_head_type_t = typename variadic_list_head_type<Args...>::type;

} // end namespace ufsel::traits
