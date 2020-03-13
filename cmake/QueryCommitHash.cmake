
if(QueryCommitHash_guard)
	return()
endif()
set(QueryCommitHash_guard YES)

include(ufsel/cmake/AddIncludePaths.cmake)

#Add definition which allows including the required header files.
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_QUERY_COMMIT_HASH ")

string(APPEND CMAKE_CXX_FLAGS " -DGIT_COMMIT_HASH=\"`git rev-parse HEAD | cut -c1-8`\" ")

#I have put together this simple script that defines GIT_REPO_DIRTY to either 1 or 0 based on the current status of the compiled repo (dirty or not)
#But as it turns out, I am unable to use it effectively, because my WSL-side git percieves all files as constantly dirty, due to line ending missmatch.
#Hence every attempt to compile the project would result in "dirty repo" warning and flag in software, which makes it effectivelly spointless.
#add_definitions("-DGIT_REPO_DIRTY=\"`if [ !$(git describe --always --dirty | grep -q dirty) ]; then echo 1; else echo 0; fi`\"")
