###
# Tests of st-server
###

stlink_add_version_test(st-server)

# Hardware-free test of the frequency option: the value is parsed before an ST-LINK is opened, so an
# invalid value ends the tool with a message of the parser (--freq took any text and multiplied the
# number by 1000)
add_test(NAME test-st-server-freq COMMAND st-server --freq=1x)
set_tests_properties(test-st-server-freq PROPERTIES PASS_REGULAR_EXPRESSION "Invalid frequency: 1x")
