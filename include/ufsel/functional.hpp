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

#include "traits.hpp"
#include "time.hpp"

namespace ufsel::functional {

	// Function objects mutating the single argument
	constexpr auto pre_inc  = [](auto && x) { ++x; };
	constexpr auto pre_dec  = [](auto && x) { --x; };
	constexpr auto post_inc = [](auto && x) { x++; };
	constexpr auto post_dec = [](auto && x) { x--; };
	constexpr auto dereference = [](auto && x) -> decltype(auto) { return *x; };

	constexpr auto always_true = []{ return true; };
	constexpr auto always_false = []{ return false; };
	constexpr auto noop = []{ };

	/*Accepts a callable and an optional list of arguments and performs such invocation when the object's lifetime ends.
	Useful for cleanup routines, as destructors are guaranteed to be executed at the end of scope. */
	template<typename Function, typename ...Args>
	requires std::invocable<Function, Args...>
	class call_at_scope_exit {
		Function callback_;
		std::tuple<Args...> args_;
		bool active_ = true; //always enabled by default

	public:
		constexpr explicit call_at_scope_exit(Function && c, Args &&... args) : callback_{std::forward<Function>(c)}, args_{std::forward<Args>(args)...} {}
		constexpr ~call_at_scope_exit() { if (active_) std::apply(callback_, args_); }

		constexpr void enable(bool do_enable) { active_ = do_enable; }
		[[nodiscard]]
		constexpr bool enabled() const { return active_; }
	};

	namespace detail {
		// Returns true when (vaguely written) the expression fun(tuple[i]) makes sense for all i in ints...
		template<typename Fun, typename TupleT, std::size_t ... ints>
		consteval bool test_invocability_on_each_elem(std::index_sequence<ints...>) {
			// Referenced by the concept from enclosing namespace, needed as an extra level of indirection to allow deduction of pack ints...
			return (std::invocable<Fun, std::tuple_element_t<ints, std::remove_cvref_t<TupleT>>> && ...);
		}
	}

	// Satisfied iff Fun is single-argument function invocable with each element element of the TupleT
	template<typename Fun, typename TupleT>
	concept invocable_on_each_elem = detail::test_invocability_on_each_elem<Fun, TupleT>(traits::index_sequence_for_tuple_t<TupleT>{});

	// Returns a tuple of passed arguments, but preserves cv and ref qualifiers
	template<typename ... Types>
	constexpr std::tuple<Types...> perfectly_forward_tuple(Types&&... types) {
		return {std::forward<Types>(types)...};
	}

	namespace detail {
		template<typename TupleT, typename Fun, std::size_t ... ints>
		requires traits::can_use_index_sequence<TupleT, std::index_sequence<ints...>> && invocable_on_each_elem<Fun, TupleT>
		constexpr auto transform_tuple(TupleT && tuple, Fun && fun, std::index_sequence<ints...>_) {
			return perfectly_forward_tuple(std::invoke(std::forward<Fun>(fun), std::get<ints>(tuple)) ...);
		}

		template<typename TupleA, typename TupleB, typename Fun, std::size_t ... ints>
		requires traits::can_use_index_sequence<TupleA, std::index_sequence<ints...>> && traits::can_use_index_sequence<TupleB, std::index_sequence<ints...>>
		constexpr auto transform_tuples(TupleA && a, TupleB && b, Fun && fun, std::index_sequence<ints...>_) {
			return perfectly_forward_tuple(std::invoke(std::forward<Fun>(fun), std::get<ints>(a), std::get<ints>(b)) ...);
		}

		template<typename TupleT, typename Fun, std::size_t ... ints>
		requires traits::can_use_index_sequence<TupleT, std::index_sequence<ints...>> && invocable_on_each_elem<Fun, TupleT>
		constexpr void mutate_tuple(TupleT && tuple, Fun && fun, std::index_sequence<ints...>_) {
			return (std::invoke(std::forward<Fun>(fun), std::get<ints>(tuple)), ...);
		}

		template<typename TupleT, typename Fun,typename ElemT, typename Projection, std::size_t ... ints>
		requires traits::can_use_index_sequence<TupleT, std::index_sequence<ints...>> && invocable_on_each_elem<decltype(std::bind_front(std::declval<Fun>(),std::declval<ElemT>())), TupleT>
		constexpr auto reduce_over_tuple(TupleT && tuple, Fun && fun, ElemT init, Projection && proj, std::index_sequence<ints...>_) {
			return ((init = std::invoke(std::forward<Fun>(fun), std::move(init), std::get<ints>(tuple))), ...);
		}
	}

	template<typename TupleT, typename Fun>
	constexpr auto transform_tuple(TupleT && tuple, Fun && fun) {
		return detail::transform_tuple(std::forward<TupleT>(tuple), std::forward<Fun>(fun), traits::index_sequence_for_tuple_t<TupleT>{});
	}

	template<typename TupleA, typename TupleB, typename Fun>
	constexpr auto transform_tuples(TupleA && tupleA, TupleB && tupleB, Fun && fun) {
		return detail::transform_tuples(std::forward<TupleA>(tupleA), std::forward<TupleB>(tupleB), std::forward<Fun>(fun), traits::index_sequence_for_tuple_t<TupleB>{});
	}

