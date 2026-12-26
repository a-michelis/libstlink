/**
  ******************************************************************************
  * @file             test_rm.h
  * @brief            The flash controller of a family for the test programs
  * @copyright        Copyright (c) 2026 stlink-org. All rights reserved.
  * @author           a-michelis (michelis.andreas@outlook.com)
  * @date             2026-12-26
  * SPDX-License-Identifier: BSD-3-Clause
  *
  * This file is licensed under the BSD 3-Clause License.
  * See the LICENSE file in the project root for full license information.
  ******************************************************************************
  */

#ifndef TEST_RM_H
#define TEST_RM_H

/* === Public Includes === */

#include <stdio.h>
#include <string.h>

#include <stlink.h>
#include <chipid.h>


/* === Public Functions === */

/**
 * @brief  Give a handle that a test builds by itself the flash controller of a
 *         flash type, as the flash functions read it from stlink_t::rm.
 * @param  sl   the handle
 * @param  type the flash type; STM32_FLASH_TYPE_UNKNOWN clears the flash data
 * @note   Copies Rm::flash of the first chip of that flash type in the chip
 *         table; the chip and RM files of TEST_CONFIG_DIR are loaded on the first
 *         call. The device data the test set (stlink_t::rm.device) is kept.
 */
static inline void test_set_flash_type(stlink_t *sl, enum stm32_flash_type type) {
    const ChipTable *chips = stlink_chip_table();

    if(chips->count == 0) { stlink_init(TEST_CONFIG_DIR); }

    memset(&sl->rm.flash, 0, sizeof(sl->rm.flash));
    sl->rm.flash.type = type;

    if(type == STM32_FLASH_TYPE_UNKNOWN) { return; }

    for(size_t i = 0; i < chips->count; i++) {
        if(chips->chip[i].rm.flash.type == type) {
            sl->rm.flash = chips->chip[i].rm.flash;
            return;
        }
    }

    fprintf(stderr, "test_set_flash_type: no chip of flash type %d in %s\n", (int)type, TEST_CONFIG_DIR);
}

#endif // TEST_RM_H
