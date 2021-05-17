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

namespace ufsel::functional {

	/*Accepts a callable and an optional list of arguments and performs such invocation when the object's lifetime ends.
	Useful for cleanup routines, as destructors are guaranteed to be executed at the end of scope. */
	template<typename Callback, typename ...Args>
	class call_at_scope_exit {
		static_assert(std::is_invocable_v<Callback, Args...>, "Given callable and arguments are incompatible for invocation.");

		Callback callback_;
		std::tuple<Args...> args_;

	public:
		call_at_scope_exit(Callback && c, Args &&... args) : callback_{std::forward<Callback>(c)}, args_{std::forward<Args>(args)...} {}
		~call_at_scope_exit() { std::apply(callback_, args_); }
	};


} //end namespace ufsel::functional