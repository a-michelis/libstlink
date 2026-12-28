###
# The stlink library: shared and static targets, headers, install rules,
# pkg-config and CMake package, device configuration and chip files
###

# Project version file
configure_file("${PROJECT_SOURCE_DIR}/stlink/res/version.h.in"
               "${CMAKE_BINARY_DIR}/inc/version.h")

# Define source- and headerfiles for stlink library
# Header files, each listed once in the group that says whether it is installed for applications
# and where it is documented (doc/api), so that a new header is only installed when added here.
# The Windows-specific ones are added by stlink-env/CMakeLists.txt.
# Public API: installed and documented
set(STLINK_API_HEADERS
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stlink.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stlink_api.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stlink_backend.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stlink_error.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/chipid.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/common_flash.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/flash_loader.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/helper.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/logging.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/map_file.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/md5.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/option_bytes.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/read_write.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/remote.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/sg_legacy.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/swo_trace.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/usb.h")
# Included by the public headers: installed, not documented
set(STLINK_INCLUDED_HEADERS
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stlink_cmd.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stm32.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stm32_flash.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stm32_register.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/libusb_settings.h"
    "${CMAKE_BINARY_DIR}/inc/version.h")
# Internal, but installed as by v1.9.0: documented with the internal functions
set(STLINK_INTERNAL_HEADERS
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/calculate.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/lib_md5.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stlink_fs.h"
    "${CMAKE_SOURCE_DIR}/stlink/include/stlink/stlink_threads.h")
# Internal, not installed: documented with the internal functions
set(STLINK_LIB_PRIVATE_HEADERS
    "${CMAKE_SOURCE_DIR}/stlink/include_pv/stlink/common_flash_internal.h"
    "${CMAKE_SOURCE_DIR}/stlink/include_pv/stlink/progress.h"
    "${CMAKE_SOURCE_DIR}/stlink/include_pv/stlink/stlink_error_internal.h"
    "${CMAKE_SOURCE_DIR}/stlink/include_pv/stlink/stlink_hw.h"
    "${CMAKE_SOURCE_DIR}/stlink/include_pv/stlink/target_internal.h")
list(APPEND STLINK_HEADERS ${STLINK_API_HEADERS} ${STLINK_INCLUDED_HEADERS} ${STLINK_INTERNAL_HEADERS}
                           ${STLINK_LIB_PRIVATE_HEADERS})

file(GLOB STLINK_LIB_SOURCES
    "${CMAKE_SOURCE_DIR}/stlink/src/*.c")
list(APPEND STLINK_SOURCES ${STLINK_LIB_SOURCES})

# The platform-aware abstraction layers of the library: threads (stlink_threads.h), file system
# lookups (stlink_fs.h: the executable's own location, walking a directory) and, on Windows, the
# Winsock wrapper (win32_socket.h). One implementation per platform in src/platform, selected here
# rather than with preprocessor branches inside a single file.
if (WIN32)
    list(APPEND STLINK_SOURCES "${CMAKE_SOURCE_DIR}/stlink/src/platform/stlink_threads_win32.c"
                               "${CMAKE_SOURCE_DIR}/stlink/src/platform/stlink_fs_win32.c"
                               "${CMAKE_SOURCE_DIR}/stlink/src/platform/win32_socket.c")
    list(APPEND STLINK_HEADERS "${CMAKE_SOURCE_DIR}/stlink/include/stlink/win32_socket.h")
else ()
    list(APPEND STLINK_SOURCES "${CMAKE_SOURCE_DIR}/stlink/src/platform/stlink_threads_posix.c"
                               "${CMAKE_SOURCE_DIR}/stlink/src/platform/stlink_fs_posix.c")
endif()

# Install library header files, except the internal ones
set(STLINK_INSTALL_HEADERS ${STLINK_HEADERS})
list(REMOVE_ITEM STLINK_INSTALL_HEADERS ${STLINK_LIB_PRIVATE_HEADERS})
install(FILES ${STLINK_INSTALL_HEADERS} DESTINATION ${STLINK_INCLUDE_PATH})

if (MSVC)
    # libusb_settings.h (installed above) includes libusb.h, so downstream consumers of
    # stlink-static.lib need it too - v1.8.0 shipped it, the vcpkg switch stopped bundling it
    # (issue #2). getopt.h: installed by stlink-env/CMakeLists.txt.
    install(FILES "${LIBUSB_INCLUDE_DIR}/libusb.h" DESTINATION "${STLINK_INCLUDE_PATH}/libusb-1.0")
endif()


###
# Shared library
###

# Set library name
set(STLINK_LIB_SHARED ${PROJECT_NAME}-shared)

add_library(${STLINK_LIB_SHARED} SHARED ${STLINK_HEADERS} ${STLINK_SOURCES})

set(STLINK_SHARED_VERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH})
message(STATUS "STLINK_LIB_SHARED: ${STLINK_LIB_SHARED}")
message(STATUS "VERSION: ${STLINK_SHARED_VERSION}")

