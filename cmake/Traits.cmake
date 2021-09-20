# 
# eForce UFSEL - Utility FSE Library
# 
# Written by Vojtech Michal
# 
# Copyright (c) 2021 eForce FEE Prague Formula
# 
# =====================================================
# 
# This Cmake file has to be included in order to use UFSEL traits library


if(Traits_guard) #Include guard
	return()
endif()
set(Traits_guard YES)

include(${CMAKE_CURRENT_LIST_DIR}/AddIncludePaths.cmake)

#Define symbol to turn on required headers.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_TRAITS")
