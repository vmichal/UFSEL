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

include(ufsel/cmake/AddIncludePaths.cmake)

#Define symbol to turn on required headers.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_ITERTOOLSBIT_OPERATIONS")
