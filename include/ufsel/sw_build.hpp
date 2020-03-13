#pragma once

/*
 * eForce UFSEL - Utility FSE Library
 *
 * Written by Vojtech Michal
 *
 * Copyright (c) 2020 eForce FEE Prague Formula
 */

/*
 * This header file wraps the software version detection machinery.
 *
 * Including this file is valid iff your project includes the QueryCommitHash cmake module.
 */

#if !defined(UFSEL_QUERY_COMMIT_HASH)
#error You must not include this file without including the QueryCommitHash cmake module. 
#endif


#include <cstdint>

#define stringify_impl(x) #x
#define stringify(x) stringify_impl(x)
#define CONCAT(a, b) a ## b
#define INT(y) CONCAT(0x, y)

#if !defined(GIT_COMMIT_HASH)
#error Compiler invocation did not specify build number via PDL_COMMIT_HASH. Please, define this constant.
#else
#pragma message("Compiling commit " stringify(GIT_COMMIT_HASH) ".")
#endif


namespace ufsel {

    /* Returns the first 8 hex digits of currently compiled Git commit's SHA1. */
    constexpr std::uint32_t sw_build() {
        return INT(GIT_COMMIT_HASH);
    }


} //end namespace ufsel

#undef INT
#undef CONCAT
#undef stringify
#undef stringify_impl

