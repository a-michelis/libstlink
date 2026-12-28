###
# Tests of st-trace
###

stlink_add_version_test(st-trace)

# Hardware-free test of the frequency option: the value is parsed before an ST-LINK is opened, so an
# invalid value ends the tool with a message of the parser (-t was not known)
add_test(NAME test-st-trace-freq COMMAND st-trace -t 1x)
set_tests_properties(test-st-trace-freq PROPERTIES PASS_REGULAR_EXPRESSION "Unknown frequency suffix 'x'")