set_target_properties(${STLINK_LIB_SHARED} PROPERTIES
                        SOVERSION ${PROJECT_VERSION_MAJOR}
                        VERSION ${STLINK_SHARED_VERSION}
                        OUTPUT_NAME ${PROJECT_NAME}
                        DEFINE_SYMBOL STLINK_API_EXPORTS # selects dllexport in stlink_api.h
                        )

# Header files of the installed library, for the exported target (see stlinkTargets.cmake)
target_include_directories(${STLINK_LIB_SHARED} INTERFACE $<INSTALL_INTERFACE:${STLINK_INCLUDE_PATH}>)

# Include directories: the public headers (and the generated version.h) for the library and, as
# system headers, for its users; the private headers for the library only. Two calls for the public
# ones: SYSTEM PUBLIC would make them system headers for the library itself too and hide the
# warnings of its own headers.
target_include_directories(
    ${STLINK_LIB_SHARED}
    SYSTEM INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/stlink>
        $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/inc>
)

target_include_directories(
    ${STLINK_LIB_SHARED}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include/stlink
        ${PROJECT_BINARY_DIR}/inc
        ${CMAKE_CURRENT_SOURCE_DIR}/include_pv/stlink
)

# Windows: STLINK_API marks only the public API with __declspec(dllexport), but the
# DLL keeps exporting all functions as before, including the internal ones exported
# by earlier releases.
# MSVC: WINDOWS_EXPORT_ALL_SYMBOLS passes a module definition (.def) file with all
# global symbols of the object files to the linker; other compilers/OSes ignore it.
# (https://cmake.org/cmake/help/latest/prop_tgt/WINDOWS_EXPORT_ALL_SYMBOLS.html)
set_target_properties(${STLINK_LIB_SHARED} PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
# MinGW/Cygwin (GNU ld): explicitly exported symbols turn off the automatic export of
# all other global symbols, --export-all-symbols keeps it.
# (https://sourceware.org/binutils/docs/ld/Options.html)
if (MINGW OR CYGWIN)
    target_link_options(${STLINK_LIB_SHARED} PRIVATE "-Wl,--export-all-symbols")
endif()

# Link dependencies of the shared and the static library, using the modern imported target of
# libusb (STLINK_THREAD_LIBRARY and STLINK_RT_LIBRARY are empty on Windows)
set(STLINK_LIB_DEPENDENCIES libusb::libusb ${STLINK_THREAD_LIBRARY} ${STLINK_RT_LIBRARY} ${SSP_LIB})
if (WIN32)
    list(APPEND STLINK_LIB_DEPENDENCIES wsock32 ws2_32)
endif()
# The POSIX drop-ins the library and its headers use, linked directly: their code (mman, time) is
# compiled into the library, their headers reach its users in the build tree. Not exported: the
# installed library carries their headers itself (see above).
list(APPEND STLINK_LIB_DEPENDENCIES
    $<BUILD_INTERFACE:stlink-env-unistd>
    $<BUILD_INTERFACE:stlink-env-mman>
    $<BUILD_INTERFACE:stlink-env-time>)
target_link_libraries(${STLINK_LIB_SHARED} ${STLINK_LIB_DEPENDENCIES})

# Installation rules for shared library (DLL vs. SO):
# shared libraries (.so, .dylib) go to `lib` (LIBRARY),
# DLLs go to `bin` (RUNTIME), their import libraries (.lib, .dll.a) go to `lib` (ARCHIVE)
install(TARGETS ${STLINK_LIB_SHARED} EXPORT stlinkTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        )


###
# Static library
###

# Set library name
set(STLINK_LIB_STATIC ${PROJECT_NAME}-static)
set(STLINK_LIB_STATIC_OUTPUT_NAME ${PROJECT_NAME})
if (MSVC)
    set(STLINK_LIB_STATIC_OUTPUT_NAME ${PROJECT_NAME}-static)
endif()

add_library(${STLINK_LIB_STATIC} STATIC ${STLINK_HEADERS} ${STLINK_SOURCES})
message(STATUS "STLINK_LIB_STATIC: ${STLINK_LIB_STATIC}")
set_target_properties(${STLINK_LIB_STATIC} PROPERTIES OUTPUT_NAME ${STLINK_LIB_STATIC_OUTPUT_NAME})

# Header files of the installed library, for the exported target (see stlinkTargets.cmake)
target_include_directories(${STLINK_LIB_STATIC} INTERFACE $<INSTALL_INTERFACE:${STLINK_INCLUDE_PATH}>)

# Include directories: the public headers (and the generated version.h) for the library and, as
# system headers, for its users; the private headers for the library only. Two calls for the public
# ones: SYSTEM PUBLIC would make them system headers for the library itself too and hide the
# warnings of its own headers.
target_include_directories(
    ${STLINK_LIB_STATIC}
    SYSTEM INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/stlink>
        $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/inc>
)

target_include_directories(
    ${STLINK_LIB_STATIC}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include/stlink
        ${PROJECT_BINARY_DIR}/inc
        ${CMAKE_CURRENT_SOURCE_DIR}/include_pv/stlink
)

target_link_libraries(${STLINK_LIB_STATIC} ${STLINK_LIB_DEPENDENCIES})

install(TARGETS ${STLINK_LIB_STATIC} EXPORT stlinkTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})


