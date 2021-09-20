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
		static constexpr auto do_dereference(Tuple & tuple, std::index_sequence<ints...>_) {
			return std::tuple<decltype(*std::declval<Iter>())...>{*std::get<ints>(tuple)...};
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
	template<std::ranges::range Range>
	[[nodiscard]]
	constexpr auto enumerate(Range&& range, std::size_t start = 0) {
		return zip(std::views::iota(start), std::forward<Range>(range));
	}

	template<std::ranges::range ... AllRangesIncludingEmpty>
	struct chain_iterator { };

	template<std::ranges::range FirstRange, std::ranges::range ...OtherRanges>
	struct chain_iterator<FirstRange, OtherRanges...> {
		using difference_type = std::common_type_t<std::ranges::range_difference_t<FirstRange>, std::ranges::range_difference_t<OtherRanges>...>;

		constexpr static bool is_most_nested = sizeof...(OtherRanges) == 0;

		std::ranges::iterator_t<FirstRange> begin_;
		std::ranges::sentinel_t<FirstRange> end_;

		chain_iterator<OtherRanges...> nested_;

		chain_iterator(FirstRange&& first, OtherRanges&&...other)
			: begin_{std::ranges::begin(first)}, end_{std::ranges::end(first)}, nested_{other...} {}

		constexpr bool operator!=(std::default_sentinel_t) const {
			if constexpr (is_most_nested) {
				return begin_ != end_;
			}
			else {
				return begin_ != end_ || nested_ != std::default_sentinel;
			}
		}

		constexpr bool operator==(std::default_sentinel_t) const {
			return !(*this != std::default_sentinel);
		}

		constexpr auto& operator++() {
			if constexpr (is_most_nested)
				++begin_;
			else {
				if (begin_ != end_)
					++begin_;
				else
					++nested_;
			}
			return *this;
		}

		constexpr auto operator++(int) {
			chain_iterator const copy = *this;
			++*this;
			return copy;
		}

		constexpr auto operator*() const {
			if constexpr (is_most_nested)
				return *begin_;
			else
				return begin_ != end_ ? *begin_ : *nested_;
		}

	};

	template<std::ranges::range ... Ranges>
	struct chained_iterable {
		std::tuple<Ranges...> ranges_;

		[[nodiscard]]
		constexpr chain_iterator<Ranges...> begin() const { return std::make_from_tuple<chain_iterator<Ranges...>>(ranges_); }

		[[nodiscard]]
		constexpr std::default_sentinel_t end() const { return std::default_sentinel; }
	};


	// Chains several iterables into a single one.
	template<std::ranges::range ... Ranges>
	[[nodiscard]]
	chained_iterable<Ranges...> chain(Ranges&& ... ranges) {
		return {{ranges...}};
	}

} //end namespace ufsel::itertools
