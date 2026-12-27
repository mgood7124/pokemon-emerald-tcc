cmake_minimum_required(VERSION 3.20)
project(TinyCC VERSION 0.9.27 LANGUAGES C)

message(STATUS "CMakeLists.txt for ${PROJECT_NAME}")
message(STATUS "Current OS is ${CMAKE_SYSTEM}")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

set(CMAKE_SKIP_BUILD_RPATH FALSE)
set(CMAKE_SKIP_INSTALL_RPATH FALSE)
set(CMAKE_BUILD_WITH_INSTALL_RPATH FALSE)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)

# TCC's target CPU/OS are distinct from the machine compiling the native
# executable. This is required for a host TCC driver that emits GBA objects.
set(TCC_TARGET "X86_64" CACHE STRING "TCC code-generation target (X86_64, I386, ARM)")
set_property(CACHE TCC_TARGET PROPERTY STRINGS X86_64 I386 ARM)
if(NOT TCC_TARGET MATCHES "^(X86_64|I386|ARM)$")
    message(FATAL_ERROR "Unsupported TCC_TARGET='${TCC_TARGET}'. Choose X86_64, I386, or ARM.")
endif()

if(TCC_TARGET STREQUAL "ARM")
    foreach(required_arm_file arm-gen.c arm-link.c arm-asm.c arm-tok.h)
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libtcc/src/${required_arm_file}")
            message(FATAL_ERROR "ARM target requested, but vendored ARM backend file is missing: libtcc/src/${required_arm_file}")
        endif()
    endforeach()
    set(TCC_ARM_CPU_VERSION 4 CACHE STRING "ARM CPU version (4 for ARM7TDMI)")
    add_compile_definitions(TCC_CPU_VERSION=${TCC_ARM_CPU_VERSION})
endif()

set(TCC_TARGET_OS "AUTO" CACHE STRING "TCC output OS format (AUTO, ELF, MACHO, PE)")
set_property(CACHE TCC_TARGET_OS PROPERTY STRINGS AUTO ELF MACHO PE)
if(TCC_TARGET_OS STREQUAL "AUTO")
    if(APPLE)
        set(TCC_TARGET_OS "MACHO")
    elseif(WIN32)
        set(TCC_TARGET_OS "PE")
    else()
        set(TCC_TARGET_OS "ELF")
    endif()
endif()
if(NOT TCC_TARGET_OS MATCHES "^(ELF|MACHO|PE)$")
    message(FATAL_ERROR "Unsupported TCC_TARGET_OS='${TCC_TARGET_OS}'. Choose ELF, MACHO, or PE.")
endif()

add_compile_definitions(TCC_TARGET_${TCC_TARGET})
if(TCC_TARGET_OS STREQUAL "MACHO")
    add_compile_definitions(TCC_TARGET_MACHO)
elseif(TCC_TARGET_OS STREQUAL "PE")
    add_compile_definitions(TCC_TARGET_PE)
endif()

message(STATUS "TCC code-generation target: ${TCC_TARGET}")
message(STATUS "TCC output format: ${TCC_TARGET_OS}")

# The host runtime is optional; the GBA runtime is a separate target-specific
# archive and must not be confused with this host runtime.
option(TCC_BUILD_RUNTIME "Build the host TCC runtime archive with TCC" OFF)
option(TCC_BUILD_DEMOS "Build libtcc demonstration programs" OFF)

add_subdirectory(libtcc)
add_subdirectory(tcc)
if(TCC_BUILD_RUNTIME AND NOT WIN32)
    add_subdirectory(runtime)
endif()
if(TCC_BUILD_DEMOS)
    add_subdirectory(demo)
endif()
