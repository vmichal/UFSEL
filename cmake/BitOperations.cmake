# 
# eForce UFSEL - Utility FSE Library
# 
# Written by Vojtech Michal
# 
# Copyright (c) 2020 eForce FEE Prague Formula
# 
# =====================================================
# 
# This Cmake file has to included in order to use low level bit operations
# implemented by the ufsel library. These include bit masking and iteration.


if(BitOperations_guard) #Include guard
	return()
endif()
set(BitOperations_guard YES)

include(ufsel/cmake/AddIncludePaths.cmake)

#Define symbol to turn on required headers.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_BIT_OPERATIONS")
