####################################################################################################
# st-flash
#
# Reads, writes and erases the flash, the option bytes and the OTP area of the target, and resets
# it. Built from the source files of src/, linked with st-common and the library.
####################################################################################################


# --------------------------------------------------------------------------------------------------
# Sources and executable
# --------------------------------------------------------------------------------------------------

# Every .c file of src/ belongs to the tool
file(GLOB TOOL_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c)

add_executable(st-flash ${TOOL_SOURCES})


# --------------------------------------------------------------------------------------------------
# Headers and libraries
# --------------------------------------------------------------------------------------------------

# The tool's own headers: private, an executable has no public ones
target_include_directories(
    st-flash
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# st-common: the command line helpers the tools share
# STLINK_LIB_TO_LINK: the library, shared (static on Windows), chosen by the root CMakeLists.txt
target_link_libraries(
    st-flash
    PRIVATE
        st-common
        ${STLINK_LIB_TO_LINK}
)


# --------------------------------------------------------------------------------------------------
# Installation
# --------------------------------------------------------------------------------------------------

# Into bin/; its runtime dependencies join stlink_deps, which the root installs on Windows
install(
    TARGETS
        st-flash
    RUNTIME_DEPENDENCY_SET
        stlink_deps
    DESTINATION
        ${CMAKE_INSTALL_BINDIR}
)
