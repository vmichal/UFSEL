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

namespace ufsel::itertools {

	/*Wraps a begin iterator and integral offset from the beginning. Iteratively returns pair {offset, iterator} and increases both.*/
	template<typename Iter>
	struct counting_iterator {
		//Types necessary for std::iterator_traits
		using difference_type = std::ptrdiff_t;
		using reference = typename std::iterator_traits<Iter>::reference;
		using value_type = std::pair<std::size_t, reference&>;
		using iterator_category = typename std::iterator_traits<Iter>::iterator_category;

		std::size_t index_;
		Iter iter_;

		//Comparison operators
		[[nodiscard]] constexpr bool operator< (counting_iterator const& rhs) const { return iter_ <  rhs.iter_; }
		[[nodiscard]] constexpr bool operator> (counting_iterator const& rhs) const { return iter_ >  rhs.iter_; }
		[[nodiscard]] constexpr bool operator==(counting_iterator const& rhs) const { return iter_ == rhs.iter_; }
		[[nodiscard]] constexpr bool operator!=(counting_iterator const& rhs) const { return iter_ != rhs.iter_; }
		[[nodiscard]] constexpr bool operator>=(counting_iterator const& rhs) const { return iter_ >= rhs.iter_; }
		[[nodiscard]] constexpr bool operator<=(counting_iterator const& rhs) const { return iter_ <= rhs.iter_; }

		//Arithmetic operators
		constexpr auto& operator+=(difference_type n) { index_ += n; iter_ += n; return *this; }
		constexpr auto& operator-=(difference_type n) { return *this -= n; }

		[[nodiscard]] constexpr auto operator+(difference_type n) const { counting_iterator updated = *this; updated += n; return updated; }
		[[nodiscard]] constexpr auto operator-(difference_type n) const { counting_iterator updated = *this; updated -= n; return updated; }

		//Increment/Decrement
		constexpr auto& operator++() { ++index_; ++iter_; return *this; }
		constexpr auto& operator--() { --index_; --iter_; return *this; }
		[[nodiscard]] constexpr auto operator++(int) { auto const copy = *this; this->operator++(); return copy; }
		[[nodiscard]] constexpr auto operator--(int) { auto const copy = *this; this->operator--(); return copy; }

		//Distance
		[[nodiscard]] constexpr difference_type operator-(counting_iterator const& rhs) const { return iter_ - rhs.iter_; }

		//Dereference
		[[nodiscard]] constexpr value_type operator*() { return { index_, *iter_ }; }

		[[nodiscard]]
		constexpr value_type operator[](difference_type n) const { return *(*this + n); }
	};

	/*Wraps a begin+end iterator pair and starting index. Exposes begin and end methods for iteration.*/
	template<typename Iter>
	struct enumerated_iterable {
	private:
		std::size_t const starting_index_;
		Iter const begin_;
		Iter const end_;

	public:
		constexpr enumerated_iterable(std::size_t const initial_index, Iter const begin, Iter const end)
			: starting_index_{ initial_index }, begin_{ begin }, end_{ end } {}

		using value_type = typename std::iterator_traits<Iter>::value_type;
		using reference = typename std::iterator_traits<Iter>::reference;
		struct end_sentinel_t {};

		[[nodiscard]] constexpr counting_iterator<Iter> begin() const { return { starting_index_, begin_ }; }
		[[nodiscard]] constexpr counting_iterator<Iter> end() const { return { starting_index_, end_ }; }
	};

	/* Implements Python-like syntax of range based iteration.

	Allows you to use the following construct `for (auto const [index, elem] : enumerate(container, start) {}`
	to iterate over all elements of the container whils simultaneously iterating over indices in range [start, size(container)).
	Argument start may be omitted, in which case it defaults to zero.*/
	template<typename Cont>
	[[nodiscard]]
	constexpr auto enumerate(Cont& cont, std::size_t start = 0) -> enumerated_iterable<decltype(std::begin(cont))> {
		// TODO allow ADL of (c)begin/(c)end. Hindered by the trailing return type - where do I put the using statement?
		return { start, std::begin(cont), std::end(cont) };
	}
	template<typename Cont>
	[[nodiscard]]
	constexpr auto enumerate(Cont const& cont, std::size_t start = 0) -> enumerated_iterable<decltype(std::cbegin(cont))>{
		// TODO allow ADL of (c)begin/(c)end. Hindered by the trailing return type - where do I put the using statement?
		return { start, std::cbegin(cont), std::cend(cont) };
	}

	template<typename ...Iter>
	struct zip_iterator {
		//Types necessary for std::iterator_traits

		using iterator_category = std::bidirectional_iterator_tag;
		using storage_type = std::tuple<Iter...>;
		using value_type = std::tuple<typename std::iterator_traits<Iter>::reference ...>;
		using reference = value_type&;
		using difference_type = std::ptrdiff_t;

	private:
		template<typename Tuple, std::size_t ...ints>
		static constexpr bool all_different(Tuple const& lhs, Tuple const& rhs, std::index_sequence<ints...>_) {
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
		static constexpr value_type do_dereference(Tuple const& tuple, std::index_sequence<ints...>_) {
			return {*std::get<ints>(tuple)...};
		}
	public:
		storage_type iterators_;

		[[nodiscard]]
		constexpr value_type operator*() const { return do_dereference(iterators_, std::make_index_sequence<sizeof...(Iter)>{}); }

		constexpr bool operator!=(zip_iterator const & rhs) const {
			return all_different(iterators_, rhs.iterators_, std::make_index_sequence<sizeof...(Iter)>{});
		}

		constexpr bool operator==(zip_iterator const& rhs) const {
			return !(*this != rhs);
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

	template<typename ...Iter>
	struct zipped_iterable {

		std::tuple<Iter...> begins_, ends_;

		[[nodiscard]]
		constexpr zip_iterator<Iter...> begin() const { return {begins_}; }
		constexpr zip_iterator<Iter...> end() const { return {ends_}; }
	};

	template<typename ...Conts>
	constexpr zipped_iterable<typename Conts::const_iterator...> zip(Conts const& ...cont) {

		std::tuple<typename Conts::const_iterator...> begins {cont.cbegin()...}, ends{cont.cend()...};
		return {begins, ends};
	}

	template<typename ...Conts>
	constexpr zipped_iterable<typename Conts::iterator...> zip(Conts & ...cont) {

		std::tuple<typename Conts::iterator...> begins{ cont.begin()... }, ends{ cont.end()... };
		return { begins, ends };
	}


} //end namespace ufsel::itertools