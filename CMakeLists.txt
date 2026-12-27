cmake_minimum_required(VERSION 3.20)

# The selected zhyingkun/TinyCC fork's project currently declares C and C++.
# The fork is added as a local source tree; this project never downloads it.
project(PokemonEmeraldTCC LANGUAGES C CXX)

set(POKEMON_TCC_PIN "8c2bf2a85174cdc7360a9ba799821f4e617f09b4" CACHE INTERNAL "Pinned TinyCC source revision")
set(TCC_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/tcc" CACHE PATH "Checked-in TinyCC source directory")

if(NOT EXISTS "${TCC_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "Missing checked-in TinyCC source at '${TCC_SOURCE_DIR}'. "
        "Import the pinned zhyingkun/TinyCC revision ${POKEMON_TCC_PIN}; "
        "CMake configuration is intentionally offline.")
endif()

if(NOT EXISTS "${TCC_SOURCE_DIR}/UPSTREAM-REVISION")
    message(FATAL_ERROR "TinyCC source is missing UPSTREAM-REVISION provenance metadata.")
endif()

file(READ "${TCC_SOURCE_DIR}/UPSTREAM-REVISION" TCC_REVISION)
string(FIND "${TCC_REVISION}" "${POKEMON_TCC_PIN}" TCC_PIN_POSITION)
if(TCC_PIN_POSITION EQUAL -1)
    message(FATAL_ERROR "vendor/tcc does not match pinned revision ${POKEMON_TCC_PIN}.")
endif()

# This fork's CMake files are the native-host build definition. Its ARM7TDMI
# backend/assembler/linker work is a separate target-toolchain task.
add_subdirectory("${TCC_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/vendor-tcc")
