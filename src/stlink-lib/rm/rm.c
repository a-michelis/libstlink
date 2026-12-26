/**
  ******************************************************************************
  * @file             rm.c
  * @brief            Using a loaded RM table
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
 * Using a loaded RM table. The table is built by rm_parser.c.
 */

#include "rm.h"

#include <stdlib.h>

const Rm *rm_find(const RmTable *table, RmNumber id) {
    for(size_t i = 0; i < table->count; i++) {
        if(table->rm[i].id == id) { return (&table->rm[i]); }
    }
    return (NULL);
}

int rm_table_add(RmTable *table, const Rm *rm) {
    if(rm->id == RM_UNKNOWN || rm_find(table, rm->id)) { return (-1); }

    Rm *grown = realloc(table->rm, (table->count + 1) * sizeof(*table->rm));
    if(grown == NULL) { return (-1); }

    table->rm = grown;
    table->rm[table->count++] = *rm;
    return (0);
}

void rm_table_free(RmTable *table) {
    free(table->rm);
    table->rm = NULL;
    table->count = 0;
}
