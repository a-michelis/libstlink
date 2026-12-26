/**
  ******************************************************************************
  * @file             stlink_fs.h
  * @brief            Filesystem lookups that differ per platform
  * @copyright        Copyright (c) 2026 stlink-org. All rights reserved.
  * @date             2026-09-17
  * SPDX-License-Identifier: BSD-3-Clause
  *
  * This file is licensed under the BSD 3-Clause License.
  * See the LICENSE file in the project root for full license information.
  ******************************************************************************
  */


#ifndef STLINK_FS_H
#define STLINK_FS_H

#include <stdbool.h>
#include <stddef.h>


#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

#define CHIP_FILE_EXT ".chip"

/**
 * Directory holding the running executable, without a trailing separator.
 * @ingroup api_internal
 * @param buf receives the directory
 * @param len size of @p buf
 * @return    false where the platform will not say (or @p buf is too small)
 */
bool stlink_exe_dir(char *buf, size_t len);

/**
 * Read every chip description file (*.chip) in a directory, see stlink_init_chipids().
 * @ingroup api_internal
 * @param dir the directory
 * @return    false if it held none, including when @p dir cannot be read at all
 */
bool search_for_chips(const char *dir);

/**
 * Call a function for every file in a directory whose name ends with a given extension.
 * @ingroup api_internal
 * @param dir the directory
 * @param ext the end of the file name, e.g. ".rm"
 * @param fn  called with the path of each file and @p ctx; a non-zero return stops the walk
 * @param ctx passed to @p fn
 * @return    the first non-zero return of @p fn, 0 if every call returned 0 (or there was
 *            no such file), -1 if @p dir cannot be read
 */
int stlink_fs_for_each(const char *dir, const char *ext, int (*fn)(const char *path, void *ctx), void *ctx);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // STLINK_FS_H
