/**
  ******************************************************************************
  * @file             chip.c
  * @brief            Using a chip table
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
 * Using a chip table. The table is built by chip_parser.c.
 */

#include "chip.h"

#include <stdlib.h>
#include <string.h>

const Chip *chip_find(const ChipTable *table, uint32_t chip_id) {
    for(size_t i = 0; i < table->count; i++) {
        if(table->chip[i].chip_id == chip_id) { return (&table->chip[i]); }
    }
    return (NULL);
}

const Chip *chip_find_name(const ChipTable *table, const char *dev_type) {
    for(size_t i = 0; i < table->count; i++) {
        if(strcmp(table->chip[i].dev_type, dev_type) == 0) { return (&table->chip[i]); }
    }
    return (NULL);
}

int chip_table_add(ChipTable *table, const Chip *chip) {
    if(chip->dev_type[0] == '\0' || chip_find_name(table, chip->dev_type)) { return (-1); }

    Chip *grown = realloc(table->chip, (table->count + 1) * sizeof(*table->chip));
    if(grown == NULL) { return (-1); }

    table->chip = grown;
    table->chip[table->count++] = *chip;
    return (0);
}

void chip_table_free(ChipTable *table) {
    free(table->chip);
    table->chip = NULL;
    table->count = 0;
}
