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
#include <limits>
#include <iterator>
#include <utility>
#include <cstdint>

#include "bit_iterator.hpp"
 /*
  * Library configuration
  *
  * If you don't provide any file via the UFSEL_CONFIGURATION_FILE macro, library falls back to default values.
  */
#if !defined(UFSEL_CONFIGURATION_FILE)
#pragma message "You did not supply configuration file to UFSEL. Using default configuration."

namespace ufsel::bit {
	//Default width used for bit operations
	using machine_word = std::uint32_t;
}

#else
  //This line includes your configuration file.
  //It must contain namespace ::ufsel::bit wrapping all types and constants required by this library (listed above)
#include UFSEL_CONFIGURATION_FILE
#endif

namespace ufsel::bit {

	namespace impl {
		template<typename T>
		struct is_sensible_integral_v = std::is_integral_v<T> && not std::is_same_v<T, bool>;
	}

	/*Returns bitwise disjunction of first argument (e.g. register value)
	and all subsequent arguments identifying separate bits or bitfields.*/
	template<typename T, typename ...Args>
	constexpr T set(T value, Args ... args) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return (value | ... | args);
	}

	//Mutates first argument INPLACE, sets all bitmasks specified by second and subsequent arguments
	template<typename T, typename ...Args>
	constexpr void set(std::reference_wrapper<T> value, Args ... args) {
		value.get() = set(value.get(), args...);
	}

	//Returns an integer of type T with single bit with given index set
	template<typename T = machine_word>
	constexpr T bit(int index) {
		static_assert(impl::is_sensible_integral_v<T>);
		return T{1} << index;
	}

	//Returns object of type T with lower 'width' bits set and the rest cleared
	template<typename T = machine_word>
	constexpr T bitmask_of_width(int width) {
		//We cannot use plain (1 << width) - 1, because shift by the width of type is undefined
		//Shift by zero is well defined. See standard 7.6.7 [expr.shift]
		return ((T{ 1 } << (width - 1)) - 1) << 1 | 1;
	}

	//Returns object of type T with only bits from range [higher:lower] (inclusive) set, others cleared
	template<typename T = machine_word>
	constexpr T bitmask_between(int higher, int lower) {
		int const length = higher - lower + 1;
		return bitmask_of_width<T>(length) << lower;
	}

	//Returns reference to memory location with given address interpreted as type T
	template<typename T = machine_word>
	inline volatile T& access_register(std::uintptr_t reg) {
		return *reinterpret_cast<T volatile*>(reg);
	}

	//Returns reference to given memory location interpreted as type T
	template<typename T = machine_word>
	inline volatile T& access_register(void volatile* reg) {
		return *static_cast<T volatile*>(reg);
	}

	// Returns bitwise conjunction of 'value' and subsequent arguments.
	template<typename T, typename ...Args>
	constexpr T get(T value, Args ... args) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return value & set(args...);
	}

	//Returns true iff all bits specified by bitmasks are set in value
	template<typename T, typename ...Args>
	constexpr bool all_set(T value, Args ...bitmask) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return set(value, bitmask...) == value;
	}

	//Returns true iff all bits specified by indices are cleared in value
	template<typename T, typename ...Args>
	constexpr bool all_cleared(T value, Args ...bitmask) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return get(value, bitmask...) == 0;
	}

	/*Performs bitwise disjunction of subsequent arguments (bitmasks), negates
	the result and bitwise ands it to the first argument (e.g. a register value).*/
	template<typename T, typename ...Args>
	constexpr T clear(T value, Args... args) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return value & ~set(args...);
	}

	// Clears bits of value matching given bitmasks. Operation is performed INPLACE
	template<typename T, typename ...Args>
	constexpr void clear(std::reference_wrapper<T> value, Args... args) {
		value.get() = clear(value.get(), args...);
	}

	/*Performs bitwise disjunction of subsequent arguments (bitmasks), negates
	the result and bitwise ands it to the first argument (e.g. a register value).*/
	template<typename T, typename ...Args>
	constexpr T toggle(T value, Args... args) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return value ^ set(args...);
	}

	/*Performs bitwise disjunction of subsequent arguments (bitmasks), negates
	the result and bitwise ands it to the first argument (e.g. a register value) INPLACE.*/
	template<typename T, typename ...Args>
	constexpr void toggle(std::reference_wrapper<T> value, Args... args) {
		value.get() = toggle(value.get(), args...);
	}

	//Clears bits of 'value' using 'mask' and overwrites them with 'new_value'.
	//Both mask and new_value are shifted by specified number of bits
	template<typename T, typename U>
	constexpr T modify(T value, U mask, U new_value, int shift = 0) {
		static_assert(impl::is_sensible_integral_v<T>);

		return (value & ~(mask << shift)) | (new_value << shift);
	}

	//Clears bits of 'value' using 'mask' and overwrites them with 'new_value' INPLACE.
	//Both mask and new_value are shifted by specified number of bits
	template<typename T, typename U>
	constexpr void modify(std::reference_wrapper<T> value, U mask, U new_value, int shift = 0) {
		value.get() = modify(value.get(), mask, new_value, shift);
	}

	/*Type used to slice integers into bitfields of custom length and position
	Accepted by sliceable::operator[] that returns proxy to specified subsequence of bits*/
	struct slice {
		int start, length;

		//Expression sliceable[slice{a, b}] accesses bits [a : b] of value stored in sliceable
		constexpr slice(int higher, int lower) : start{ lower }, length{ higher - lower + 1 } {}
	};

	namespace impl {

		/*Readonly proxy class mediating access to contiguous subsequence of bits of an integer type T

		Implicitly convertible to T (this implicit conversion reads and returns the underlying bitfield)
		It should be noted that the value is shifted before being returned.
		This way underlying bitfield behaves as if it started at the lsb*/
		template<typename T>
		struct bit_proxy {
			static_assert(impl::is_sensible_integral_v<T>, "Oh come on, gimme something sensible.");

			T const& value_;
			int const start_, length_;

			constexpr T unshifted() const {
				int const end_ = start + length - 1;
				return value_ & bitmask_between(end_, start_);
			}

			constexpr T shifted() const {
				return (value_ >> start_) & bitmask_of_width<T>(length_);
			}

			constexpr operator T() const {
				return shifted();
			}
		};

		/*Proxy class allowing access and modification of specified contiguous subsequence of bits of given integer

		Implicitly convertible to T (this implicit conversion reads and returns the underlying value)

		Assignable from T. Such operation overwrites underlying bits using the new value (if assigned to bitfield is
		not wide enough, only the lowest bits of the assigned value are taken, the rest discarded*/
		template<typename T>
		struct mutable_bit_proxy {
			static_assert(impl::is_sensible_integral_v<T>, "Oh come on, gimme something sensible.");
			T& value_;
			int const start_, length_;

			constexpr T unshifted() const {
				int const end_ = start + length - 1;
				return value_ & bitmask_between(end_, start_);
			}

			constexpr T shifted() const {
				return (value_ >> start_) & bitmask_of_width<T>(length_);
			}

			constexpr operator T() const {
				return shifted();
			}

			constexpr mutable_bit_proxy& operator=(T rhs) {
				auto const mask = bitmask_of_width<T>(this->length_);
				modify(std::ref(this->value_), mask, static_cast<T>(rhs & mask), this->start_);
				return *this;
			}

			constexpr mutable_bit_proxy& operator=(mutable_bit_proxy<T> const& rhs) {
				return *this = static_cast<T>(rhs);
			}
		};
	}

	/* Wraps a value of intergal type T and exposes operator[] allowing bitwise slicing.

	Underlying integer is assigned during construction. It is either stored using local copy
	or a reference, depending on the value of template parameter 'use_reference'. If a reference is used
	and the underlying value is mutated, this modification propagates to the original integer object.*/
	template<bool use_reference, typename T = machine_word>
	struct sliceable {
		static_assert(impl::is_sensible_integral_v<T>, "Oh come on, gimme something sensible.");
		//Object stores either an integer directly, or stores a reference wrapper.
		//Both the constructor's parameter and internal storage change type accordingly
		using storage_type = std::conditional_t<use_reference, std::reference_wrapper<T>, T>;

		storage_type value_;

		constexpr sliceable(storage_type val) : value_{ val } {}

		//Accesses some contiguous subsequence of bits for reading only
		[[nodiscard]] constexpr impl::bit_proxy<T> operator[](slice slice) const {
			return impl::bit_proxy<T>{ value_, slice.start, slice.length };
		}

		//Accesses some contiguous subsequence of bits, allows mutation
		[[nodiscard]] constexpr impl::mutable_bit_proxy<T> operator[](slice slice) {
			return impl::mutable_bit_proxy<T>{ value_, slice.start, slice.length };
		}

		//Accesses single underlying bit, readonly
		[[nodiscard]] constexpr impl::bit_proxy<T> operator[](int index) const {
			return this->operator[](slice{ index, index });
		}

		//Accesses single underlying bit, allows mutation
		[[nodiscard]] constexpr impl::mutable_bit_proxy<T> operator[](int index) {
			return this->operator[](slice{ index, index });
		}

		//Returns whole stored value
		[[nodiscard]] constexpr T value() const {
			return value_;
		}

		//Returns whole stored value
		[[nodiscard]] constexpr operator T() const {
			return value();
		}
	};

	//Specialization of sliceable, takes integer by value. Preferred over direct specialization of sliceable
	template<typename T>
	struct sliceable_value : public sliceable<false, T> {
		using base = sliceable<false, T>;
		using base::base;
	};

	//Specialization of sliceable, takes integer by reference. Preferred over direct specialization of sliceable
	template<typename T>
	struct sliceable_reference : public sliceable<true, T> {
		using base = sliceable<true, T>;
		using base::base;
	};

	//Deduction guides for the two specializations of sliceable
	template<typename T>
	sliceable_value(T)->sliceable_value<T>;

	template<typename T>
	sliceable_reference(T&)->sliceable_reference<T>;

} //end namespace ufsel::bit


