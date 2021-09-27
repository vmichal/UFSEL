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
#include <functional>
#include <ranges>

#include "functional.hpp"
#include "traits.hpp"


namespace ufsel::itertools {

	namespace detail {
		template<typename ... Ranges>
		struct zip_iterator_traits {
			using difference_type = std::common_type_t<std::ranges::range_difference_t<Ranges>...>;
			using value_type = decltype(functional::transform_tuple(std::declval<std::tuple<std::ranges::iterator_t<Ranges>...>>(), functional::dereference));
		};

		template<typename Iter>
		concept one_can_be_dereferenced = requires (Iter iter) { *iter; };

		template<typename ... Iter>
		concept can_be_dereferenced = (one_can_be_dereferenced<Iter> && ...);
	}

	template<typename Traits, typename ...Iter>
	struct zip_iterator {
		std::tuple<Iter...> iterators_;

		using difference_type = typename Traits::difference_type;
		using value_type = typename Traits::value_type;

		[[nodiscard]]
		constexpr auto operator*() const requires detail::can_be_dereferenced<Iter...> {
			return functional::transform_tuple(iterators_, functional::dereference);
		}

		template<typename ...OtherIter>
		requires requires { sizeof...(Iter) == sizeof...(OtherIter); }
		constexpr friend bool operator!=(zip_iterator const& self, zip_iterator<OtherIter...> const & rhs) {
			auto const comparisons = functional::transform_tuples(self.iterators_, rhs.iterators_, std::not_equal_to{});
			return functional::reduce_over_tuple(comparisons, std::logical_and{}, true);
		}

		template<typename ...OtherIter>
		requires requires {sizeof...(Iter) == sizeof...(OtherIter);}
		constexpr friend bool operator==(zip_iterator const& self, zip_iterator<OtherIter...> const& rhs) {
			return !(self != rhs);
		}

		constexpr zip_iterator& operator++() {
			functional::mutate_tuple(iterators_, functional::pre_inc);
			return *this;
		}
		constexpr zip_iterator& operator--() {
			functional::mutate_tuple(iterators_, functional::pre_dec);
			return *this;
		}

		constexpr zip_iterator operator++(int) {
			auto copy = *this;
			++*this;
			return copy;
		}
		constexpr zip_iterator operator--(int) {
			auto copy = *this;
			--*this;
			return copy;
		}
	};


	template<std::ranges::range ...Ranges>
	struct zipped_iterable {
		using my_traits = detail::zip_iterator_traits<Ranges...>;

		std::tuple<Ranges...> ranges_;


		template<typename ...Iters>
		constexpr static zip_iterator<my_traits, Iters...> zip_iterator_from_iter_tuple(std::tuple<Iters...> const &tuple) {
			return { tuple };
		}

		[[nodiscard]]
		constexpr auto begin() const {
			return zip_iterator_from_iter_tuple(functional::transform_tuple(ranges_, std::ranges::begin));
		}
		[[nodiscard]]
		constexpr auto end() const {
			return zip_iterator_from_iter_tuple(functional::transform_tuple(ranges_, std::ranges::end));
		}
	};

	template<std::ranges::range ...Ranges>
	[[nodiscard]]
	constexpr zipped_iterable<Ranges...> zip(Ranges&& ...ranges) {
		return {{ ranges... }};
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
		using value_type = std::ranges::range_value_t<FirstRange>;

		constexpr static bool is_most_nested = sizeof...(OtherRanges) == 0;

		std::ranges::iterator_t<FirstRange> begin_;
		std::ranges::sentinel_t<FirstRange> end_;

		chain_iterator<OtherRanges...> nested_;

		constexpr chain_iterator(FirstRange&& first, OtherRanges&&...other)
			: begin_{std::ranges::begin(first)}, end_{std::ranges::end(first)}, nested_{std::forward<OtherRanges>(other)...} {}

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
	constexpr chained_iterable<Ranges...> chain(Ranges&& ... ranges) {
		return {{ranges...}};
	}

} //end namespace ufsel::itertools


// Make ufsel::itertools::zipped_iterable a borrowed range iff all underlying ranges are borrowed.
template<typename ... Ranges>
constexpr bool std::ranges::enable_borrowed_range<ufsel::itertools::zipped_iterable<Ranges...>> = (std::ranges::borrowed_range<Ranges> && ...);

// Make ufsel::itertools::chained_iterable a borrowed range iff all underlying ranges are borrowed as well.
template<typename ... Ranges>
constexpr bool std::ranges::enable_borrowed_range<ufsel::itertools::chained_iterable<Ranges...>> = (std::ranges::borrowed_range<Ranges> && ...);

