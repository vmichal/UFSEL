# 
# eForce UFSEL - Utility FSE Library
# 
# Written by Vojtech Michal
# 
# Copyright (c) 2020 eForce FEE Prague Formula
# 
# =====================================================
# 
# This Cmake file has to be included in order to use UFSEL Itertools library.


if(Itertools_guard) #Include guard
	return()
endif()
set(Itertools_guard YES)

include(${CMAKE_CURRENT_LIST_DIR}/AddIncludePaths.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/Functional.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/Traits.cmake)

#Define symbol to turn on required headers.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_ITERTOOLS")
