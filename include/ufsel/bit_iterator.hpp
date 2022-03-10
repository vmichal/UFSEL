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
 * This header file wraps various useful bitwise operations and bit iteration
 */

#if !defined(UFSEL_BIT_OPERATIONS)
#error You must not include this file without including the BitOperations cmake module. 
#endif

#include <type_traits>

#include "bit_operations.hpp"

namespace ufsel::bit {
	namespace iter {

		//Tag types. Objects of these types are used for iteration configuration using the | operator

//What should we iterate on:
		namespace lvl {

			//Iterate over set bits
			struct ones_t { constexpr static int bit_value = 1; };
			//Iterate over cleared bits
			struct zeros_t { constexpr static int bit_value = 0; };
			//Iterate over all bits
			struct all_bits_t { };

			constexpr inline lvl::ones_t ones;
			constexpr inline lvl::zeros_t zeros;
			constexpr inline lvl::all_bits_t all_bits;
		}

		//What shall be returned:
		namespace ret {

			//Return indices of selected bits
			struct indices_t {};
			//Return bitmasks of selected bits
			struct bitmasks_t {};
			//Return proxies to selected bits
			struct proxy_t {};
			//Return structure {index, mask}
			struct index_mask_struct_t {};

			constexpr inline ret::indices_t indices;
			constexpr inline ret::bitmasks_t bitmasks;
			constexpr inline ret::proxy_t proxy;
			constexpr inline ret::index_mask_struct_t indices_and_masks{};
		}

		//Which direction is resired:
		namespace dir {

			//Iteratation starts at the LSB and ends on the MSB
			struct fromLSB_t {};
			//Iteratation starts at the MSB and ends on the LSB
			struct fromMSB_t {};

			constexpr inline dir::fromMSB_t fromMSB;
			constexpr inline dir::fromLSB_t fromLSB;
		}

		namespace impl {
			template<typename T, typename ...Args>
			constexpr bool is_one_of_v = (std::is_same_v<T, Args> || ...);

			template<typename T>
			constexpr bool is_lvl_v = is_one_of_v<std::remove_reference_t<T>, lvl::ones_t, lvl::zeros_t, lvl::all_bits_t>;

			template<typename T>
			constexpr bool is_direction_v = is_one_of_v<std::remove_reference_t<T>, dir::fromLSB_t, dir::fromMSB_t>;

			template<typename T>
			constexpr bool is_returnable_v = is_one_of_v<std::remove_reference_t<T>, ret::bitmasks_t, ret::indices_t, ret::proxy_t, ret::index_mask_struct_t>;
		}

		/* Random access iterator traversing the low level bitwise representation of given integral value.
		Starts from least significant bit and goes to the most significant.
		Constructed using the 'begin_for' and 'end_for' static functions, as both begin and end have to keep a copy of iterated value.

		Dereferencing returns either zero iff given bit is cleared or a power of two if given bit is set (2 to the power of current index).
		Current position within the value (the current index) is retrievable.
		Suitable for use with std::reverse_iterator if iteration from msb to lsb is desired.

		Useable by all standard algorithms with iterator based API.*/
		template<typename T, bool use_reference = false>
		struct bit_iterator {
			static_assert(std::is_integral_v<T> && not std::is_same_v<T, bool>);

			//Types necessary for std::iterator_traits
			using difference_type = std::ptrdiff_t;
			using value_type = std::remove_cv_t<T>;
			using reference = value_type;
			using iterator_category = std::random_access_iterator_tag;

			struct result_type {
				difference_type index;
				value_type masked_value;
			};

			static constexpr int bit_count = std::numeric_limits<std::make_unsigned_t<value_type>>::digits;

			using argument_type = std::conditional_t<use_reference, value_type&, value_type>;
		private:
			argument_type const value_;
			difference_type index_;

			constexpr bit_iterator(argument_type value, difference_type index) : value_{ value }, index_{ index } {}