//TODO move tests to separate file
#include <numeric>
#include <functional>
#include <array>
#include <algorithm>

namespace ufsel::bit::tests {


	constexpr bool test1() {
		int result = 0;

		for (unsigned i : make_index_iterator<1>(0b1100'0011))
			result += i;

		return result == 0 + 1 + 6 + 7;
	}

	constexpr bool test2() {

		constexpr unsigned test_value = 0xcafe'babe;
		using iter = bit_iterator<decltype(test_value)>;
		return std::reduce(iter::begin_for(test_value), iter::end_for(test_value), 0, std::plus<>{}) == test_value;
	}

	constexpr bool test3() {
		constexpr std::uint8_t value = 0b1010'0010;
		std::array<bool, 8> array;

		std::copy(bit_iterator<std::uint8_t>::begin_for(value), bit_iterator<std::uint8_t>::end_for(value), array.begin());

		return !array[0] && array[1] && !array[2] && !array[3] && !array[4] && array[5] && !array[6] && array[7];
	}

	constexpr bool test4() {
		constexpr std::uint8_t value = 0b1010'0010;
		std::array<bool, 8> array;

		auto const iterable = make_bit_iterator(value);

		std::copy(iterable.begin(), iterable.end(), array.begin());

		return !array[0] && array[1] && !array[2] && !array[3] && !array[4] && array[5] && !array[6] && array[7];
	}

	constexpr bool test5() {
		constexpr std::uint8_t value = 0b10100010;
		std::array<bool, 8> array;

		auto const iterable = make_bit_iterator(value).reverse();

		std::copy(iterable.begin(), iterable.end(), array.begin());

		return array[0] && !array[1];
	}

	constexpr bool test6() {
		constexpr std::uint8_t value = 0b1010'0010;
		std::array<bool, 8> array;

		auto const [begin, end] = make_bit_iterator(value);

		std::copy(begin, end, array.begin());

		return !array[0] && array[1] && !array[2] && !array[3] && !array[4] && array[5] && !array[6] && array[7];
	}

	static_assert(test1());
	static_assert(test2());
	static_assert(test3());
	static_assert(test4());
	static_assert(test5());
	static_assert(test6());

	//TODO move tests of bit operations into separate file

	constexpr bool test7() {
		using namespace ::ufsel::bit;
		return set(bit(0), bit(17), bit(16), bit(4), bit(2), bit(1), bit(3), bit(0), bit(8), bit(10)) == 0b11'0000'0101'0001'1111;
	}

	constexpr bool test8() {
		return ::ufsel::bit::set(0, 1 << 31, 1 << 27, 3 << 7) == 0x88'00'01'80;
	}

	constexpr bool test9() {
		return ::ufsel::bit::get(0xcafe'babe, 0xff, 0xff << 16) == 0x00fe'00be;
	}

	constexpr bool test10() {
		return ::ufsel::bit::modify(0xcafe'babe, 0xff, 0xa5, 16) == 0xcaa5'babe;
	}

	constexpr bool test11() {
		return ::ufsel::bit::clear(0xb16'b00b5, bit(21)) == 0xb14'b00b5;
	}

	constexpr bool test12() {
		return ::ufsel::bit::modify(0xb16'b00b5, 0xf, 0xa, 24) == 0xba6'b00b5;
	}

	constexpr bool test13() {
		return ::ufsel::bit::toggle(0xb16'b00b5, bit(23), bit(11), bit(10), bit(8)) == 0xb1e'b0db5;
	}

	constexpr bool test14() {
		return ::ufsel::bit::toggle(0xde5d'bee5, 10, 0xf << 20) == 0xdead'beef;
	}

	static_assert(test7());
	static_assert(test8());
	static_assert(test9());
	static_assert(test10());
	static_assert(test11());
	static_assert(test12());
	static_assert(test13());
	static_assert(test14());

	constexpr bool test15() {

		constexpr unsigned value = 0xcafe'babe;
		return ::ufsel::bit::sliceable_value{ value } [ufsel::bit::slice{ 31,20 }] == 0xcaf;
	}

	constexpr bool test16() {
		unsigned value = 0;
		::ufsel::bit::sliceable_reference{ value } [ufsel::bit::slice{ 7,1 }] = 127;
		return value == 254;
	}

	constexpr bool test17() {
		std::uint16_t val = 0;
		::ufsel::bit::sliceable_value s{ val };
		s[ufsel::bit::slice{ 1,0 }] = 0xf;
		return s == 3;
	}

	constexpr bool test18() {
		std::int64_t i = -1;
		::ufsel::bit::sliceable_reference ref{ i };
		ref[63] = 0;
		return i == std::numeric_limits<decltype(i)>::max();
	}

	constexpr bool test19() {
		std::uint64_t j = 0x12'34'56'78'00'00'00'00;
		using namespace ::ufsel::bit;
		sliceable_value val{ j };

		val[slice{ 15,8 }] = val[slice{ 47, 40 }];
		return val.value() == 0x12'34'56'78'00'00'56'00;
	}

	constexpr bool test20() {
		unsigned char c = 0;
		using namespace ::ufsel::bit;

		sliceable_reference r{ c };

		r[slice{ 6,4 }] = 0b1111;
		r[slice{ 7,6 }] = 10;

		return c == 0b1011'0000;
	}

	constexpr bool test21() {
		unsigned short s = 15;
		using namespace ::ufsel::bit;

		sliceable_value r{ s };

		r[slice{ 3,0 }] = 0xd;
		r[slice{ 1,0 }] = 18;

		return r == 0xe;
	}



	static_assert(test15());
	static_assert(test16());
	static_assert(test17());
	static_assert(test18());
	static_assert(test19());
	static_assert(test20());
	static_assert(test21());

} //end namespace ufsel::bit::tests
