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

#include "chip_parser.h"
#include "logging.h"
#include "rm_parser.h"


/* The RM and chip tables of the library, loaded by stlink_init(); an application may add to them */
static RmTable rm_table;
static ChipTable chip_table;

RmTable *stlink_rm_table(void) {
    return (&rm_table);
}

ChipTable *stlink_chip_table(void) {
    return (&chip_table);
}

/* Where to look beside the executable, in order: each holds rm/ and chip/. */
static const char *const config_rel_dirs[] = {
    "../share/stlink/config",
    "config",
};

/* Load <dir>/rm and <dir>/chip; on success they replace the tables. */
static bool load_config(const char *dir) {
    char rm_dir[1024], chip_dir[1024];
    RmTable rms;
    ChipTable chips;

    DLOG("Looking for the RM and chip files in %s\n", dir);

    if(snprintf(rm_dir, sizeof(rm_dir), "%s/rm", dir) >= (int)sizeof(rm_dir) ||
       snprintf(chip_dir, sizeof(chip_dir), "%s/chip", dir) >= (int)sizeof(chip_dir)) {
        ELOG("Path too long: %s\n", dir);
        return (false);
    }

    if(rm_load_dir(rm_dir, &rms)) { return (false); }

    if(chip_load_dir(chip_dir, &rms, &chips) || chips.count == 0) {
        rm_table_free(&rms);
        return (false);
    }

    rm_table_free(&rm_table);
    chip_table_free(&chip_table);
    rm_table = rms;
    chip_table = chips;
    return (true);
}

/**
 * @brief  Load the RM files and the chip files.
 * @param  dir_to_scan directory holding rm/ and chip/, or NULL or "" to search the default locations
 * @retval None
 */
void stlink_init(const char *dir_to_scan) {
    char exe[1024];
    const char *from_env;

    /* The caller named a directory, very likely to test it. Falling back to the
     * usual places would hide their mistake, so nothing else is tried. */
    if((dir_to_scan != NULL) && (*dir_to_scan != '\0')) {
        if(!load_config(dir_to_scan)) { ELOG("No RM and chip files in %s\n", dir_to_scan); }

        return;
    }

#ifdef STLINK_CONFIG_SRC_DIR
    /* A debug build is for working on the code, not for installing, so it reads
     * the checkout. The macro is only defined for that configuration. */
    if(load_config(STLINK_CONFIG_SRC_DIR)) { return; }
#endif

    /* The name of v1.9.0, no longer read: say so instead of ignoring it silently */
    from_env = getenv("STLINK_CHIPS_DIR");

    if((from_env != NULL) && (*from_env != '\0')) {
        WLOG("STLINK_CHIPS_DIR is no longer used, set STLINK_CONFIG_DIR instead\n");
    }

    from_env = getenv("STLINK_CONFIG_DIR");

    if((from_env != NULL) && (*from_env != '\0') && load_config(from_env)) { return; }

    if(stlink_exe_dir(exe, sizeof(exe))) {
        for(size_t i = 0; i < STLINK_ARRAY_SIZE(config_rel_dirs); i++) {
            char path[1024];

            if(snprintf(path, sizeof(path), "%s/%s", exe, config_rel_dirs[i]) >= (int)sizeof(path)) { continue; }

            if(load_config(path)) { return; }
        }
    }

    ELOG("Can't find the RM and chip files. Set STLINK_CONFIG_DIR to the folder holding rm/ and chip/, "
         "or log at debug level (st-flash --debug, st-util -v) to see every path that was tried.\n");
}

/**
 * @brief  Load the RM files and the chip files (deprecated name).
 * @param  dir_to_scan directory holding rm/ and chip/, or NULL or "" to search the default locations
 * @retval None
 * @note   Kept for binary and source compatibility with v1.9.0, see stlink_init().
 *         A pointer to a qualified type has the same representation (C11 6.2.5p28),
 *         so the const of the parameter does not change the binary interface.
 */
void init_chipids(const char *dir_to_scan) {
    stlink_init(dir_to_scan);
}
