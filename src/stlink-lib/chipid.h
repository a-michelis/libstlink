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


#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * @addtogroup api_chipid
 * @{
 */

/**
 * @brief  Load the chip database from the chip description files (*.chip).
 *
 * Call it once before opening a device: without it no target can be
 * identified. Not thread safe.
 *
 * If @p dir_to_scan is given, only this directory is read. Otherwise the first
 * of these directories containing chip files is used: the source tree
 * (debug builds only), the directory in the environment variable
 * STLINK_CONFIG_DIR, then "../share/stlink/config/chips" and "chips"
 * relative to the directory of the executable.
 *
 * @ingroup api_chipid
 * @param  dir_to_scan directory with chip description files, or NULL or "" to search the default locations;
 *                     not changed by the function
 */
STLINK_API
void stlink_init(const char *dir_to_scan);

/**
 * @brief  Load the chip database from the chip description files (*.chip).
 * @deprecated Use stlink_init().
 * @ingroup api_legacy
 * @param  dir_to_scan directory with chip description files, or NULL or "" to search the default locations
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
