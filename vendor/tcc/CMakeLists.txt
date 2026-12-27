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

# Build the host runtime with the just-built TCC driver. This is still part of
# the native bootstrap; no external assembler or archive tool is involved.
option(TCC_BUILD_RUNTIME "Build the TCC runtime archive with TCC" OFF)
option(TCC_BUILD_DEMOS "Build libtcc demonstration programs" OFF)

add_subdirectory(libtcc)
add_subdirectory(tcc)
if(TCC_BUILD_RUNTIME AND NOT WIN32)
    add_subdirectory(runtime)
endif()
if(TCC_BUILD_DEMOS)
    add_subdirectory(demo)
endif()
