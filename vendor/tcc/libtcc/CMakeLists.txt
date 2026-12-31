cmake_minimum_required(VERSION 3.20)
project(libtcc VERSION 0.9.27 LANGUAGES C)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release")
endif()
message(STATUS "CMakeLists.txt for ${PROJECT_NAME}")
message(STATUS "CMAKE_BUILD_TYPE is ${CMAKE_BUILD_TYPE}")

if(APPLE OR CMAKE_SYSTEM_NAME MATCHES "Linux")
    add_compile_options(-Wall -Wextra -DONE_SOURCE=0 -Wdeclaration-after-statement -fno-strict-aliasing -Wno-pointer-sign -Wno-sign-compare -Wno-unused-result)
elseif(WIN32)
    add_compile_options(-Wall -DLIBTCC_AS_DLL -DONE_SOURCE=0 -fno-strict-aliasing)
endif()

include_directories(./include ./src)
file(GLOB LIBTCC_HEADERS "./include/*.h")
file(GLOB LIBTCC_CORE_HEADERS "./src/*.h")

if(APPLE)
    include_directories(./src/macosx)
    file(GLOB PLATFORM_HEADERS "./src/macosx/*.h")
elseif(CMAKE_SYSTEM_NAME MATCHES "Linux")
    include_directories(./src/linux)
    file(GLOB PLATFORM_HEADERS "./src/linux/*.h")
elseif(WIN32)
    include_directories(./src/win32)
    file(GLOB PLATFORM_HEADERS "./src/win32/*.h")
endif()

aux_source_directory(./src LIBTCC_CORE_SRC)
list(FILTER LIBTCC_CORE_SRC EXCLUDE REGEX "/thumb1-(encode|codegen)\\.c$")
if(TCC_TARGET STREQUAL "ARM")
    # The AArch32 backend must not pick up host x86 or any future AArch64
    # implementation sources. ARMv4T/ARMv7 selection is handled inside the
    # AArch32 backend through TCC_CPU_VERSION.
    list(FILTER LIBTCC_CORE_SRC EXCLUDE REGEX "/(i386|x86_64)-.*\\.c$")
elseif(TCC_TARGET STREQUAL "AARCH64")
    # AArch64 is a separate ISA and ABI. This vendored TCC revision has no
    # AArch64 code generator; do not silently compile the AArch32 ARM backend
    # (or host backends) and label the result AArch64.
    message(FATAL_ERROR
        "TCC_TARGET=AARCH64 is not supported: this TinyCC source tree has no AArch64 code generator")
elseif(TCC_TARGET STREQUAL "X86_64")
    list(FILTER LIBTCC_CORE_SRC EXCLUDE REGEX "/i386-(gen|link)\\.c$")
    list(FILTER LIBTCC_CORE_SRC EXCLUDE REGEX "/(arm)-(gen|link|asm)-?.*\\.c$")
elseif(TCC_TARGET STREQUAL "I386")
    list(FILTER LIBTCC_CORE_SRC EXCLUDE REGEX "/x86_64-.*\\.c$")
    list(FILTER LIBTCC_CORE_SRC EXCLUDE REGEX "/(arm)-(gen|link|asm)-?.*\\.c$")
endif()
if(WIN32)
    list(APPEND LIBTCC_CORE_SRC ./src/win32/tccpe.c)
endif()

# Keep the standalone Allegrex backend primitives in the native CMake
# build even before the backend is wired into libtcc's compiler pipeline.
# This makes their headers/objects consumable by TCC-side integration work
# without requiring a PSP cross toolchain.
option(TCC_BUILD_MIPS_PSP_BACKEND "Build the standalone MIPS/Allegrex backend foundation" ON)
if(TCC_BUILD_MIPS_PSP_BACKEND)
    add_library(tcc-mips-psp-backend STATIC
        src/mips/mips-encode.c
        src/mips/mips-reloc.c
        src/mips/mips-abi.c
        src/mips/mips-codegen.c
        src/mips/mips-frame.c
        src/mips/mips-call.c
        src/mips/mips-param.c
        src/mips/mips-return.c
        src/mips/mips-elf32.c
        src/mips/mips-psp-elf.c
        src/mips/mips-psp-link.c
    )
    target_include_directories(tcc-mips-psp-backend
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/mips
    )
    set_target_properties(tcc-mips-psp-backend PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        POSITION_INDEPENDENT_CODE ON
        OUTPUT_NAME tcc-mips-psp
    )
    install(TARGETS tcc-mips-psp-backend
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION bin
    )
endif()

