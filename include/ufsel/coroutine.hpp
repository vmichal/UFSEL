#pragma once

/*
 * eForce UFSEL - Utility FSE Library
 *
 * Written by Vojtech Michal
 *
 * Copyright (c) 2022 eForce FEE Prague Formula
 *
 * =====================================================
 *
 * This header contains various types and functions useful for C++20 coroutine operation
 * in eForce embedded software systems.
 */

#if !defined(UFSEL_COROUTINE)
#error You must not include this file without including the Coroutine cmake module.
#endif


#include <coroutine>
#include <functional>
#include <utility>
#include <optional>
#include "units.hpp"
#include "time.hpp"
#include "assert.hpp"

namespace ufsel::coroutine {

	// RAII wrapper around a std::coroutine_handle forwarding all function calls to the underlying handle
	// and guaranteeing deterministic destruction at the end of lifetime
	template<typename Promise>
	struct RAII_handle {
		std::coroutine_handle<Promise> handle_;

		constexpr RAII_handle() = default;
		constexpr explicit RAII_handle(std::coroutine_handle<Promise> h) : handle_{h} {}

		constexpr ~RAII_handle() {
			// Only call destroy if *this represents a valid coroutine
			if (handle_)
				handle_.destroy();
		}

		// Mimic the interface of std::unique_ptr : prohibit copy construction
		// and allow move construction. Similarly for assignment operators.
		constexpr RAII_handle(RAII_handle const&) = delete;
		constexpr RAII_handle & operator=(RAII_handle const&) = delete;

		constexpr RAII_handle(RAII_handle && rhs) noexcept
				: handle_{std::exchange(rhs.handle_, nullptr)} { }

		constexpr RAII_handle & operator=(RAII_handle && rhs) noexcept {
			if (this == &rhs)
				return *this;

			// Destroy the currently represented coroutine
			if (handle_)
				handle_.destroy();
			// steal the coro from rhs and clear theirs handle
			handle_ = std::exchange(rhs.handle_, nullptr);
			return *this;
		}

		std::coroutine_handle<Promise> get() const { return handle_; }
	};

	template<typename ReturnObject>
	struct this_coroutine {
		// When awaited using the expression co_await this_coroutine<...>::get_handle; returns
		// the handle to the currently executing coroutine
		struct get_handle_t {
			using handle_type = std::coroutine_handle<typename ReturnObject::promise_type>;
			handle_type h_;

			constexpr bool await_ready() const { return false; }
			constexpr bool await_suspend(handle_type h) {
				h_ = h;
				return false;
			}
			constexpr handle_type await_resume() const { return h_; }
		} inline static get_handle{};

		// When awaited using the expression co_await this_coroutine<...>::get_promise; returns
		// the promise for the currently executing coroutine
		struct get_promise_t : public get_handle_t {
			constexpr auto& await_resume() const { return this->h_.promise(); }
		} inline static get_promise{};
	};

	namespace impl {
		// Abstract base class for all PredicateAwaitables, such that the ReturnObject (task etc) can store a pointer
		// to the currently active awaitable. This way, it is possible to resume the coroutine only when needed.
		struct AbstractAwaitable {
			virtual bool can_resume() const = 0;
			virtual ~AbstractAwaitable() = default;
		};

		/*
        * Takes a predicate and suspends the current coroutine until the predicate becomes true.
        */
		template<typename Pred, typename Promise>
		struct PredicateAwaitable : public impl::AbstractAwaitable {
			Pred pred_;
			std::coroutine_handle<Promise> handle_;

			constexpr explicit PredicateAwaitable(Pred && p) : pred_{std::move(p)} {}

			constexpr bool await_ready() const { return can_resume(); }
			void await_suspend(std::coroutine_handle<Promise> handle) {
				handle_ = handle;

				handle_.promise().set_awaitable(this);
			}
			constexpr void await_resume() {
				handle_.promise().clear_awaitable(this);
			}

			constexpr bool can_resume() const override { return std::invoke(pred_); }
		};
	} // end namespace ufsel::coroutine::impl

	enum class start_policy {
		lazy, eager
	};

	template<typename T>
	concept is_coroutine = requires (T coro) {
		typename T::promise;
		coro.resume();
		coro();
		{ coro.can_resume() } -> std::same_as<bool>;
		{ coro.done() } -> std::same_as<bool>;
	};

	namespace impl {

		// Helper type defining the initial_suspend method for derived types to inherit based on start_policy specified
		template<start_policy sp>
		struct initial_suspend_for_start_policy {
			auto initial_suspend() noexcept {
				constexpr static bool is_lazy = sp == start_policy::lazy;
				if constexpr (is_lazy)
					return std::suspend_always{};
				else
					return std::suspend_never{};
			}
		};

		template<typename Promise>
		concept promise_returns_void = requires (Promise p) {
			p.return_void();
		};

		template<typename InnerReturnObject, typename OuterPromise>
		struct nested_coroutine_awaitable : public AbstractAwaitable {
			InnerReturnObject & nested_;
			OuterPromise * outer_promise_;
			constexpr explicit nested_coroutine_awaitable(InnerReturnObject & o) : nested_{o} {}

