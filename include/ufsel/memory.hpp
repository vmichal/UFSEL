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
 * This header file wraps various useful stuff related to memory allocation and management.
 */

#if !defined(UFSEL_MEMORY)
#error You must not include this file without including the Memory cmake module.
#endif

#include <type_traits>
#include "assert.hpp"

namespace ufsel::memory {

	template<typename T, std::size_t N>
	struct StaticAllocator {
		typename std::aligned_storage<sizeof(T), alignof(T)>::type buffer_[N];
		bool already_allocated_ = false;

		bool already_allocated() const { return already_allocated_; }
		std::size_t size() const { return N; }

		using value_type = T;

		T* allocate(std::size_t size) {
			UFSEL_ASSERT_INTERNAL(!already_allocated_ && "Must not allocate from this allocator multiple times! Memory fragmentation would occur.");
			UFSEL_ASSERT_INTERNAL(size <= N && "Cannot allocate that many elements!");
			already_allocated_ = true;
			return reinterpret_cast<T*>(buffer_);
		}

		void deallocate(void * ptr, std::size_t n) {
			UFSEL_ASSERT_INTERNAL(ptr == buffer_);
			UFSEL_ASSERT_INTERNAL(already_allocated_);
			already_allocated_ = false;
		}

		template<typename U>
		struct rebind {
			using other = StaticAllocator<U, N>;
		};

		//Since static allocators hold all elements inside internal storage, two distinct allocators are never equal.
		// Comparison is therefore performed address-wise.
		bool operator==(StaticAllocator const &rhs) { return this == &rhs; }
		bool operator!=(StaticAllocator const &rhs) { return this != &rhs; }
	};


} //end namespace ufsel::memory