###
# Package configuration files
###

## pkg-config (stlink.pc)
# includedir is the directory holding stlink.h. libusb-1.0 is a private requirement:
# the installed headers include libusb.h, but applications need not link libusb.
# Libs.private lists the other link dependencies of the static library: the thread library
# (CMAKE_THREAD_LIBS_INIT of FindThreads, empty where the C library provides the threads) and rt
# where clock_gettime() needs it (STLINK_RT_LIBRARY); on Windows SSP_LIB, wsock32 and ws2_32
# (Winsock: remote.c, win32_socket.c) as the static library links them (see above).
# prefix:
# - Windows: relative to ${pcfiledir}, the directory pkg-config found the file in, if the file is
#   installed below the prefix; the binary packages (ZIP) can be unpacked anywhere.
# - otherwise: the installation prefix of the install step (CMAKE_INSTALL_PREFIX of the install
#   script; $<INSTALL_PREFIX> in install(CODE) needs CMake 3.27), so that it also holds for
#   `cmake --install --prefix`; DESTDIR is not part of it. A relative
#   --prefix is made absolute, the root directory is the empty prefix. The file is configured in
#   two steps: everything but prefix now, prefix at install time. An installation moved as a
#   whole needs `pkg-config --define-prefix`.
# Install directories given as relative paths are below ${prefix}, absolute ones are used verbatim.
set(STLINK_PC_LIBDIR ${CMAKE_INSTALL_LIBDIR})
set(STLINK_PC_INCLUDEDIR ${STLINK_INCLUDE_PATH})
foreach(STLINK_PC_VAR STLINK_PC_LIBDIR STLINK_PC_INCLUDEDIR)
    if (NOT IS_ABSOLUTE "${${STLINK_PC_VAR}}")
        set(${STLINK_PC_VAR} "\${prefix}/${${STLINK_PC_VAR}}") # relative to the installation prefix
    endif()
