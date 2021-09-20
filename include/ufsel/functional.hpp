#pragma once

/*
 * eForce UFSEL - Utility FSE Library
 *
 * Written by Vojtech Michal
 *
 * Copyright (c) 2021 eForce FEE Prague Formula
 *
 * =====================================================
 *
 * This header file wraps various useful stuff related to function manipulation and callbacks.
 */

#if !defined(UFSEL_FUNCTIONAL)
#error You must not include this file without including the Functional cmake module. 
#endif

#include <type_traits>
#include <functional>
#include <tuple>

namespace ufsel::functional {

	// Function objects mutating the single argument
	constexpr auto pre_inc  = [](auto && x) { ++x; };
	constexpr auto pre_dec  = [](auto && x) { --x; };
	constexpr auto post_inc = [](auto && x) { x++; };
	constexpr auto post_dec = [](auto && x) { x--; };
	constexpr auto dereference = [](auto && x) { return *x; };

	constexpr auto always_true = []{ return true; };
	constexpr auto always_false = []{ return false; };
	constexpr auto noop = []{ };

	/*Accepts a callable and an optional list of arguments and performs such invocation when the object's lifetime ends.
	Useful for cleanup routines, as destructors are guaranteed to be executed at the end of scope. */
	template<typename Callback, typename ...Args>
	class call_at_scope_exit {
		static_assert(std::is_invocable_v<Callback, Args...>, "Given callable and arguments are incompatible for invocation.");

		Callback callback_;
		std::tuple<Args...> args_;
		bool active_ = true; //always enabled by default

	public:
		explicit call_at_scope_exit(Callback && c, Args &&... args) : callback_{std::forward<Callback>(c)}, args_{std::forward<Args>(args)...} {}
		~call_at_scope_exit() { if (active_) std::apply(callback_, args_); }

		void enable(bool do_enable) { active_ = do_enable; }
	};
	

} //end namespace ufsel::functional
