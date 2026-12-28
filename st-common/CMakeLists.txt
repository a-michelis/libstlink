####################################################################################################
# st-common
#
# Helpers the tools share that are not part of the library: command line parsing, and getopt on
# Windows. A static library linked into each tool, never installed: a tool takes only what it uses.
####################################################################################################


# --------------------------------------------------------------------------------------------------
# Sources and library
# --------------------------------------------------------------------------------------------------

add_library(st-common STATIC ${CMAKE_CURRENT_SOURCE_DIR}/src/cmdline.c)


# --------------------------------------------------------------------------------------------------
# Headers and libraries
# --------------------------------------------------------------------------------------------------

# cmdline.h, for the tools that link st-common
target_include_directories(
    st-common
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include/st-common
)

# libusb: libusb.h, which usb.h of the library includes
# stlink-env-getopt: getopt_long() and getopt.h for the tools, linked directly so its code (Windows)
# is compiled into st-common
# stlink-env-unistd: unistd.h, which the library's headers include
target_link_libraries(
    st-common
    PUBLIC
        libusb::libusb
        stlink-env-getopt
        stlink-env-unistd
)