	template<typename TupleT, typename Fun>
	constexpr void mutate_tuple(TupleT && tuple, Fun && fun) {
		detail::mutate_tuple(std::forward<TupleT>(tuple), std::forward<Fun>(fun), traits::index_sequence_for_tuple_t<TupleT>{});
	}

	template<typename TupleT, typename ElemT, typename Fun, typename Proj = std::identity>
	constexpr auto reduce_over_tuple(TupleT && tuple, Fun && fun, ElemT &&init, Proj && projection = {}) {
		return detail::reduce_over_tuple(std::forward<TupleT>(tuple), std::forward<Fun>(fun), std::forward<ElemT>(init), std::forward<Proj>(projection), traits::index_sequence_for_tuple_t<TupleT>{});
	}

	namespace detail {
		// Like std::tuple_size, but supports any type T. If the specialization std::tuple_size<T> does not exist,
		// the size is 1 (T is not tuple-like and does not contain any other tuple-like elements)
		template<typename T>
		struct generalized_tuple_size {
			// Fallback for types for whichi no specialization of std::tuple_size exists
			constexpr static std::size_t value = 1;
		};

		template<traits::has_tuple_size T>
		struct generalized_tuple_size<T> {
			// Specialization for types that support std::tuple_size. The generalized size of a tuple is
			// the sum of generalized sizes of each element. These are calculated recursively

			using decayed_self = std::remove_cvref_t<T>;

			template<std::size_t ... indices>
			constexpr static std::size_t branch_to_leaves(std::index_sequence<indices...> _) {
				return (generalized_tuple_size<std::tuple_element_t<indices, decayed_self>>::value + ...);
			}

			constexpr static std::size_t count_nested_sizes() {
				constexpr std::size_t N = std::tuple_size_v<decayed_self>;
				return branch_to_leaves(std::make_index_sequence<N>{});
			}

			constexpr static std::size_t value = count_nested_sizes();
		};

		template<typename T>
		constexpr std::size_t generalized_tuple_size_v = generalized_tuple_size<T>::value;

		// Takes an object (nested tuple) and accesses the element specified by LeafIndex, searching in the NextBranchIndex-th element
		// of arg. If the desired object is nested within this branch, recursively descend the tree until the leaf is reached.
		// Otherwise try the next branch leaving the current layer.
		template<std::size_t LeafIndex, std::size_t NextBranchIndex, std::size_t AlreadySeenLeaves, typename T>
		constexpr decltype(auto) get_nested_tuple_element(T arg) {
			//TODO the argument arg is not taken by universal reference. Investigate whether it is a problem or not.
			if constexpr (!traits::has_tuple_size<T>) {
				// We have found the leaf. Recursive descend is finished, return the value.
				static_assert(LeafIndex == AlreadySeenLeaves);
				static_assert(NextBranchIndex == 0);
				return arg;
			}
			else {
				using branch_t = std::tuple_element_t<NextBranchIndex, std::remove_cvref_t<T>>;
				constexpr std::size_t branch_size = generalized_tuple_size_v<branch_t>;
				if constexpr (LeafIndex < AlreadySeenLeaves + branch_size) {
					// the searched for leaf is nested within this branch. Go one layer deeper into the nested tuple.
					return get_nested_tuple_element<LeafIndex, 0, AlreadySeenLeaves, branch_t>(std::get<NextBranchIndex>(arg));
				}
				else { // continue searching in the next branch
					return get_nested_tuple_element<LeafIndex, NextBranchIndex + 1, AlreadySeenLeaves + branch_size>(std::forward<T>(arg));
				}
			}
		}

		// Helper function for flatten(), needed to deduce pack of indices into the tuple to decompose.
		template<typename T, std::size_t ... indices>
		constexpr auto do_flatten(T && arg, std::index_sequence<indices...> _) {
			return perfectly_forward_tuple(get_nested_tuple_element<indices, 0, 0>(std::forward<T>(arg))...);
		}
	}

	// Takes a tuple-like object with other (nested) tuple-like objects and returns a new tuple containing only the most nested elements
	// that were not tuple-like anymore. More precisely - traverses the oriented tree made of nested tuple-like objects
	// and returns a tuple of leaves.
	template<typename T>
	constexpr auto flatten(T && arg) {
		return detail::do_flatten(std::forward<T>(arg), std::make_index_sequence<detail::generalized_tuple_size_v<T>>{});
	}

	// Waits until specified predicate returns true (in which case true is returned)
	// or the specified time runs out (in which case false is returned).
	template<typename Pred> requires std::predicate<Pred>
	inline bool WaitUntilOrTimeout(Pred && pred, Duration const timeout) {
		auto const start = ufsel::time::Timestamp::Now();
		for (;;) {
			if (std::invoke(pred))
				return true;
			if (start.TimeElapsed(timeout))
				return false;
		}
	}

} //end namespace ufsel::functional
