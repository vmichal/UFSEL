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
 * usage of constants defined by the QueryCommitHash module, which is required to compile this file.
 */

#if !defined(UFSEL_QUERY_COMMIT_HASH)
#error You must not include this file without including the QueryCommitHash cmake module. 
#endif


#include <cstdint>

#define stringify_impl(x) #x
#define stringify(x) stringify_impl(x)
#define CONCAT(a, b) a ## b
#define FROM_HEX(y) CONCAT(0x, y)

#if !defined(GIT_COMMIT_HASH)
#error Compiler invocation did not specify build number via GIT_COMMIT_HASH. Please, define this constant.
#else
#pragma message("Compiling commit " stringify(GIT_COMMIT_HASH) ".")
#endif


namespace ufsel {

    /* Returns the first 8 hex digits of currently compiled Git commit's SHA1. */
    constexpr std::uint32_t sw_build() {
        return FROM_HEX(GIT_COMMIT_HASH);
    }


} //end namespace ufsel

#undef FROM_HEX
#undef CONCAT
#undef stringify
#undef stringify_impl