endforeach()
set(STLINK_PC_LIBS_PRIVATE ${CMAKE_THREAD_LIBS_INIT})
if (STLINK_RT_LIBRARY)
    list(APPEND STLINK_PC_LIBS_PRIVATE "-l${STLINK_RT_LIBRARY}")
endif()
if (WIN32)
    foreach(STLINK_PC_LIB ${SSP_LIB} wsock32 ws2_32)
        if (NOT STLINK_PC_LIB MATCHES "^-") # library names only: -static of SSP_LIB would make the
            list(APPEND STLINK_PC_LIBS_PRIVATE "-l${STLINK_PC_LIB}") # whole application link static
        endif()
    endforeach()
endif()
set(STLINK_PC_LIBS_PRIVATE_FIELD "") # the field is left out if empty
if (STLINK_PC_LIBS_PRIVATE)
    list(JOIN STLINK_PC_LIBS_PRIVATE " " STLINK_PC_LIBS_PRIVATE)
    set(STLINK_PC_LIBS_PRIVATE_FIELD "\nLibs.private: ${STLINK_PC_LIBS_PRIVATE}")
endif()
set(STLINK_PC_INSTALL_DIR ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
set(STLINK_PC_PREFIX "@STLINK_PC_PREFIX@") # set at install time
if (WIN32 AND NOT IS_ABSOLUTE "${STLINK_PC_INSTALL_DIR}")
    # One ".." per directory level, e.g. "../.." for lib/pkgconfig
    cmake_path(SET STLINK_PC_PREFIX_PATH NORMALIZE "${CMAKE_INSTALL_PREFIX}")
    cmake_path(ABSOLUTE_PATH STLINK_PC_INSTALL_DIR BASE_DIRECTORY "${STLINK_PC_PREFIX_PATH}" NORMALIZE
               OUTPUT_VARIABLE STLINK_PC_INSTALL_PATH)
    cmake_path(IS_PREFIX STLINK_PC_PREFIX_PATH "${STLINK_PC_INSTALL_PATH}" STLINK_PC_BELOW_PREFIX)
    if (STLINK_PC_BELOW_PREFIX)
        cmake_path(RELATIVE_PATH STLINK_PC_PREFIX_PATH BASE_DIRECTORY "${STLINK_PC_INSTALL_PATH}"
                   OUTPUT_VARIABLE STLINK_PC_PREFIX)
        string(REGEX REPLACE "/$" "" STLINK_PC_PREFIX "${STLINK_PC_PREFIX}")
        set(STLINK_PC_PREFIX "\${pcfiledir}/${STLINK_PC_PREFIX}")
    endif()
endif()
configure_file("${CMAKE_SOURCE_DIR}/cmake/pkgconfig/stlink.pc.in"
               "${CMAKE_BINARY_DIR}/cmake/pkgconfig/stlink.pc.in" @ONLY)
install(CODE "
    set(STLINK_PC_PREFIX \"\${CMAKE_INSTALL_PREFIX}\")
    if (NOT STLINK_PC_PREFIX STREQUAL \"\" AND NOT IS_ABSOLUTE \"\${STLINK_PC_PREFIX}\")
        cmake_path(ABSOLUTE_PATH STLINK_PC_PREFIX) # relative to the working directory
    endif()
    cmake_path(NORMAL_PATH STLINK_PC_PREFIX)
    string(REGEX REPLACE \"/+$\" \"\" STLINK_PC_PREFIX \"\${STLINK_PC_PREFIX}\")
    configure_file(\"${CMAKE_BINARY_DIR}/cmake/pkgconfig/stlink.pc.in\"
                   \"${CMAKE_BINARY_DIR}/cmake/pkgconfig/stlink.pc\" @ONLY)
")
install(FILES "${CMAKE_BINARY_DIR}/cmake/pkgconfig/stlink.pc"
        DESTINATION ${STLINK_PC_INSTALL_DIR})

## CMake (find_package(stlink CONFIG))
# Imported targets stlink::stlink-shared and stlink::stlink-static. The major
# version is the SOVERSION, so only versions with the same major are compatible.
include(CMakePackageConfigHelpers)
set(STLINK_CMAKE_CONFIG_PATH ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME})
install(EXPORT stlinkTargets
        NAMESPACE stlink::
        DESTINATION ${STLINK_CMAKE_CONFIG_PATH})
configure_package_config_file("${CMAKE_SOURCE_DIR}/cmake/stlinkConfig.cmake.in"
                              "${CMAKE_BINARY_DIR}/cmake/stlinkConfig.cmake"
                              INSTALL_DESTINATION ${STLINK_CMAKE_CONFIG_PATH})
write_basic_package_version_file("${CMAKE_BINARY_DIR}/cmake/stlinkConfigVersion.cmake"
                                 VERSION ${STLINK_SHARED_VERSION}
                                 COMPATIBILITY SameMajorVersion)
install(FILES "${CMAKE_BINARY_DIR}/cmake/stlinkConfig.cmake"
              "${CMAKE_BINARY_DIR}/cmake/stlinkConfigVersion.cmake"
              "${CMAKE_SOURCE_DIR}/cmake/modules/Findlibusb.cmake" # libusb::libusb, see stlinkConfig.cmake.in
        DESTINATION ${STLINK_CMAKE_CONFIG_PATH})


###
# Device configuration (Linux only)
###

if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    ## Install modprobe.d conf files to /etc/modprobe.d/ (explicitly hardcoded)
    set(STLINK_MODPROBED_DIR "/etc/modprobe.d" CACHE PATH "modprobe.d directory")
    install(FILES ${CMAKE_SOURCE_DIR}/stlink/res/modprobe.d/stlink_v1.conf DESTINATION ${STLINK_MODPROBED_DIR})

    ## Install udev rules files to /lib/udev/rules.d/ (explicitly hardcoded)
    set(STLINK_UDEV_RULES_DIR "/lib/udev/rules.d" CACHE PATH "udev rules directory")
    file(GLOB RULES_FILES ${CMAKE_SOURCE_DIR}/stlink/res/udev/rules.d/*.rules)
    install(FILES ${RULES_FILES} DESTINATION ${STLINK_UDEV_RULES_DIR})
endif()


# MCU chip configuration files
add_compile_definitions( $<$<CONFIG:Debug>:STLINK_CHIPS_SRC_DIR="${CMAKE_SOURCE_DIR}/stlink/res/config/chips"> )
# stlink/res/config holds only what is installed as share/stlink/config
install(DIRECTORY ${CMAKE_SOURCE_DIR}/stlink/res/config DESTINATION ${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME})


# For the rest of the project: the target names (tools, GUI, tests) and the header lists (doc/api)
set(STLINK_LIB_SHARED ${STLINK_LIB_SHARED} PARENT_SCOPE)
set(STLINK_LIB_STATIC ${STLINK_LIB_STATIC} PARENT_SCOPE)
set(STLINK_API_HEADERS ${STLINK_API_HEADERS} PARENT_SCOPE)
set(STLINK_INTERNAL_HEADERS ${STLINK_INTERNAL_HEADERS} PARENT_SCOPE)
set(STLINK_LIB_PRIVATE_HEADERS ${STLINK_LIB_PRIVATE_HEADERS} PARENT_SCOPE)
