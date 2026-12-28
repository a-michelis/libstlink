###
# Tests of the library
###

foreach (test usb sg_legacy)
    stlink_add_test(${test} MANUAL LIB ${STLINK_LIB_SHARED})
endforeach ()

# These tests call library internal functions (STLINK_LOCAL), which the shared
# library does not export: link them against the static library.
foreach (test logging progress hw)
    stlink_add_test(${test} LIB ${STLINK_LIB_STATIC})
endforeach ()

foreach (test target_info read_mem write_mem error compat)
    stlink_add_test(${test} LIB ${STLINK_LIB_SHARED})
endforeach ()

# Hardware-free tests of the libusb backend: the libusb functions called by the
# library are replaced by the mock in mock_libusb.c, or by the one of the test,
# with the linker option --wrap (GNU ld, gold, lld). This works with the static
# library only, and not with the Apple and Windows linkers. The wrapped functions
# are defined in shared libraries (libusb, C library), outside of the code link
# time optimization sees, as --wrap requires with -flto (see test-st-flash).
if (NOT WIN32 AND NOT APPLE)
    # USB enumeration; DAP register access: stlink_read_dap_reg(), stlink_write_dap_reg()
    foreach (test usb-list dap-reg)
        stlink_add_test(${test} LIB ${STLINK_LIB_STATIC} SOURCES mock_libusb.c WRAP
            calloc
            libusb_init libusb_exit libusb_set_option
            libusb_get_device_list libusb_free_device_list libusb_get_device_descriptor
            libusb_get_bus_number libusb_get_device_address libusb_get_port_numbers
            libusb_open libusb_close libusb_control_transfer libusb_get_string_descriptor_ascii
            libusb_kernel_driver_active libusb_detach_kernel_driver
            libusb_get_configuration libusb_set_configuration libusb_claim_interface
            libusb_bulk_transfer libusb_clear_halt)
    endforeach ()
    # memory commands: repetition after a WAIT status
    stlink_add_test(usb-mem LIB ${STLINK_LIB_STATIC} WRAP libusb_bulk_transfer usleep)
    # transport: mass storage framing of the ST-LINK/V1, trace read
    stlink_add_test(usb-transport LIB ${STLINK_LIB_STATIC} WRAP libusb_bulk_transfer)
endif ()

# Hardware-free test of the request dispatch of st-server with a backend whose
# members are all NULL; the client side is a socket pair (POSIX).
if (NOT WIN32)
    stlink_add_test(remote-serve LIB ${STLINK_LIB_SHARED})
endif ()

# The tests that use private headers of the library (the internals of the USB backends, stlink_hw.h,
# stlink_cmd.h, progress.h, stlink_error_internal.h, libusb_settings.h)
foreach (test progress hw logging error read_mem write_mem usb-list dap-reg usb-mem usb-transport)
    if (TARGET test-${test})
        target_include_directories(
            test-${test}
            PRIVATE
                ${CMAKE_SOURCE_DIR}/stlink/include_pv
        )
    endif()
endforeach ()
