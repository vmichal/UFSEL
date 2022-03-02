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
 * This header file contains tests for bit operations functionality of UFSEL library
 */

#include <numeric>
#include <functional>
#include <array>
#include <algorithm>

#include <ufsel/bit.hpp>

#include "helpers.hpp"

namespace ufsel::bit::tests {

	constexpr bool test1() {
		using namespace ufsel::bit::iter;
		int result = 0;

		for (unsigned i : make_index_iterator(0b1100'0011, lvl::ones))
			result += i;

		return result == 0 + 1 + 6 + 7;
	}

	constexpr bool test2() {

		constexpr unsigned test_value = 0xcafe'babe;
		using namespace ufsel::bit::iter;
		using iter = bitmask_iterator<decltype(test_value)>;
		return std::reduce(iter::begin_for(test_value), iter::end_for(test_value), 0u, std::plus<>{}) == test_value;
	}


	constexpr bool test3() {
		constexpr std::uint8_t value = 0b1010'0010;
		std::array<bool, 8> array{ {0} };

		using iter = ufsel::bit::iter::bitmask_iterator<decltype(value)>;
		std::copy(iter::begin_for(value), iter::end_for(value), array.begin());

		return !array[0] && array[1] && !array[2] && !array[3] && !array[4] && array[5] && !array[6] && array[7];
	}

	//TODO used for printing values of array
	//return std::index_sequence<array[0], array[1], array[2], array[3], array[4], array[5], array[6], array[7]>{};
	constexpr bool test4() {
		using namespace ufsel::bit::iter;
		constexpr std::uint8_t value = 0b1010'0010;
		std::array<bool, 8> array{ {0} };

		auto const iterable = make_proxy_iterator(value);

		std::copy(iterable.begin(), iterable.end(), array.begin());

		return !array[0] && array[1] && !array[2] && !array[3] && !array[4] && array[5] && !array[6] && array[7];
	}

	constexpr bool test5() {
		return true;
	}

	constexpr bool test6() {
		using namespace ufsel::bit::iter;
		constexpr std::uint8_t value = 0b1010'1111;
		std::array<bool, 8> array{ {0} };

		auto const iterator = make_proxy_iterator(value);

		std::copy(iterator.begin(), iterator.end(), array.begin());

		return array[0] && array[1] && array[2] && array[3] && !array[4] && array[5] && !array[6] && array[7];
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
		return bitmask(bit(0), bit(17), bit(16), bit(4), bit(2), bit(1), bit(3), bit(0), bit(8), bit(10)) == 0b11'0000'0101'0001'1111;
	}

	constexpr bool test8() {
		return ::ufsel::bit::bitmask(0, 1 << 31, 1 << 27, 3 << 7) == 0x88'00'01'80;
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
		return ::ufsel::bit::sliceable_value{ value } [31_to, 20 ] == 0xcaf;
	}

	constexpr bool test16() {
		unsigned value = 0;
		::ufsel::bit::sliceable_reference{ value } [ 7_to, 1 ] = 127;
		return value == 254;
	}

	constexpr bool test17() {
		std::uint16_t val = 0;
		::ufsel::bit::sliceable_value s{ val };
		s[1_to,0 ] = 0xf;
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

		val[ 15_to, 8 ] = val[ 47_to, 40 ];
		return val.value() == 0x12'34'56'78'00'00'56'00;
	}

	constexpr bool test20() {
		unsigned char c = 0;
		using namespace ::ufsel::bit;

		sliceable_reference r{ c };

		r[6_to, 4] = 0b1111;
		r[7_to, 6] = 10;

		return c == 0b1011'0000;
	}

	constexpr bool test21() {
		unsigned short s = 15;
		using namespace ::ufsel::bit;

		sliceable_value r{ s };

		r[3_to, 0] = 0xd;
		r[1_to, 0] = 18;

		return r == 0xe;
	}



	static_assert(test15());
	static_assert(test16());
	static_assert(test17());
	static_assert(test18());
	static_assert(test19());
	static_assert(test20());
	static_assert(test21());

	constexpr bool test22() {
		using namespace ufsel::bit;
		std::uint32_t reg = 0;
		{
			sliceable_with_deffered_writeback sliceable = reg;

			if (reg != 0) return false;
			sliceable[2_to, 0] = 0b101;
			if (reg != 0) return false;
		}
		return reg == 5;
	}

	constexpr bool test23() {
		using namespace ufsel;
		std::uint32_t faultStatus = 0;

		for ([[maybe_unused]] int const bitIndex : bit::make_index_iterator(faultStatus, bit::iter::lvl::ones)) {
			return false; //there shall not be any iteration, since the value has all bits cleared.
		}
		return true;
	}

	constexpr bool test24() {
		using namespace ufsel;
		std::array<std::uint8_t, 4> buffer{ {0xff, 0xff, 0xff, 0xff} };
		bit::sliceable_bitset sliceable{ buffer };

		sliceable[26_to, 3].write(0x555555);

		return buffer[0] == 0b1010'1111 && buffer[1] == 0b1010'1010 && buffer[2] == 0b1010'1010 && buffer[3] == 0b1111'1010;
	}

	constexpr bool test25() {
		using namespace ufsel;
		std::array<std::uint8_t, 4> buffer{ {0xff, 0xff, 0xff, 0xff} };
		bit::sliceable_bitset sliceable{ buffer };

		sliceable[27_to, 4].write(0x555555);
		return 0x555555 == sliceable[27_to, 4].read<std::uint32_t>();
	}

	static_assert(test22());
	static_assert(test23());
	static_assert(test24());
	static_assert(test25());

	constexpr bool test26() {
		auto const slice = slice::for_mask(bitmask_of_width(8) << 3);
		return slice.offset == 3 && slice.width == 8;
	}

	constexpr bool test27() {
		auto const slice = slice::for_mask(bitmask_of_width(17) << 12);
		return slice.offset == 12 && slice.width == 17;
	}

	static_assert(test26());
	static_assert(test27());

	// Test new exposition types of sliceable_*

	namespace test28 {

		enum class letters { A = 'A', B, C, D, E, F, G, H, I, J, K, L };
		static_assert(static_cast<std::uint8_t>(letters::L) == 'L', "Sanity check that the enumeration is written correctly.");

		// Make sure that sliceable_reference with different Exposition type is capable of modifying underlying bytes of storage.
		constexpr bool test() {
			using namespace ufsel;

			using underlying_t = std::uint32_t;
			underlying_t string = 0;

			bit::sliceable_reference normal_sliceable{string};
			static_assert(std::same_as<decltype(normal_sliceable[3_to, 0].shifted()), underlying_t>);

			bit::sliceable_reference casting_sliceable = normal_sliceable.decode_as<letters>();

			// Implicitly converting values from enumeration type to underlying bits
			casting_sliceable[ 7_to, 0]  = letters::H;
			casting_sliceable[15_to, 8]  = letters::E;
			casting_sliceable[23_to, 16] = letters::L;
			casting_sliceable[31_to, 24] = letters::I;

			return string == 'H' + ('E' << 8) + ('L' << 16) + ('I' << 24);
		}
	}
	static_assert(test28::test());

	// Test (de)composition of split register fields

	// Test that whenever the field mask and set of ones in the register value have empty
	// intersection, the field value is zero.
	constexpr bool test29() {
		return split_field{0}.register_to_value(0xff'ff'ff'ff) == 0;
	}

	constexpr bool test30() {
		return split_field{0xff'ff'ff'ff}.register_to_value(1) == 1;
	}

	constexpr bool test31a() {
		return split_field{0xf0}.register_from_value(13) == 13 << 4;
	}

	constexpr bool test31b() {
		return split_field{0b1100'0011}.register_from_value(0b1111) == 0b1100'0011;
	}

	constexpr bool test31c() {
		return split_field{0xff'00'00'ff}.register_from_value(140) == 140;
	}

	constexpr bool test31d() {
		return split_field{0xff'00'01'fe}.register_from_value(140) == 140 << 1;
	}

	constexpr bool test31e() {
		return split_field{0xff'00'ff'01}.register_from_value(0b111) == 0x301;
	}

	constexpr bool test31f() {
		return split_field{0xaa'aa'aa'aa}.register_from_value(0xff'ff'ff'ff) == 0xaa'aa'aa'aa;
	}

	constexpr bool test31g() {
		return split_field{0b1010'0101}.register_from_value(0b0110) == 0b0010'0100;
	}

	constexpr bool test31h() {
		return split_field{0b1010'0101}.register_to_value(0b1111'1111) == 0b1111;
	}

	constexpr bool test31i() {
		constexpr auto value = split_field{0b1111'1010'0101}.register_to_value(0b1010'1111'1111);
		return value == 0b1010'1111;
	}

	constexpr bool test32() {
		constexpr std::uint32_t field_mask     = 0b1010'0000'1111'0000;
		constexpr std::uint32_t register_value = 0b1000'0000'0001'1111;

		return split_field{field_mask}.register_to_value(register_value) == 0b10'0001;
	}

	constexpr bool test33() {
		constexpr std::uint32_t field_mask = 0b1010'0000'1111'0000;
		constexpr std::uint32_t field_value = 0b111'000;

		auto const reg_value = split_field{field_mask}.register_from_value(field_value);
		return split_field{field_mask}.register_to_value(reg_value) == field_value;
	}

	static_assert(test29());
	static_assert(test30());
	static_assert(test31a());
	static_assert(test31b());
	static_assert(test31c());
	static_assert(test31d());
	static_assert(test31e());
	static_assert(test31f());
	static_assert(test31g());
	static_assert(test31h());
	static_assert(test31i());
	static_assert(test32());
	static_assert(test33());



} //end namespace ufsel::bit::tests
