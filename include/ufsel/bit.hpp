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

	namespace impl {
		template<typename T>
		struct is_sensible_integral : public std::bool_constant<std::is_integral_v<T> && not std::is_same_v<T, bool>> { };
	}

	//Returns an integer of type T with specified bits set. Arguments are simply ORed together
	template<typename T = machine_word, typename ...Args>
	constexpr T bits_by_mask(Args ... indices) {
		static_assert(impl::is_sensible_integral<T>::value);
		static_assert((impl::is_sensible_integral<Args>::value && ...));
		return static_cast<T>((indices | ...)); //Pretty basic, but I really want to have the API symmetric (both by_mask and by_index functions)
	}

	//Returns an integer of type T with specified bits set. Bits are selected by their index (lsb has index 0)
	template<typename T = machine_word, typename ...Args>
	constexpr T bits_by_index(Args ... indices) {
		static_assert(impl::is_sensible_integral<T>::value);
		static_assert((impl::is_sensible_integral<Args>::value && ...));
		return bits_by_mask<T>((T{ 1 } << indices)...);
	}

	//Returns an integer of type T with single bit with given index set
	template<typename T = machine_word>
	constexpr T bit(int index) {
		static_assert(impl::is_sensible_integral<T>::value);
		return bits_by_index<T>(index);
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
	constexpr T get_by_mask(T value, Args ... args) {
		static_assert(impl::is_sensible_integral<T>::value);
		static_assert((impl::is_sensible_integral<Args>::value && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return value & (args | ...);
	}

	// Returns bitwise conjunction of 'value' and bits with indices specified by subsequent arguments.
	template<typename T, typename ...Args>
	constexpr T get_by_index(T value, Args ... args) {
		return get_by_mask(value, (1 << args)...);
	}

	//Returns true iff all bits specified by bitmasks are set in value
	template<typename T, typename ...Args>
	constexpr bool all_set_by_mask(T value, Args ...bitmask) {
		static_assert(impl::is_sensible_integral<T>::value);
		static_assert((impl::is_sensible_integral<Args>::value && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		auto const mask = (bitmask | ...);
		return (value & mask) == mask;
	}

	//Returns true iff all bits specified by indices are set in value
	template<typename T, typename ...Args>
	constexpr bool all_set_by_index(T value, Args... indices) {
		return all_set_by_mask(value, (1 << indices)...);
	}

	//Returns true iff all bits specified by indices are cleared in value
	template<typename T, typename ...Args>
	constexpr bool all_cleared_by_mask(T value, Args ...bitmask) {
		static_assert(impl::is_sensible_integral<T>::value);
		static_assert((impl::is_sensible_integral<Args>::value && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return get_by_mask(value, bitmask...) == 0;
	}

	//Returns true iff all bits specified by bitmasks cleared in value
	template<typename T, typename ...Args>
	constexpr bool all_cleared_by_index(T value, Args... indices) {
		return all_cleared_by_mask(value, (1 << indices)...);
	}

	/*Returns bitwise disjunction of first argument (e.g. register value)
	and all subsequent arguments identifying separate bits or bitfields.*/
	template<typename T, typename ...Args>
	constexpr T set_by_mask(T value, Args ... args) {
		static_assert(impl::is_sensible_integral<T>::value);
		static_assert((impl::is_sensible_integral<Args>::value && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return (value | ... | args);
	}

	//Mutates first argument INPLACE, sets all bitmasks specified by second and subsequent arguments
	template<typename T, typename ...Args>
	constexpr void set_by_mask(std::reference_wrapper<T> value, Args ... args) {
		value.get() = set_by_mask(value.get(), args...);
	}


	//Sets bits of 'value' with indices specified by subsequent arguments and returns the result
	template<typename T, typename ...Args>
	constexpr T set_by_index(T value, Args ... args) {
		return set_by_mask(value, (1 << args)...);
	}

	//Sets bits of 'value' INPLACE with indices specified by subsequent arguments
	template<typename T, typename ...Args>
	constexpr void set_by_index(std::reference_wrapper<T> value, Args ... args) {
		value.get() = get_by_index(value.get(), args...);
	}

	/*Performs bitwise disjunction of subsequent arguments (bitmasks), negates
	the result and bitwise ands it to the first argument (e.g. a register value).*/
	template<typename T, typename ...Args>
	constexpr T clear_by_mask(T value, Args... args) {
		static_assert(impl::is_sensible_integral<T>::value);
		static_assert((impl::is_sensible_integral<Args>::value && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return value & ~(... | args);
	}

	// Clears bits of value matching given bitmasks. Operation is performed INPLACE
	template<typename T, typename ...Args>
	constexpr void clear_by_mask(std::reference_wrapper<T> value, Args... args) {
		value.get() = clear_by_mask(value.get(), args...);
	}

	//Clears bits of 'value' with indices specified by subsequent arguments
	template<typename T, typename ...Args>
	constexpr T clear_by_index(T value, Args... args) {
		return clear_by_mask(value, (1 << args)...);
	}

	//Clears bits of 'value' with indices specified by subsequent arguments INPLACE
	template<typename T, typename ...Args>
	constexpr void clear_by_index(std::reference_wrapper<T> value, Args... args) {
		value.get() = clear_by_index(value.get(), args...);
	}

	/*Performs bitwise disjunction of subsequent arguments (bitmasks), negates
	the result and bitwise ands it to the first argument (e.g. a register value).*/
	template<typename T, typename ...Args>
	constexpr T toggle_by_mask(T value, Args... args) {
		static_assert(impl::is_sensible_integral<T>::value);
		static_assert((impl::is_sensible_integral<Args>::value && ...));
		static_assert(sizeof...(Args), "You must specify at least some bit.");

		return value ^ (... | args);
	}

	/*Performs bitwise disjunction of subsequent arguments (bitmasks), negates
	the result and bitwise ands it to the first argument (e.g. a register value) INPLACE.*/
	template<typename T, typename ...Args>
	constexpr void toggle_by_mask(std::reference_wrapper<T> value, Args... args) {
		value.get() = toggle_by_mask(value.get(), args...);
	}

	//Toggles bits of 'value' with indices specified by subsequent arguments
	template<typename T, typename ...Args>
	constexpr T toggle_by_index(T value, Args... args) {
		return toggle_by_mask(value, (1 << args)...);
	}

	//Toggles bits of 'value' with indices specified by subsequent arguments INPLACE
	template<typename T, typename ...Args>
	constexpr void toggle_by_index(std::reference_wrapper<T> value, Args... args) {
		value.get() = toggle_by_index(value.get(), args...);
	}

	//Clears bits of 'value' using 'mask' and overwrites them with 'new_value'.
	//Both mask and new_value are shifted by specified number of bits
	template<typename T, typename U>
	constexpr T modify(T value, U mask, U new_value, int shift = 0) {
		static_assert(impl::is_sensible_integral<T>::value);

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

		/*Readonly proxy class mediating access to contiguous subsequence of bit of an integer type T

		Implicitly convertible to T (this implicit conversion reads and returns the underlying bitfield)
		It should be noted that the value is shifted before being returned.
		This way underlying bitfield behaves as if it started at the lsb*/
		template<typename T>
		struct bit_proxy {
			static_assert(impl::is_sensible_integral<T>::value, "Oh come on, gimme something sensible.");

			T const& value_;
			int const start_, length_;

			constexpr operator T() const {
				return (value_ >> start_) & bitmask_of_width<T>(length_);
			}
		};

		/*Proxy class allowing access and modification of specified contiguous subsequence of bits of given integer

		Implicitly convertible to T (this implicit conversion reads and returns the underlying value)

		Assignable from T. Such operation overwrites underlying bits using the new value (if assigned to bitfield is
		not wide enough, only the lowest bits of the assigned value are taken, the rest discarded*/
		template<typename T>
		struct mutable_bit_proxy {
			static_assert(impl::is_sensible_integral<T>::value, "Oh come on, gimme something sensible.");
			T& value_;
			int const start_, length_;

			constexpr operator T() const {
				return (value_ >> start_) & bitmask_of_width<T>(length_);
			}

			constexpr mutable_bit_proxy& operator=(T rhs) {
				auto const mask = bitmask_of_width<T>(this->length_);
				this->value_ = modify(this->value_, mask, static_cast<T>(rhs & mask), this->start_);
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
		static_assert(impl::is_sensible_integral<T>::value, "Oh come on, gimme something sensible.");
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
		[[nodiscard]] constexpr auto operator[](int index) const {
			return this->operator[](slice{ index, index });
		}

		//Accesses single underlying bit, allows mutation
		[[nodiscard]] constexpr auto operator[](int index) {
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

	inline namespace iterators {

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

			static constexpr int bit_count = std::numeric_limits<std::make_unsigned_t<value_type>>::digits;

			using argument_type = typename sliceable<use_reference, T>::storage_type;
		private:
			sliceable<use_reference, T> value_;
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
			[[nodiscard]] constexpr auto operator*() const { return value_.value() & (T{ 1 } << index_); }
			[[nodiscard]] constexpr auto operator*() { return value_.value() & (T{ 1 } << index_); }

			[[nodiscard]] constexpr auto operator[](difference_type n) const { return *(*this + n); } //TODO decide, what to do here (return bits/bitmasks etc)
			[[nodiscard]] constexpr auto operator[](difference_type n) { return  *(*this + n); }
		};

		/* Iterator type supporting iteration over separate bits using a range based for loop.
		Iteration runs over bitmasks (powers of two), not bit indices (e.g. 0 through 31)!
		For iteration over bit indices, see index_iterator

		Iteratively finds the least significant bit that has value equal to 'level' and returns it throught the * operator.
		Takes value to iterate over by value and thus modifications for the purpose of iteration do not propagate to external world.

		Example:
		for (int i : bitmask_iterator<int, 1>{0b1010'0101})
			//do something with i
		In this example, i goes through values 1, 4, 32 and 128 in this order. */
		template<typename T, int level = 1, bool use_reference = false>
		struct bitmask_iterator {
			static_assert(level == 1 || level == 0, "Level has to have a sensible value. If you find a bit with value 2, call me pls.");

			//Types necessary for std::iterator_traits
			using difference_type = std::ptrdiff_t;
			using value_type = std::remove_cv_t<T>;
			using reference = value_type;
			using iterator_category = std::bidirectional_iterator_tag;

			using underlying = bit_iterator<T, use_reference>;

			underlying iter_;

			//Returns a begin iterator for iteration over bits of given value
			[[nodiscard]] constexpr static auto begin_for(T value) {
				return bitmask_iterator{ underlying::begin_for(value) };
			}

			//Returns an end iterator for iteration over bits of given value
			[[nodiscard]] constexpr static auto end_for(T value) {
				return bitmask_iterator{ underlying::end_for(value) };
			}

			constexpr auto& operator++() {
				for (++iter_; iter_.index() < underlying::bit_count; ++iter_)
					if (bool(level == 1) == bool(*iter_))
						return *this;
				return *this;
			}

			constexpr auto& operator--() {
				for (--iter_; iter_.index() >= 0; --iter_)
					if (bool(level == 1) == bool(*iter_))
						return *this;
				return *this;
			}

			constexpr auto operator*() const {
				return *iter_;
			}

			constexpr bool operator!=(bitmask_iterator const& rhs) const {
				return iter_ != rhs.iter_;
			}
		};

		/* Iterator over separate bits of given value.
		Similar to bitmask_iterator, except that operator* returns index (e.g. 0 through 31 for 4 Byte integer) of current bit. */
		template<typename T, int level = 1, bool use_reference = false>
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

		/* Simple wrapper around integral value that is to be iterated over.
		Exposes begin and end iterators.
		Direction of iteration can be reversed using the reverse method.*/
		template<typename Iter>
		struct iterable_wrapper {
			Iter begin_, end_;

			[[nodiscard]] constexpr auto begin() const { return begin_; }
			[[nodiscard]] constexpr auto end()   const { return end_; }

			//Returns a wrapper containing reverse iterators to the same data
			[[nodiscard]] constexpr auto reverse() const {
				using RevIter = std::reverse_iterator<Iter>;
				return iterable_wrapper<RevIter>{RevIter{ end_ }, RevIter{ begin_ }};
			}
		};

		template<typename Iter>
		iterable_wrapper(Iter, Iter)->iterable_wrapper<Iter>;

		/*Helper functions constructing iterator types. See their respective documentation for more info.
		Returns a structure containing both the begin as well as end iterators. These iterators can be accessed
		using the begin and end member functions or as members of aggregate (using structured binding/member access).

		Allows the user to use the following syntax:
		for (int i : make_bitmask_iterator<1>(0xcafe'babe))
			; //do something with i

		Note that it is not neccessary to specify the type template argument as the underlying iterable type is deduced.*/

		template<typename Iter, typename T>
		constexpr auto make_iterable_wrapper_for(T value) {
			return iterable_wrapper{ Iter::begin_for(value), Iter::end_for(value) };
		}

		template<int level = 1, typename T>
		constexpr auto make_bitmask_iterator(T value) {
			return make_iterable_wrapper_for<bitmask_iterator<T, level, false>>(value);
		}

		template<int level = 1, typename T>
		constexpr auto make_index_iterator(T value) {
			return make_iterable_wrapper_for<index_iterator<T, level, false>>(value);
		}

		template<typename T>
		constexpr auto make_bit_iterator(T value) {
			return make_iterable_wrapper_for<bit_iterator<T, false>>(value);
		}

		//Alternative API for iteration

		//Tag types. Objects of these types are used for iteration configuration using the | operator

		//Iterate over set bits
		struct one_t {};
		//Iterate over cleared bits
		struct zero_t {};
		//Return indices of selected bits
		struct indices_t {};
		//Return bitmasks of selected bits
		struct bitmask_t {};

		constexpr inline one_t one;
		constexpr inline zero_t zero;
		constexpr inline indices_t indices;
		constexpr inline bitmask_t bitmask;

		namespace impl {

			//Type used for static dispatch of used iterator based on combination of template arguments
			template<typename T, typename Level, typename RetVal, bool use_reference>
			struct IteratorChoice { };

			template<typename T, typename Level, bool use_reference>
			struct IteratorChoice<T, Level, indices_t, use_reference> {
				using Iter = index_iterator<T, std::is_same_v<Level, one_t> ? 1 : 0, use_reference>;
			};

			template<typename T, typename Level, bool use_reference>
			struct IteratorChoice<T, Level, bitmask_t, use_reference> {
				using Iter = bitmask_iterator<T, std::is_same_v<Level, one_t> ? 1 : 0, use_reference>;
			};

			//Metaclass propagating though the chain of pipe operators 
			//Exposes begin and end iterators to given value. Type of iterators is selected based on user's wish
			template<bool use_reference, typename T, typename Level = one_t, typename RetVal = indices_t>
			struct PipeIterable : IteratorChoice<T, Level, RetVal, use_reference> {
				using typename IteratorChoice<T, Level, RetVal, use_reference>::Iter;
				using storage_type = std::conditional_t<use_reference, std::reference_wrapper<T>, T>;

				storage_type value_;

				constexpr auto begin() const {
					return Iter::start_for(value_);
				}

				constexpr auto end() const {
					return Iter::end_for(value_);
				}
			};
		}

		//Initiate readonly iteration over given value. 
		//Call to this function can be followed by | operators to customize the behaviour
		template<typename T>
		constexpr auto iterate(T value) {
			return impl::PipeIterable<false, T>(value);
		}

		//Initiate iteration over given value, allows its mutation.
		//Call to this function can be followed by | operators to customize the behaviour
		template<typename T>
		constexpr auto iterate_mutable(T& value) {
			return impl::PipeIterable<true, T>(value);
		}

		/* Modifies the mode of iteration.
		Supplying one_t or zero_t chooses which bits are selected by the iterator.
		Supplying indices_t or bitmask_t chooses whether index or bitmask of given bit is returned.*/
		template<typename T, typename Level, typename RetVal, typename NewStuff, bool use_reference>
		constexpr auto operator|(impl::PipeIterable<use_reference, T, Level, RetVal> const& lhs, NewStuff const& rhs) {
			if constexpr (std::is_same_v<NewStuff, one_t> || std::is_same_v<NewStuff, zero_t>)
				return impl::PipeIterable<use_reference, T, NewStuff, RetVal>{lhs.value_};

			else if constexpr (std::is_same_v<NewStuff, indices_t> || std::is_same_v<NewStuff, bitmask_t>)
				return impl::PipeIterable<use_reference, T, Level, NewStuff>{lhs.value_};

			else
				return;
		}

	} //end inline namespace iterators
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
		return ::ufsel::bit::set_by_index(0, 17, 16, 4, 2, 1, 3, 0, 8, 10) == 0b11'0000'0101'0001'1111;
	}

	constexpr bool test8() {
		return ::ufsel::bit::set_by_mask(0, 1 << 31, 1 << 27, 3 << 7) == 0x88'00'01'80;
	}

	constexpr bool test9() {
		return ::ufsel::bit::get_by_mask(0xcafe'babe, 0xff, 0xff << 16) == 0x00fe'00be;
	}

	constexpr bool test10() {
		return ::ufsel::bit::modify(0xcafe'babe, 0xff, 0xa5, 16) == 0xcaa5'babe;
	}

	constexpr bool test11() {
		return ::ufsel::bit::clear_by_index(0xb16'b00b5, 21) == 0xb14'b00b5;
	}

	constexpr bool test12() {
		return ::ufsel::bit::modify(0xb16'b00b5, 0xf, 0xa, 24) == 0xba6'b00b5;
	}

	constexpr bool test13() {
		return ::ufsel::bit::toggle_by_index(0xb16'b00b5, 23, 11, 10, 8) == 0xb1e'b0db5;
	}

	constexpr bool test14() {
		return ::ufsel::bit::toggle_by_mask(0xde5d'bee5, 10, 0xf << 20) == 0xdead'beef;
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
