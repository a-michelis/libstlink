###
# General cmake settings
###

cmake_minimum_required(VERSION 3.21)

# Enable modern install destination normalization (fixes CMP0177 warning)
if(POLICY CMP0177)
    cmake_policy(SET CMP0177 NEW)
endif()

set(CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake/modules)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


###
# General Project Settings
###

project(stlink C)
set(PROJECT_DESCRIPTION "Open source version of the STMicroelectronics ST-LINK Tools")
include(${CMAKE_MODULE_PATH}/get_version.cmake) # Determine project version

include(GNUInstallDirs) # Define GNU standard installation directories

## Test execution with ctest, for every build type: the test executables (each component's tests/) are built
# in all of them. add_test() generates tests only if enable_testing() has been called, which
# include(CTest) does unless BUILD_TESTING is OFF.
# (https://cmake.org/cmake/help/latest/command/add_test.html)
include(CTest)

# Check operating system
cmake_host_system_information(RESULT OS_NAME QUERY OS_NAME)
message(STATUS "Checking for OS_NAME: ${OS_NAME}")

# Threading support
# pthreads on Unix; on Windows the Win32 API is used directly, so that neither
# PThreads4W (MSVC) nor winpthread (MinGW) has to be found, linked or shipped.
if (WIN32)
    # Nothing to link here: _beginthreadex comes from the CRT, and
    # WaitForSingleObject and CloseHandle from kernel32, both of which MSVC and
    # MinGW link by default. Deliberately no find_package(Threads): with
    # THREADS_PREFER_PTHREAD_FLAG it would pick winpthread on MinGW and add
    # -pthread, restoring the libwinpthread-1.dll dependency.
    set(STLINK_THREAD_LIBRARY "")
else ()
    set(THREADS_PREFER_PTHREAD_FLAG ON)
    find_package(Threads REQUIRED)
    set(STLINK_THREAD_LIBRARY Threads::Threads)
endif()

# Set C build flags
if (NOT MSVC)
    include(${CMAKE_MODULE_PATH}/c_flags.cmake)
endif()
# MSVC runtime selection is left to CMAKE_MSVC_RUNTIME_LIBRARY/the toolchain.


###
# Dependencies
###

# The POSIX drop-ins (targets stlink-env-*), system-specific definitions and libraries
# Set system-specific installation directory for header files
# (type STRING: a relative path given with -D would be made absolute for the type PATH)
if (WIN32)
    set(STLINK_INCLUDE_PATH ${CMAKE_INSTALL_INCLUDEDIR} CACHE STRING "Main include install directory")
else ()
    set(STLINK_INCLUDE_PATH ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME} CACHE STRING "Main include install directory")
endif()

add_subdirectory(stlink-env)
add_definitions(${STLINK_DEFINITIONS})
add_compile_options(${STLINK_COMPILE_OPTIONS})


###
# Main build process
###

# The library: targets, install rules, pkg-config and CMake package (stlink/CMakeLists.txt)
add_subdirectory(stlink)


###
# Build toolset executables
###

# Platform-specific library linking
if (WIN32)
    set(STLINK_LIB_TO_LINK ${STLINK_LIB_STATIC})
else ()
    set(STLINK_LIB_TO_LINK ${STLINK_LIB_SHARED})
endif()

message(STATUS "STLINK_LIB_TO_LINK: ${STLINK_LIB_TO_LINK}")

# st-common, the helpers the tools share, and the tools: each in its own directory
add_subdirectory(st-common)
foreach (tool st-info st-trace st-server st-flash st-util)
    add_subdirectory(${tool})
endforeach ()
if (WIN32)
    # Windows: adds the dependencies of the DLL to stlink_deps (installed for MSVC below) and
    # installs the DLL and its import library to bin as well. Elsewhere the shared library is
    # installed to lib only (see "Shared library" above).
    install(TARGETS stlink-shared RUNTIME_DEPENDENCY_SET stlink_deps DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()


if (MSVC)
    # vcpkg links libusb as a DLL on Windows; without this, an installed exe imports libusb-1.0.dll
    # that was never installed and fails to start.
    #
    # Resolution does not rely solely on VCPKG_APPLOCAL_DEPS having already copied the DLL next
    # to the exe at build time (that in turn relies on applocal.ps1 finding dumpbin/objdump
    # on PATH, which is not guaranteed outside a VS developer shell, e.g. plain Ninja builds);
    # the vcpkg triplet's own bin directory is searched directly as a second source.
    # Anything still unresolved is reported instead of aborting the install.

    install(RUNTIME_DEPENDENCY_SET stlink_deps
        PRE_EXCLUDE_REGEXES "api-ms-" "ext-ms-"
        POST_EXCLUDE_REGEXES ".*[Ss][Yy][Ss][Tt][Ee][Mm]32.*"
        DIRECTORIES "${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}$<$<CONFIG:Debug>:/debug>/bin"
        UNRESOLVED_DEPENDENCIES_VAR stlink_unresolved_deps
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    install(CODE "
        if(stlink_unresolved_deps)
            message(WARNING \"cmake --install: unresolved runtime dependencies, not installed: \${stlink_unresolved_deps}\")
        endif()
    ")
endif()


###
# Additional build tasks
###

# Documentation / manpages
option(STLINK_GENERATE_MANPAGES "Generate manpages with pandoc" OFF)
add_subdirectory(doc/man)         # contains subordinate CMakeLists to generate manpages

# Documentation / API (doc-api target)
option(STLINK_GENERATE_API_DOCS "Generate the stlink-lib API documentation with Doxygen" OFF)
option(STLINK_API_DOCS_INTERNAL "Include the internal functions in the API documentation" OFF)
add_subdirectory(doc/api)         # contains subordinate CMakeLists to generate the API documentation

# Optional build components
add_subdirectory(stlink-gui)      # contains subordinate CMakeLists to build GUI
add_subdirectory(cmake/packaging) # contains subordinate CMakeLists to build packages

# Tests: each component's tests/, with the helpers of cmake/modules/stlink_test.cmake
include(${CMAKE_MODULE_PATH}/stlink_test.cmake)
add_subdirectory(stlink-env/tests)
add_subdirectory(stlink/tests)
add_subdirectory(st-common/tests)
add_subdirectory(st-info/tests)
add_subdirectory(st-flash/tests)
add_subdirectory(st-util/tests)
add_subdirectory(st-trace/tests)
add_subdirectory(st-server/tests)


###
# Uninstall target
###

if (NOT TARGET uninstall)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake_uninstall.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/cmake_uninstall.cmake"
        IMMEDIATE @ONLY
        )
    add_custom_target(
        uninstall COMMAND ${CMAKE_COMMAND}
        -P ${CMAKE_CURRENT_BINARY_DIR}/cmake/cmake_uninstall.cmake
        )
endif()
