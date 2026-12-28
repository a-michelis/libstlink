/**
  ******************************************************************************
  * @file             usb_internal.h
  * @brief            Internals of the libusb backend: its private data and the functions behind stlink_backend_t
  * @copyright        Copyright (c) 2026 stlink-org. All rights reserved.
  * @author           a-michelis (michelis.andreas@outlook.com)
  * @date             2026-12-29
  * SPDX-License-Identifier: BSD-3-Clause
  *
  * This file is licensed under the BSD 3-Clause License.
  * See the LICENSE file in the project root for full license information.
  ******************************************************************************
  */


#ifndef USB_INTERNAL_H
#define USB_INTERNAL_H

// what usb.h included before its internals moved here, for the backend and its tests
#if !defined(_MSC_VER)
#include <sys/time.h>
#endif // _MSC_VER

#if defined(_WIN32)
#include <windows.h>
#endif // _WIN32

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <unistd.h>

#include <stlink/logging.h>
#include <stlink/stlink.h>
#include <stlink/stlink_backend.h>
#include <stlink/stlink_cmd.h>
#include <stlink/stm32_register.h>
#include <stlink/usb.h>

#include <stlink/libusb_settings.h>


#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/** @cond STLINK_INTERNAL */

#define STLINK_SG_SIZE 31
#define STLINK_CMD_SIZE 16

enum SCSI_Generic_Direction {SG_DXFER_TO_DEV = 0, SG_DXFER_FROM_DEV = 0x80};

/** Private data of the libusb backend (stlink_t::backend_data) */
struct stlink_libusb {
    libusb_context* libusb_ctx;
    libusb_device_handle* usb_handle;
    uint32_t ep_req;
    uint32_t ep_rep;
    uint32_t ep_trace;
    int32_t protocol;
    uint32_t sg_transfer_idx;
    uint32_t cmd_len;
};

/**
 * @name Implementation of the libusb backend
 * The functions behind stlink_backend_t for the libusb backend, see there for
 * their contract. Exported only because they are not static; use the stlink_*
 * functions instead.
 */
/** @{ */
/** libusb backend: implementation of stlink_backend_t::close. */
void _stlink_usb_close(stlink_t* sl);
/** Send a command to the ST-LINK and receive the reply (transport of the libusb backend). */
ssize_t send_recv(struct stlink_libusb* handle, int32_t terminate, unsigned char* txbuf, uint32_t txsize,
                    unsigned char* rxbuf, uint32_t rxsize, int32_t check_error, const char *cmd);