			bool can_resume() const override {
				if (nested_.done())
					return true;
				nested_();
				return nested_.done();
			}

			// Interface when another coroutine stars awaiting on this coroutine

			bool await_ready() const {
				// The nested coroutine just suspended - it certainly is not ready to be resumed.
				return false;
			}
			auto&& await_resume() {
				outer_promise_->clear_awaitable(this);
				outer_promise_ = nullptr;
				// Returns either the whole return object (pretty much useless, but it gives a reasonable
				// error message, should anyone try to capture it), or just the result of calling get_result
				// for return objects with such method (like async_calculation).
				if constexpr (promise_returns_void<typename InnerReturnObject::promise_type>)
					return nested_;
				else
					return nested_.get_result();
			}

			template<typename Promise>
			void await_suspend(std::coroutine_handle<Promise> outer) {
				outer_promise_ = &outer.promise();
				outer_promise_->set_awaitable(this);
			}
		};

		// Defines several versions of await_transform for all promise_types to inherit.
		// Defines overload for ufsel::units::Duration (timed coroutine suspension),
		// overload for invocable predicates (suspension until given predicate returns true)
		// and one pass-through fallback version for all other types
		template<typename Derived>
		struct common_await_transform_definitions {

			// Await transform fallback for things that do not match any of the more specialized variants
			template<typename T>
			constexpr T await_transform(T && arg) {
				return std::forward<T>(arg);
			}

			// Await transform for invocable predicates
			template<typename Pred>
			requires std::invocable<Pred> && std::convertible_to<std::invoke_result_t<Pred>, bool>
			constexpr auto await_transform(Pred && pred) {
				return PredicateAwaitable<Pred, Derived>{std::forward<Pred>(pred)};
			}

			// Await transform for timed suspend (takes Duration and makes the coroutine suspend for the given time
			constexpr auto await_transform(units::Duration dur) {
				return await_transform(
						[dur, start = ufsel::time::Timestamp::Now()]() { return start.TimeElapsed(dur); }
				);
			}

			// Await transform for nested coroutines
			template<typename NestedReturnObject>
			requires requires { typename NestedReturnObject::promise_type; }
			constexpr auto await_transform(NestedReturnObject && nested) {
				// Signature constexpr auto await_transform(NestedReturnObject & nested) for lvalue references only
				// did not compile properly (it was not a valid candidate for call to await_transform and the all-pass
				// alternative was probably chosen. Investigate the temporary materialization process, when does it occur
				// when calling co_await
				return nested_coroutine_awaitable<NestedReturnObject, Derived>{nested};
			}
		};

		class awaitable_aware_promise_base {
			AbstractAwaitable const * awaitable_ = nullptr;
		public:
			void set_awaitable(AbstractAwaitable const* ptr) {
				assert(!awaitable_);
				awaitable_ = ptr;
			}

			void clear_awaitable(AbstractAwaitable const* ptr) {
				assert (awaitable_ && awaitable_ == ptr);
				awaitable_ = nullptr;
			}

			AbstractAwaitable const * get_awaitable() const { return awaitable_; }
		};

		template<typename ReturnObject>
		struct promise_common_base {
			std::suspend_always final_suspend() noexcept { return {}; }
			void unhandled_exception() { assert_unreachable(); }

			ReturnObject get_return_object() {
				return ReturnObject{
						std::coroutine_handle<typename ReturnObject::promise_type>::from_promise(*static_cast<typename ReturnObject::promise_type*>(this))
				};
			}


		};
	} // end namespace ufsel::coroutine::impl

	// Represents an "async" task with no input or output orchestrated by the promise or future objects.
	// Such a coroutine is like another thread of execution, not talking to the "main" thread by means
	// other than coroutine arguments or global variables. This coroutine can be resumed and queried for completion.
	template<start_policy sp>
	struct task {
		struct promise_type
				: public impl::awaitable_aware_promise_base
				  , public impl::common_await_transform_definitions<promise_type>
				  , public impl::promise_common_base<task>
				  , public impl::initial_suspend_for_start_policy<sp> {
			void return_void() { }
		};

		RAII_handle<promise_type> h_;
		explicit constexpr task(std::coroutine_handle<promise_type> h) : h_{h} {}

		// Returns true when the coroutine is complete
		constexpr bool done() const { return h_.get().done();}
		// Returns true when the awaitable, this coroutine has been co_awaiting for, permits resumption
		constexpr bool can_resume() {
			UFSEL_ASSERT_INTERNAL(bool(h_.get()));
			impl::AbstractAwaitable const * awaitable = h_.get().promise().get_awaitable();

			return !awaitable || awaitable->can_resume();
		}

		// If can_resume, resumes the coroutine
		constexpr void resume() {
			if (can_resume())
				h_.get().resume();
		}

		// If can_resume, resumes the coroutine
		constexpr void operator()() {
			resume();
		}
	};

	// Represents a task that immediatelly suspends (needs one resume to properly start).
	using lazy_task = task<start_policy::lazy>;

	// Represents a task that immediatelly starts executing without need for resume.
	using eager_task = task<start_policy::eager>;

