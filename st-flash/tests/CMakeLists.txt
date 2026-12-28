###
# Tests of st-flash
###

# st-flash's options and the functions of the tools they use
set(ST_FLASH_OPTS "${CMAKE_SOURCE_DIR}/st-flash/src/flash_opts.c" "${CMAKE_SOURCE_DIR}/st-common/src/cmdline.c")
set(ST_FLASH_INCLUDES "${CMAKE_SOURCE_DIR}/st-flash/include" "${CMAKE_SOURCE_DIR}/st-common/include/st-common")

# Hardware-free test of st-flash and the flash and file functions: st-flash's
# main() is compiled as st_flash_main(), stlink_open_usb() is replaced by the
# mock target in st_flash.c with the linker option --wrap (GNU ld, gold, lld).
# The wrapped call is made by flash.c, not by the library, so the test links
# the shared library like st-flash: with link time optimization (-flto, e.g.
# from dpkg-buildflags) the definition of a wrapped function must not be in
# the LTO intermediate code, as LTO does not know about --wrap
# (https://sourceware.org/bugzilla/show_bug.cgi?id=31956#c7; up to binutils
# 2.42 the link fails: undefined reference to __wrap_stlink_open_usb).
# The test forks and uses /proc and /dev/full: Linux only.
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    stlink_add_test(st-flash LIB ${STLINK_LIB_SHARED} WRAP stlink_open_usb
        SOURCES "${CMAKE_SOURCE_DIR}/st-flash/src/flash.c" ${ST_FLASH_OPTS}
        INCLUDES ${ST_FLASH_INCLUDES})
    set_source_files_properties("${CMAKE_SOURCE_DIR}/st-flash/src/flash.c" PROPERTIES
        COMPILE_DEFINITIONS main=st_flash_main
        COMPILE_OPTIONS -Wno-missing-prototypes)
    # stlink_error_internal.h, a private header of the library
    target_include_directories(test-st-flash PRIVATE ${CMAKE_SOURCE_DIR}/stlink/include_pv)
    # the chip descriptions of the source tree, for the checks that use them
    target_compile_definitions(test-st-flash PRIVATE TEST_CHIPS_DIR="${CMAKE_SOURCE_DIR}/stlink/res/config/chips")
endif ()

stlink_add_test(flash LIB ${STLINK_LIB_SHARED} SOURCES ${ST_FLASH_OPTS} INCLUDES ${ST_FLASH_INCLUDES})

stlink_add_version_test(st-flash)
