/**
  ******************************************************************************
  * @file             chip_parser.h
  * @brief            Reading the chip files (*.chip) into Chip structs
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
 * Turns .chip files into Chip structs. A chip file has:
 *
 *   dev_type   STM32H74x_H75x      mandatory
 *   chip_id    0x450               mandatory
 *   rm         0433                mandatory, must be in the RM table
 *   rm.<key>   value               any number of overrides of the RM values
 *
 * The overrides are applied after the RM is copied, whatever the order of
 * the lines.
 */

#ifndef CHIP_CHIP_PARSER_H
#define CHIP_CHIP_PARSER_H

#include "chip.h"

/* Read every *.chip file in dir. Their RMs must be in rms.
 * 0 on success; on error a message with file and line goes to stderr and
 * the table is left empty. */
STLINK_LOCAL
int chip_load_dir(const char *dir, const RmTable *rms, ChipTable *chips);

/* Load one more chip file into a table. Nothing is added on an error, or
 * if its dev_type is already in the table. 0 on success. */
STLINK_LOCAL
int chip_load_file(ChipTable *chips, const RmTable *rms, const char *path);

#endif /* CHIP_CHIP_PARSER_H */
