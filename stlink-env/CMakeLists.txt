###
# The POSIX drop-ins, system-specific definitions and libraries
###

# Check for system-specific additional header files and libraries
include(CheckIncludeFile)
include(CheckLibraryExists)
include(CheckSymbolExists)

set(STLINK_DEFINITIONS)      # collect all system-specific compiler definitions here
set(STLINK_COMPILE_OPTIONS)  # collect all system-specific compiler flags here

# ====================================================================================================

## Windows-specific build configuration
if (WIN32)
    message(STATUS "Configuring for Windows (Windows 10+)")

    # Compiler definitions for Windows
    list(APPEND STLINK_DEFINITIONS
        -D_WIN32_WINNT=0x0A00   # Minimum system requirement: Windows 10
        -DWIN32_LEAN_AND_MEAN   # Keep windows.h from pulling in winsock.h v1, which conflicts with
                                # winsock2.h regardless of include order (libusb.h drags in windows.h
                                # ahead of remote.h/win32_socket.h in some TUs)
    )

endif()

## Additional fixes for MSVC
if (MSVC)
    # Use string.h rather than strings.h and disable annoying warnings
    list(APPEND STLINK_DEFINITIONS
        -DHAVE_STRING_H
        -D_CRT_SECURE_NO_WARNINGS
        -D_CRT_NONSTDC_NO_WARNINGS
        )
    list(APPEND STLINK_COMPILE_OPTIONS /wd4710)
endif()

# ====================================================================================================

### libusb

find_package(libusb REQUIRED)


### Stack Smashing Protection Library (SSP)

CHECK_LIBRARY_EXISTS(ssp __stack_chk_fail "" _stack_chk_fail_exists)
if (_stack_chk_fail_exists)
    if (WIN32)
        set(SSP_LIB -static ssp) # static linking
    else ()
        set(SSP_LIB ssp)
    endif()
else ()
    set(SSP_LIB "")
endif()


### Monotonic clock clock_gettime() [POSIX], used by time_ms() (Windows: GetTickCount64())
# glibc before 2.17 provides it in librt only: "Link with -lrt (only for glibc versions before
# 2.17)" (https://man7.org/linux/man-pages/man3/clock_gettime.3.html). rt is linked only if the
# C library itself does not provide the function.

set(STLINK_RT_LIBRARY "")
if (NOT WIN32)
    CHECK_SYMBOL_EXISTS(clock_gettime "time.h" STLINK_HAVE_CLOCK_GETTIME)
    if (NOT STLINK_HAVE_CLOCK_GETTIME)
        CHECK_LIBRARY_EXISTS(rt clock_gettime "" STLINK_HAVE_CLOCK_GETTIME_RT)
        if (STLINK_HAVE_CLOCK_GETTIME_RT)
            set(STLINK_RT_LIBRARY rt)
        else ()
            message(FATAL_ERROR "clock_gettime() not found, neither in the C library nor in librt.")
        endif()
    endif()
endif()


### Check for C standard library include files [POSIX]

CHECK_INCLUDE_FILE(sys/mman.h STLINK_HAVE_SYS_MMAN_H)

CHECK_INCLUDE_FILE(sys/time.h STLINK_HAVE_SYS_TIME_H)

CHECK_INCLUDE_FILE(unistd.h STLINK_HAVE_UNISTD_H)
if (STLINK_HAVE_UNISTD_H)
    list(APPEND STLINK_DEFINITIONS -DSTLINK_HAVE_UNISTD_H)
endif()


### Check for non C standard library include files [POSIX]

if (NOT WIN32)
    CHECK_INCLUDE_FILE(dirent.h STLINK_HAVE_DIRENT_H)
    if (STLINK_HAVE_DIRENT_H)
        list(APPEND STLINK_DEFINITIONS -DSTLINK_HAVE_DIRENT_H)
    else ()
        message(FATAL_ERROR "dirent.h not found! init_chipids can not be compiled for Unix/Linux.")
    endif()
else () # WIN32
    message(STATUS "Windows platform detected. Using Windows API for init_chipids.")
    list(APPEND STLINK_DEFINITIONS -DSTLINK_HAVE_WINDOWS_H)
endif()

# ====================================================================================================


