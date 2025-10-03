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

	namespace impl {
		template<typename Range>
		struct wraparound_iterator {
			Range range_;
			using iter_t = std::ranges::iterator_t<Range>;
			iter_t iter_;

			constexpr wraparound_iterator(Range r, iter_t iter) : range_{r}, iter_{iter} {}

			constexpr auto operator*() const { return *iter_; }

			constexpr auto& operator++() {
				if (++iter_ == std::ranges::end(range_))
					iter_ = std::ranges::begin(range_);

				return *this;
			}

			constexpr auto& operator--() {
				if (iter_ == range_.begin())
					iter_ = range_.end() - 1;
				else
					--iter_;

				return *this;
			}

			constexpr friend bool operator!=(wraparound_iterator a, iter_t b) {
				return !(a == b);
			}

			constexpr friend bool operator==(wraparound_iterator a, iter_t b) {
				return a.iter_ == b;
			}

			constexpr friend bool operator==(wraparound_iterator a, wraparound_iterator b) {
				return a == b.iter_;
			}

			constexpr friend bool operator!=(wraparound_iterator a, wraparound_iterator b) {
				return !(a == b);
			}
		};
	}

	template<typename Range>
	constexpr auto iterate_with_wraparound(Range && r) {
		return iterate_with_wraparound(std::forward<Range>(r), std::ranges::begin(r));
	};

	template<typename Range>
	constexpr auto iterate_with_wraparound(Range && r, std::ranges::iterator_t<Range> iter) {
		return impl::wraparound_iterator<Range>(std::forward<Range>(r), iter);
	};

	namespace impl {

		// Defines nested types value_type and difference_type for zip_iterator with the given pack of ranges.
		template<typename ... Ranges>
		struct zip_iterator_traits {
			// Common type of all difference_types.
			using difference_type = std::common_type_t<std::ranges::range_difference_t<Ranges>...>;
			// functional::transform_tuple is used in zip_iterator::operator* to return value
			using value_type = decltype(functional::transform_tuple(std::declval<std::tuple<std::ranges::iterator_t<Ranges>...>>(), functional::dereference));
		};

		template<typename Iter>
		concept one_can_be_dereferenced = requires (Iter iter) { *iter; };

		template<typename ... Iter>
		concept can_be_dereferenced = (one_can_be_dereferenced<Iter> && ...);

		template<typename Traits, typename ...Iter>
		struct zip_iterator {
			std::tuple<Iter...> iterators_;

			using difference_type = typename Traits::difference_type;
			using value_type = typename Traits::value_type;

			[[nodiscard]]
			constexpr auto operator*() const requires can_be_dereferenced<Iter...> {
				return functional::transform_tuple(iterators_, functional::dereference);
			}

			// Returns true iff all underlying iterators are unequal
			template<typename OtherTraits, typename ...OtherIter>
			requires requires { sizeof...(Iter) == sizeof...(OtherIter); }
			constexpr friend bool operator!=(zip_iterator const& self, zip_iterator<OtherTraits, OtherIter...> const & rhs) {
				auto const comparisons = functional::transform_tuples(self.iterators_, rhs.iterators_, std::not_equal_to{});
				return functional::reduce_over_tuple(comparisons, std::logical_and{}, true);
			}

			// Returns true iff all underlying iterators are equal
			template<typename OtherTraits, typename ...OtherIter>
			requires requires { sizeof...(Iter) == sizeof...(OtherIter); }
			constexpr friend bool operator==(zip_iterator const& self, zip_iterator<OtherTraits, OtherIter...> const & rhs) {
				auto const comparisons = functional::transform_tuples(self.iterators_, rhs.iterators_, std::equal_to{});
				return functional::reduce_over_tuple(comparisons, std::logical_and{}, true);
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
			using my_traits = zip_iterator_traits<Ranges...>;

			std::tuple<Ranges...> ranges_; // TODO this probably should capture by reference? Check that no copy is made!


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
	}

	template<std::ranges::range ...Ranges>
	[[nodiscard]]
	constexpr impl::zipped_iterable<Ranges...> zip(Ranges&& ...ranges) {
		return {{ ranges... }}; // TODO probably call forward, check together with copy in zipped_iterable
	}

	/* Implements Python-like syntax of range based iteration.

	Allows you to use the following construct `for (auto const [index, elem] : enumerate(container, start) {}`
	to iterate over all elements of the container whilst simultaneously iterating over indices in range [start, size(container)).
	Argument start may be omitted, in which case it defaults to zero.*/
	template<std::ranges::range Range, typename IndexT = int>
	[[nodiscard]]
	constexpr auto enumerate(Range&& range, IndexT start = 0) {
		return zip(std::views::iota(start), std::forward<Range>(range));
	}

	namespace impl {

		template<typename ...Ranges>
		constexpr bool ranges_use_reference = (std::is_lvalue_reference_v<std::ranges::range_reference_t<Ranges>> && ...);


		/* Iterator over a chain of ranges. Depending on the first template argument, references from operator* of underlying iterators
		 * may be discarded. If you desire to preserve references, you have to explicitly ask for it. Asking for references and supplying
		 * ranges that do not support them is a hard error. On the other hand, discarding references is always possible. */
		template<bool preserve_references, std::ranges::range ... AllRangesIncludingEmpty>
		requires (ranges_use_reference<AllRangesIncludingEmpty...> || ! preserve_references)
		struct chain_iterator { };

		template<bool preserve_references, std::ranges::range FirstRange, std::ranges::range ...OtherRanges>
		requires (ranges_use_reference<FirstRange, OtherRanges...> || ! preserve_references)
		struct chain_iterator<preserve_references, FirstRange, OtherRanges...> {

			using difference_type = std::common_type_t<std::ranges::range_difference_t<FirstRange>, std::ranges::range_difference_t<OtherRanges>...>;
			using value_type = std::ranges::range_value_t<FirstRange>;
			using reference_type = std::conditional_t<preserve_references, value_type&, value_type>;

			constexpr static bool is_most_nested = sizeof...(OtherRanges) == 0;

			std::ranges::iterator_t<FirstRange> begin_;
			std::ranges::sentinel_t<FirstRange> end_;

			chain_iterator<preserve_references, OtherRanges...> nested_;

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

			constexpr chain_iterator& operator++() {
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

			constexpr chain_iterator operator++(int) {
				chain_iterator const copy = *this;
				++*this;
				return copy;
			}

			constexpr reference_type operator*() const {
				if constexpr (is_most_nested)
					return *begin_;
				else
					return begin_ != end_ ? *begin_ : *nested_;
			}

		};

		template<bool preserve_references, std::ranges::range ... Ranges>
		requires (ranges_use_reference<Ranges...> || ! preserve_references)
		struct chained_iterable {
			std::tuple<Ranges...> ranges_;

			using my_iterator = chain_iterator<preserve_references, Ranges...>;

			[[nodiscard]]
			constexpr my_iterator begin() const { return std::make_from_tuple<my_iterator>(ranges_); }

			[[nodiscard]]
			constexpr std::default_sentinel_t end() const { return std::default_sentinel; }
		};
	}


	// Chains several iterables into a single one. Underlying elements are returned using value semantics,
	// that is, if any of the undelying iterators returns a reference, this reference is discarded and a copy
	// of the referenced object is returned. Beware that this may have unwanted side effects for big objects.
	template<std::ranges::range ... Ranges>
	[[nodiscard]]
	constexpr impl::chained_iterable<false, Ranges...> chain(Ranges&& ... ranges) {
		return {{std::forward<Ranges>(ranges)...}};
	}

	// Like chain(), but preserves references, when the underlying ranges support them.
	template<std::ranges::range ... Ranges>
	[[nodiscard]]
	constexpr impl::chained_iterable<true, Ranges...> chain_ref(Ranges&& ... ranges) {
		return {{ std::forward<Ranges>(ranges)...}};
	}

	namespace impl {

		// Satisfied iff all ranges in the pack support references when traversing elements
		template<typename ... Ranges>
		concept can_form_chain_while_preserving_references = requires {
			typename chained_iterable<true, Ranges...>;
		};

		template<typename Iter>
		struct flattening_iterator {
			using difference_type = std::ptrdiff_t; // TODO maybe use std::common_type_t<std::ranges::range_difference_t<Iters>...>

			Iter iter_;

			[[nodiscard]]
			constexpr auto operator*() const requires can_be_dereferenced<Iter> {
				return functional::flatten(*iter_);
			}

			template<typename OtherIter>
			[[nodiscard]]
			friend constexpr bool operator!=(flattening_iterator<Iter> const& lhs, flattening_iterator<OtherIter> const& rhs) {
				return lhs.iter_ != rhs.iter_;
			}

			template<typename OtherIter>
			[[nodiscard]]
			friend constexpr bool operator==(flattening_iterator<Iter> const& lhs, flattening_iterator<OtherIter> const& rhs) {
				return !(lhs != rhs);
			}

			constexpr flattening_iterator& operator++() {
				++iter_;
				return *this;
			}

			constexpr flattening_iterator& operator--() {
				--iter_;
				return *this;
			}

			constexpr flattening_iterator operator++(int) {
				auto copy = *this;
				++*this;
				return copy;
			}

			constexpr flattening_iterator operator--(int) {
				auto copy = *this;
				--*this;
				return copy;
			}

			//TODO missing operators for random access. They may be implemented later
		};

		template<std::ranges::range Range>
		struct flattening_iterable {
			Range range_;

			[[nodiscard]]
			constexpr flattening_iterator<std::ranges::iterator_t<Range>> begin() const {
				return {{range_.begin()}};
			}

			[[nodiscard]]
			constexpr flattening_iterator<std::ranges::sentinel_t<Range>> end() const {
				return {{range_.end()}};
			}
		};
	}


template<std::ranges::range Range>
	[[nodiscard]]
	constexpr impl::flattening_iterable<Range> flatten_ranges(Range&& ranges) {
		return {{ std::forward<Range>(ranges) }};
	}

} //end namespace ufsel::itertools

template<typename Range>
constexpr bool std::ranges::enable_borrowed_range<ufsel::itertools::impl::wraparound_iterator<Range>> = std::ranges::borrowed_range<Range>;

// Make ufsel::itertools::zipped_iterable a borrowed range iff all underlying ranges are borrowed.
template<typename ... Ranges>
constexpr bool std::ranges::enable_borrowed_range<ufsel::itertools::impl::zipped_iterable<Ranges...>> = (std::ranges::borrowed_range<Ranges> && ...);

// Make ufsel::itertools::chained_iterable a borrowed range iff all underlying ranges are borrowed as well.
template<bool preserve_references, typename ... Ranges>
constexpr bool std::ranges::enable_borrowed_range<ufsel::itertools::impl::chained_iterable<preserve_references, Ranges...>> = (std::ranges::borrowed_range<Ranges> && ...);

template<typename Range>
constexpr bool std::ranges::enable_borrowed_range<ufsel::itertools::impl::flattening_iterator<Range>> = std::ranges::borrowed_range<Range>;