		public:
			//Returns a begin iterator for iteration over bits of given value
			[[nodiscard]] constexpr static bit_iterator begin_for(argument_type value) {
				return bit_iterator{ value, 0 };
			}

			//Returns an end iterator for iteration over bits of given value
			[[nodiscard]] constexpr static bit_iterator end_for(argument_type value) {
				return bit_iterator{ value, bit_count };
			}

			constexpr difference_type index() const { return index_; }
			constexpr argument_type const& value() const { return value_; }

			//Comparison operators
			//TODO add asserts that compared iterators point to the same value
			[[nodiscard]] constexpr bool operator< (bit_iterator const& rhs) const { return index_ < rhs.index_; }
			[[nodiscard]] constexpr bool operator> (bit_iterator const& rhs) const { return index_ > rhs.index_; }
			[[nodiscard]] constexpr bool operator==(bit_iterator const& rhs) const { return index_ == rhs.index_; }
			[[nodiscard]] constexpr bool operator!=(bit_iterator const& rhs) const { return index_ != rhs.index_; }
			[[nodiscard]] constexpr bool operator>=(bit_iterator const& rhs) const { return index_ >= rhs.index_; }
			[[nodiscard]] constexpr bool operator<=(bit_iterator const& rhs) const { return index_ <= rhs.index_; }

			//Arithmetic operators
			constexpr auto& operator+=(difference_type n) { index_ += n; return *this; }
			constexpr auto& operator-=(difference_type n) { index_ -= n; return *this; }

			[[nodiscard]] constexpr bit_iterator operator+(difference_type n) const { return bit_iterator{ value_, index_ + n }; }
			[[nodiscard]] constexpr bit_iterator operator-(difference_type n) const { return bit_iterator{ value_, index_ - n }; }

			//Increment/Decrement
			constexpr auto& operator++() { ++index_; return *this; }
			constexpr auto& operator--() { --index_; return *this; }
			[[nodiscard]] constexpr auto operator++(int) { auto const copy = *this; this->operator++(); return copy; }
			[[nodiscard]] constexpr auto operator--(int) { auto const copy = *this; this->operator--(); return copy; }

			//Distance
			[[nodiscard]] constexpr difference_type operator-(bit_iterator const& rhs) const { return index_ - rhs.index_; }

			//Dereference
			[[nodiscard]] constexpr result_type operator*() const { return { index_, bit::get(value_, bit::bit(index_)) }; }

			[[nodiscard]] constexpr result_type operator[](difference_type n) const { return *(*this + n); }
			[[nodiscard]] constexpr result_type get() const { return **this; }
			[[nodiscard]] constexpr result_type get(difference_type n) const { return *(*this + n); }
		};

		/* Iterator type supporting iteration over separate bits using a range based for loop.
		Iteration runs over bitmasks (powers of two), not bit indices (e.g. 0 through 31)!
		For iteration over bit indices, see index_iterator

		Iteratively finds the least significant bit that has value equal to 'level' and returns it throught the * operator.
		Takes value to iterate over by value and thus modifications for the purpose of iteration do not propagate to external world.

		There is a class invariant that the iterator at all times either:
			- compares equal to an end iterator
			- points to a bit with the desired polarity.
		This invariant is estabilished during construstion and is reestabilished each time the iterator is advanced,
		hence it is entirely possible that iteration ends immediatelly, when the value to be iterated contains no bits
		with desired polarity. In such case, the iterator is advanced by the constructor until end iterator is hit.

		Example:
		for (int i : bitmask_iterator<int, 1>{0b1010'0101})
			//do something with i
		In this example, i goes through values 1, 4, 32 and 128 in this order. */
		template<typename T, typename level = lvl::all_bits_t, bool use_reference = false>
		struct bitmask_iterator {
			static_assert(impl::is_lvl_v<level>, "Polarity has to have a sensible value. If you find a bit with value 2, call me pls.");
			constexpr static bool all_bits = std::is_same_v<level, lvl::all_bits_t>;

