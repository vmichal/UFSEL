# 
# eForce UFSEL - Utility FSE Library
# 
# Written by Vojtech Michal
# 
# Copyright (c) 2020 eForce FEE Prague Formula
# 
# =====================================================
# 
# 

if(QueryRepositoryState_guard) #Include guard
	return()
endif()
set(QueryRepositoryState_guard YES)

include(${CMAKE_CURRENT_LIST_DIR}/AddIncludePaths.cmake)

#Define symbol to turn on required headers.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_QUERY_REPOSITORY_STATE")

#Define symbol UFSEL_GIT_COMMIT_HASH to the sha1 of current HEAD, from which only eight leading characters are cut.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_GIT_COMMIT_HASH=\"`git rev-parse HEAD | cut -c1-8`\" ")

#Define symbol UFSEL_GIT_REPO_DIRTY to 0 iff the current repository contains NO unsaved work (has clean working directory). 
#Otherwise 1 is used to indicate the existence of unsaved changes.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_GIT_REPO_DIRTY=\"`git diff --no-ext-diff --ignore-submodules --ignore-space-at-eol --exit-code --quiet && echo 0 || echo 1`\" ")
