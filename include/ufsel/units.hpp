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
 * This header file wraps types and functions manipulating physical units - temperatures, voltages etc.
 */

#if !defined(UFSEL_UNITS)
#error You must not include this file without including the Units cmake module. 
#endif

#include <cstdint>
#include <limits>

#include <type_traits>
#include <cstdint>

namespace ufsel::units {

 /* Base type for all quantities. Defines arithmetic and relational operators. */
	template<typename Storage, typename Derived>
	struct Quantity {

		using underlying = Storage;
		underlying raw_value;

		constexpr friend bool operator< (Derived lhs, Derived rhs) { return lhs.raw_value < rhs.raw_value; }
		constexpr friend bool operator> (Derived lhs, Derived rhs) { return lhs.raw_value > rhs.raw_value; }
		constexpr friend bool operator==(Derived lhs, Derived rhs) { return lhs.raw_value == rhs.raw_value; }
		constexpr friend bool operator!=(Derived lhs, Derived rhs) { return lhs.raw_value != rhs.raw_value; }
		constexpr friend bool operator>=(Derived lhs, Derived rhs) { return lhs.raw_value >= rhs.raw_value; }
		constexpr friend bool operator<=(Derived lhs, Derived rhs) { return lhs.raw_value <= rhs.raw_value; }

		constexpr Derived operator- () const {
			static_assert(std::is_signed_v<underlying>, "Underlying type must be signed to apply unary minus operator.");
			return { static_cast<underlying>(-raw_value) };
		}

		constexpr Derived  operator+ (Derived rhs) const { return {{ static_cast<underlying>(raw_value + rhs.raw_value) }}; }
		constexpr Derived  operator- (Derived rhs) const { return {{ static_cast<underlying>(raw_value - rhs.raw_value) }}; }
		constexpr Derived& operator+=(Derived rhs) { raw_value += rhs.raw_value; return static_cast<Derived&>(*this); }
		constexpr Derived& operator-=(Derived rhs) { raw_value -= rhs.raw_value; return static_cast<Derived&>(*this); }

		template<typename Scalar> constexpr friend Derived operator* (Scalar s, Quantity q) { return {{ static_cast<underlying>(q.raw_value * s) }}; }
		template<typename Scalar> constexpr friend Derived operator* (Quantity q, Scalar s) { return {{ static_cast<underlying>(q.raw_value * s) }}; }

		template<typename Scalar> constexpr std::enable_if_t<std::is_arithmetic_v<Scalar>, Derived>
			operator/ (Scalar s) const { return { static_cast<underlying>(raw_value / s) }; }
			constexpr float    operator/ (Quantity q) const { return raw_value / static_cast<float>(q.raw_value); }

			template<typename Scalar> constexpr Derived& operator*=(Scalar s) { raw_value *= s; return static_cast<Derived&>(*this); }
			template<typename Scalar> constexpr Derived& operator/=(Scalar s) { raw_value /= s; return static_cast<Derived&>(*this); }

	};

	struct InformationSize : public Quantity<std::uint32_t, InformationSize> {
		//Internally stores storage size in bytes

		constexpr static InformationSize fromBytes  (underlying bytes) { return {{ bytes }}; }
		constexpr static InformationSize fromKibiBytes(underlying KiB) { return {{ KiB << 10 }}; }
		constexpr static InformationSize fromMebiBytes(underlying MiB) { return {{ MiB << 20 }}; }

		constexpr underlying toBytes()     const { return raw_value; }
		constexpr underlying toKibiBytes() const { return raw_value >> 10; }
		constexpr float      toMebiBytes() const { return raw_value / float(1 << 20); }
	};

	struct Voltage : public Quantity<int, Voltage> {
		//Internally stores voltage in microvolts

		template<typename T>
		constexpr static Voltage fromVolts(T volts) { return {{ static_cast<underlying>(volts * 1'000'000) }}; }
		constexpr static Voltage fromMillivolts(underlying millivolts) { return {{ millivolts * 1000 }}; }
		constexpr static Voltage fromMicrovolts(underlying uV) { return {{ uV }}; }

		constexpr underlying toMicrovolts() const { return raw_value; }
		constexpr underlying toMillivolts() const { return raw_value / 1000; }
		constexpr underlying toTenthsMillivolt() const { return raw_value / 100; }
		constexpr float toVolts() const { return raw_value / 1'000'000.0f; }

	};

