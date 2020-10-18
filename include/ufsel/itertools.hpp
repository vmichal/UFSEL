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

namespace ufsel::itertools {

	/*Wraps a begin+end iterator pair, iterates over given range and returns
	pair of index and reference to underlying element.*/
	template<typename Iter>
	struct counting_adaptor_for {
	private:
		std::size_t index_;
		Iter begin_;
		Iter const end_;

	public:
		counting_adaptor_for(std::size_t start, Iter begin, Iter end) : index_{ start }, begin_{ begin }, end_{ end } {}

		using value_type = typename std::iterator_traits<Iter>::value_type;
		using reference = typename std::iterator_traits<Iter>::reference;
		struct end_sentinel_t {};

		[[nodiscard]] std::pair<std::size_t, reference&> operator*() {
			return { index_, *begin_ };
		}

		counting_adaptor_for& operator++() {
			++index_;
			++begin_;
			return *this;
		}


		[[nodiscard]] bool operator!=(end_sentinel_t) const { return begin_ != end_; }

		[[nodiscard]] counting_adaptor_for begin() const { return *this; }
		[[nodiscard]] end_sentinel_t end() const { return {}; }
	};

	/* Implements Python-like syntax of range based iteration.
	
	Allows you to use the following construct `for (auto const [index, elem] : enumerate(container, start) {}`
	to iterate over all elements of the container whils simultaneously iterating over indices in range [start, size(container)).
	Argument start may be omitted, in which case it defaults to zero.*/
	template<typename Cont>
	[[nodiscard]]
	counting_adaptor_for<typename Cont::iterator> enumerate(Cont& cont, std::size_t start = 0) {
		return counting_adaptor_for{ start, begin(cont), end(cont) };
	}
	template<typename Cont>
	[[nodiscard]]
	counting_adaptor_for<typename Cont::const_iterator> enumerate(Cont const& cont, std::size_t start = 0) {
		return counting_adaptor_for{ start, begin(cont), end(cont) };
	}

} //end namespace ufsel::itertools