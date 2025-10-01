# 
# eForce UFSEL - Utility FSE Library
# 
# Written by Vojtech Michal
# 
# Copyright (c) 2025 eForce FEE Prague Formula
# 
# =====================================================
# 
# This Cmake file has to be included in order to use UFSEL provided dummy syscalls


if(DummySyscalls_guard) #Include guard
	return()
endif()
set(DummySyscalls_guard YES)

include(${CMAKE_CURRENT_LIST_DIR}/AddIncludePaths.cmake)

#Define symbol to turn on required headers.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_UNITS")
string(APPEND UFSEL_SRC "ufsel/src/dummy_syscalls.cpp")
