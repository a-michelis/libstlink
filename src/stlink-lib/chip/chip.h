/**
  ******************************************************************************
  * @file             chip.h
  * @brief            A chip: its name, its chip id and its RM with the chip's overrides
  * @copyright        Copyright (c) 2026 stlink-org. All rights reserved.
  * @author           a-michelis (michelis.andreas@outlook.com)
  * @date             2026-12-26
  * SPDX-License-Identifier: BSD-3-Clause
  *
  * This file is licensed under the BSD 3-Clause License.
  * See the LICENSE file in the project root for full license information.
  ******************************************************************************
  */

/*
 * A chip: its name, its chip id, and its own copy of its RM with the chip's
 * overrides applied. That copy is what the stlink context uses (sl->rm).
 * A table of these is built by chip_parser.c, or by the program.
 */

#ifndef CHIP_CHIP_H
#define CHIP_CHIP_H

#include "rm.h"

/**
 * @addtogroup api_chipid
 * @{
 */

#define CHIP_NAME_MAX 32                ///< size of Chip::dev_type, with the terminating 0

/** A chip: its name, its chip id and its own copy of its RM with the chip's overrides. */
typedef struct {
    char     dev_type[CHIP_NAME_MAX];   ///< the name, e.g. "STM32H74x_H75x"
    uint32_t chip_id;                   ///< DEV_ID, e.g. 0x450
    Rm       rm;                        ///< the RM of this chip, with its overrides
} Chip;

/** A table of chips. */
typedef struct {
    Chip   *chip;                       ///< loaded chips, in load order
    size_t  count;                      ///< number of chips in chip
} ChipTable;

/**
 * @brief  The first chip with that chip id.
 * @param  table   the table
 * @param  chip_id the chip id (DEV_ID)
 * @retval the chip, NULL if none has that id
 * @note   Several chips can share an id (e.g. 0x450: H74x/H75x and the dual-core
 *         H745/H747); telling them apart is the job of the discriminators, later.
 */
STLINK_API
const Chip *chip_find(const ChipTable *table, uint32_t chip_id);

/**
 * @brief  The chip with that dev_type.
 * @param  table    the table
 * @param  dev_type the name of the chip
 * @retval the chip, NULL if none has that name
 */
STLINK_API
const Chip *chip_find_name(const ChipTable *table, const char *dev_type);

/**
 * @brief  Add a copy of a ready-made chip.
 * @param  table the table
 * @param  chip  the chip to copy
 * @retval 0 on success, -1 (table unchanged) if its dev_type is empty or already in the table
 * @note   The table may move: pointers from chip_find() are not valid after this call.
 */
STLINK_API
int chip_table_add(ChipTable *table, const Chip *chip);

/**
 * @brief  Free the chips of a table and empty it.
 * @param  table the table
 */
STLINK_API
void chip_table_free(ChipTable *table);

/** @} */

#endif /* CHIP_CHIP_H */
