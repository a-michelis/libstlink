/**
  ******************************************************************************
  * @file             chipid.c
  * @brief            Chip-ID parametres
  * @copyright        Copyright (c) 2026 stlink-org. All rights reserved.
  * @date             2026-07-27
  * SPDX-License-Identifier: BSD-3-Clause
  *
  * This file is licensed under the BSD 3-Clause License.
  * See the LICENSE file in the project root for full license information.
  ******************************************************************************
  */


#include "chipid.h"

#include <errno.h>
#include <stddef.h>

#include <stlink_fs.h>

#include "logging.h"


/* Where to look beside the executable, in order. */
static const char *const chips_rel_dirs[] = {
    "../share/stlink/config/chips",
    "chips",
};

/**
 * @brief  Load the chip database from the chip description files (*.chip).
 * @param  dir_to_scan directory with chip description files, or NULL or "" to search the default locations
 * @retval None
 */
void stlink_init(const char *dir_to_scan) {
    char exe[1024];
    const char *from_env;

    // the entries of an earlier call are not released: the application may still hold pointers to them
    devicelist = NULL;

    /* The caller named a directory, very likely to test it. Falling back to the
     * usual places would hide their mistake, so nothing else is tried. */
    if((dir_to_scan != NULL) && (*dir_to_scan != '\0')) {
        if(!search_for_chips(dir_to_scan)) { ELOG("No chip description file in %s\n", dir_to_scan); }

        return;
    }

#ifdef STLINK_CONFIG_SRC_DIR
    /* A debug build is for working on the code, not for installing, so it reads
     * the checkout. The macro is only defined for that configuration. */
    if(search_for_chips(STLINK_CONFIG_SRC_DIR)) { return; }
#endif

    /* The name of v1.9.0, no longer read: say so instead of ignoring it silently */
    from_env = getenv("STLINK_CHIPS_DIR");

    if((from_env != NULL) && (*from_env != '\0')) {
        WLOG("STLINK_CHIPS_DIR is no longer used, set STLINK_CONFIG_DIR instead\n");
    }

    from_env = getenv("STLINK_CONFIG_DIR");

    if((from_env != NULL) && (*from_env != '\0') && search_for_chips(from_env)) { return; }

    if(stlink_exe_dir(exe, sizeof(exe))) {
        for(size_t i = 0; i < STLINK_ARRAY_SIZE(chips_rel_dirs); i++) {
            char path[1024];

            if(snprintf(path, sizeof(path), "%s/%s", exe, chips_rel_dirs[i]) >= (int)sizeof(path)) { continue; }

            if(search_for_chips(path)) { return; }
        }
    }

    ELOG("Can't find any chip description file. Set STLINK_CONFIG_DIR, or log at debug level "
         "(st-flash --debug, st-util -v) to see every path that was tried.\n");
}

/**
 * @brief  Load the chip database from the chip description files (deprecated name).
 * @param  dir_to_scan directory with chip description files, or NULL or "" to search the default locations
 * @retval None
 * @note   Kept for binary and source compatibility with v1.9.0, see stlink_init().
 *         A pointer to a qualified type has the same representation (C11 6.2.5p28),
 *         so the const of the parameter does not change the binary interface.
 */
void init_chipids(const char *dir_to_scan) {
    stlink_init(dir_to_scan);
}