# ARMv4T Thumb-1 encoding primitives are isolated until the C backend,
# assembler parser, mode-aware relocations and interworking are integrated.
add_library(tcc-thumb1-encoder STATIC src/thumb1-encode.c)
target_include_directories(tcc-thumb1-encoder PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(tcc-thumb1-encoder PROPERTIES
    C_STANDARD 99 C_STANDARD_REQUIRED ON POSITION_INDEPENDENT_CODE ON)

# A small executable Thumb-1 emission layer, still separate from arm-gen.c.
add_library(tcc-thumb1-codegen STATIC src/thumb1-codegen.c)
target_link_libraries(tcc-thumb1-codegen PUBLIC tcc-thumb1-encoder)
target_include_directories(tcc-thumb1-codegen PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(tcc-thumb1-codegen PROPERTIES
    C_STANDARD 99 C_STANDARD_REQUIRED ON POSITION_INDEPENDENT_CODE ON)

# Keep the encoder's regression suite available to both the repository's
# Make-based tests and anyone building the vendored TCC tree with CTest.
include(CTest)
if(BUILD_TESTING)
    add_executable(test-thumb1-encode
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../tests/test-thumb1-encode.c)
    target_link_libraries(test-thumb1-encode PRIVATE tcc-thumb1-encoder)
    # Assertions are the test oracle; keep them active in Release CI builds.
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test-thumb1-encode PRIVATE -UNDEBUG)
    endif()
    set_target_properties(test-thumb1-encode PROPERTIES
        C_STANDARD 99 C_STANDARD_REQUIRED ON)
    add_test(NAME thumb1-encode COMMAND test-thumb1-encode)

    add_executable(test-thumb1-codegen
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../tests/test-thumb1-codegen.c)
    target_link_libraries(test-thumb1-codegen PRIVATE tcc-thumb1-codegen)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test-thumb1-codegen PRIVATE -UNDEBUG)
    endif()
    set_target_properties(test-thumb1-codegen PROPERTIES
        C_STANDARD 99 C_STANDARD_REQUIRED ON)
    add_test(NAME thumb1-codegen COMMAND test-thumb1-codegen)
    add_executable(test-arm-thumb-reloc
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../tests/test-arm-thumb-reloc.c)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test-arm-thumb-reloc PRIVATE -UNDEBUG)
    endif()
    set_target_properties(test-arm-thumb-reloc PROPERTIES
        C_STANDARD 99 C_STANDARD_REQUIRED ON)
    # Exercise hostile ELF relocation addresses under UBSan. Keep the
    # sanitizer scoped to this small, standalone arithmetic test so normal
    # libtcc builds remain unaffected.
    option(TCC_TEST_ARM_RELOC_UBSAN
        "Run ARM Thumb relocation tests with undefined-behaviour sanitizer" ON)
    if(TCC_TEST_ARM_RELOC_UBSAN AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test-arm-thumb-reloc PRIVATE
            -fsanitize=undefined -fno-sanitize-recover=undefined)
        target_link_options(test-arm-thumb-reloc PRIVATE
            -fsanitize=undefined -fno-sanitize-recover=undefined)
    endif()
    add_test(NAME arm-thumb-reloc COMMAND test-arm-thumb-reloc)
    add_executable(test-arm-emit
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../tests/test-arm-emit.c)
    target_include_directories(test-arm-emit PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test-arm-emit PRIVATE -UNDEBUG)
    endif()
    set_target_properties(test-arm-emit PROPERTIES
        C_STANDARD 99 C_STANDARD_REQUIRED ON)
    add_test(NAME arm-emit COMMAND test-arm-emit)

    # Test the two AArch32 ISA baselines relevant to this backend.
    foreach(profile IN ITEMS armv4t armv7)
        add_executable(test-arm-profile-${profile}
            ${CMAKE_CURRENT_SOURCE_DIR}/../../../tests/test-arm-target-profiles.c)
        target_include_directories(test-arm-profile-${profile} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src)
        if(profile STREQUAL "armv4t")
            target_compile_definitions(test-arm-profile-${profile} PRIVATE
                TCC_TARGET_ARM TEST_AARCH32 TCC_CPU_VERSION=4)
        else()
            target_compile_definitions(test-arm-profile-${profile} PRIVATE
                TCC_TARGET_ARM TEST_AARCH32 TCC_CPU_VERSION=7)
        endif()
        add_test(NAME arm-profile-${profile} COMMAND test-arm-profile-${profile})
    endforeach()

endif()

add_library(libtcc SHARED
    ${LIBTCC_CORE_SRC}
    ${LIBTCC_CORE_HEADERS}
    ${PLATFORM_HEADERS}
    ${LIBTCC_HEADERS}
)
set_target_properties(libtcc PROPERTIES
    OUTPUT_NAME "tcc"
    VERSION ${PROJECT_VERSION}
    SOVERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}"
    POSITION_INDEPENDENT_CODE ON
)

# The ARM backend calls the standalone Thumb-1 lowering layer when compiling
# Thumb-state integer operations. Keep it out of non-ARM libtcc builds.
if(TCC_TARGET STREQUAL "ARM")
    target_link_libraries(libtcc PRIVATE tcc-thumb1-codegen)
endif()

# Make installed TCC relocatable to the selected install prefix and discover
# the host's multiarch system libraries (e.g. x86_64-linux-gnu).
target_compile_definitions(libtcc PRIVATE
    "CONFIG_TCCDIR=\"${CMAKE_INSTALL_PREFIX}/lib/tcc\""
)
if(CMAKE_LIBRARY_ARCHITECTURE)
    target_compile_definitions(libtcc PRIVATE
        "CONFIG_TRIPLET=\"${CMAKE_LIBRARY_ARCHITECTURE}\""
    )
endif()

if(CMAKE_SYSTEM_NAME MATCHES "Linux")
    target_link_libraries(libtcc PRIVATE m dl)
endif()

install(TARGETS tcc-thumb1-encoder ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS tcc-thumb1-codegen ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(FILES src/thumb1-encode.h src/thumb1-codegen.h src/arm-emit.h DESTINATION include/tcc)

install(TARGETS libtcc
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)
install(FILES ${LIBTCC_HEADERS} DESTINATION include/tcc)