/** libusb backend: implementation of stlink_backend_t::version. */
int32_t _stlink_usb_version(stlink_t *sl);
/** libusb backend: implementation of stlink_backend_t::target_voltage. */
int32_t _stlink_usb_target_voltage(stlink_t *sl);
/** libusb backend: implementation of stlink_backend_t::read_debug32. */
int32_t _stlink_usb_read_debug32(stlink_t *sl, uint32_t addr, uint32_t *data);
/** libusb backend: implementation of stlink_backend_t::write_debug32. */
int32_t _stlink_usb_write_debug32(stlink_t *sl, uint32_t addr, uint32_t data);
/** Read the status of the last memory read/write command, the reply overwrites stlink_t::q_buf (libusb backend helper). */
int32_t _stlink_usb_get_rw_status(stlink_t *sl);
/** libusb backend: implementation of stlink_backend_t::write_mem32. */
int32_t _stlink_usb_write_mem32(stlink_t *sl, uint32_t addr, uint16_t len);
/** libusb backend: implementation of stlink_backend_t::write_mem8. */
int32_t _stlink_usb_write_mem8(stlink_t *sl, uint32_t addr, uint16_t len);
/** libusb backend: implementation of stlink_backend_t::current_mode. */
int32_t _stlink_usb_current_mode(stlink_t * sl);
/** libusb backend: implementation of stlink_backend_t::core_id. */
int32_t _stlink_usb_core_id(stlink_t * sl);
/** Read the core state from DHCSR (debug API V2/V3), used by the status operation of the libusb backend. */
int32_t _stlink_usb_status_v2(stlink_t *sl);
/** libusb backend: implementation of stlink_backend_t::status. */
int32_t _stlink_usb_status(stlink_t * sl);
/** libusb backend: implementation of stlink_backend_t::force_debug. */
int32_t _stlink_usb_force_debug(stlink_t *sl);
/** libusb backend: implementation of stlink_backend_t::enter_swd_mode. */
int32_t _stlink_usb_enter_swd_mode(stlink_t * sl);
/** libusb backend: implementation of stlink_backend_t::init_ap. */
int32_t _stlink_usb_init_ap(stlink_t * sl, uint8_t ap);
/** libusb backend: implementation of stlink_backend_t::exit_dfu_mode. */
int32_t _stlink_usb_exit_dfu_mode(stlink_t* sl);
/** libusb backend: implementation of stlink_backend_t::reset. */
int32_t _stlink_usb_reset(stlink_t * sl);
/** libusb backend: implementation of stlink_backend_t::jtag_reset. */
int32_t _stlink_usb_jtag_reset(stlink_t * sl, int32_t value);
/** libusb backend: implementation of stlink_backend_t::step. */
int32_t _stlink_usb_step(stlink_t* sl);
/** libusb backend: implementation of stlink_backend_t::run. */
int32_t _stlink_usb_run(stlink_t* sl, enum run_type type);
/** libusb backend: implementation of stlink_backend_t::set_swdclk. */
int32_t _stlink_usb_set_swdclk(stlink_t* sl, int32_t clk_freq);
/** libusb backend: implementation of stlink_backend_t::exit_debug_mode. */
int32_t _stlink_usb_exit_debug_mode(stlink_t *sl);
/** libusb backend: implementation of stlink_backend_t::read_mem32. */
int32_t _stlink_usb_read_mem32(stlink_t *sl, uint32_t addr, uint16_t len);
/** libusb backend: implementation of stlink_backend_t::read_all_regs. */
int32_t _stlink_usb_read_all_regs(stlink_t *sl, struct stlink_reg *regp);
/** libusb backend: implementation of stlink_backend_t::read_reg. */
int32_t _stlink_usb_read_reg(stlink_t *sl, int32_t r_idx, struct stlink_reg *regp);
/** libusb backend: implementation of stlink_backend_t::read_unsupported_reg. */
int32_t _stlink_usb_read_unsupported_reg(stlink_t *sl, int32_t r_idx, struct stlink_reg *regp);
/** libusb backend: implementation of stlink_backend_t::read_all_unsupported_regs. */
int32_t _stlink_usb_read_all_unsupported_regs(stlink_t *sl, struct stlink_reg *regp);
/** libusb backend: implementation of stlink_backend_t::write_unsupported_reg. */
int32_t _stlink_usb_write_unsupported_reg(stlink_t *sl, uint32_t val, int32_t r_idx, struct stlink_reg *regp);
/** libusb backend: implementation of stlink_backend_t::write_reg. */
int32_t _stlink_usb_write_reg(stlink_t *sl, uint32_t reg, int32_t idx);
/** libusb backend: implementation of stlink_backend_t::trace_enable. */
int32_t _stlink_usb_enable_trace(stlink_t* sl, uint32_t frequency);
/** libusb backend: implementation of stlink_backend_t::trace_disable. */
int32_t _stlink_usb_disable_trace(stlink_t* sl);
/** libusb backend: implementation of stlink_backend_t::trace_read. */
int32_t _stlink_usb_read_trace(stlink_t* sl, uint8_t* buf, uint32_t size);

/** @} */

/**
 * Read the serial number of an ST-LINK as hex string.
 *
 * Repairs the 12 byte binary serial reported by some ST-LINK firmware versions.
 *
 * @ingroup api_internal
 * @param handle open libusb device
 * @param desc   its device descriptor
 * @param serial receives the serial, at least STLINK_SERIAL_BUFFER_SIZE bytes; empty on error
 * @return       the length of the serial (STLINK_SERIAL_LENGTH for a valid serial), 0 on error
 */
uint32_t stlink_serial(struct libusb_device_handle *handle, struct libusb_device_descriptor *desc, char *serial);

/** @endcond */

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // USB_INTERNAL_H