# --------------------------------------------------------------------------------------------------
# The POSIX drop-ins
#
# One target per drop-in, always defined, so that a consumer links it without an if: where the
# system lacks the header, an OBJECT library with its source and header (an INTERFACE library for
# the header-only unistd), elsewhere an empty INTERFACE library. A consumer links each drop-in it
# uses directly: a direct link of an OBJECT library brings its code and its header together, a
# consumer further down gets the header only, the code being in what it links.
# --------------------------------------------------------------------------------------------------

# The definitions and options the root sets for its targets, for the drop-ins of this directory
add_definitions(${STLINK_DEFINITIONS})
add_compile_options(${STLINK_COMPILE_OPTIONS})

# getopt.h, getopt_long(): Windows, for the tools (compiled into st-common)
if (WIN32)
    add_library(stlink-env-getopt OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/getopt/src/getopt.c)

    target_include_directories(
        stlink-env-getopt
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/getopt/include
    )

    # MSVC: installed with the library, as before
    if (MSVC)
        install(
            FILES
                ${CMAKE_CURRENT_SOURCE_DIR}/getopt/include/getopt.h
            DESTINATION
                ${CMAKE_INSTALL_INCLUDEDIR}
        )
    endif()
else ()
    add_library(stlink-env-getopt INTERFACE)
endif()

# unistd.h: Windows, a header only (the POSIX names mapped to the MSVC ones)
add_library(stlink-env-unistd INTERFACE)

if (WIN32)
    target_include_directories(
        stlink-env-unistd
        INTERFACE
            ${CMAKE_CURRENT_SOURCE_DIR}/unistd/include
    )

    # installed with the library, whose installed headers include it, where the system has none
    if (NOT STLINK_HAVE_UNISTD_H)
        install(
            FILES
                ${CMAKE_CURRENT_SOURCE_DIR}/unistd/include/unistd.h
            DESTINATION
                ${CMAKE_INSTALL_INCLUDEDIR}
        )
    endif()
endif()

# sys/mman.h, mmap(): where the system has none; its header includes unistd.h
if (NOT STLINK_HAVE_SYS_MMAN_H AND WIN32)
    add_library(stlink-env-mman OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/mman/src/sys_mmap.c)

    target_include_directories(
        stlink-env-mman
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/mman/include
    )

    target_link_libraries(
        stlink-env-mman
        PUBLIC
            stlink-env-unistd
    )

    # compiled into the shared library too
    set_target_properties(stlink-env-mman PROPERTIES POSITION_INDEPENDENT_CODE ON)

    # installed with the library, whose installed headers include it; into sys/ as <sys/mman.h>
    install(
        FILES
            ${CMAKE_CURRENT_SOURCE_DIR}/mman/include/sys/mman.h
        DESTINATION
            ${CMAKE_INSTALL_INCLUDEDIR}/sys
    )
else ()
    add_library(stlink-env-mman INTERFACE)
endif()

# sys/time.h, gettimeofday(): where the system has none (MSVC)
if (NOT STLINK_HAVE_SYS_TIME_H AND WIN32)
    add_library(stlink-env-time OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/time/src/sys_time.c)

    target_include_directories(
        stlink-env-time
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/time/include
    )

    # compiled into the shared library too
    set_target_properties(stlink-env-time PROPERTIES POSITION_INDEPENDENT_CODE ON)

    # installed with the library, whose installed headers include it; into sys/ as <sys/time.h>
    install(
        FILES
            ${CMAKE_CURRENT_SOURCE_DIR}/time/include/sys/time.h
        DESTINATION
            ${CMAKE_INSTALL_INCLUDEDIR}/sys
    )
else ()
    add_library(stlink-env-time INTERFACE)
endif()


# ====================================================================================================

### Propagate system-specific additional definitions, headers and libraries to parent scope
set(STLINK_DEFINITIONS ${STLINK_DEFINITIONS} PARENT_SCOPE)
set(STLINK_COMPILE_OPTIONS ${STLINK_COMPILE_OPTIONS} PARENT_SCOPE)
set(SSP_LIB ${SSP_LIB} PARENT_SCOPE)
set(STLINK_RT_LIBRARY ${STLINK_RT_LIBRARY} PARENT_SCOPE)