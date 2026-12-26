/**
  ******************************************************************************
  * @file             chip_parser.c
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
 * Loads a chip file in three steps:
 *
 *   1. read    every line: dev_type, chip_id and rm into the chip, the
 *              rm.* lines into a list of overrides
 *   2. copy    the chip's RM from the RM table
 *   3. apply   the overrides to that copy, through rm_apply()
 */

#include "chip_parser.h"
#include "rm_parser.h"

#include <stlink_fs.h>

#include "logging.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *key;                          /* without the "rm." */
    char *value;
    int   lineno;
} override_t;

typedef struct {
    const char *path;
    Chip        chip;
    RmNumber    rm_id;
    int         line_dev_type, line_chip_id, line_rm;   /* 0: not in the file */
    override_t *overrides;
    size_t      count;
} chip_file;

static int fail(const chip_file *f, int lineno, const char *msg, const char *arg) {
    ELOG("%s:%d: %s%s\n", f->path, lineno, msg, arg);
    return (-1);
}

static char *trim(char *s) {
    while(isspace((unsigned char)*s)) { s++; }
    char *e = s + strlen(s);
    while(e > s && isspace((unsigned char)e[-1])) { *--e = '\0'; }
    return (s);
}


// =========================================================================================
// === step 1: read ========================================================================
// =========================================================================================

/* a line seen twice is an error; *line remembers where it was */
static int once(chip_file *f, int *line, int lineno, const char *key) {
    if(*line) { return (fail(f, lineno, "set twice: ", key)); }
    *line = lineno;
    return (0);
}

static int read_line(chip_file *f, char *key, int lineno) {
    char *value = key, *end;

    while(*value && !isspace((unsigned char)*value)) { value++; }      // first word
    if(*value) { *value++ = '\0'; }
    value = trim(value);

    if(*value == '\0') { return (fail(f, lineno, "no value for ", key)); }

    if(strcmp(key, "dev_type") == 0) {
        if(once(f, &f->line_dev_type, lineno, key)) { return (-1); }
        if(strlen(value) >= CHIP_NAME_MAX) { return (fail(f, lineno, "dev_type too long: ", value)); }
        strcpy(f->chip.dev_type, value);
        return (0);
    }

    if(strcmp(key, "chip_id") == 0) {
        if(once(f, &f->line_chip_id, lineno, key)) { return (-1); }
        errno = 0;
        unsigned long v = strtoul(value, &end, 0);
        if(*end != '\0' || errno || v > 0xFFFFFFFFul) { return (fail(f, lineno, "bad chip_id: ", value)); }
        f->chip.chip_id = (uint32_t)v;
        return (0);
    }

    if(strcmp(key, "rm") == 0) {
        if(once(f, &f->line_rm, lineno, key)) { return (-1); }
        unsigned long v = strtoul(value, &end, 10);
        if(*end != '\0' || v == 0 || v > 9999) { return (fail(f, lineno, "bad rm number: ", value)); }
        f->rm_id = (RmNumber)v;
        return (0);
    }

    if(strncmp(key, "rm.", 3) == 0) {
        for(size_t i = 0; i < f->count; i++) {
            if(strcmp(f->overrides[i].key, key + 3) == 0) { return (fail(f, lineno, "set twice: ", key)); }
        }
        f->overrides = realloc(f->overrides, (f->count + 1) * sizeof(*f->overrides));
        f->overrides[f->count++] = (override_t){strdup(key + 3), strdup(value), lineno};
        return (0);
    }

    return (fail(f, lineno, "unknown key ", key));
}

static int read_file(chip_file *f) {
    FILE *fp = fopen(f->path, "r");
    char buf[256];
    int lineno = 0, ret = 0;

    if(fp == NULL) { return (fail(f, 0, "cannot open: ", strerror(errno))); }

    while(ret == 0 && fgets(buf, sizeof(buf), fp)) {
        lineno++;
        char *cmt = strstr(buf, "//");
        if(cmt) { *cmt = '\0'; }
        char *line = trim(buf);
        if(*line && *line != '#') { ret = read_line(f, line, lineno); }
    }
    fclose(fp);

    if(ret == 0 && f->line_dev_type == 0) { ret = fail(f, 0, "no dev_type line", ""); }
    if(ret == 0 && f->line_chip_id == 0) { ret = fail(f, 0, "no chip_id line", ""); }
    if(ret == 0 && f->line_rm == 0) { ret = fail(f, 0, "no rm line", ""); }
    return (ret);
}


// =========================================================================================
// === steps 2 and 3: copy the RM, apply the overrides =====================================
// =========================================================================================

static int build(chip_file *f, const RmTable *rms) {
    char num[8];
    const Rm *rm = rm_find(rms, f->rm_id);

    if(rm == NULL) {
        snprintf(num, sizeof(num), "%04u", f->rm_id);
        return (fail(f, f->line_rm, "rm not in the RM table: ", num));
    }

    f->chip.rm = *rm;

    for(size_t i = 0; i < f->count; i++) {
        char where[1100];
        snprintf(where, sizeof(where), "%s:%d", f->path, f->overrides[i].lineno);
        if(rm_apply(&f->chip.rm, f->overrides[i].key, f->overrides[i].value, where)) { return (-1); }
    }
    return (0);
}

/* read and build one file into *out */
static int load_one(const char *path, const RmTable *rms, Chip *out) {
    chip_file f;
    int ret;

    memset(&f, 0, sizeof(f));
    f.path = path;

    ret = read_file(&f);
    if(ret == 0) { ret = build(&f, rms); }
    if(ret == 0) { *out = f.chip; }

    for(size_t i = 0; i < f.count; i++) {
        free(f.overrides[i].key);
        free(f.overrides[i].value);
    }
    free(f.overrides);
    return (ret);
}


// =========================================================================================
// === public ==============================================================================
// =========================================================================================

/* the tables, for stlink_fs_for_each() */
typedef struct {
    const RmTable *rms;
    ChipTable     *chips;
} load_ctx;

int chip_load_file(ChipTable *chips, const RmTable *rms, const char *path) {
    Chip chip;

    if(load_one(path, rms, &chip)) { return (-1); }

    if(chip_table_add(chips, &chip)) {
        ELOG("%s: dev_type %s is already loaded\n", path, chip.dev_type);
        return (-1);
    }
    return (0);
}

/* 1 stops the walk on a file error; -1 is left to stlink_fs_for_each() for a directory it cannot read */
static int load_one_file(const char *path, void *ctx) {
    const load_ctx *c = ctx;
    return ((chip_load_file(c->chips, c->rms, path) == 0) ? 0 : 1);
}

int chip_load_dir(const char *dir, const RmTable *rms, ChipTable *chips) {
    load_ctx c = {rms, chips};
    int ret;

    chips->chip = NULL;
    chips->count = 0;

    ret = stlink_fs_for_each(dir, ".chip", load_one_file, &c);
    if(ret < 0) { ELOG("%s: cannot read the directory\n", dir); }

    if(ret) {
        chip_table_free(chips);
        return (-1);
    }
    return (0);
}
