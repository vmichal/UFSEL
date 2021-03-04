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
#include <functional>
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
	//TODO use C++20 [[nodiscard("Reason")]]

	namespace impl {
		template<typename T>
		constexpr bool is_sensible_integral_v = std::is_integral_v<T> && not std::is_same_v<T, bool>;

		template<typename T>
		struct type_identity {
			using type = T; //TODO use std::type_identity
		};
	}

	/*Returns bitwise disjunction of first argument (e.g. register value)
	and all subsequent arguments identifying separate bits or bitfields.*/
	template<typename T, typename ...Args>
	[[nodiscard]]
	constexpr T set(T value, Args ... args) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));

		return (value | ... | args);
	}

	//Mutates first argument INPLACE, sets all bitmasks specified by second and subsequent arguments
	template<typename T, typename ...Args>
	constexpr void set(std::reference_wrapper<T> value, Args ... args) {
		value.get() = set(value.get(), args...);
	}

	//Returns an integer of type T with single bit with given index set
	template<typename T = machine_word>
	[[nodiscard]]
	constexpr T bit(int index) {
		static_assert(impl::is_sensible_integral_v<T>);
		return T{ 1 } << index;
	}

	//Returns bitwise disjunction of all arguments. They are converted to T before folding over |
	template<typename T = machine_word, typename ...Args>
	[[nodiscard]]
	constexpr T bitmask(Args ... args) {
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		return (T(args) | ...);
	}

	//Returns object of type T with lower 'width' bits set and the rest cleared
	template<typename T = machine_word>
	[[nodiscard]]
	constexpr T bitmask_of_width(int width) {
		//We cannot use plain (1 << width) - 1, because shift by the width of type is undefined
		//Shift by zero is well defined. See standard 7.6.7 [expr.shift]
		return ((T{ 1 } << (width - 1)) - 1) << 1 | 1;
	}

	//Returns object of type T with only bits from range [higher:lower] (inclusive) set, others cleared
	template<typename T = machine_word>
	[[nodiscard]]
	constexpr T bitmask_between(int higher, int lower) {
		int const width = higher - lower + 1;
		return bitmask_of_width<T>(width) << lower;
	}

	//Returns reference to memory location with given address interpreted as type T
	template<typename T = machine_word>
	[[nodiscard]]
	inline volatile T& access_register(std::uintptr_t reg) {
		return *reinterpret_cast<T volatile*>(reg);
	}

	//Returns reference to given memory location interpreted as type T
	template<typename T = machine_word>
	[[nodiscard]]
	inline volatile T& access_register(void volatile* reg) {
		return *static_cast<T volatile*>(reg);
	}

	// Returns bitwise conjunction of 'value' and subsequent arguments.
	template<typename T, typename ...Args>
	[[nodiscard]]
	constexpr T get(T value, Args ... args) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return value & set(args...);
	}

	//Returns true iff all bits specified by bitmasks are set in value
	template<typename T, typename ...Args>
	[[nodiscard]]
	constexpr bool all_set(T value, Args ...bitmask) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return set(value, bitmask...) == value;
	}

	//Returns true iff all bits specified by bitmasks are cleared in value
	template<typename T, typename ...Args>
	[[nodiscard]]
	constexpr bool all_cleared(T value, Args ...bitmask) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return get(value, bitmask...) == 0;
	}

	//Returns true iff any bit specified by bitmasks is set in value
	template<typename T, typename ...Args>
	[[nodiscard]]
	constexpr bool any_set(T value, Args ...bitmask) {
		return !all_cleared(value, bitmask...);
	}

	//Returns true iff any bit specified by bitmasks is cleared in value
	template<typename T, typename ...Args>
	[[nodiscard]]
	constexpr bool any_cleared(T value, Args ...bitmask) {
		return !all_set(value, bitmask...);
	}

	/*Performs bitwise disjunction of subsequent arguments (bitmasks), negates
	the result and bitwise ands it to the first argument (e.g. a register value).*/
	template<typename T, typename ...Args>
	[[nodiscard]]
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

	/*Performs bitwise disjunction of subsequent arguments (bitmasks)
	and xors this value with the first argument (e.g. a register value).*/
	template<typename T, typename ...Args>
	[[nodiscard]]
	constexpr T toggle(T value, Args... args) {
		static_assert(impl::is_sensible_integral_v<T>);
		static_assert((impl::is_sensible_integral_v<Args> && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return value ^ set(args...);
	}


	/*Performs bitwise disjunction of subsequent arguments (bitmasks)
	and xors this value with the first argument (e.g. a register value). INPLACE*/
	template<typename T, typename ...Args>
	constexpr void toggle(std::reference_wrapper<T> value, Args... args) {
		value.get() = toggle(value.get(), args...);
	}

	//Clears bits of 'value' using 'mask' and overwrites them with 'new_value'.
	//Both mask and new_value are shifted by specified number of bits
	template<typename T, typename U>
	[[nodiscard]]
	constexpr T modify(T value, U mask, typename impl::type_identity<U>::type new_value, int shift = 0) {
		static_assert(impl::is_sensible_integral_v<T>);

		return (value & ~(mask << shift)) | (new_value << shift);
	}

	//Clears bits of 'value' using 'mask' and overwrites them with 'new_value' INPLACE.
	//Both mask and new_value are shifted by specified number of bits
	template<typename T, typename U>
	constexpr void modify(std::reference_wrapper<T> value, U mask, typename impl::type_identity<U>::type new_value, int shift = 0) {
		value.get() = modify(value.get(), mask, new_value, shift);
	}

	//Enters blocking loop until all bits specified by 'bitmask' are set
	template<typename T>
	constexpr void wait_until_set(T volatile const& reg, typename impl::type_identity<T>::type bitmask) {
		while ((reg & bitmask) != bitmask) {}
	}

	//Enters blocking loop until all bits specified by 'bitmask' are cleared
	template<typename T>
	void wait_until_cleared(T volatile const& reg, typename impl::type_identity<T>::type bitmask) {
		while ((reg & bitmask) != 0) {}
	}

	/*Type used to slice integers into bitfields of custom width and position
	Accepted by sliceable::operator[] that returns proxy to specified subsequence of bits*/
	struct slice {
		unsigned offset, width;

		//Expression sliceable[slice{a, b}] accesses bits [a : b] of value stored in sliceable
		constexpr slice(unsigned higher, unsigned lower) : offset{ lower }, width{ higher - lower + 1 } {}
		template<typename Field> //Generalized constructor for implicit conversion from things that have some notion of 'width' and 'offset'
		constexpr slice(Field && field) : offset{ field.offset }, width{ field.width } {}

		constexpr slice operator,(unsigned lower) {
			return slice(offset+width-1, lower);
		}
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
			unsigned const start_, length_;

			[[nodiscard]]
			constexpr T unshifted() const {
				int const end = start_ + length_ - 1;
				return value_ & bitmask_between(end, start_);
			}

			[[nodiscard]]
			constexpr T shifted() const {
				return (value_ >> start_) & bitmask_of_width<T>(length_);
			}

			[[nodiscard]]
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

			[[nodiscard]]
			constexpr T unshifted() const {
				int const end = start_ + length_ - 1;
				return value_ & bitmask_between(end, start_);
			}

			[[nodiscard]]
			constexpr T shifted() const {
				return (value_ >> start_) & bitmask_of_width<T>(length_);
			}

			[[nodiscard]]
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

	/* Wraps a value of integral type T and exposes operator[] allowing bitwise slicing.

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
			return impl::bit_proxy<T>{ value_, slice.offset, slice.width };
		}

		//Accesses some contiguous subsequence of bits, allows mutation
		[[nodiscard]] constexpr impl::mutable_bit_proxy<T> operator[](slice slice) {
			return impl::mutable_bit_proxy<T>{ value_, slice.offset, slice.width };
		}

		//Accesses single underlying bit, readonly
		[[nodiscard]] constexpr impl::bit_proxy<T> operator[](unsigned index) const {
			return this->operator[](slice{ index, index });
		}

		//Accesses single underlying bit, allows mutation
		[[nodiscard]] constexpr impl::mutable_bit_proxy<T> operator[](unsigned index) {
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

	/* Takes a reference to a register, reads its value and internally creates a sliceable_value with this initial value.
	All bitwise accesses are forwarded to this sliceable_value which gets modified. The final value is written
	back into the register when lifetime of this object ends (during the destructor call). */
	template<typename T = machine_word>
	struct sliceable_with_deffered_writeback : public sliceable_value<T> {

		T& reg_reference_;

		constexpr sliceable_with_deffered_writeback(T& reg) : sliceable_value<T>{reg}, reg_reference_{reg} {}

	#if __cplusplus > 201703
		constexpr /*For compatibility with C++17 projects. Constexpr destructor has been added in C++20 */
	#endif
		~sliceable_with_deffered_writeback() {
			//perform the writeback during destructor call
			writeback();
		}

		//Force the object to write currently stored value into the referenced memory location
		constexpr void writeback() {
			reg_reference_ = this->value();
		}

	};


	//Deduction guides for the two specializations of sliceable
	template<typename T>
	sliceable_value(T)->sliceable_value<T>;

	template<typename T>
	sliceable_reference(T&)->sliceable_reference<T>;

} //end namespace ufsel::bit

namespace ufsel {
	constexpr bit::slice operator ""_to(unsigned long long higher) {
		int const high = static_cast<int>(higher);
		return bit::slice{high, high};
	}
}
