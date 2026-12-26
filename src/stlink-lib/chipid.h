/**
  ******************************************************************************
  * @file             chipid.h
  * @brief            Chip-ID parametres
  * @copyright        Copyright (c) 2026 stlink-org. All rights reserved.
  * @date             2026-07-27
  * SPDX-License-Identifier: BSD-3-Clause
  *
  * This file is licensed under the BSD 3-Clause License.
  * See the LICENSE file in the project root for full license information.
  ******************************************************************************
  */


#ifndef CHIPID_H
#define CHIPID_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "stm32.h"
#include "stlink.h"
#include "chip.h"
#include "rm.h"


#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * @addtogroup api_chipid
 * @{
 */

/**
 * @brief  Load the RM files (*.rm) and the chip files (*.chip).
 *
 * Call it once before opening a device: without it no target can be
 * identified. A successful load replaces the tables of an earlier call:
 * pointers into them (chip_find(), rm_find()) are no longer valid after it.
 * Not thread safe.
 *
 * A configuration directory holds the subdirectories rm/ and chip/. If
 * @p dir_to_scan is given, only this directory is read. Otherwise the first
 * of these directories whose files load is used: the source tree (debug
 * builds only), the directory in the environment variable STLINK_CONFIG_DIR,
 * then "../share/stlink/config" and "config" relative to the directory of the
 * executable.
 *
 * @ingroup api_chipid
 * @param  dir_to_scan directory holding rm/ and chip/, or NULL or "" to search the default locations;
 *                     not changed by the function
 */
STLINK_API
void stlink_init(const char *dir_to_scan);

/**
 * The RM table of the library, as loaded by stlink_init(). An application may
 * add an RM to it with rm_table_add().
 * @ingroup api_chipid
 * @retval the RM table, never NULL; empty before stlink_init()
 */
STLINK_API
RmTable *stlink_rm_table(void);

/**
 * The chip table of the library, as loaded by stlink_init(). An application
 * may add a chip to it with chip_table_add(); its Chip::rm is a complete copy,
 * the RM need not be in the RM table.
 * @ingroup api_chipid
 * @retval the chip table, never NULL; empty before stlink_init()
 */
STLINK_API
ChipTable *stlink_chip_table(void);

/** @} */

/**
 * @brief  Load the RM files and the chip files (the name of v1.9.0).
 * @deprecated Use stlink_init().
 * @ingroup api_legacy
 * @param  dir_to_scan directory holding rm/ and chip/, or NULL or "" to search the default locations
 * @note   The parameter is const char * since v1.9.1 (char * in v1.9.0): callers
 *         passing a char * compile unchanged, the binary interface is the same.
 */
STLINK_DEPRECATED("use stlink_init()")
STLINK_API
void init_chipids(const char *dir_to_scan);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // CHIPID_H
