
Utility FSE Library
===================

Vojtìch Michal<br/> 
eForce FEE Prague Formula, 2020

Universal collection of mostly header only libraries containing hopefully useful stuff. 
Wrappers, helper functions and/or classes, all of that can be located here, as well as meta utilities like git commit querying.

### General overview

**Requirements**:
  - **CMake** ... tested on CMake 3.6
  - **Git** ... expected to be used as git submodule
  - Compilation requires language features of **C++17**

Each 'submodule' corresponds directly to one cmake file situated in `ufsel/cmake` directory. If you would like to use
functionality of some module, you have to include the corresponding cmake file. That automatically takes care of all necessary
work (adding defines, compiler flags etc) to make requested module available.

The directory `ufsel/include` contains all C++ header files. Using any module automatically adds this directory to the include path.
All header files are deactivated by default using preprocessor guards. Their functionality is enabled only when corresponding cmake script
is included (this functionality is internally implemented using preprocessor guards).<br/>
Including header file without include corresponsing cmake file will lead to compile time error.<br/>
Please **do not define macros with prefix `UFSEL_`** unless noted otherwise (several customization points are implemented using macros).

#### Setup
The initial setup is performed in one step:
```
git submodule add https://eforce1.feld.cvut.cz/gitlab/vomi/ufsel
```

To make use of a specific feature to its full potential, 
include cmake script belonging to the desired feature in your `CMakeLists.txt`.
Add this line (or similar) to your `CMakeLists.txt` file:
```
include("${CMAKE_CURRENT_LIST_DIR}/ufsel/cmake/featureYouAreInterestedIn.cmake")
```

#### Library configuration
Some libraries require further configuration by the user.<br/>
This configuration is implemented using dedicated configuration file, whose name is passed to the library using 
a preprocessor definition `UFSEL_CONFIGURATION_FILE`. Each library that needs such special care will state its expectations clearly, 
so refer to individual header files to learn more. Customization points will be implemented as type aliases or constants
wrapped by a namespace corresponding to given library.<br/>
For example the `BitOperations` library expects your configuration file to define several types and values wraped by
namespace `::ufsel::bit`. These types inform the library - among others - about the size of target machine native word.
The configuration may be done as follows:
```cpp
//File ufsel-configuration.hpp located in the application root
#pragma once
#include <cstdint>

namespace ufsel::bit {
	using machine_word = std::uint32_t;
}
```
```cmake
#in file toolchain.cmake
SET(CONFIG_FILES "-DUFSEL_CONFIGURATION_FILE=\"<ufsel-configuration.hpp>\"")
```

### Currently supported features

 - **QueryRepositoryState** ... Storesh SHA256 of ompiled git commit and allows you to query state of the repository at runtime
 - **BitOperations** ... Bit operations, integer slicing, bit iteration
 - **Itertools** ... Collection of helpers bringing Python-like syntax to C++ iteration
 - **Units** ... Collection of physical units. Defines literals, conversion operators and arithmetic.

 ## QueryRepositoryState

 Modifies the build process to issue a call to `git rev-parse` during compilation to retrieve the SHA1 hash of HEAD.
 Eight leading characters of the hash are then passed to the compiler as `-DUFSEL_GIT_COMMIT_HASH=wwxxyyzz`.
 
 Additionally, this feature detects whether the currently compiled git repository has dirty working tree with 
 uncommitted changes. The constant `UFSEL_GIT_REPO_DIRTY` is defined to either one or zero accordingly. 

 Using this cmake module in your project allows you to include header `ufsel/sw_build.hpp`, which contains API to query
 the current repository state.
```cpp
//Synopsis of file include/ufsel/sw_build.hpp
namespace ufsel::git {
	std::uint32_t commit_hash();
	bool has_dirty_working_tree();
}_
```

 ## BitOperations
 Header only library implementing many commonly used bitwise operations using variadic function templates,
 accessing bit subsequences of integer values and highly configurable iteration overbits of an integral value.
 All functionality is located within `namespace ufsel::bit`.

 ### Bitwise operations:
Functions defined in this module oprate on powers of two (or more generally bitmasks) instead of bit indices.
To acquire power of two with bit `x` high, use the function `bit(x)`. e.g. the following holds: `static_assert(bit(11) == 2048);`.
The least significant bit has index zero. 

Most of the functions have two overloads. One is a pure function affecting only values of its arguments and returning the result.
The other takes `std::reference_wrapper` as the first argument and performs modification in place (result is written right back to the source memory location).
The `reference_wrapper` overload is only a syntactic sugar as can be seen from the next example. The following two calls have the same semantics:
  - `register = ufsel::bit::clear(register, bit(7), 0x1'00);`
  - `ufsel::bit::clear(std::ref(register), 256, 128)`

Functions in this module can be classified as follows:
- Bitmask generation functions: `bit`, `bitmask`, `bitmask_of_width`, `bitmask_between`
- Raw memory access: `access_register`
- Bitwise operations: `get`, `set`, `clear`, `toggle`
- Bitfield modification and querying: `modify`, `all_set`, `all_cleared`

Please referer to `include/ufsel/bit_operations.hpp` for documentation of individual functions.

 ### Slicing integers into bitfields:
Objects of type `sliceable` wrap an integral value and expose `operator[]` whose return value is a proxy class.
Classes `bit_proxy` and `mutable_bit_proxy` facilitate read access to contiguous subsequences of bits of the stored value.
Furthermore, objects of type `mutable_bit_proxy` are assignable as well. 
Reads and writes though these types perform bit shifting automatically, the user should therefore use them as if all bitfields 
spanned bits `[length-1 : 0]`. 
If a written value is wider than the available number of bits, it is truncated modulo `2^(width)`.

Integral value can be wrapped either by copy or by reference. In later case all modifications via the `mutable_bit_proxy` propagate
to the original object. In former case, all modifications are local. Choice between value and reference semantics is performed based on a non-type template parameter of type `sliceable`, 
or - more conveniently - using specialized types `sliceable_value` and `sliceable_reference`.

There are two overloads of `sliceable::operator[]`. One accepts plain int, in which case the function returns proxy to a single bit with specified index.
The other expects an object of type `slice`, whose constructor takes two indices - the higher and the lower end of desired bitfield (both indices are inclusive).

Example: expression `sliceable_value{register}[slice{15,8}] = 0x123;` writes `0x23` to byte 1 of `register`.
No other bits are modified. Since the `register` has been wrapped by value, this write access does not propagate
to underlying memory and hence is discarded a the end of this full expression (because of the end of temporary's lifetime).
	
 ### Bitwise iteration:
TODO to be filled

 ## Itertools
 TODO to be filled

 ## Units
 Configured by macros UFSEL_USING_UNIT_LITERALS and UFSEL_USING_UNITS. Defining them will 
 insert a declaration `using namespace ufsel::units` or `ufsel::units::literals` respectivelly
into the global namespace.<br/>
 TODO to be filled



	
