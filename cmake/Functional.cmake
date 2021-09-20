# 
# eForce UFSEL - Utility FSE Library
# 
# Written by Vojtech Michal
# 
# Copyright (c) 2021 eForce FEE Prague Formula
# 
# =====================================================
# 
# This Cmake file has to be included in order to use UFSEL functional library


if(Functional_guard) #Include guard
	return()
endif()
set(Functional_guard YES)

include(${CMAKE_CURRENT_LIST_DIR}/AddIncludePaths.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/Traits.cmake)

#Define symbol to turn on required headers.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_FUNCTIONAL")
