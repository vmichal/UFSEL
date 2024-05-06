# 
# eForce UFSEL - Utility FSE Library
# 
# Written by Vojtech Michal
# 
# Copyright (c) 2024 eForce FEE Prague Formula
# 
# =====================================================
# 
# This Cmake file has to be included in order to use UFSEL logic library


if(Logic_guard) #Include guard
	return()
endif()
set(Logic_guard YES)

include(${CMAKE_CURRENT_LIST_DIR}/AddIncludePaths.cmake)

#Define symbol to turn on required headers.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_LOGIC")