			using underlying = bit_iterator<T, use_reference>;

			//Types necessary for std::iterator_traits
			using difference_type = typename underlying::difference_type;
			using value_type = typename underlying::value_type;
			using reference = typename underlying::reference;
			using iterator_category = std::bidirectional_iterator_tag;


			underlying iter_;

			//Returns a begin iterator for iteration over bits of given value
			[[nodiscard]] constexpr static bitmask_iterator begin_for(T value) {
				bitmask_iterator iter { underlying::begin_for(value) };
				iter.estabilish_invariant_forward();
				return iter;
			}

			//Returns an end iterator for iteration over bits of given value
			[[nodiscard]] constexpr static bitmask_iterator end_for(T value) {
				return { underlying::end_for(value) };
			}

		private:

			//Advances the iterator until a bit with matching level is found
			constexpr void estabilish_invariant_forward() {
				if constexpr (all_bits) {
					//noop because every bit must be matched
				}
				else {
					for (; iter_.index() < underlying::bit_count; ++iter_)
						if (level::bit_value == bool(iter_.get().masked_value))
							break;
				}
			}

			//Decreases the iterator until a bit with matching level is found
			constexpr void estabilish_invariant_backward() {
				if constexpr (all_bits) {
					//noop because every bit must be matched
				}
				else {
					for (; iter_.index() >= 0; --iter_)
						if (level::bit_value == bool(iter_.get().masked_value))
							break;
				}
			}

		public:

			constexpr auto& operator++() {
				++iter_;
				estabilish_invariant_forward();
				return *this;
			}

			constexpr auto& operator--() {
				--iter_;
				estabilish_invariant_backward();
				return *this;
			}

			[[nodiscard]]
			constexpr auto operator++(int) { auto copy = *this; this->operator++(); return copy; }
			[[nodiscard]]
			constexpr auto operator--(int) { auto copy = *this; this->operator--(); return copy; }

			constexpr value_type operator*() const {
				return iter_.get().masked_value;
			}

			constexpr bool operator!=(bitmask_iterator const& rhs) const {
				return iter_ != rhs.iter_;
			}
		};

		/* Iterator over separate bits of given value.
		Similar to bitmask_iterator, except that operator* returns index (e.g. 0 through 31 for 4 Byte integer) of current bit. */
		template<typename T, typename level = lvl::ones_t, bool use_reference = false>
		struct index_iterator : public bitmask_iterator<T, level, use_reference> {

			using base = bitmask_iterator<T, level, use_reference>;
			using typename base::difference_type;
			using typename base::value_type;
			using typename base::reference;
			using typename base::iterator_category;

			//Returns a begin iterator for iteration over bits of given value
			[[nodiscard]] constexpr static auto begin_for(T value) {
				return index_iterator{ base::begin_for(value) };
			}

			//Returns an end iterator for iteration over bits of given value
			[[nodiscard]] constexpr static auto end_for(T value) {
				return index_iterator{ base::end_for(value) };
			}

			constexpr bool operator!=(index_iterator const& other) const {
				return base::operator!=(other);
			}

			constexpr difference_type operator*() const {
				return this->iter_.index();
			}
		};

		/* Iterator over separate bits of given value.
		Similar to bitmask_iterator, except that operator* returns proxy to the current bit. */
		template<typename T, typename level = lvl::ones_t, bool use_reference = false>
		struct proxy_iterator : public bitmask_iterator<T, level, use_reference> {

			using base = bitmask_iterator<T, level, use_reference>;
			using typename base::difference_type;
			using typename base::value_type;
			using typename base::reference;
			using typename base::iterator_category;

			using proxy_type = std::conditional_t<use_reference, ufsel::bit::impl::mutable_bit_proxy<value_type>, ufsel::bit::impl::bit_proxy<value_type>>;

