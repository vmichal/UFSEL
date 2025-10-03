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
#error You must not include this file without including the Traits cmake module.
#endif

#include <type_traits>
#include <utility>
#include <tuple>
#include <span>
#include <cstring>
#include <algorithm>
#include <optional>
#include <cstdint>

namespace ufsel::traits {

	//TODO test this thoroughly
	template<typename U, template<typename ...> class Template>
	struct is_specialization_of : std::false_type {};

	template<template<typename ...> class Template, typename ... Args>
	struct is_specialization_of<Template<Args...>, Template> : std::true_type {};

	template<typename U, template<typename ...> class Template>
	constexpr bool is_specialization_of_v = is_specialization_of<U, Template>::value;

	template<typename U, template<typename ...> class Template>
	concept specialization_of = is_specialization_of_v<U, Template>;


	// Type trait and concept detecting that the given type is integral other than bool
	template<typename T>
	constexpr bool is_nonbool_integral_v = std::is_integral_v<T> && not std::is_same_v<T, bool>;

	template<typename T>
	struct is_nonbool_integral : std::bool_constant<is_nonbool_integral_v<T>> {};

	template<typename T>
	concept nonbool_integral = is_nonbool_integral_v<T>;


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

	template<typename T, T value, T ... list>
	struct value_is_one_of : std::bool_constant<((value == list) || ...)> {};

	// Returns true iff `value` is found in the `list`
	template<typename T, T value, T ... list>
	constexpr bool value_is_one_of_v = value_is_one_of<T, value, list...>::value;

	template<typename T, typename ...Args>
	struct type_is_one_of : std::bool_constant<(std::is_same_v<T, Args> || ...)> {};

	template<typename T, typename ...Args>
	constexpr bool type_is_one_of_v = type_is_one_of<T, Args...>::value;

	namespace detail {
		template<std::size_t size>
		auto deduce_int_type_of_size() {
			static_assert(value_is_one_of_v<std::size_t, size, 1, 2, 4, 8>, "Can't deduce any integer type of this width!");

			if constexpr (size == 1)
				return std::uint8_t{0};
			else if constexpr (size == 2)
				return std::uint16_t{0};
			else if constexpr (size == 4)
				return std::uint32_t{0};
			else if constexpr (size == 8)
				return std::uint64_t{0};
		}
	}

	template<std::size_t size>
	struct uint_of_size : std::type_identity<decltype(detail::deduce_int_type_of_size<size>())> {};

	template<std::size_t size>
	using uint_of_size_t = typename uint_of_size<size>::type;

	// Returns the type of first element of variadic pack
	template<typename ... Args>
	// Fallback when the pack is empty
	struct variadic_list_head_type {};
	template<typename Head, typename ... Args>
	// Extracts the first type from variadic pack
	struct variadic_list_head_type<Head, Args...> : std::type_identity<Head> {};

	template<typename ... Args>
	using variadic_list_head_type_t = typename variadic_list_head_type<Args...>::type;


	struct enumerator_doc {
		int enumerator;
		char const * name_, *desc_;
	};

	struct enumeration_doc {
		std::span<enumerator_doc const> enumerators_;

		[[nodiscard]]
		char const * get_name(int value) const {
			auto const iter = std::ranges::find(enumerators_, value, &enumerator_doc::enumerator);
			return iter != end(enumerators_) ? iter->name_ : "";
		}

		[[nodiscard]]
		char const * get_description(int value) const {
			auto const iter = std::ranges::find(enumerators_, value, &enumerator_doc::enumerator);
			return iter != end(enumerators_) ? iter->desc_ : "";
		}

		[[nodiscard]]
		std::optional<int> by_name(char const * name) const {
			auto const iter = std::ranges::find_if(enumerators_, [name](enumerator_doc e) { return strcmp(e.desc_, name) == 0; });
			if ( iter != end(enumerators_))
				return iter->enumerator;
			return std::nullopt;
		}
	};

#define DEFINE_ENUM_DOC(doc_name, ...)                                                      \
constexpr std::array enum_doc_ ## doc_name ## _array  {                                            \
				__VA_ARGS__                                                                 \
};                                                                                          \
constexpr ufsel::traits::enumeration_doc doc_name{enum_doc_ ## doc_name ## _array};

#define DEFINE_ENUMERATOR_DOC(enum_name, enumerator, description) \
	ufsel::traits::enumerator_doc{(int)enum_name::enumerator, #enumerator, description}

} // end namespace ufsel::traits
