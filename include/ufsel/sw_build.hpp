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
 * This header file wraps the software version detection machinery. It contains code that simplifies
 * usage of constants defined by the QueryRepositoryState module, which is required to compile this file.
 */

#if !defined(UFSEL_QUERY_REPOSITORY_STATE)
#error You must not include this file without including the QueryRepositoryState cmake module. 
#endif


#include <cstdint>

#define stringify_impl(x) #x
#define stringify(x) stringify_impl(x)
#define CONCAT(a, b) a ## b
#define FROM_HEX(y) CONCAT(0x, y)

#pragma message("DIRTY=" stringify(UFSEL_GIT_REPO_DIRTY) ".")

#if !defined(UFSEL_GIT_COMMIT_HASH)
#error Compiler invocation did not specify build number via UFSEL_GIT_COMMIT_HASH. Please, define this constant.
#else
#pragma message("Compiling commit " stringify(UFSEL_GIT_COMMIT_HASH) ".")
#endif

#if !defined(UFSEL_GIT_REPO_DIRTY)
#error Build system did not detect, whether dirty or clean is being built. Please define constant UFSEL_GIT_REPO_DIRTY.
#else
static_assert(UFSEL_GIT_REPO_DIRTY == 0 || UFSEL_GIT_REPO_DIRTY == 1, "Macro UFSEL_GIT_REPO_DIRTY must have values 0 or 1!");
#if UFSEL_GIT_REPO_DIRTY
#pragma message("Warning: You are compiling DIRTY repository! Exercise caution and commit changes if you intend to flash the binary into the ECU!")
#endif
#endif


namespace ufsel::git {

    /* Returns the first 8 hex digits of currently compiled Git commit's SHA1. */
    constexpr std::uint32_t commit_hash() {
        return FROM_HEX(UFSEL_GIT_COMMIT_HASH);
    }

    /* Returns true iff the currently compiled repository contains uncommited changes. */
    constexpr bool has_dirty_working_tree() {
        return UFSEL_GIT_REPO_DIRTY;
    }


} //end namespace ufsel

#undef FROM_HEX
#undef CONCAT
#undef stringify
#undef stringify_impl

