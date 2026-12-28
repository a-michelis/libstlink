###
# Tests of st-common
###

# test-aliases compares the deprecated arg_parse_freq() of the library with the
# copy the tools use instead
stlink_add_test(aliases LIB ${STLINK_LIB_SHARED}
    SOURCES "${CMAKE_SOURCE_DIR}/st-common/src/cmdline.c"
    INCLUDES "${CMAKE_SOURCE_DIR}/st-common/include/st-common")
