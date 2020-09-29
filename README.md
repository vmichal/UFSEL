
Utility FSE Library
===================

Written by Vojtech Michal

Universal collection of mostly header files containing possibly useful stuff. 
Wrappers, helper functions and/or classes, all of that can be located here.

### General usage

The project is mainly used by including desired cmake modules situated in ufsel/cmake directory.
Each project feature corresponds directly to one cmake file, that takes care of all necessary work (defines, compiler flags etc).

Many features require support in a form of header/implementation C++ files, which all reside within the ufsel/include directory.
Using any feature automatically adds this directory to the include path. All header files are deactivated by default using 
preprocessor guards. Their functionality is enabled only when corresponding symbol is `#define`d, which is done automatically by 
the Cmake script that requires given header as support.

To include a feature and use it to the full potential in your project, you must only have to add this repo as git submodule and 
include cmake script belonging to the desired feature in your `CMakeLists.txt`, as shown in HEAD of pdl-sw.
Add this line (or similar) to your CMakeLists.txt file:
`include("${CMAKE_CURRENT_LIST_DIR}/ufsel/cmake/featureYouAreInterestedIn.cmake")`

Some libraries require further configuration from the user.
This configuration is implemented using dedicated configuration file, whose name is passed to the library using 
a preprocessor definition `UFSEL_CONFIGURATION_FILE`. Each library that needs such special care will state its expectations clearly, 
so refer to individual header files to learn more.
For example the BitOperations library expects your configuration file to define several types and values wraped by
namespace ::ufsel::bit. These types inform the library e.g. about the native word of target machine.

### Currently supported features

 - QueryRepositoryState
 - BitOperations
 - Itertools (Iterator library)
 - Units

 ## QueryRepositoryState

 Modifies the build process to issue a call to git rev-parse during compilation to retrieve the SHA1 hash of HEAD.
 Eight leading characters from this sha are then given to the compiler as `-DUFSEL_GIT_COMMIT_HASH=wwxxyyzz`.
 
 Additionally, this feature detects whether the currently compiled git repository has dirty working tree with 
 uncommitted changes. The constant `DUFSEL_GIT_REPO_DIRTY` is defined to either one or zero accordingly. 

 Using this cmake module in your project allows you to include header `sw_build.hpp`, which contains API to query
 the current repository state inside the namespace `ufsel::git`. 
 You will be looking for functions `std::uint32_t commit_hash()` and `bool has_dirty_working_tree()`.

 ## BitOperations
 Header only library implementing many commonly used bitwise operations using variadic function templates,
 accessing bit subsequences of integer values and highly configurable iteration over set/cleared bits.
 All functionality is located within `namespace ufsel::bit`.

 ### Bitwise operations:
Majority of following functions is symmetrical - they operate on bits using either their bitmasks or their indices 
(with the least significant bit having index zero). Functions expecting indices (e.g. 0 thourgh 31 for 32bit int) have name followed by suffix `by_index`.
Functions expecting bitmask arguments (e.g. 0x8'00) have name with suffix `by_mask`.

Most of the functions have two overloads. One is a pure function, which performs only reads its arguments and returns result.
The other takes `std::reference_wrapper` as the first argument and performs modification in place (result is written right back to the source memory location).

Except for the following functions: `bit`, `modify` `access_register`, all functions use one of listed suffixes, 
hence this documentation will cut off suffix of their name and only use its meaningful part.

- Bitmask generation functions: `bit`, `bits`, `bitmask_of_width`, `bitmask_between`
- Raw memory access: `access_register`
- Bitwise operations: `get`, `set`, `clear`, `toggle`
- Bitfield modification and querying: `modify`, `all_set`, `all_cleared`

Please referer to `include/ufsel/bit.hpp` for documentation of individual functions.

 ### Slicing integers into bitfields:
Objects af type `sliceable` wrap an integral value and expose operator[] whose return value is a proxy class.
Classes `bit_proxy` and `mutable_bit_proxy` facilitate read access to contiguous subsequences of bits of the stored value;
objects of type `mutable_bit_proxy` are also assignable. 
Reads and writes though these types handle bit shifting automatically, the user should therefore use them as if all bitfields 
spanned bits `[length-1 : 0]`. 
Written values wider than the available number of bits are truncated.

Integral value can be wrapped either by copy or by reference. In later case all modifications via the `mutable_bit_proxy` propagate
to the original object. In former case, all modifications are local. Choice between value and reference semantics is performed based on a non-type template parameter of type `sliceable`, 
or - more conveniently - using specialized types `sliceable_value` and `sliceable_reference`.

There are two overloads of `sliceable::operator[]`. One accepts plain int, in which case the function returns proxy to a single bit with specified index.
The other expects an object of type `slice`, whose constructor takes two indices - the higher and the lower end of desired bitfield (both indices are inclusive).

Example: expression `sliceable{unsigned_value}[slice{15:8}] = 0x123;` writes `0x23` to byte 1 of `unsigned_value`. No other bits are modified.
	
 ### Bitwise iteration:
TODO to be filled

 ## Itertools
 TODO to be filled

 ## Units
 Configured by macros UFSEL_USING_UNIT_LITERALS and UFSEL_USING_UNITS. Defining them to nonzero value
 will insert a declaration `using namespace ufsel::units or ufsel::units::literals` respectivelly.
 TODO to be filled



	
