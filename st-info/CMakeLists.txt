####################################################################################################
# st-info
#
# Prints the description of the target and the ST-LINK: chip id, flash and SRAM size, serial,
# version. Built from the source files of src/, linked with st-common and the library.
####################################################################################################


# --------------------------------------------------------------------------------------------------
# Sources and executable
# --------------------------------------------------------------------------------------------------

# Every .c file of src/ belongs to the tool
file(GLOB TOOL_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)

add_executable(st-info ${TOOL_SOURCES})


# --------------------------------------------------------------------------------------------------
# Headers and libraries
# --------------------------------------------------------------------------------------------------

# The tool's own headers: private, an executable has no public ones
target_include_directories(
    st-info
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# st-common: the command line helpers the tools share
# stlink-shared: the library; the tools use only its public API (STLINK_API), on every platform
target_link_libraries(
    st-info
    PRIVATE
        st-common
        ${STLINK_LIB_SHARED}
)


# --------------------------------------------------------------------------------------------------
# Installation
# --------------------------------------------------------------------------------------------------

# Into bin/; its runtime dependencies join stlink_deps, which the root installs on Windows
install(
    TARGETS
        st-info
    RUNTIME_DEPENDENCY_SET
        stlink_deps
    DESTINATION
        ${CMAKE_INSTALL_BINDIR}
)
