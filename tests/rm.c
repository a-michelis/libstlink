/**
  ******************************************************************************
  * @file             rm.c
  * @brief            Test of the RM files loader (src/stlink-lib/rm)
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
 * Loads the small RM files in tests/rm/<case>/ (TEST_RM_DIR): inheritance of
 * the whole file, of a section and of one key, the precedence of a written
 * key, and every error the loader reports. Each error case has a folder of
 * its own.
 */

#include <stdio.h>
#include <string.h>

#include "test_util.h"

#include "rm.h"
#include "rm_parser.h"

static int load(const char *name, RmTable *t) {
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s/%s", TEST_RM_DIR, name);
    return (rm_load_dir(dir, t));
}

static int add(RmTable *t, const char *file) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/add/%s", TEST_RM_DIR, file);
    return (rm_load_file(t, path));
}

int main(void) {
    RmTable t;

    // inheritance
    CHECK(load("ok", &t) == 0);
    CHECK(t.count == 4);                                            // ignored.txt is not read

    const Rm *a = rm_find(&t, 9001), *b = rm_find(&t, 9002), *c = rm_find(&t, 9003), *d = rm_find(&t, 9005);
    CHECK(a && b && c && d);
    if(a && b && c && d) {
        CHECK(a->flash.lock.kind == UNLOCK_KEYR && a->flash.lock.lock_bit == 31);
        CHECK(b->flash.lock.lock_bit == 7 && b->flash.lock.key1 == 0x45670123);   // whole file + override
        CHECK(b->device.sram_size == 0x2000 && b->id == 9002);
        CHECK(c->flash.lock.lock_bit == 31);                                       // section from 9001
        CHECK(c->flash.bank[0].cr == 0x40022014);                                  // rest from 9002
        CHECK(c->flash.lock.key2 == 0x1 && c->device.sram_size == 0x3000);         // written keys win
        CHECK(d->device.sram_size == 0x5000 && d->flash.lock.lock_bit == RM_NO_BIT);
        CHECK(d->flash.erase_page.start_bit == RM_NO_BIT);                         // missing = not applicable
    }

    // one more file into a loaded table
    size_t before = t.count;
    CHECK(add(&t, "custom.rm") == 0 && t.count == before + 1);
    const Rm *e = rm_find(&t, 9100);
    CHECK(e && e->flash.bank[0].cr == 0x40022014 && e->flash.lock.lock_bit == 31 && e->device.sram_size == 0x1234);
    CHECK(add(&t, "dup.rm") != 0 && t.count == before + 1);        // already loaded
    CHECK(add(&t, "orphan.rm") != 0 && t.count == before + 1);     // source not in the table

    // a ready-made RM from code; the table may have moved, so look it up again
    a = rm_find(&t, 9001);
    if(a) {
        Rm own = *a;
        own.id = 9200;
        CHECK(rm_table_add(&t, &own) == 0 && rm_find(&t, 9200));
        CHECK(rm_table_add(&t, &own) != 0);                         // same number again
        own.id = RM_UNKNOWN;
        CHECK(rm_table_add(&t, &own) != 0);                         // no number
    }

    // one key applied, as a chip file does
    a = rm_find(&t, 9001);
    if(a) {
        Rm chip = *a;
        CHECK(rm_apply(&chip, "device.sram_size", "0x3000", "test:1") == 0 && chip.device.sram_size == 0x3000);
        CHECK(rm_apply(&chip, "flash.no.such.key", "1", "test:2") != 0);
    }
    rm_table_free(&t);

    // each error stops the load and leaves the table empty
    const char *errors[] = {"cycle", "missing", "no_rm", "rm_inherit", "duplicate", "bad_section",
                            "bad_value", "procedure", "no_such_folder"};
    for(size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
        int r = load(errors[i], &t);
        CHECK(r != 0 && t.count == 0);
        if(r == 0) { fprintf(stderr, "  loaded although wrong: %s\n", errors[i]); }
        rm_table_free(&t);
    }

    printf("%s (%d failed)\n", failures ? "FAILED" : "OK", failures);
    return (failures != 0);
}
