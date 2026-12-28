###
# Tests of stlink-env
###

# getopt_long() of stlink-env/getopt, which the Windows builds of st-util, st-trace and
# st-server use; the test does not use the library and runs on every platform.
stlink_add_test(getopt
    SOURCES "${CMAKE_SOURCE_DIR}/stlink-env/getopt/src/getopt.c"
    INCLUDES "${CMAKE_SOURCE_DIR}/stlink-env/getopt/include")
