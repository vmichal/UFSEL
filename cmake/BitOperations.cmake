# 
# eForce UFSEL - Utility FSE Library
# 
# Written by Vojtech Michal
# 
# Copyright (c) 2020 eForce FEE Prague Formula
# 
# =====================================================
# 
# This Cmake file has to be included in order to use low level bit operations
# implemented by the ufsel library. These operations include various bit masking and
# setting/clearing/toggling specific bits, as well as widely configurable bitwise iteration
# or the ability to interface separate bitfields contained within a single integer
#
# Several implementation details (e.g. default machine word) can be configured in separate file
# whose path is supplied to UFSEL using the UFSEL_CONFIGURATION_FILE preprocessor macro during compilation
# This file needs to contain all required types and constants wrapped in a namespace ufsel::bit
# (see include/ufsel/bit.hpp for more details)


if(BitOperations_guard) #Include guard
	return()
endif()
set(BitOperations_guard YES)

include(${CMAKE_CURRENT_LIST_DIR}/AddIncludePaths.cmake)

#Define symbol to turn on required headers.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_BIT_OPERATIONS")