			//Returns a begin iterator for iteration over bits of given value
			[[nodiscard]] constexpr static auto begin_for(T value) {
				return proxy_iterator{ base::begin_for(value) };
			}

			//Returns an end iterator for iteration over bits of given value
			[[nodiscard]] constexpr static auto end_for(T value) {
				return proxy_iterator{ base::end_for(value) };
			}

			constexpr bool operator!=(proxy_iterator const& other) const {
				return base::operator!=(other);
			}

			constexpr proxy_type operator*() const {
				return { this->iter_.value(), static_cast<unsigned>(this->iter_.index()), 1 };
			}
		};

		//Alternative API for iteration

		namespace impl {

			//Type used for static dispatch of used iterator based on combination of template arguments
			template<typename T, typename Polarity, typename Returnable, bool use_reference>
			struct IteratorChoice { }; //Default template definition

			template<typename T, typename Polarity, bool use_reference>
			struct IteratorChoice<T, Polarity, ret::indices_t, use_reference> {
				using Iter = index_iterator<T, Polarity, use_reference>;
			};

			template<typename T, typename Polarity, bool use_reference>
			struct IteratorChoice<T, Polarity, ret::bitmasks_t, use_reference> {
				using Iter = bitmask_iterator<T, Polarity, use_reference>;
			};

			template<typename T, typename Polarity, bool use_reference>
			struct IteratorChoice<T, Polarity, ret::proxy_t, use_reference> {
				using Iter = proxy_iterator<T, Polarity, use_reference>;
			};

			template<typename T, typename Polarity, bool use_reference>
			struct IteratorChoice<T, Polarity, ret::index_mask_struct_t, use_reference> {
				using Iter = bit_iterator<T, use_reference>;
			};

			template<typename T, typename Polarity, typename Returnable, bool use_reference>
			constexpr bool validate_iterator_choice(IteratorChoice<T, Polarity, Returnable, use_reference>) {
				constexpr bool problem = !std::is_same_v<Polarity, lvl::all_bits_t> && std::is_same_v<Returnable, ret::index_mask_struct_t>;
				static_assert(!problem, "It is currently not supported to iterate over only set or only cleared bits with bit_iterator (iterating over indices and mask simultaneously).");
				return not problem;
			}


			//Metaclass propagating though the chain of pipe operators 
			//Exposes begin and end iterators to given value. Type of iterators is selected based on user's wish
			template<bool use_reference, typename T, typename Polarity = lvl::all_bits_t, typename Returnable = ret::index_mask_struct_t, typename Direction = dir::fromLSB_t>
			struct Iterable : IteratorChoice<T, Polarity, Returnable, use_reference> {
				static_assert(is_direction_v<Direction>, "Incorrect type supplied.");
				static_assert(is_returnable_v<Returnable>, "Incorrect type supplied.");
				static_assert(is_lvl_v<Polarity>, "Incorrect type supplied.");

				using IterChoice = IteratorChoice<T, Polarity, Returnable, use_reference>;
				using iterator = typename IterChoice::Iter;
				using const_iterator = iterator;
				using storage_type = std::conditional_t<use_reference, std::reference_wrapper<T>, T>;

				storage_type value_;
				constexpr Iterable(storage_type val) : value_{ val } {}

				constexpr auto begin() const {
					static_assert(validate_iterator_choice(IterChoice{}), "Given iterator choice is not valid!");
					if constexpr (std::is_same_v<Direction, dir::fromLSB_t>)
						return iterator::begin_for(value_);
					else
						return std::make_reverse_iterator(iterator::end_for(value_));
				}

				constexpr auto end() const {
					if constexpr (std::is_same_v<Direction, dir::fromLSB_t>)
						return iterator::end_for(value_);
					else
						return std::make_reverse_iterator(iterator::begin_for(value_));
				}
			};


