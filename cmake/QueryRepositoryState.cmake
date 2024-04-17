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
execute_process(COMMAND git rev-parse HEAD OUTPUT_VARIABLE UFSEL_REV_PARSE_RESULT)
string(STRIP "${UFSEL_REV_PARSE_RESULT}" UFSEL_REV_PARSE_RESULT) # Strip leading and trailing whitespaces
string(LENGTH "${UFSEL_REV_PARSE_RESULT}" UFSEL_REV_PARSE_RESULT_LENGTH) # Extract string length (should be 40)
set(UFSEL_GIT_COMMIT_HASH_LENGTH 8) # Define the length of the hash to be extracted (8)
math(EXPR UFSEL_GIT_COMMIT_HASH_START "${UFSEL_REV_PARSE_RESULT_LENGTH} - ${UFSEL_GIT_COMMIT_HASH_LENGTH}") # Set the start index for substring extraction
string(SUBSTRING "${UFSEL_REV_PARSE_RESULT}" ${UFSEL_GIT_COMMIT_HASH_START} ${UFSEL_GIT_COMMIT_HASH_LENGTH} UFSEL_REV_PARSE_RESULT)
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_GIT_COMMIT_HASH=${UFSEL_REV_PARSE_RESULT} ")

#Define symbol UFSEL_GIT_REPO_DIRTY to 0 iff the current repository contains NO unsaved work (has clean working directory). 
#Otherwise 1 is used to indicate the existence of unsaved changes.
execute_process(COMMAND git diff --no-ext-diff --ignore-submodules --ignore-space-at-eol --exit-code --quiet RESULT_VARIABLE UFSEL_GIT_DIFF_RESULT)
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_GIT_REPO_DIRTY=${UFSEL_GIT_DIFF_RESULT} ")
