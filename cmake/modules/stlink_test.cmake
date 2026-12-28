# stlink_test.cmake
# Helpers for the tests of all components: each component's tests/CMakeLists.txt uses them.
# The test support shared by several components lives in test-utils/ at the root (test_util.h);
# every test gets it on its include path.

# The tests link the shared library (STLINK_LIB_SHARED) like the tools; those that call internal
# functions (STLINK_LOCAL) name the static one (STLINK_LIB_STATIC), which the shared one does not
# export.

# stlink_add_test(<name> [MANUAL] [LIB <library>] [SOURCES <file>...] [INCLUDES <directory>...] [WRAP <function>...])
# Build test-<name> from <name>.c (with '_' for '-') and SOURCES, and register it with ctest.
# LIB:    library to link; without it the test does not use the library
# WRAP:   functions replaced by the mock __wrap_<function>() of the test with the linker option --wrap
# MANUAL: the test needs an ST-LINK and a target: built, but not run by ctest (without hardware it
#         ends with exit code 0 and checks nothing)
function (stlink_add_test name)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "MANUAL" "LIB" "SOURCES;INCLUDES;WRAP")
    string(REPLACE "-" "_" source ${name})
    add_executable(test-${name} ${source}.c ${ARG_SOURCES})
    target_include_directories(test-${name} PRIVATE ${CMAKE_SOURCE_DIR}/test-utils ${ARG_INCLUDES})
    target_link_libraries(test-${name} ${ARG_LIB})
    foreach (function ${ARG_WRAP})
        target_link_options(test-${name} PRIVATE "LINKER:--wrap=${function}")
    endforeach ()
    if (NOT ARG_MANUAL)
        add_test(NAME test-${name} COMMAND test-${name})
    endif()
endfunction ()

# stlink_add_version_test(<tool>)
# Hardware-free test of the option --version of a tool: the version is printed without opening an
# ST-LINK and without loading the chip description files, so the output starts with it and holds no
# error or warning (the exit code is not checked, as an output pattern is given).
function (stlink_add_version_test tool)
    add_test(NAME test-${tool}-version COMMAND ${tool} --version)
    set_tests_properties(test-${tool}-version PROPERTIES
        PASS_REGULAR_EXPRESSION "^v[0-9]+\\.[0-9]+\\.[0-9]+"
        FAIL_REGULAR_EXPRESSION "ERROR|WARN|unrecognized")
endfunction ()
