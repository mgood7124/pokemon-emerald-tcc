cmake_minimum_required(VERSION 3.20)
project(runtime LANGUAGES C)

set(TCC_RUNTIME_LIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lib")
set(TCC_RUNTIME_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/include")
set(TCC_RUNTIME_OUT "${CMAKE_CURRENT_BINARY_DIR}/libtcc1.a")
set(TCC_DRIVER "$<TARGET_FILE:tcc>")

set(TCC_RUNTIME_LIB_SRC
    "${TCC_RUNTIME_LIB_PATH}/libtcc1.c"
    "${TCC_RUNTIME_LIB_PATH}/alloca86_64-bt.S"
    "${TCC_RUNTIME_LIB_PATH}/alloca86_64.S"
)

if(APPLE)
    list(APPEND TCC_RUNTIME_LIB_SRC "${TCC_RUNTIME_LIB_PATH}/va_list.c")
    set(TCC_RUNTIME_OBJECTS libtcc1.o alloca86_64-bt.o alloca86_64.o va_list.o)
elseif(CMAKE_SYSTEM_NAME MATCHES "Linux")
    list(APPEND TCC_RUNTIME_LIB_SRC
        "${TCC_RUNTIME_LIB_PATH}/va_list.c"
        "${TCC_RUNTIME_LIB_PATH}/bcheck.c"
    )
    set(TCC_RUNTIME_OBJECTS libtcc1.o alloca86_64-bt.o alloca86_64.o va_list.o bcheck.o)
else()
    message(FATAL_ERROR "The vendored runtime build is not yet implemented for this host.")
endif()

set(TCC_RUNTIME_COMMANDS
    COMMAND "${TCC_DRIVER}" -c "${TCC_RUNTIME_LIB_PATH}/libtcc1.c" -o libtcc1.o -D_ANSI_SOURCE -I"${TCC_RUNTIME_INCLUDE_PATH}" -B"${CMAKE_INSTALL_PREFIX}/lib/tcc"
    COMMAND "${TCC_DRIVER}" -c "${TCC_RUNTIME_LIB_PATH}/alloca86_64-bt.S" -o alloca86_64-bt.o -D_ANSI_SOURCE -B"${CMAKE_INSTALL_PREFIX}/lib/tcc"
    COMMAND "${TCC_DRIVER}" -c "${TCC_RUNTIME_LIB_PATH}/alloca86_64.S" -o alloca86_64.o -D_ANSI_SOURCE -B"${CMAKE_INSTALL_PREFIX}/lib/tcc"
)
if(APPLE OR CMAKE_SYSTEM_NAME MATCHES "Linux")
    list(APPEND TCC_RUNTIME_COMMANDS
        COMMAND "${TCC_DRIVER}" -c "${TCC_RUNTIME_LIB_PATH}/va_list.c" -o va_list.o -D_ANSI_SOURCE -I"${TCC_RUNTIME_INCLUDE_PATH}" -B"${CMAKE_INSTALL_PREFIX}/lib/tcc"
    )
endif()
if(CMAKE_SYSTEM_NAME MATCHES "Linux")
    list(APPEND TCC_RUNTIME_COMMANDS
        COMMAND "${TCC_DRIVER}" -c "${TCC_RUNTIME_LIB_PATH}/bcheck.c" -o bcheck.o -D_ANSI_SOURCE -I"${TCC_RUNTIME_INCLUDE_PATH}" -B"${CMAKE_INSTALL_PREFIX}/lib/tcc"
    )
endif()
list(APPEND TCC_RUNTIME_COMMANDS
    COMMAND "${TCC_DRIVER}" -ar rcs "${TCC_RUNTIME_OUT}" ${TCC_RUNTIME_OBJECTS}
)

add_custom_command(
    OUTPUT "${TCC_RUNTIME_OUT}"
    ${TCC_RUNTIME_COMMANDS}
    DEPENDS tcc ${TCC_RUNTIME_LIB_SRC}
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    VERBATIM
)
add_custom_target(libtcc1 ALL DEPENDS "${TCC_RUNTIME_OUT}")

install(FILES "${TCC_RUNTIME_OUT}" DESTINATION lib/tcc)
file(GLOB TCC_RUNTIME_HEADERS "${TCC_RUNTIME_INCLUDE_PATH}/*.h")
install(FILES ${TCC_RUNTIME_HEADERS} DESTINATION lib/tcc/include)
