###
# Tests of st-util
###

# Hardware-free test of the semihosting of st-util with a mock backend
stlink_add_test(semihosting LIB ${STLINK_LIB_SHARED}
    SOURCES "${CMAKE_SOURCE_DIR}/st-util/src/semihosting.c"
    INCLUDES "${CMAKE_SOURCE_DIR}/st-util/include")

# Hardware-free test of the GDB server of st-util: main() is compiled as st_util_main(), the
# functions of the library that need a real target are replaced by the mock in gdb_server.c.
# --wrap and the shared library as for test-st-flash; the test forks: Linux only.
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    stlink_add_test(gdb-server LIB ${STLINK_LIB_SHARED}
        WRAP stlink_open_usb stlink_target_connect stlink_reset stlink_erase_flash_page
            stlink_flashloader_start stlink_flashloader_write stlink_flashloader_stop
        SOURCES "${CMAKE_SOURCE_DIR}/st-util/src/gdb-server.c" "${CMAKE_SOURCE_DIR}/st-util/src/gdb-remote.c"
            "${CMAKE_SOURCE_DIR}/st-util/src/semihosting.c" "${CMAKE_SOURCE_DIR}/st-common/src/cmdline.c"
        INCLUDES "${CMAKE_SOURCE_DIR}/st-util/include" "${CMAKE_SOURCE_DIR}/st-common/include/st-common")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/st-util/src/gdb-server.c" PROPERTIES
        COMPILE_DEFINITIONS main=st_util_main
        COMPILE_OPTIONS -Wno-missing-prototypes)
endif ()

stlink_add_version_test(st-util)