			/* Modifies the mode of iteration.
			Supplying one_t or zero_t chooses which bits are selected by the iterator.
			Supplying indices_t or bitmasks_t chooses whether index or bitmask of given bit is returned.*/
			template<typename T, typename Polarity, typename Returnable, typename Direction, typename NewStuff, bool use_reference>
			constexpr auto operator|(Iterable<use_reference, T, Polarity, Returnable, Direction>&& lhs, NewStuff rhs) {
				if constexpr (is_lvl_v<NewStuff>)
					return Iterable<use_reference, T, NewStuff, Returnable, Direction>{lhs.value_};

				else if constexpr (is_returnable_v<NewStuff>)
					return Iterable<use_reference, T, Polarity, NewStuff, Direction>{lhs.value_};

				else if constexpr (is_direction_v<NewStuff>)
					return Iterable<use_reference, T, Polarity, Returnable, NewStuff>{lhs.value_};

			}

			template<bool use_reference, typename T, typename Polarity, typename Returnable, typename Direction>
			constexpr auto begin(Iterable<use_reference, T, Polarity, Returnable, Direction>& iter) {
				return iter.begin();
			}
			template<bool use_reference, typename T, typename Polarity, typename Returnable, typename Direction>
			constexpr auto begin(Iterable<use_reference, T, Polarity, Returnable, Direction> const& iter) {
				return iter.begin();
			}
			template<bool use_reference, typename T, typename Polarity, typename Returnable, typename Direction>
			constexpr auto end(Iterable<use_reference, T, Polarity, Returnable, Direction>& iter) {
				return iter.end();
			}
			template<bool use_reference, typename T, typename Polarity, typename Returnable, typename Direction>
			constexpr auto end(Iterable<use_reference, T, Polarity, Returnable, Direction> const& iter) {
				return iter.end();
			}

		} //end namespace impl
	} //end namespace iter

	//Initiate readonly iteration over given value. 
	//Call to this function can be followed by | operators to customize the behaviour
	template<typename T>
	constexpr auto iterate(T value) {
		static_assert(impl::is_sensible_integral_v<T>, "Pls, gimme something sensible.");
		return iter::impl::Iterable<false, T>{value};
	}

	//Initiate iteration over given value, allows mutation.
	//Call to this function can be followed by | operators to customize the behaviour
	template<typename T>
	constexpr auto iterate_mutable(T& value) {
		static_assert(!std::is_const_v<T>, "Don't pass constant values when you desire mutation!");
		static_assert(impl::is_sensible_integral_v<T>, "Pls, gimme something sensible.");
		return iter::impl::Iterable<true, T>{value};
	}

	template<typename T, typename rettype, typename polarity>
	constexpr auto make_iterator(T&& value) {
		static_assert(iter::impl::is_lvl_v<polarity>, "There are no more values of a single bit.");
		static_assert(iter::impl::is_returnable_v<rettype>, "Supplied argument is not a tag type selecting bitmasks/idicies/proxies.");

		return iterate(value) | rettype{} | polarity{};
	}

	template<typename T, typename polarity = iter::lvl::all_bits_t>
	constexpr auto make_index_iterator(T&& value, polarity = {}) {
		return make_iterator<T, iter::ret::indices_t, polarity>(std::forward<T>(value));
	}

	template<typename T, typename polarity = iter::lvl::all_bits_t>
	constexpr auto make_bitmask_iterator(T&& value, polarity = {}) {
		return make_iterator<T, iter::ret::bitmasks_t, polarity>(std::forward<T>(value));
	}

	template<typename T, typename polarity = iter::lvl::all_bits_t>
	constexpr auto make_proxy_iterator(T&& value, polarity = {}) {
		return make_iterator<T, iter::ret::proxy_t, polarity>(std::forward<T>(value));
	}

	template<typename T, typename polarity = iter::lvl::all_bits_t>
	constexpr auto make_structured_iterator(T&& value) {
		return make_iterator<T, iter::ret::index_mask_struct_t, polarity>(std::forward<T>(value));
	}
} //end namespace ufsel::bit