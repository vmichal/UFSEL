cmake_minimum_required(VERSION 3.14)
project(UfselTest CXX C ASM)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/QueryRepositoryState.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Itertools.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Units.cmake")
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_USING_UNITS")
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_USING_UNIT_LITERALS")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Functional.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/BitOperations.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Time.cmake")
string(APPEND CMAKE_CXX_FLAGS " -DUFSEL_USING_TIME")

set(SRC
        tests/src/main.cpp
        )

add_executable(${PROJECT_NAME}.elf ${SRC} ${CAN_SRC})

target_include_directories(${PROJECT_NAME}.elf PRIVATE
        include
        )



set(HEX_FILE ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.hex)
set(BIN_FILE ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.bin)

add_custom_command(
        POST_BUILD
        TARGET ${PROJECT_NAME}.elf
        COMMAND ${CMAKE_OBJCOPY} -Oihex $<TARGET_FILE:${PROJECT_NAME}.elf> ${HEX_FILE}
        # COMMAND ${CMAKE_OBJCOPY} -Obinary $<TARGET_FILE:${PROJECT_NAME}.elf> ${BIN_FILE}
        COMMENT "Building ${HEX_FILE} \\nBuilding ${BIN_FILE}")

add_custom_command(
        POST_BUILD
        TARGET ${PROJECT_NAME}.elf
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}.elf>
        )

add_custom_command(
      POST_BUILD
      TARGET ${PROJECT_NAME}.elf
      WORKING_DIRECTORY ..
      COMMAND bash ./tests/disassemble.sh
)