	struct Torque : public Quantity<int, Torque> {
		//Internally stores voltage in millionths of newtonmeter

		template<typename T>
		constexpr static Torque fromNewtonmeter(T Nm) { return {{ static_cast<underlying>(Nm * 1'000'000) }}; }

		constexpr float toNewtonmeters() const { return raw_value / 1'000'000.0f; }
	};

	struct Current : public Quantity<int, Current> {
		//Internally stores current in microamperes

		template<typename T>
		constexpr static Current fromAmps(T amps) { return {{ static_cast<underlying>(amps * 1'000'000) }}; }
		constexpr static Current fromMilliamps(int milliamps) { return {{ milliamps * 1'000 }}; }
		constexpr static Current fromMicroamps(int micro) { return {{ micro }}; }

		constexpr int   toMicroamps() const { return raw_value; }
		constexpr int   toMilliamps() const { return raw_value / 1000; }
		constexpr float toAmps() const { return raw_value / 1'000'000.0f; }
	};

	/*Simple structure wrapping a short integer representing temperature in degrees of the centigrade scale.
		It should be prefered over plain ints throughout the codebase. Only right before transmission is it
		allowed to convert Celsius to CAN protocol temperature encoding with supplied member function.*/
	struct Temperature : Quantity<short, Temperature> {
		//Internally stores temperature in tenths of degree centigrade

		template<typename T>
		constexpr static Temperature fromDegC(T degrees) { return {{ static_cast<underlying>(degrees * 10) }}; }
		template<typename T>
		constexpr static Temperature fromKelvins(T K) { return {{ static_cast<underlying>(K * 10 - 273.15f * 10) }}; }

		constexpr int toDegC() const { return raw_value / 10; }
		constexpr int toTenthDegC() const { return raw_value; }

		constexpr float toKelvins() const { return raw_value / 10.0f + 273.15f; }
	};

	/*Simple structure for transforming voltage to units of illumination (lux)  */
	struct Light : Quantity<unsigned, Light> {
		//Stores values in units of lux

		//Illuminance maximum value
		constexpr static uint32_t direct_sunlight_illuminance = 75000;

		template<typename T> 
		constexpr static Light fromLux(T illumination) { return {{ static_cast<underlying>(illumination) }}; }

		constexpr unsigned toLux() const { return raw_value; }
		template<typename T>
		constexpr T percentIlluminance() const { return static_cast<T>(toLux()) * 100 / direct_sunlight_illuminance; }

	};

	/* Stores duration information within the codebase. Allows arithmetic operations like plain ints, but contains
		information about the unit and thus shall be prefered. */
	template<typename T>
	struct GenericDuration : Quantity<T, GenericDuration<T>> {
		//Internally stores duration in milliseconds

		constexpr static GenericDuration fromMilliseconds(unsigned millis) { return {{ millis }}; }
		constexpr static GenericDuration fromSeconds(unsigned seconds) { return {{ seconds * 1'000 }}; }
		constexpr static GenericDuration fromMinutes(unsigned minutes) { return {{ minutes * (1'000 * 60) }}; }

		constexpr T     toMilliseconds() const { return this->raw_value; }
		constexpr float      toSeconds() const { return this->raw_value / 1000.0f; }
		constexpr float      toMinutes() const { return this->raw_value / (1000.0f * 60); }

		template<typename Rhs> constexpr bool operator==(GenericDuration<Rhs> rhs) const { return this->raw_value == rhs.raw_value; }
		template<typename Rhs> constexpr bool operator!=(GenericDuration<Rhs> rhs) const { return this->raw_value != rhs.raw_value; }
		template<typename Rhs> constexpr bool operator<=(GenericDuration<Rhs> rhs) const { return this->raw_value <= rhs.raw_value; }
		template<typename Rhs> constexpr bool operator>=(GenericDuration<Rhs> rhs) const { return this->raw_value >= rhs.raw_value; }
		template<typename Rhs> constexpr bool operator <(GenericDuration<Rhs> rhs) const { return this->raw_value < rhs.raw_value; }
		template<typename Rhs> constexpr bool operator >(GenericDuration<Rhs> rhs) const { return this->raw_value > rhs.raw_value; }

		template<typename Dest> //Conversion operator for converting between GenericDurations
		operator GenericDuration<Dest>() const { return { static_cast<Dest>(this->raw_value) }; } //TODO make explicit if sizeof(Dest) < sizeof(T)
	};
	static_assert(sizeof(unsigned) == sizeof(std::uint32_t), "For backwards compatibility");

	using Duration = GenericDuration<unsigned>;
	using LongDuration = GenericDuration<std::uint64_t>;

	/* Wraps raw frequency in hertz and offers conversion to period. */
	struct Frequency : Quantity<unsigned, Frequency> {
		//internally stores frequency in hertz

		template<typename T>
		constexpr static Frequency fromHertz(T hz) { return {{ static_cast<underlying>(hz) }}; }
		template<typename T>
		constexpr static Frequency fromKiloHertz(T kHz) { return {{ static_cast<underlying>(kHz*1000) }}; }
		template<typename T>
		constexpr static Frequency fromMegaHertz(T MHz) { return {{ static_cast<underlying>(MHz*1'000'000) }}; }

		constexpr underlying toHertz() const { return raw_value; }

		constexpr Duration period() const { return Duration::fromMilliseconds(1'000 / raw_value); }
	};

	struct Power : Quantity<signed, Power> {
		//internally stores power in watts

		static constexpr Power fromWatts(signed power) { return { {power} }; }
		static constexpr Power fromKilowatts(signed power) { return {{ power * 1'000 }}; }

		constexpr signed toWatts() const { return raw_value; }
		constexpr signed toKilowatts() const { return raw_value / 1'000; }

	};

	struct Energy : Quantity<unsigned, Energy> {
		//internally stores energy in joules

		static constexpr Energy fromJoules       (unsigned energy) { return {{ energy }}; }
		static constexpr Energy fromKilojoules   (unsigned energy) { return {{ energy * 1'000 }}; }
		static constexpr Energy fromWattHours    (unsigned energy) { return {{ energy * 3'600 }}; }
		static constexpr Energy fromKilowattHours(unsigned energy) { return {{ energy * 3'600'000 }}; }

		constexpr unsigned toJoules()        const { return raw_value; }
		constexpr unsigned toKilojoules()    const { return raw_value / 1'000; }
		constexpr unsigned toWattHours()     const { return raw_value / 3'600; }
		constexpr    float toKilowattHours() const { return raw_value / 3'600'000.f; }

	};

	struct Resistance : Quantity<unsigned, Resistance> {
		//internally stores resistance in milliohms

		static constexpr Resistance fromMilliohms(unsigned resistance) { return { {resistance} }; }
		static constexpr Resistance fromOhms	 (unsigned resistance) { return { {resistance * 1'000} }; }
		static constexpr Resistance fromKiloohms (unsigned resistance) { return { {resistance * 1'000'000} }; }
		static constexpr Resistance fromMegaohms (unsigned resistance) { return { {resistance * 1'000'000'000} }; }

		constexpr unsigned toMilliohms() const { return raw_value; }
		constexpr unsigned toOhms() 	 const { return raw_value / 1'000; }
		constexpr unsigned toKiloohms()  const { return raw_value / 1'000'000; }
		constexpr    float toMegaohms()  const { return raw_value / 1'000'000'000.f; }

	};

	struct Capacity : Quantity<signed, Capacity> {
		// Internally stores capacity in nanofarads

		static constexpr Capacity fromNanofarads(signed nF) { return {{nF}}; }
		static constexpr Capacity fromMicrofarads(signed uF) { return {{uF * 1'000}}; }
		static constexpr Capacity fromMillifarads(signed mF) { return {{mF * 1'000'000}}; }

		constexpr signed toNanofarads() const { return raw_value; }
		constexpr signed toMicrofarads() const { return raw_value / 1'000; }
		constexpr signed toMillifarads() const { return raw_value / 1'000'000; }
		constexpr float toFarads() const { return raw_value / 1'000'000'000.0f; }
	};

	struct Pressure : Quantity<unsigned, Pressure> {
		//internally stores pressure in pascals

		static constexpr Pressure fromPascals(unsigned pa) { return { pa }; }
		static constexpr Pressure fromKilopascals(unsigned kpa) { return { kpa * 1000 }; }

		constexpr unsigned toPascals() const { return raw_value; }
		constexpr unsigned toKilopascals() const { return raw_value / 1000; }
	};

	namespace literals {

		constexpr Pressure operator""_Pa(unsigned long long pa) { return Pressure::fromPascals(pa); }
		constexpr Pressure operator""_kPa(unsigned long long kpa) { return Pressure::fromKilopascals(kpa); }

		constexpr Resistance operator""_mOhm(unsigned long long resistance) { return Resistance::fromMilliohms(resistance); }
		constexpr Resistance operator""_Ohm(unsigned long long resistance) { return Resistance::fromOhms(resistance); }
		constexpr Resistance operator""_kOhm(unsigned long long resistance) { return Resistance::fromKiloohms(resistance); }
		constexpr Resistance operator""_MOhm(unsigned long long resistance) { return Resistance::fromMegaohms(resistance); }

		constexpr Power operator""_W(unsigned long long power) { return Power::fromWatts(power); }
		constexpr Power operator""_kW(unsigned long long power) { return Power::fromKilowatts(power); }

		constexpr Energy operator""_J  (unsigned long long energy) { return Energy::fromJoules       (energy); }
		constexpr Energy operator""_kJ (unsigned long long energy) { return Energy::fromKilojoules   (energy); }
		constexpr Energy operator""_Wh (unsigned long long energy) { return Energy::fromWattHours    (energy); }
		constexpr Energy operator""_kWh(unsigned long long energy) { return Energy::fromKilowattHours(energy); }

		constexpr Frequency operator""_Hz(unsigned long long freq) { return Frequency::fromHertz(freq); }
		constexpr Frequency operator""_kHz(unsigned long long freq) { return Frequency::fromKiloHertz(freq); }
		constexpr Frequency operator""_MHz(unsigned long long freq) { return Frequency::fromMegaHertz(freq); }

		constexpr Duration operator""_ms(unsigned long long dur) { return Duration::fromMilliseconds(dur); }
		constexpr Duration operator""_s(unsigned long long dur) { return Duration::fromSeconds(dur); }
		constexpr Duration operator""_min(unsigned long long dur) { return Duration::fromMinutes(dur); }

		constexpr Temperature operator""_degC(unsigned long long temp) { return Temperature::fromDegC(temp); }
		constexpr Temperature operator""_K(unsigned long long temp) { return Temperature::fromKelvins(temp); }

		constexpr Voltage operator""_V(unsigned long long voltage) { return Voltage::fromVolts(voltage); }
		constexpr Voltage operator""_mV(unsigned long long voltage) { return Voltage::fromMillivolts(voltage); }

		constexpr Torque operator""_Nm(long double Nm) { return Torque::fromNewtonmeter(Nm); }
		constexpr Torque operator""_Nm(unsigned long long Nm) { return Torque::fromNewtonmeter(Nm); }

		constexpr Current operator""_A(unsigned long long current) { return Current::fromAmps(current); }
		constexpr Current operator""_mA(unsigned long long current) { return Current::fromMilliamps(current); }
		constexpr Current operator""_uA(unsigned long long current) { return Current::fromMicroamps(current); }

		constexpr Capacity operator""_nF(unsigned long long capacity) { return Capacity::fromNanofarads( capacity); }
		constexpr Capacity operator""_uF(unsigned long long capacity) { return Capacity::fromMicrofarads(capacity); }
		constexpr Capacity operator""_mF(unsigned long long capacity) { return Capacity::fromMillifarads(capacity); }

		constexpr Light operator""_lx(unsigned long long illuminantion) { return Light::fromLux(illuminantion); }

		constexpr InformationSize operator""_B   (unsigned long long size) {return InformationSize::fromBytes    (size); }
		constexpr InformationSize operator""_KiB (unsigned long long size) {return InformationSize::fromKibiBytes(size); }
		constexpr InformationSize operator""_MiB (unsigned long long size) {return InformationSize::fromMebiBytes(size); }

		static_assert(393_V - 394_V < 0_V, "Sanity check of unit arithmetic.");

	} //end namespace literals

} //end namespace ufsel::units

//Customization points. Conditionally imports all units to global namespace
#ifdef UFSEL_USING_UNIT_LITERALS
using namespace ufsel::units::literals;
#endif

#ifdef UFSEL_USING_UNITS
using namespace ufsel::units;
#endif
