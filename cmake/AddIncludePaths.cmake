# 
# eForce UFSEL - Utility FSE Library
# 
# Written by Vojtech Michal
# 
# Copyright (c) 2020 eForce FEE Prague Formula
# 
# =====================================================
# 
# Very simple include file that only adds UFSEL source files to the compiler include path.

if (IncludePathAdded)
	return()
endif()
set(IncludePathAdded YES)

include_directories(SYSTEM ufsel/include)
#set(UFSEL_SRC "" PARENT_SCOPE)
