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
#include <climits>
#include <iterator>
#include <bitset>
#include <utility>
#include <algorithm>
#include <cstdint>
#include <functional>
#include <bit>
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
	constexpr T bit(unsigned index) {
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
	// Returns object of type T with lower 'width' bits set and the rest cleared.
	// Does not check for pathological case with width==0 (invokes UB)
	template<typename T = machine_word>
	[[nodiscard]]
	constexpr T bitmask_of_width_unchecked(unsigned width) {
		return ((T{ 1 } << (width - 1)) - 1) << 1 | 1;
	}

	//Returns object of type T with lower 'width' bits set and the rest cleared
	template<typename T = machine_word>
	[[nodiscard]]
	constexpr T bitmask_of_width(unsigned width) {
		if (width == 0) return 0; //handle pathological case
		//We cannot use plain (1 << width) - 1, because shift by the width of type is undefined
		//Shift by zero is well defined. See standard 7.6.7 [expr.shift]
		return bitmask_of_width_unchecked(width);
	}

	//Returns object of type T with only bits from range [higher:lower] (inclusive) set, others cleared
	template<typename T = machine_word>
	[[nodiscard]]
	constexpr T bitmask_between(unsigned higher, unsigned lower) {
		unsigned const width = higher - lower + 1;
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
	constexpr T modify(T value, U mask, typename std::type_identity<U>::type new_value, unsigned shift = 0) {
		static_assert(impl::is_sensible_integral_v<T>);

		return (value & ~(mask << shift)) | (new_value << shift);
	}

	//Clears bits of 'value' using 'mask' and overwrites them with 'new_value' INPLACE.
	//Both mask and new_value are shifted by specified number of bits
	template<typename T, typename U>
	constexpr void modify(std::reference_wrapper<T> value, U mask, typename std::type_identity<U>::type new_value, unsigned shift = 0) {
		value.get() = modify(value.get(), mask, new_value, shift);
	}

	//Enters blocking loop until all bits specified by 'bitmask' are set
	template<typename T>
	constexpr void wait_until_set(T volatile const& reg, typename std::type_identity<T>::type bitmask) {
		while ((reg & bitmask) != bitmask) {}
	}

	//Enters blocking loop until all bits specified by 'bitmask' are cleared
	template<typename T>
	void wait_until_cleared(T volatile const& reg, typename std::type_identity<T>::type bitmask) {
		while ((reg & bitmask) != 0) {}
	}

	/*Type used to slice integers into bitfields of custom width and position
	Accepted by sliceable::operator[] that returns proxy to specified subsequence of bits*/
	struct slice {
		// Helper type allowing more type safe construction of bit::slice.
		// By using the upper_bound, using half-constructed bit::slices is avoided
		struct slice_upper_bound {
			unsigned upper;

			[[nodiscard]] constexpr slice operator,(unsigned lower) const {
				//Enables the syntax (12_to, 9) for creating slices with specific bounds
				return slice(lower, upper + 1 - lower);
			}
		};

		unsigned offset, width;

		//Expression sliceable[slice{start, num}] accesses bits [start+num-1 : start] of value stored in sliceable
		constexpr slice(unsigned offset, unsigned width) : offset{ offset}, width{ width } {}
		template<typename Field> //Generalized constructor for implicit conversion from things that have some notion of 'width' and 'offset'
		explicit constexpr slice(Field && field) : offset{ field.offset }, width{ field.width } {}

		[[nodiscard]] constexpr unsigned lower() const { return offset; }
		[[nodiscard]] constexpr unsigned higher() const { return offset + width - 1; }

		// Takes an integer containing a single block of set bits (e.g. a mask for some field in a MCU peripheral register)
		// and returns bit::slice corresponding to said bits.
		template<typename T>
		static constexpr slice for_mask(T value) {
			return slice(std::countr_zero(value), std::popcount(value));
		}
	};

	//Moves the slice object to the "left/right" in terms of bit indices. Internal offset member is
	//increased so that the slice object points to higer bits.
	constexpr slice operator<<(slice s, int offset) {
		s.offset += offset;
		return s;
	}
	constexpr slice operator>>(slice s, int offset) {
		s.offset -= offset;
		return s;
	}

	namespace impl {

		// Contains functionality shared between bit_proxy and mutable_bit_proxy
		template<typename UnderlyingT, typename ExpositionT = UnderlyingT>
		struct bit_proxy_base {
			static_assert(impl::is_sensible_integral_v<UnderlyingT>, "Oh come on, gimme something sensible.");
			//TODO consider asserting that UnderlyingT is underlying type for ExpositionT
			UnderlyingT & value_;
			unsigned const start_, length_;

			[[nodiscard]]
			constexpr UnderlyingT unshifted() const {
				unsigned const end = start_ + length_ - 1;
				return value_ & bitmask_between(end, start_);
			}

			[[nodiscard]]
			constexpr ExpositionT shifted() const {
				return static_cast<ExpositionT>((value_ >> start_) & bitmask_of_width<UnderlyingT>(length_));
			}

			[[nodiscard]]
			constexpr operator ExpositionT() const {
				return shifted();
			}
		};

		/*Readonly proxy class mediating access to contiguous subsequence of bits of an integer type UnderlyingT
		exposing them as value of type ExpositionT (typically a scopen enumeration or similar).

		Implicitly convertible to ExpositionT (this implicit conversion reads and returns the underlying bitfield)
		It should be noted that the value is shifted before being returned.
		This way underlying bitfield behaves as if it started at the lsb.*/
		template<typename UnderlyingT, typename ExpositionT = UnderlyingT>
		using bit_proxy = bit_proxy_base<UnderlyingT const, ExpositionT>;

		/*Proxy class allowing access and modification of specified contiguous subsequence of bits of given integer UnderlyingT
		using values of type ExpositionT (typically a scopen enumeration or similar).

		Implicitly convertible to T (this implicit conversion reads and returns the underlying value)

		Assignable from T. Such operation overwrites underlying bits using the new value (if assigned to bitfield is
		not wide enough, only the lowest bits of the assigned value are taken, the rest discarded*/
		template<typename UnderlyingT, typename ExpositionT = UnderlyingT>
		struct mutable_bit_proxy  : public bit_proxy_base<UnderlyingT, ExpositionT> {
			constexpr mutable_bit_proxy& operator=(ExpositionT const rhs) {
				auto const mask = bitmask_of_width<UnderlyingT>(this->length_);
				modify(std::ref(this->value_), mask, static_cast<UnderlyingT>(rhs) & mask, this->start_);
				return *this;
			}

			constexpr mutable_bit_proxy& operator=(mutable_bit_proxy const& rhs) {
				return *this = static_cast<ExpositionT>(rhs);
			}
		};

		template<typename Cont>
		struct bitset_proxy_base {
			Cont& cont_;
			unsigned const start_, length_;

			template<typename ExtractAs>
			[[nodiscard]]
			constexpr ExtractAs read() const {
				static_assert(std::is_integral_v<ExtractAs>, "Oh come on, gimme something sensible.");

				using value_type = typename Cont::value_type;
				using carry_type = typename std::common_type<ExtractAs, value_type>::type;


				constexpr unsigned element_width = sizeof(value_type) * 8; //number of bits in one element

				unsigned const last_bit = start_ + length_ - 1;
				unsigned const last_element_offset = last_bit / element_width;

				//*iter points to element where the first data to be extracted is
				auto iter = cont_.begin() + last_element_offset;
				unsigned const width_in_last = last_bit - last_element_offset * element_width + 1;

				if (length_ <= width_in_last) { //The whole field is contained within this single element. Handles boolean access as well
					//We shall read the value, shift it to the right so that the field aligns and then mask all unnecessary data
					value_type const shifted = *iter >> (width_in_last - length_);
					return shifted & bitmask_of_width<value_type>(length_);
				}

				//Now we know that the field spans multiple elements
				carry_type result = *iter & bitmask_of_width(width_in_last);

				unsigned remaining_bits = length_ - width_in_last;
				//Read data spanning whole elements
				if constexpr (sizeof(result) > sizeof(value_type)) {
					//Only in this case is it not UB to shift result by element_width. Good thing is that it actually is not normally required.
					//If this branch gets discarded, we can be sure that sizeof(result) <= sizeof(value_type) and hence at most two read 
					//accesses are sufficient to read the complete unaligned data.
					for (; remaining_bits >= element_width; remaining_bits -= element_width) {
						--iter;
						result = (result << element_width) | *iter;
					}
				}

				//Read the remaining unaligned bits
				if (remaining_bits)
					result = (result << remaining_bits) | (*iter & bitmask_of_width<value_type>(remaining_bits));

				return result;
			}

			template<typename ExtractAs>
			[[nodiscard]]
			constexpr operator ExtractAs() const {
				return read<ExtractAs>();
			}
		};

		template<typename Cont>
		struct bitset_proxy : public impl::bitset_proxy_base<Cont const> { };

		template<typename Cont>
		struct mutable_bitset_proxy : public impl::bitset_proxy_base<Cont> {

			using impl::bitset_proxy_base<Cont>::start_;
			using impl::bitset_proxy_base<Cont>::cont_;
			using impl::bitset_proxy_base<Cont>::length_;

			template<typename WriteAs>
			constexpr void write(WriteAs value) {
				static_assert(impl::is_sensible_integral_v<WriteAs>, "Oh come on, gimme something sensible.");

				using value_type = typename Cont::value_type;
				std::common_type_t<WriteAs, value_type> carry = value;

				constexpr unsigned element_width = sizeof(value_type) * 8; //number of bits in one element

				unsigned const first_element_offset = start_ / element_width;

				//*iter points to element where the first data to be written is
				auto iter = cont_.begin() + first_element_offset;
				unsigned const offset_in_first = start_ - first_element_offset * element_width;
				unsigned const width_in_first = element_width - offset_in_first;

				if (length_ <= width_in_first) {//The whole field is contained within this single element
					modify(std::ref(*iter), bitmask_of_width(length_), carry, offset_in_first);
					return; //We can return because it was already written
				}

				//Now we know that the field spans multiple elements.
				//Write bits in the first (unaligned) element
				modify(std::ref(*iter), bitmask_of_width(width_in_first), carry, offset_in_first);
				carry >>= width_in_first;
				++iter;

				unsigned remaining_bits = length_ - width_in_first;

				//Shifting T by sizeof(T) is UB, therefore we have to distinguish two cases
				if constexpr (sizeof(carry) > sizeof(value_type)) {
					//If sizeof(carry) <= element_width, it would be guaranteed that the value does not span more than 2 elements. Since we have already
					//written at least one bit in the previous element, we are sure that remaining_bits < element_width.
					//In the other case, we may need to enter a forloop so that all data is written

					//Write data spanning whole elements
					for (; remaining_bits >= element_width; remaining_bits -= element_width, ++iter) {
						*iter = carry;
						carry >>= element_width;
					}
				}


				//Write the remaining unaligned bits
				if (remaining_bits)
					modify(std::ref(*iter), bitmask_of_width(remaining_bits), carry);
			}

			template<typename WriteAs>
			constexpr mutable_bitset_proxy& operator=(WriteAs rhs) {
				write(rhs);
				return *this;
			}
		};

		template<typename T>
		struct is_specialization_of_bitset : std::false_type {};

		template<std::size_t N>
		struct is_specialization_of_bitset<std::bitset<N>> : std::true_type {};

		template<typename T>
		struct bitset_size { };

		template<std::size_t N>
		struct bitset_size<std::bitset<N>> {
			constexpr static std::size_t value = N;
		};

		constexpr std::array integer_widths {8,16,32,64};

		template<std::size_t N>
		concept is_valid_integer_width = std::ranges::find(impl::integer_widths, N) != std::end(impl::integer_widths);

		template<typename T>
		struct underlying_type_for_bitset { };

		template<std::size_t N> requires is_valid_integer_width<N>
		struct underlying_type_for_bitset<std::bitset<N>>{
		private:
			static constexpr auto deduce_storage_type() {
				constexpr std::size_t width = N;

				if constexpr (width == 8)
					return std::uint8_t{0};
				else if constexpr (width == 16)
					return std::uint16_t{0};
				else if constexpr (width == 32)
					return std::uint32_t{0};
				else if constexpr (width == 64)
					return std::uint64_t{0};
				else
					return; //results in deduction of void, shall not be reached (protected by the concept above)
			}
		public:
			using type = decltype(deduce_storage_type());
		};

		template<bool use_reference, typename T>
		struct deduce_sliceable_storage_type_for {
			using type = std::conditional_t<use_reference, std::reference_wrapper<T>, T>;
		};

		template<bool use_reference, std::size_t N>
		struct deduce_sliceable_storage_type_for<use_reference, std::bitset<N>> {
			static_assert(not use_reference, "Cannot make sliceable refer to underlying bits of std::bitset!");
			using type = typename underlying_type_for_bitset<std::bitset<N>>::type;
		};

		template<typename T>
		struct deduce_underlying_type_for {
			using type = T;
		};

		template<std::size_t N>
		struct deduce_underlying_type_for<std::bitset<N>> {
			using type = typename impl::underlying_type_for_bitset<std::bitset<N>>::type;
		};
	}

	/* Wraps a value of integral type T and exposes operator[] allowing bitwise slicing.

	Underlying integer is assigned during construction. It is either stored using local copy
	or a reference, depending on the value of template parameter 'use_reference'. If a reference is used
	and the underlying value is mutated, this modification propagates to the original integer object.*/
	template<bool use_reference, typename UnderlyingT = machine_word, typename ExpositionT = UnderlyingT>
	struct sliceable {
		//Object stores either an integer directly, or stores a reference wrapper.
		//Both the constructor's parameter and internal storage change type accordingly

		using underlying_type = typename impl::deduce_underlying_type_for<UnderlyingT>::type;
		using storage_type = typename impl::deduce_sliceable_storage_type_for<use_reference, UnderlyingT>::type;
		static_assert(impl::is_sensible_integral_v<underlying_type>);

		storage_type value_;

		explicit constexpr sliceable(storage_type val) : value_{ val } {}

		template<std::size_t N> requires requires {
			impl::is_specialization_of_bitset<UnderlyingT>::value;
			impl::is_valid_integer_width<N>;
		}
		explicit constexpr sliceable(std::bitset<N> const &val) : value_( val.to_ullong() ) {}

		//Accesses some contiguous subsequence of bits for reading only
		[[nodiscard]] constexpr impl::bit_proxy<underlying_type, ExpositionT> operator[](slice slice) const {
			return { value_, slice.offset, slice.width };
		}

		//Accesses some contiguous subsequence of bits, allows mutation
		[[nodiscard]] constexpr impl::mutable_bit_proxy<underlying_type, ExpositionT> operator[](slice slice) {
			return { value_, slice.offset, slice.width };
		}

		//Accesses single underlying bit, readonly
		[[nodiscard]] constexpr impl::bit_proxy<underlying_type, ExpositionT> operator[](unsigned index) const {
			return this->operator[](slice{ index, 1 });
		}

		//Accesses single underlying bit, allows mutation
		[[nodiscard]] constexpr impl::mutable_bit_proxy<underlying_type, ExpositionT> operator[](unsigned index) {
			return this->operator[](slice{ index, 1 });
		}

		//Returns whole stored value
		[[nodiscard]] constexpr underlying_type value() const {
			return value_;
		}

		//Returns whole stored value
		[[nodiscard]] constexpr operator underlying_type() const {
			return value();
		}

		// Changes the exposition type of sliceable
		template<typename NewExpositionType>
		[[nodiscard]] constexpr sliceable<use_reference, UnderlyingT, NewExpositionType> decode_as() const {
			return sliceable<use_reference, UnderlyingT, NewExpositionType>{value_};
		}
	};

	//Specialization of sliceable, takes integer by value. Preferred over direct specialization of sliceable
	template<typename UnderlyingT, typename ExpositionT>
	struct sliceable_value : public sliceable<false, UnderlyingT, ExpositionT> {
		using base = sliceable<false, UnderlyingT, ExpositionT>;
		using base::base;

		// Constructor from the base class to support syntax like
		// bit::sliceable_value casting_sliceable = normal_sliceable.decode_as<letters>();
		constexpr sliceable_value(base const& rhs) : sliceable_value(rhs.value_) {}
	};

	//Specialization of sliceable, takes integer by reference. Preferred over direct specialization of sliceable
	template<typename UnderlyingT, typename ExpositionT>
	struct sliceable_reference : public sliceable<true, UnderlyingT, ExpositionT> {
		using base = sliceable<true, UnderlyingT, ExpositionT>;
		using base::base;

		// Constructor from the base class to support syntax like
		// bit::sliceable_value casting_sliceable = normal_sliceable.decode_as<letters>();
		constexpr sliceable_reference(base const& rhs) : sliceable_reference(rhs.value_) {}
	};

	/* Takes a reference to a register, reads its value and internally creates a sliceable_value with this initial value.
	All bitwise accesses are forwarded to this sliceable_value which gets modified. The final value is written
	back into the register when lifetime of this object ends (during the destructor call). */
	template<typename UnderlyingT = machine_word, typename ExpositionT = UnderlyingT>
	struct sliceable_with_deffered_writeback : public sliceable_value<UnderlyingT, ExpositionT> {

		UnderlyingT& reg_reference_;

		constexpr sliceable_with_deffered_writeback(UnderlyingT& reg) : sliceable_value<UnderlyingT, ExpositionT>{reg}, reg_reference_{reg} {}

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

		// Changes the exposition type of sliceable
		template<typename NewExpositionType>
		[[nodiscard]] sliceable_with_deffered_writeback<UnderlyingT, NewExpositionType> decode_as() const {
			return sliceable_with_deffered_writeback<UnderlyingT, NewExpositionType>{*this};
		}
	};


	//Deduction guides for the two specializations of sliceable
	template<typename T>
	sliceable_value(T)->sliceable_value<T, T>;
	template<typename UnderlyingT, typename ExpositionT>
	sliceable_value(sliceable<false, UnderlyingT, ExpositionT>) -> sliceable_value<UnderlyingT, ExpositionT>;

	template<typename T>
	sliceable_reference(T&)->sliceable_reference<T, T>;
	template<typename UnderlyingT, typename ExpositionT>
	sliceable_reference(sliceable<true, UnderlyingT, ExpositionT>) -> sliceable_reference<UnderlyingT, ExpositionT>;

	//TODO document this
	template<typename Cont>
	struct sliceable_bitset {
		using value_type = typename Cont::value_type;

		Cont& container_;

		constexpr sliceable_bitset(Cont& val) : container_{ val } {}

		//Accesses some contiguous subsequence of bits for reading only
		[[nodiscard]] constexpr impl::bitset_proxy<Cont> operator[](slice slice) const {
			return { container_, slice.offset, slice.width };
		}

		//Accesses some contiguous subsequence of bits, allows mutation
		[[nodiscard]] constexpr impl::mutable_bitset_proxy<Cont> operator[](slice slice) {
			return { container_, slice.offset, slice.width };
		}

		//Accesses single underlying bit, readonly
		[[nodiscard]] constexpr impl::bitset_proxy<Cont> operator[](unsigned index) const {
			return this->operator[](slice{ index, 1 });
		}

		//Accesses single underlying bit, allows mutation
		[[nodiscard]] constexpr impl::mutable_bitset_proxy<Cont> operator[](unsigned index) {
			return this->operator[](slice{ index, 1 });
		}

		[[nodiscard]] constexpr Cont& data() {
			return container_;
		}
		[[nodiscard]] constexpr Cont const& data() const {
			return container_;
		}
	};
} //end namespace ufsel::bit

namespace ufsel {
	constexpr bit::slice::slice_upper_bound operator ""_to(unsigned long long higher) {
		return bit::slice::slice_upper_bound{static_cast<unsigned>(higher)};
	}
}