	//TODO nodiscard everything

	template<typename T, start_policy sp>
	struct generator {

		struct promise_type
				: public impl::promise_common_base<generator>
				  , public impl::initial_suspend_for_start_policy<sp>
				  , public impl::common_await_transform_definitions<promise_type>
				  , public impl::awaitable_aware_promise_base  {
			void return_void() { }

			std::optional<T> storage_;

			template<typename U> requires std::constructible_from<T, U>
			std::suspend_always yield_value(U && val) {
				storage_.emplace(std::forward<U>(val));
				return {};
			}

		};

		RAII_handle<promise_type> h_;
		constexpr explicit generator(std::coroutine_handle<promise_type> h) : h_{h} {}

		// Returns true when the coroutine is complete
		constexpr bool done() const { return h_.done();}
		// Returns true when the awaitable, this coroutine has been co_awaiting for, permits resumption
		constexpr bool can_resume() {
			impl::AbstractAwaitable const * awaitable = h_.promise().get_awaitable();

			return !awaitable || awaitable->can_resume();
		}

		// If can_resume, resumes the coroutine
		constexpr void resume() {
			if (can_resume())
				h_.resume();
		}

		// If can_resume, resumes the coroutine
		constexpr void operator()() {
			resume();
		}

		// If the promise is empty, resume the generator to calculate new value.
		// Returns false when the generator is exhausted
		constexpr bool has_next() {
			auto const &storage = h_.promise().storage_;
			return storage.has_value();
		}

		// Obtain the currently stored value yielded by the generator
		// Can be called only iff has_next returns true!
		constexpr T get_next() const { return h_.promise().storage_.value(); }
	};

	// Represents a generator that only calculates values when asked to. Must be resumed first, after which
	// it may yield a value or finish execution yielding new other value
	template<typename T>
	using lazy_generator = generator<T, start_policy::lazy>;
	// Represents a generator that always has a value ready. After coroutine construction, it immediately calculates the first value
	// and always has a value ready. First, value is obtained and only after that is the generator resumed.
	template<typename T>
	using eager_generator = generator<T, start_policy::eager>;

	template<typename Func>
	requires std::invocable<Func>
	eager_task invoke_regularly(Func f, Duration period, start_policy sp = start_policy::eager) {

		if (sp == start_policy::eager)
			std::invoke(f);

		while (true) {
			co_await period;
			std::invoke(f);
		}
	}

	template<typename Func>
	requires std::invocable<Func>
	eager_task invoke_forever(Func f, start_policy sp = start_policy::eager) {

		if (sp == start_policy::lazy)
			co_await std::suspend_always{};

		while (true) {
			// Func is a simple invocable
			std::invoke(f);
			co_await std::suspend_always{};
		}

	}

	template<typename Func, typename Pred>
	requires std::invocable<Func> && std::invocable<Pred> && std::convertible_to<std::invoke_result_t<Pred>, bool>
	eager_task invoke_if(Func f, Pred p) {
		while (true) {
			co_await p;
			std::invoke(f);
		}
	}

	template<typename Func, typename Query>
	requires std::invocable<Query> && std::invocable<Func, std::invoke_result_t<Query>>
	eager_task invoke_on_change(Func f, Query q, start_policy sp) {

		auto last_result = std::invoke(q);
		if (sp == start_policy::eager)
			std::invoke(f, last_result);

		while (true) {
			co_await [&last_result, &q]() {
				auto new_result = std::invoke(q);
				bool changed = new_result != last_result;
				last_result = new_result;
				return changed;
			};

			std::invoke(f, last_result);
		}
	}

	// Return type of coroutines that should behave like normal functions (they primarily compute some value)
	// but this computation may take some time / several resumptions
	template<typename T, start_policy sp = start_policy::eager>
	struct async_calculation {

		struct promise_type
				: public impl::promise_common_base<async_calculation>
				  , public impl::initial_suspend_for_start_policy<sp>
				  , public impl::common_await_transform_definitions<promise_type>
				  , public impl::awaitable_aware_promise_base  {
			std::optional<T> result_;

			template<typename U> requires std::constructible_from<T, U>
			std::suspend_always return_value(U && val) {
				result_.emplace(std::forward<U>(val));
				return {};
			}
		};

		RAII_handle<promise_type> h_;
		constexpr explicit async_calculation(std::coroutine_handle<promise_type> h) : h_{h} {}

		// Returns true when the coroutine is complete
		constexpr bool done() const { return h_.get().done();}
		// Returns true when the awaitable, this coroutine has been co_awaiting for, permits resumption
		constexpr bool can_resume() {
			impl::AbstractAwaitable const * awaitable = h_.get().promise().get_awaitable();

			return !awaitable || awaitable->can_resume();
		}

		// If can_resume, resumes the coroutine
		constexpr void resume() {
			if (can_resume())
				h_.get().resume();
		}

		// If can_resume, resumes the coroutine
		constexpr void operator()() {
			resume();
		}

		// Obtain the calculated result.
		// Can be called only iff done() returns true!
		constexpr T& get_result() {
			return h_.get().promise().result_.value();
		}
	};
} // end namespace ufsel::coroutine


