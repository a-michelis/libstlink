/**
  ******************************************************************************
  * @file             chip.c
  * @brief            Test of the chip files loader (src/stlink-lib/chip)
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
 * Loads the small chip files in tests/chip/<case>/ (TEST_CHIP_DIR) on top of
 * the RM files in tests/rm/ok/ (TEST_RM_DIR): the copy of the RM, the
 * overrides, the order of the lines, and every error the loader reports.
 */

#include <stdio.h>
#include <string.h>

#include "test_util.h"

#include "chip.h"
#include "chip_parser.h"
#include "rm_parser.h"

static int load(const char *name, const RmTable *rms, ChipTable *chips) {
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s/%s", TEST_CHIP_DIR, name);
    return (chip_load_dir(dir, rms, chips));
}

int main(void) {
    char rm_dir[1024];
    RmTable rms;
    ChipTable chips;

    snprintf(rm_dir, sizeof(rm_dir), "%s/ok", TEST_RM_DIR);
    CHECK(rm_load_dir(rm_dir, &rms) == 0);

    // the chips, their RM and their overrides
    CHECK(load("ok", &rms, &chips) == 0);
    CHECK(chips.count == 3);                                        // ignored.txt is not read

    const Chip *a = chip_find_name(&chips, "CHIP_A");
    const Chip *b = chip_find(&chips, 0x222);
    const Chip *c = chip_find_name(&chips, "CHIP_C");
    CHECK(a && b && c);
    if(a && b && c) {
        CHECK(a->chip_id == 0x111 && a->rm.id == 9001 && a->rm.device.sram_size == 0x1000);
        CHECK(b->rm.id == 9002 && b->rm.device.sram_size == 0x8000 && b->rm.flash.lock.per_bank);
        CHECK(b->rm.flash.lock.lock_bit == 7);                      // the rest as in RM 9002
        CHECK(c->rm.device.sram_size == 0x400);
        CHECK(rm_find(&rms, 9002)->device.sram_size == 0x2000);     // the RM itself is not changed
    }

    // a ready-made chip from code
    if(a) {
        Chip own = *a;
        strcpy(own.dev_type, "CHIP_OWN");
        CHECK(chip_table_add(&chips, &own) == 0 && chip_find_name(&chips, "CHIP_OWN"));
        CHECK(chip_table_add(&chips, &own) != 0);                   // the same name again
        own.dev_type[0] = '\0';
        CHECK(chip_table_add(&chips, &own) != 0);                   // no name
    }
    chip_table_free(&chips);

    // each error stops the load and leaves the table empty
    const char *errors[] = {"no_rm", "rm_missing", "unknown_key", "bad_override", "twice", "duplicate",
                            "no_such_folder"};
    for(size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
        int r = load(errors[i], &rms, &chips);
        CHECK(r != 0 && chips.count == 0);
        if(r == 0) { fprintf(stderr, "  loaded although wrong: %s\n", errors[i]); }
        chip_table_free(&chips);
    }

    rm_table_free(&rms);
    printf("%s (%d failed)\n", failures ? "FAILED" : "OK", failures);
    return (failures != 0);
}
