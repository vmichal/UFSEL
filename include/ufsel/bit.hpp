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


#include "bit_iterator.hpp"
#include "bit_operations.hpp"

namespace ufsel::bit {

	// TODO find a good place for this. Putting it into bit_operations.hpp causes circular dependency.

	template<typename T = machine_word>
	struct split_field {
		T field_mask;

		// There exsists an alternative implementation with functions in the deactivated
		// branch of this conditional compilation.
		// TODO find out why it doesn't compile and what to do with it...
#if 0

		[[nodiscard]]
		constexpr T register_from_value(std::integral auto value) const {
			// Assume that all bits of the field are to be set. Traverse all bits of field value
			// and clear bits of mask corresponding to cleared bits of value

			// Iterate over set bits in mask, returning bit proxy each time
			auto iter_over_value = (iterate(value) | iter::lvl::all_bits | iter::dir::fromLSB | iter::ret::bitmasks).begin();

			T mutable_mask_copy = field_mask;
			for (auto bit_proxy : iterate_mutable(mutable_mask_copy) | iter::lvl::ones | iter::dir::fromLSB | iter::ret::proxy) {
				// If the i-th bit (lsb has index 0) of new field value is cleared, clear
				// the i-th set bit in mask (i.e. the i-th bit of register field)
				if (*iter_over_value)
					bit_proxy = 0;
				++iter_over_value;
			}
			return mutable_mask_copy;
		}

		[[nodiscard]]
		constexpr T register_to_value(std::integral auto reg) const {
			// Assume that the value of register field has all bits zero by default.
			// Go through set bits of field_mask (identifying bits belonging to this register)
			// and if i-th bit of field is set, set the i-th bit of intermediate value.
			// When all bits of the field have been visited, the result contains value of this register.
			T result = 0;
			auto iter_over_result = (iterate_mutable(result) | iter::lvl::all_bits | iter::ret::proxy | iter::dir::fromLSB).begin();

			for (auto const bitmask : iterate(field_mask) | iter::lvl::ones | iter::ret::bitmasks | iter::dir::fromLSB) {
				if (reg & bitmask)
					*iter_over_result = 1;
				++iter_over_result;
			}

			return result;
		}

#else


		[[nodiscard]]
		constexpr T register_from_value(std::integral auto value) const {
			// Assume that all bits of the field are to be set. Traverse all bits of field value
			// and clear bits of mask corresponding to cleared bits of value

			T mutable_mask_copy = field_mask;
			std::make_unsigned_t<decltype(value)> value_bitmask = 1;
			for (std::make_unsigned_t<T> field_bitmask = 1; field_bitmask; field_bitmask <<=1) {
				if (field_mask & field_bitmask) {
					// This bit belongs to the field
					if ((value & value_bitmask) == 0)
						//and it has to be cleared
						mutable_mask_copy &= ~field_bitmask;
					value_bitmask <<= 1;
				}
			}
			return mutable_mask_copy;
		}

		[[nodiscard]]
		constexpr T register_to_value(std::integral auto reg) const {
			// Assume that the value of register field has all bits zero by default.
			// Go through set bits of field_mask (identifying bits belonging to this register)
			// and if i-th bit of field is set, set the i-th bit of intermediate value.
			// When all bits of the field have been visited, the result contains value of this register.
			T result = 0;

			std::make_unsigned_t<decltype(reg)> result_bitmask = 1;

			for (std::make_unsigned_t<T> field_bitmask = 1; field_bitmask; field_bitmask <<= 1) {
				if (field_mask & field_bitmask) {
					if (reg & field_bitmask)
						result |= result_bitmask;

					result_bitmask <<= 1;
				}
			}

			return result;
		}
#endif
	};

	// Deduction guide for split_field
	template<typename T>
	split_field(T) -> split_field<T>;


} //end namespace ufsel::bit

