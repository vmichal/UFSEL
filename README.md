
Utility FSE Library
===================

Universal collection of mostly header files containing possibly usefull stuff. 
Wrappers, helper functions and/or classes, all of that can be located here.

### General usage

The project is mainly used by including requested cmake modules situated in ufsel/cmake directory.
Each project feature corresponds directly to one cmake file, that takes care of all necessary work (defines, compiler flags etc).

Many features require support in a form of header/implementation C++ files, which all reside within the ufsel/include directory.
Using any feature automatically adds this directory to the include path. All header files are "turned off" by default using 
preprocessor guards. Their functionality is enabled only when corresponding symbol is `#define`d, which is done automatically by 
the Cmake script that requires given header as support.

To include a feature and use it to the full potential in your project, you must only have to add this repo as git submodule and 
include cmake script belonging to the desired feature in your CMakeLists.txt, as shown in HEAD of pdl-sw.

### Currently supported features

 - QueryRepositoryState

 QueryRepositoryState
 --------------------
 Modifies the build process to issue a call to git rev-parse during compilation to retrieve the SHA1 hash of HEAD.
 Eight leading characters from this sha are then given to the compiler as `-DUFSEL_GIT_COMMIT_HASH=wwxxyyzz`.
 
 Additionally, this feature detects whether the currently compiled git repository has dirty working tree with 
 uncommitted changes. The constant `DUFSEL_GIT_REPO_DIRTY` is defined to either one or zero accordingly. 

 Using this cmake module in your project allows you to include header `sw_build.hpp`, which contains API to query
 the current repository state inside the namespace `ufsel::git`. 
 You will be looking for functions `commit_hash` and `has_dirty_working_tree`.

