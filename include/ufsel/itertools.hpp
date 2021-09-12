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
 * This header file wraps various useful stuff related to iteration.
 */

#if !defined(UFSEL_ITERTOOLS)
#error You must not include this file without including the Itertools cmake module. 
#endif

#include <cstddef>
#include <iterator>
#include <tuple>
#include <ranges>

namespace ufsel::itertools {

	template<typename ...Iter>
	struct zip_iterator {
	private:
		template<typename TupleA, typename TupleB, std::size_t ...ints>
		static constexpr bool all_different(TupleA const& lhs, TupleB const& rhs, std::index_sequence<ints...>_) {
			return ((std::get<ints>(lhs) != std::get<ints>(rhs)) && ...);
		}

		template<typename Tuple, std::size_t ...ints>
		static constexpr void advance_iter_tuple(Tuple& tuple, std::index_sequence<ints...>_) {
			(++std::get<ints>(tuple), ...);
		}

		template<typename Tuple, std::size_t ...ints>
		static constexpr void advance_iter_tuple_backwards(Tuple& tuple, std::index_sequence<ints...>_) {
			(--std::get<ints>(tuple), ...);
		}


		template<typename Tuple, std::size_t ...ints>
		static constexpr auto do_dereference(Tuple const& tuple, std::index_sequence<ints...>_) {
			return std::tuple{*std::get<ints>(tuple)...};
		}
	public:
		std::tuple<Iter...> iterators_;

		[[nodiscard]]
		constexpr auto operator*() const {
			return do_dereference(iterators_, std::make_index_sequence<sizeof...(Iter)>{});
		}

		template<typename ...OtherIter>
		constexpr friend bool operator!=(zip_iterator const& self, zip_iterator<OtherIter...> const & rhs)
		requires requires {sizeof...(Iter) == sizeof...(OtherIter);} {
			return all_different(self.iterators_, rhs.iterators_, std::make_index_sequence<sizeof...(Iter)>{});
		}

		template<typename ...OtherIter>
		constexpr friend bool operator==(zip_iterator const& self, zip_iterator<OtherIter...> const& rhs)
		requires requires {sizeof...(Iter) == sizeof...(OtherIter);} {
			return !(self != rhs);
		}

		constexpr zip_iterator& operator++() {
			advance_iter_tuple(iterators_, std::make_index_sequence<sizeof...(Iter)>{});
			return *this;
		}
		constexpr zip_iterator& operator--() {
			advance_iter_tuple_backwards(iterators_, std::make_index_sequence<sizeof...(Iter)>{});
			return *this;
		}
	};


	template<typename ...Ranges>
	struct zipped_iterable {

		std::tuple<decltype(std::declval<Ranges>().begin())...> begins_;
		std::tuple<decltype(std::declval<Ranges>().end())...> ends_;

		template<typename ...Iters>
		constexpr static zip_iterator<Iters...> zip_iterator_from_iter_tuple(std::tuple<Iters...> const &tuple) {
			return { tuple };
		}

		[[nodiscard]]
		constexpr auto begin() const { return zip_iterator_from_iter_tuple(begins_); }
		[[nodiscard]]
		constexpr auto end() const { return zip_iterator_from_iter_tuple(ends_); }
	};

	template<typename ...Ranges>
	[[nodiscard]]
	constexpr zipped_iterable<Ranges...> zip(Ranges&& ...ranges) {
		std::tuple<decltype(ranges.begin())...> begins {ranges.begin()...};
		std::tuple<decltype(ranges.end())...> ends {ranges.end()...};
		return {.begins_ = begins, .ends_ = ends};
	}

	/* Implements Python-like syntax of range based iteration.

	Allows you to use the following construct `for (auto const [index, elem] : enumerate(container, start) {}`
	to iterate over all elements of the container whils simultaneously iterating over indices in range [start, size(container)).
	Argument start may be omitted, in which case it defaults to zero.*/
	template<typename Range>
	[[nodiscard]]
	constexpr auto enumerate(Range&& range, std::size_t start = 0) {
		return zip(std::views::iota(start), range);
	}
} //end namespace ufsel::itertools
