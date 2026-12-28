/**
  ******************************************************************************
  * @file             sg_legacy.h
  * @brief            Legacy ST-LINK/V1 backend (SCSI commands over USB mass storage)
  * @copyright        Copyright (c) 2026 stlink-org. All rights reserved.
  * @date             2026-10-08
  * SPDX-License-Identifier: BSD-3-Clause
  *
  * This file is licensed under the BSD 3-Clause License.
  * See the LICENSE file in the project root for full license information.
  ******************************************************************************
  */


#ifndef SG_LEGACY_H
#define SG_LEGACY_H

#include <stdint.h>

#include <stlink/stlink.h>

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * Open the first ST-LINK/V1 with the legacy SCSI/USB mass storage backend.
 *
 * Enters SWD mode, optionally resets the target (RESET_AUTO) and loads the
 * target parameters. Only used by the hardware test stlink/tests/sg_legacy.c:
 * stlink_open_usb() supports the ST-LINK/V1 as well.
 *
 * @deprecated Use stlink_open_usb(), which drives the ST-LINK/V1 with the
 *             libusb backend (commands wrapped in USB mass storage command
 *             blocks). The legacy backend does not implement the optional
 *             special register, target voltage, SWD clock, trace and access
 *             port members of stlink_backend_t: on a handle from this
 *             function, stlink_read_unsupported_reg(),
 *             stlink_write_unsupported_reg(), stlink_read_all_unsupported_regs(),
 *             stlink_target_voltage() and stlink_set_swdclk() return -1.
 *
 * @ingroup api_legacy
 * @param verbose log level, see stlink_open_usb(); also stored in stlink_t::verbose
 * @param reset   non-zero to reset the target before loading its parameters
 * @return        the device handle, to be released with stlink_close(), or NULL if no
 *                ST-LINK/V1 was found or it could not be opened
 */
STLINK_DEPRECATED("use stlink_open_usb()")
STLINK_API
stlink_t* stlink_v1_open(const int32_t verbose, int32_t reset);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // SG_LEGACY_H
