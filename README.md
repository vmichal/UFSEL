
### Utility FSE Library

Universal collection of mostly header files containing possibly usefull stuff. 
Wrappers, helper functions and/or classes, all of that can be located here.

### General usage

The project is mainly used by including requested cmake modules situated in ufsel/cmake directory.
Each feature corresponds directly to one cmake module file, that takes care of all necessary work.
It automatically adds include directories, includes other cmake modules etc.

### Currently supported features

 - QueryCommitHash

 QueryCommitHash
 ---------------
 Modifies the build process to issue a call to git rev-parse during compilation to retrieve the SHA1 hash of HEAD.
 Eight leading characters from this sha are then given to the compiler as "-DGIT_COMMIT_HASH=wwxxyyzz".
 Using this cmake module in your project allows you to include header 'sw_build.hpp', which contains API to poll
 the commit's hash. 

