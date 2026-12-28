###
# Tests of st-info
###

stlink_add_version_test(st-info)

# st-info sets its log level before it reads the chip description files: no debug output (the
# address of the st-server is not in use, so that no ST-LINK is accessed)
add_test(NAME test-st-info-log COMMAND st-info --serial --remote=127.0.0.1:1)
set_tests_properties(test-st-info-log PROPERTIES
    PASS_REGULAR_EXPRESSION "cannot connect to st-server"
    FAIL_REGULAR_EXPRESSION "DEBUG")
