/**
  ******************************************************************************
  * @file             rm_parser.c
  * @brief            Reading the RM files (*.rm) into Rm structs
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
 * Turns .rm files into Rm structs.
 *
 * The keys of an .rm file, in two parts:
 *
 *   parsers   one per value type, each with the text for its error message
 *   rm_keys   one definition per key: name, section, place in Rm, parser;
 *             a key without a parser is a section
 *
 * A new key is one line in key_type_t and one line in rm_keys.
 */

#include "rm_parser.h"

#include <stlink_fs.h>

#include "logging.h"

#include <ctype.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// =========================================================================================
// === keys: types =========================================================================
// =========================================================================================

typedef enum {
    KT_NONE = -1,                       /* no section above: KT_RM and KT_INHERIT */

    KT_RM,                              /* "rm NNNN": the RM number, mandatory */
    KT_INHERIT,                         /* "inherit NNNN": the root section, above device, flash, trace */

    KT_DEVICE,                          /* section */
    KT_DEVICE_FLASH_SIZE_REG,
    KT_DEVICE_FLASH_PAGESIZE,
    KT_DEVICE_SRAM_SIZE,
    KT_DEVICE_BOOTROM_BASE,
    KT_DEVICE_BOOTROM_SIZE,
    KT_DEVICE_OPTION_BASE,
    KT_DEVICE_OPTION_SIZE,
    KT_DEVICE_OTP_BASE,
    KT_DEVICE_OTP_SIZE,
    KT_DEVICE_DUALBANK,

    KT_FLASH,                           /* section */
    KT_FLASH_TYPE,
    KT_FLASH_BANK1,                     /* section */
    KT_FLASH_BANK1_CR,
    KT_FLASH_BANK1_SR,
    KT_FLASH_BANK1_KEYR,
    KT_FLASH_BANK1_AR,
    KT_FLASH_BANK1_CCR,
    KT_FLASH_BANK2,                     /* section */
    KT_FLASH_BANK2_CR,
    KT_FLASH_BANK2_SR,
    KT_FLASH_BANK2_KEYR,
    KT_FLASH_BANK2_AR,
    KT_FLASH_BANK2_CCR,
    KT_FLASH_STATUS,                    /* section */
    KT_FLASH_STATUS_BUSY_MASK,
    KT_FLASH_STATUS_READY_MASK,
    KT_FLASH_STATUS_ERROR_MASK,
    KT_FLASH_STATUS_WRPERR_MASK,
    KT_FLASH_STATUS_PROGERR_MASK,
    KT_FLASH_STATUS_PGAERR_MASK,
    KT_FLASH_LOCK,                      /* section */
    KT_FLASH_LOCK_KIND,
    KT_FLASH_LOCK_KEY1,
    KT_FLASH_LOCK_KEY2,
    KT_FLASH_LOCK_PRGKEYR,
    KT_FLASH_LOCK_PRGKEY1,
    KT_FLASH_LOCK_PRGKEY2,
    KT_FLASH_LOCK_LOCK_BIT,
    KT_FLASH_LOCK_PER_BANK,
    KT_FLASH_OPTION,                    /* section */
    KT_FLASH_OPTION_CR,
    KT_FLASH_OPTION_KEYR,
    KT_FLASH_OPTION_LOCK_BIT,
    KT_FLASH_OPTION_WRITE_ENABLE,
    KT_FLASH_SECURE,                    /* section */
    KT_FLASH_SECURE_CR,
    KT_FLASH_SECURE_SR,
    KT_FLASH_SECURE_KEYR,
    KT_FLASH_SECURE_ERROR_MASK,
    KT_FLASH_ERASE_PAGE,                /* section */
    KT_FLASH_ERASE_PAGE_IMPL,
    KT_FLASH_ERASE_PAGE_SELECT,
    KT_FLASH_ERASE_PAGE_ENABLE_BIT,
    KT_FLASH_ERASE_PAGE_INDEX,
    KT_FLASH_ERASE_PAGE_BANK_BIT,
    KT_FLASH_ERASE_PAGE_CLEAR_WITH_SELECT,
    KT_FLASH_ERASE_PAGE_ENABLE_FIRST,
    KT_FLASH_ERASE_PAGE_START_BIT,
    KT_FLASH_ERASE_PAGE_COMMAND,
    KT_FLASH_ERASE_PAGE_CLEAR_AFTER,
    KT_FLASH_ERASE_PAGE_MAP,
    KT_FLASH_PROGRAM,                   /* section */
    KT_FLASH_PROGRAM_PG_BIT,
    KT_FLASH_MASS_ERASE,                /* section */
    KT_FLASH_MASS_ERASE_MASK,

    KT_TRACE,                           /* section */
    KT_TRACE_PORT,                      /* section */
    KT_TRACE_PORT_IMPL,
    KT_TRACE_PORT_BASE,
    KT_TRACE_PORT_FUNNEL,
    KT_TRACE_DBGMCU,                    /* section */
    KT_TRACE_DBGMCU_CR,
    KT_TRACE_DBGMCU_SET,
    KT_TRACE_DBGMCU_CLEAR,

    KT_SIZE                             /* not a key: the number of keys */
} key_type_t;

/* how a value is read: private to rm_keys.c */
typedef struct parser parser_t;

/* everything about one key */
typedef struct {
    const char *name;                   /* "flash.lock.kind" */
    key_type_t  section;                /* the section it is in, KT_NONE at the top */
    size_t      offset;                 /* leaves: where the value is in Rm */
    size_t      size;                   /* leaves: its size, to copy it from another Rm */
    const parser_t *parser;             /* NULL: a section, accepts only inherit */
    bool        mandatory;              /* a leaf that must not stay missing */
} key_def_t;

static const key_def_t rm_keys[KT_SIZE];

/* the key with that name, or KT_NONE */
static key_type_t rm_key_find(const char *name);

/* a section: no value of its own, accepts only inherit */
static bool rm_key_is_section(key_type_t key);

/* text -> the key's place in rm; 0 on success, else a message to stderr */
static int rm_key_parse(key_type_t key, Rm *rm, const char *text, const char *where);


#define NA(text) (strcmp((text), "-") == 0)


// =========================================================================================
// === parsers, one per value type =========================================================
// =========================================================================================

/* text -> value at dst; 0 on success. "-" (not applicable) is accepted by every parser. */
typedef int (*parse_fn)(void *dst, const char *text);

struct parser {
    parse_fn    parse;
    const char *expect;                 /* "a number", for the error message */
};

static int parse_u32(void *dst, const char *text) {      /* "-" = 0 */
    char *end;
    if(NA(text)) { *(uint32_t *)dst = 0; return (0); }
    errno = 0;
    unsigned long long v = strtoull(text, &end, 0);
    if(*end != '\0' || errno || v > UINT32_MAX) { return (-1); }
    *(uint32_t *)dst = (uint32_t)v;
    return (0);
}

static int parse_bool(void *dst, const char *text) {     /* "-" = false */
    if(NA(text) || strcmp(text, "false") == 0) { *(bool *)dst = false; return (0); }
    if(strcmp(text, "true") == 0) { *(bool *)dst = true; return (0); }
    return (-1);
}

static int parse_bit(void *dst, const char *text) {      /* "-" = RM_NO_BIT */
    uint32_t v;
    if(NA(text)) { *(int8_t *)dst = RM_NO_BIT; return (0); }
    if(parse_u32(&v, text) || v > 31) { return (-1); }
    *(int8_t *)dst = (int8_t)v;
    return (0);
}

static int parse_field(void *dst, const char *text) {    /* "pos width", "-" = width 0 */
    unsigned pos, width;
    char extra;
    if(NA(text)) { *(BitField *)dst = (BitField){0, 0}; return (0); }
    if(sscanf(text, "%u %u %c", &pos, &width, &extra) != 2) { return (-1); }
    if(width == 0 || pos + width > 32) { return (-1); }
    *(BitField *)dst = (BitField){(uint8_t)pos, (uint8_t)width};
    return (0);
}

static int parse_rm(void *dst, const char *text) {       /* "0433" -> 433; "-" is not allowed */
    char *end;
    unsigned long v = strtoul(text, &end, 10);
    if(*text == '\0' || *end != '\0' || v == 0 || v > 9999) { return (-1); }
    *(RmNumber *)dst = (RmNumber)v;
    return (0);
}

/* the flash controller family, by the names of the chip files of v1.9 */
static const struct {
    const char           *name;
    enum stm32_flash_type type;
} flash_types[] = {
    {"C0", STM32_FLASH_TYPE_C0},       {"F0_F1_F3", STM32_FLASH_TYPE_F0_F1_F3},
    {"F1_XL", STM32_FLASH_TYPE_F1_XL}, {"F2_F4", STM32_FLASH_TYPE_F2_F4},
    {"F7", STM32_FLASH_TYPE_F7},       {"G0", STM32_FLASH_TYPE_G0},
    {"G4", STM32_FLASH_TYPE_G4},       {"H7", STM32_FLASH_TYPE_H7},
    {"L0_L1", STM32_FLASH_TYPE_L0_L1}, {"L4", STM32_FLASH_TYPE_L4},
    {"L5", STM32_FLASH_TYPE_L5},       {"U3", STM32_FLASH_TYPE_U3},
    {"U5", STM32_FLASH_TYPE_U5},       {"WB_WL", STM32_FLASH_TYPE_WB_WL},
    {"WB0", STM32_FLASH_TYPE_WB0},     {"H5", STM32_FLASH_TYPE_H5},
    {"C5", STM32_FLASH_TYPE_C5},
};

static int parse_flash_type(void *dst, const char *text) {   /* "-" = STM32_FLASH_TYPE_UNKNOWN */
    enum stm32_flash_type *t = dst;
    if(NA(text)) { *t = STM32_FLASH_TYPE_UNKNOWN; return (0); }
    for(size_t i = 0; i < sizeof(flash_types) / sizeof(flash_types[0]); i++) {
        if(strcmp(flash_types[i].name, text) == 0) { *t = flash_types[i].type; return (0); }
    }
    return (-1);
}

static int parse_select(void *dst, const char *text) {
    Select *s = dst;
    if(NA(text)) { *s = SELECT_NONE; return (0); }
    if(strcmp(text, "address") == 0) { *s = BY_ADDRESS; return (0); }
    if(strcmp(text, "sector") == 0) { *s = BY_SECTOR; return (0); }
    if(strcmp(text, "page") == 0) { *s = BY_PAGE; return (0); }
    return (-1);
}

static int parse_unlock(void *dst, const char *text) {
    UnlockKind *k = dst;
    if(NA(text) || strcmp(text, "none") == 0) { *k = UNLOCK_NONE; return (0); }
    if(strcmp(text, "keyr") == 0) { *k = UNLOCK_KEYR; return (0); }
    if(strcmp(text, "pecr") == 0) { *k = UNLOCK_PECR; return (0); }
    return (-1);
}

/* The procedures named by impl, map and trace.port.impl are not implemented
 * yet: these keys accept only "-" for now. */
static int parse_no_procedure(void *dst, const char *text) {
    if(!NA(text)) { return (-1); }
    memset(dst, 0, sizeof(void (*)(void)));
    return (0);
}

static const parser_t RM         = {parse_rm,         "an RM number 1..9999"};
static const parser_t U32        = {parse_u32,        "a number"};
static const parser_t BOOL       = {parse_bool,       "true, false or -"};
static const parser_t BIT        = {parse_bit,        "a bit number 0..31"};
static const parser_t FIELD      = {parse_field,      "\"position width\""};
static const parser_t SELECT     = {parse_select,     "address, sector, page or -"};
static const parser_t UNLOCK     = {parse_unlock,     "none, keyr or pecr"};
static const parser_t FLASH_TYPE = {parse_flash_type, "a flash type: C0, F0_F1_F3, F1_XL, F2_F4, F7, G0, G4, H7, L0_L1, L4, L5, U3, U5, WB_WL, WB0, H5, C5"};
static const parser_t ERASE_IMPL = {parse_no_procedure, "- (no erase procedure is implemented yet)"};
static const parser_t MAP        = {parse_no_procedure, "- (no map function is implemented yet)"};
static const parser_t TRACE_IMPL = {parse_no_procedure, "- (no trace port procedure is implemented yet)"};


// =========================================================================================
// === the key definitions =================================================================
// =========================================================================================

#define SECTION(kt, name, in)       [kt] = {name, in, 0, 0, NULL, false}
#define LEAF(kt, name, in, m, p)    [kt] = {name, in, offsetof(Rm, m), sizeof(((Rm *)0)->m), &p, false}

static const key_def_t rm_keys[KT_SIZE] = {
    [KT_RM] = {"rm", KT_NONE, offsetof(Rm, id), sizeof(RmNumber), &RM, true},
    SECTION(KT_INHERIT,                            "inherit",                            KT_NONE),

    SECTION(KT_DEVICE,                             "device",                             KT_INHERIT),
    LEAF(KT_DEVICE_FLASH_SIZE_REG,                 "device.flash_size_reg",              KT_DEVICE, device.flash_size_reg, U32),
    LEAF(KT_DEVICE_FLASH_PAGESIZE,                 "device.flash_pagesize",              KT_DEVICE, device.flash_pagesize, U32),
    LEAF(KT_DEVICE_SRAM_SIZE,                      "device.sram_size",                   KT_DEVICE, device.sram_size, U32),
    LEAF(KT_DEVICE_BOOTROM_BASE,                   "device.bootrom_base",                KT_DEVICE, device.bootrom_base, U32),
    LEAF(KT_DEVICE_BOOTROM_SIZE,                   "device.bootrom_size",                KT_DEVICE, device.bootrom_size, U32),
    LEAF(KT_DEVICE_OPTION_BASE,                    "device.option_base",                 KT_DEVICE, device.option_base, U32),
    LEAF(KT_DEVICE_OPTION_SIZE,                    "device.option_size",                 KT_DEVICE, device.option_size, U32),
    LEAF(KT_DEVICE_OTP_BASE,                       "device.otp_base",                    KT_DEVICE, device.otp_base, U32),
    LEAF(KT_DEVICE_OTP_SIZE,                       "device.otp_size",                    KT_DEVICE, device.otp_size, U32),
    LEAF(KT_DEVICE_DUALBANK,                       "device.dualbank",                    KT_DEVICE, device.dualbank, BOOL),

    SECTION(KT_FLASH,                              "flash",                              KT_INHERIT),
    LEAF(KT_FLASH_TYPE,                            "flash.type",                         KT_FLASH, flash.type, FLASH_TYPE),

    SECTION(KT_FLASH_BANK1,                        "flash.bank1",                        KT_FLASH),
    LEAF(KT_FLASH_BANK1_CR,                        "flash.bank1.cr",                     KT_FLASH_BANK1, flash.bank[0].cr, U32),
    LEAF(KT_FLASH_BANK1_SR,                        "flash.bank1.sr",                     KT_FLASH_BANK1, flash.bank[0].sr, U32),
    LEAF(KT_FLASH_BANK1_KEYR,                      "flash.bank1.keyr",                   KT_FLASH_BANK1, flash.bank[0].keyr, U32),
    LEAF(KT_FLASH_BANK1_AR,                        "flash.bank1.ar",                     KT_FLASH_BANK1, flash.bank[0].ar, U32),
    LEAF(KT_FLASH_BANK1_CCR,                       "flash.bank1.ccr",                    KT_FLASH_BANK1, flash.bank[0].ccr, U32),

    SECTION(KT_FLASH_BANK2,                        "flash.bank2",                        KT_FLASH),
    LEAF(KT_FLASH_BANK2_CR,                        "flash.bank2.cr",                     KT_FLASH_BANK2, flash.bank[1].cr, U32),
    LEAF(KT_FLASH_BANK2_SR,                        "flash.bank2.sr",                     KT_FLASH_BANK2, flash.bank[1].sr, U32),
    LEAF(KT_FLASH_BANK2_KEYR,                      "flash.bank2.keyr",                   KT_FLASH_BANK2, flash.bank[1].keyr, U32),
    LEAF(KT_FLASH_BANK2_AR,                        "flash.bank2.ar",                     KT_FLASH_BANK2, flash.bank[1].ar, U32),
    LEAF(KT_FLASH_BANK2_CCR,                       "flash.bank2.ccr",                    KT_FLASH_BANK2, flash.bank[1].ccr, U32),

    SECTION(KT_FLASH_STATUS,                       "flash.status",                       KT_FLASH),
    LEAF(KT_FLASH_STATUS_BUSY_MASK,                "flash.status.busy_mask",             KT_FLASH_STATUS, flash.status.busy_mask, U32),
    LEAF(KT_FLASH_STATUS_READY_MASK,               "flash.status.ready_mask",            KT_FLASH_STATUS, flash.status.ready_mask, U32),
    LEAF(KT_FLASH_STATUS_ERROR_MASK,               "flash.status.error_mask",            KT_FLASH_STATUS, flash.status.error_mask, U32),
    LEAF(KT_FLASH_STATUS_WRPERR_MASK,              "flash.status.wrperr_mask",           KT_FLASH_STATUS, flash.status.wrperr_mask, U32),
    LEAF(KT_FLASH_STATUS_PROGERR_MASK,             "flash.status.progerr_mask",          KT_FLASH_STATUS, flash.status.progerr_mask, U32),
    LEAF(KT_FLASH_STATUS_PGAERR_MASK,              "flash.status.pgaerr_mask",           KT_FLASH_STATUS, flash.status.pgaerr_mask, U32),

    SECTION(KT_FLASH_LOCK,                         "flash.lock",                         KT_FLASH),
    LEAF(KT_FLASH_LOCK_KIND,                       "flash.lock.kind",                    KT_FLASH_LOCK, flash.lock.kind, UNLOCK),
    LEAF(KT_FLASH_LOCK_KEY1,                       "flash.lock.key1",                    KT_FLASH_LOCK, flash.lock.key1, U32),
    LEAF(KT_FLASH_LOCK_KEY2,                       "flash.lock.key2",                    KT_FLASH_LOCK, flash.lock.key2, U32),
    LEAF(KT_FLASH_LOCK_PRGKEYR,                    "flash.lock.prgkeyr",                 KT_FLASH_LOCK, flash.lock.prgkeyr, U32),
    LEAF(KT_FLASH_LOCK_PRGKEY1,                    "flash.lock.prgkey1",                 KT_FLASH_LOCK, flash.lock.prgkey1, U32),
    LEAF(KT_FLASH_LOCK_PRGKEY2,                    "flash.lock.prgkey2",                 KT_FLASH_LOCK, flash.lock.prgkey2, U32),
    LEAF(KT_FLASH_LOCK_LOCK_BIT,                   "flash.lock.lock_bit",                KT_FLASH_LOCK, flash.lock.lock_bit, BIT),
    LEAF(KT_FLASH_LOCK_PER_BANK,                   "flash.lock.per_bank",                KT_FLASH_LOCK, flash.lock.per_bank, BOOL),

    SECTION(KT_FLASH_OPTION,                       "flash.option",                       KT_FLASH),
    LEAF(KT_FLASH_OPTION_CR,                       "flash.option.cr",                    KT_FLASH_OPTION, flash.option.cr, U32),
    LEAF(KT_FLASH_OPTION_KEYR,                     "flash.option.keyr",                  KT_FLASH_OPTION, flash.option.keyr, U32),
    LEAF(KT_FLASH_OPTION_LOCK_BIT,                 "flash.option.lock_bit",              KT_FLASH_OPTION, flash.option.lock_bit, BIT),
    LEAF(KT_FLASH_OPTION_WRITE_ENABLE,             "flash.option.write_enable",          KT_FLASH_OPTION, flash.option.write_enable, BOOL),

    SECTION(KT_FLASH_SECURE,                       "flash.secure",                       KT_FLASH),
    LEAF(KT_FLASH_SECURE_CR,                       "flash.secure.cr",                    KT_FLASH_SECURE, flash.secure.cr, U32),
    LEAF(KT_FLASH_SECURE_SR,                       "flash.secure.sr",                    KT_FLASH_SECURE, flash.secure.sr, U32),
    LEAF(KT_FLASH_SECURE_KEYR,                     "flash.secure.keyr",                  KT_FLASH_SECURE, flash.secure.keyr, U32),
    LEAF(KT_FLASH_SECURE_ERROR_MASK,               "flash.secure.error_mask",            KT_FLASH_SECURE, flash.secure_error_mask, U32),

    SECTION(KT_FLASH_ERASE_PAGE,                   "flash.erase_page",                   KT_FLASH),
    LEAF(KT_FLASH_ERASE_PAGE_IMPL,                 "flash.erase_page.impl",              KT_FLASH_ERASE_PAGE, flash.erase_page.impl, ERASE_IMPL),
    LEAF(KT_FLASH_ERASE_PAGE_SELECT,               "flash.erase_page.select",            KT_FLASH_ERASE_PAGE, flash.erase_page.select, SELECT),
    LEAF(KT_FLASH_ERASE_PAGE_ENABLE_BIT,           "flash.erase_page.enable_bit",        KT_FLASH_ERASE_PAGE, flash.erase_page.enable_bit, BIT),
    LEAF(KT_FLASH_ERASE_PAGE_INDEX,                "flash.erase_page.index",             KT_FLASH_ERASE_PAGE, flash.erase_page.index, FIELD),
    LEAF(KT_FLASH_ERASE_PAGE_BANK_BIT,             "flash.erase_page.bank_bit",          KT_FLASH_ERASE_PAGE, flash.erase_page.bank_bit, BIT),
    LEAF(KT_FLASH_ERASE_PAGE_CLEAR_WITH_SELECT,    "flash.erase_page.clear_with_select", KT_FLASH_ERASE_PAGE, flash.erase_page.clear_with_select, U32),
    LEAF(KT_FLASH_ERASE_PAGE_ENABLE_FIRST,         "flash.erase_page.enable_first",      KT_FLASH_ERASE_PAGE, flash.erase_page.enable_first, BOOL),
    LEAF(KT_FLASH_ERASE_PAGE_START_BIT,            "flash.erase_page.start_bit",         KT_FLASH_ERASE_PAGE, flash.erase_page.start_bit, BIT),
    LEAF(KT_FLASH_ERASE_PAGE_COMMAND,              "flash.erase_page.command",           KT_FLASH_ERASE_PAGE, flash.erase_page.command, U32),
    LEAF(KT_FLASH_ERASE_PAGE_CLEAR_AFTER,          "flash.erase_page.clear_after",       KT_FLASH_ERASE_PAGE, flash.erase_page.clear_after, U32),
    LEAF(KT_FLASH_ERASE_PAGE_MAP,                  "flash.erase_page.map",               KT_FLASH_ERASE_PAGE, flash.erase_page.map, MAP),

    SECTION(KT_FLASH_PROGRAM,                      "flash.program",                      KT_FLASH),
    LEAF(KT_FLASH_PROGRAM_PG_BIT,                  "flash.program.pg_bit",               KT_FLASH_PROGRAM, flash.program.pg_bit, BIT),

    SECTION(KT_FLASH_MASS_ERASE,                   "flash.mass_erase",                   KT_FLASH),
    LEAF(KT_FLASH_MASS_ERASE_MASK,                 "flash.mass_erase.mask",              KT_FLASH_MASS_ERASE, flash.mass_erase.mask, U32),

    SECTION(KT_TRACE,                              "trace",                              KT_INHERIT),
    SECTION(KT_TRACE_PORT,                         "trace.port",                         KT_TRACE),
    LEAF(KT_TRACE_PORT_IMPL,                       "trace.port.impl",                    KT_TRACE_PORT, trace.port_impl, TRACE_IMPL),
    LEAF(KT_TRACE_PORT_BASE,                       "trace.port.base",                    KT_TRACE_PORT, trace.port_base, U32),
    LEAF(KT_TRACE_PORT_FUNNEL,                     "trace.port.funnel",                  KT_TRACE_PORT, trace.port_funnel, U32),
    SECTION(KT_TRACE_DBGMCU,                       "trace.dbgmcu",                       KT_TRACE),
    LEAF(KT_TRACE_DBGMCU_CR,                       "trace.dbgmcu.cr",                    KT_TRACE_DBGMCU, trace.dbgmcu_cr, U32),
    LEAF(KT_TRACE_DBGMCU_SET,                      "trace.dbgmcu.set",                   KT_TRACE_DBGMCU, trace.dbgmcu_set, U32),
    LEAF(KT_TRACE_DBGMCU_CLEAR,                    "trace.dbgmcu.clear",                 KT_TRACE_DBGMCU, trace.dbgmcu_clear, U32),
};


// =========================================================================================
// === lookups =============================================================================
// =========================================================================================

static key_type_t rm_key_find(const char *name) {
    for(int k = 0; k < KT_SIZE; k++) {
        if(rm_keys[k].name && strcmp(rm_keys[k].name, name) == 0) { return ((key_type_t)k); }
    }
    return (KT_NONE);
}

static bool rm_key_is_section(key_type_t key) {
    return (rm_keys[key].parser == NULL);
}

static int rm_key_parse(key_type_t key, Rm *rm, const char *text, const char *where) {
    const parser_t *p = rm_keys[key].parser;

    if(p == NULL) {
        ELOG("%s: %s: a section has no value\n", where, rm_keys[key].name);
        return (-1);
    }
    if(p->parse((char *)rm + rm_keys[key].offset, text)) {
        ELOG("%s: %s: \"%s\" is not %s\n", where, rm_keys[key].name, text, p->expect);
        return (-1);
    }
    return (0);
}


// =========================================================================================
// === loading =============================================================================
// =========================================================================================

/*
 * Loads the RM files (data/rm/rmNNNN.rm) in three steps:
 *
 *   1. read     every file: each line sets one entry to VT_NA, VT_VALUE or
 *               VT_INHERIT, with the text as written. "inherit NNNN" is the
 *               inherit of the root section KT_INHERIT. Nothing is parsed yet.
 *   2. resolve  in passes. A leaf inherits when its own entry is VT_INHERIT,
 *               or when it is VT_MISSING and the nearest section above it is
 *               VT_INHERIT. It takes the entry of the same leaf in the source
 *               RM once that one is resolved. A leaf written in the file
 *               always wins over the sections above it.
 *               A pass that resolves nothing while leaves are still waiting
 *               means a cycle.
 *   3. parse    the text of every leaf into the Rm struct.
 */

typedef struct rm_file rm_file;

typedef enum {
    VT_MISSING,                         /* not in the file */
    VT_NA,                              /* in the file as "-" */
    VT_VALUE,                           /* in the file with a value */
    VT_INHERIT,                         /* in the file as "inherit NNNN" */
} value_type_t;

typedef struct {
    key_type_t   key;
    value_type_t value_type;
    char        *value;                 /* the text; for VT_INHERIT the source RM number */
    size_t       value_size;
    rm_file     *parent_rm;             /* set once the entry is resolved from that RM */
    int          lineno;                /* where it was set, for messages */
} rm_entry_t;

struct rm_file {
    uint16_t   rm_id;
    char      *path;
    rm_entry_t entries[KT_SIZE];
};


// =========================================================================================
// === step 1: read ========================================================================
// =========================================================================================

static char *trim(char *s) {
    while(isspace((unsigned char)*s)) { s++; }
    char *e = s + strlen(s);
    while(e > s && isspace((unsigned char)e[-1])) { *--e = '\0'; }
    return (s);
}

/* "0433" -> 433; RM_UNKNOWN if not 1..9999 */
static RmNumber rm_number(const char *s) {
    char *end;
    unsigned long v = strtoul(s, &end, 10);
    return ((*s && *end == '\0' && v > 0 && v <= 9999) ? (RmNumber)v : RM_UNKNOWN);
}

static int fail(const rm_file *f, int lineno, const char *msg, const char *arg) {
    ELOG("%s:%d: %s%s\n", f->path, lineno, msg, arg);
    return (-1);
}

static int set_entry(rm_file *f, key_type_t k, value_type_t type, const char *text, int lineno) {
    rm_entry_t *e = &f->entries[k];

    if(e->value_type != VT_MISSING) {
        return (fail(f, lineno, "set twice: ", rm_keys[k].name));
    }
    e->value_type = type;
    e->value = strdup(text);
    e->value_size = strlen(text);
    e->lineno = lineno;
    return (0);
}

static int read_line(rm_file *f, char *line, int lineno) {
    char *name = line, *rest = line;

    while(*rest && !isspace((unsigned char)*rest)) { rest++; }     // first word
    if(*rest) { *rest++ = '\0'; }
    rest = trim(rest);

    if(*rest == '\0') { return (fail(f, lineno, "no value for ", name)); }

    if(strcmp(name, "inherit") == 0) {                              // inherit NNNN: the root section
        if(rm_number(rest) == RM_UNKNOWN) { return (fail(f, lineno, "bad RM number: ", rest)); }
        return (set_entry(f, KT_INHERIT, VT_INHERIT, rest, lineno));
    }

    key_type_t k = rm_key_find(name);
    if(k == KT_NONE) { return (fail(f, lineno, "unknown key ", name)); }

    if(strncmp(rest, "inherit", 7) == 0 && isspace((unsigned char)rest[7])) {   // <key> inherit NNNN
        char *num = trim(rest + 7);
        if(k == KT_RM) { return (fail(f, lineno, "the rm number cannot be inherited", "")); }
        if(rm_number(num) == RM_UNKNOWN) { return (fail(f, lineno, "bad RM number: ", num)); }
        return (set_entry(f, k, VT_INHERIT, num, lineno));
    }

    if(rm_key_is_section(k)) { return (fail(f, lineno, "a section accepts only inherit: ", name)); }

    return (set_entry(f, k, strcmp(rest, "-") == 0 ? VT_NA : VT_VALUE, rest, lineno));
}

static int read_file(rm_file *f) {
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
    return (ret);
}


// =========================================================================================
// === step 2: resolve =====================================================================
// =========================================================================================

/* The entry that says where leaf k inherits from: its own, or the nearest
 * section above it. NULL: the leaf does not inherit. */
static const rm_entry_t *inherit_entry(const rm_file *f, key_type_t k) {
    if(f->entries[k].value_type == VT_INHERIT) { return (&f->entries[k]); }
    if(f->entries[k].value_type != VT_MISSING) { return (NULL); }

    for(key_type_t s = rm_keys[k].section; s != KT_NONE; s = rm_keys[s].section) {
        if(f->entries[s].value_type == VT_INHERIT) { return (&f->entries[s]); }
    }
    return (NULL);
}

/* a leaf still waiting for its source */
static bool waiting(const rm_file *f, key_type_t k) {
    return (!rm_key_is_section(k) && f->entries[k].parent_rm == NULL && inherit_entry(f, k) != NULL);
}

static rm_file *find_file(rm_file *files, size_t n, RmNumber id) {
    for(size_t i = 0; i < n; i++) {
        if(files[i].rm_id == id) { return (&files[i]); }
    }
    return (NULL);
}

static int resolve(rm_file *files, size_t n) {
    size_t resolved, left;

    do {
        resolved = 0;
        left = 0;

        for(size_t i = 0; i < n; i++) {
            rm_file *f = &files[i];

            for(int k = 0; k < KT_SIZE; k++) {
                if(!waiting(f, (key_type_t)k)) { continue; }

                const rm_entry_t *how = inherit_entry(f, (key_type_t)k);
                rm_file *src = find_file(files, n, rm_number(how->value));

                if(src == NULL) { return (fail(f, how->lineno, "inherit: no such RM file: ", how->value)); }
                if(waiting(src, (key_type_t)k)) { left++; continue; }          // not ready yet

                rm_entry_t *e = &f->entries[k];
                const rm_entry_t *from = &src->entries[k];
                free(e->value);
                e->value_type = from->value_type;
                e->value = from->value ? strdup(from->value) : NULL;
                e->value_size = from->value_size;
                e->parent_rm = src;
                e->lineno = how->lineno;
                resolved++;
            }
        }
    } while(left > 0 && resolved > 0);

    if(left == 0) { return (0); }

    for(size_t i = 0; i < n; i++) {                                  // a cycle: name one key per RM
        for(int k = 0; k < KT_SIZE; k++) {
            if(waiting(&files[i], (key_type_t)k)) {
                const rm_entry_t *how = inherit_entry(&files[i], (key_type_t)k);
                fail(&files[i], how->lineno, "inherit cycle at ", rm_keys[k].name);
                break;
            }
        }
    }
    return (-1);
}


// =========================================================================================
// === step 3: parse =======================================================================
// =========================================================================================

static int parse_file(const rm_file *f, Rm *rm) {
    memset(rm, 0, sizeof(*rm));

    for(int k = 0; k < KT_SIZE; k++) {
        const rm_entry_t *e = &f->entries[k];
        char where[1100];

        if(rm_key_is_section((key_type_t)k)) { continue; }          // sections hold no value

        if(e->value_type == VT_MISSING && rm_keys[k].mandatory) {
            return (fail(f, 0, "missing mandatory key ", rm_keys[k].name));
        }

        snprintf(where, sizeof(where), "%s:%d", f->path, e->lineno);
        if(rm_key_parse((key_type_t)k, rm, (e->value_type == VT_VALUE) ? e->value : "-", where)) { return (-1); }
    }

    return (0);
}


// =========================================================================================
// === public ==============================================================================
// =========================================================================================

/* Step 1 for one file: create it empty, read it, take its number from the rm line. */
static int load_file(rm_file *f, const char *path) {
    memset(f, 0, sizeof(*f));                                       // rm_id 0
    f->path = strdup(path);
    for(int k = 0; k < KT_SIZE; k++) {                              // every entry VT_MISSING
        f->entries[k].key = (key_type_t)k;
        f->entries[k].value_type = VT_MISSING;
    }

    if(read_file(f)) { return (-1); }                               // read the file

    const rm_entry_t *rm = &f->entries[KT_RM];                      // the rm line is mandatory
    if(rm->value_type != VT_VALUE) { return (fail(f, 0, "no rm line", "")); }

    f->rm_id = rm_number(rm->value);
    if(f->rm_id == RM_UNKNOWN) { return (fail(f, rm->lineno, "bad RM number: ", rm->value)); }
    return (0);
}

/* the files read so far, for stlink_fs_for_each() */
typedef struct {
    rm_file *files;
    size_t   n, cap;
} file_list;

/* 1 stops the walk on a file error; -1 is left to stlink_fs_for_each() for a directory it cannot read */
static int read_one(const char *path, void *ctx) {
    file_list *list = ctx;

    if(list->n == list->cap) {
        list->cap = list->cap ? list->cap * 2 : 64;
        list->files = realloc(list->files, list->cap * sizeof(*list->files));
    }
    return ((load_file(&list->files[list->n++], path) == 0) ? 0 : 1);
}

int rm_load_dir(const char *dir, RmTable *table) {
    file_list list = {NULL, 0, 0};
    int ret;

    table->rm = NULL;
    table->count = 0;

    ret = stlink_fs_for_each(dir, ".rm", read_one, &list);         // step 1: every *.rm file
    if(ret < 0) { ELOG("%s: cannot read the directory\n", dir); }
    if(ret) { ret = -1; }

    rm_file *files = list.files;
    size_t n = list.n;

    for(size_t i = 0; ret == 0 && i < n; i++) {                     // one file per RM number
        for(size_t j = i + 1; ret == 0 && j < n; j++) {
            if(files[i].rm_id == files[j].rm_id) {
                ret = fail(&files[j], files[j].entries[KT_RM].lineno, "the same rm as ", files[i].path);
            }
        }
    }

    if(ret == 0) { ret = resolve(files, n); }                       // step 2

    if(ret == 0) {                                                  // step 3
        table->rm = calloc(n ? n : 1, sizeof(*table->rm));
        for(size_t i = 0; i < n && ret == 0; i++) { ret = parse_file(&files[i], &table->rm[i]); }
        table->count = (ret == 0) ? n : 0;
        if(ret) { rm_table_free(table); }
    }

    for(size_t i = 0; i < n; i++) {
        for(int k = 0; k < KT_SIZE; k++) { free(files[i].entries[k].value); }
        free(files[i].path);
    }
    free(files);
    return (ret);
}

int rm_apply(Rm *rm, const char *key, const char *value, const char *where) {
    key_type_t k = rm_key_find(key);

    if(k == KT_NONE) {
        ELOG("%s: unknown key %s\n", where, key);
        return (-1);
    }
    return (rm_key_parse(k, rm, value, where));
}

int rm_load_file(RmTable *table, const char *path) {
    rm_file f;
    Rm rm;
    int ret = load_file(&f, path);

    if(ret == 0 && rm_find(table, f.rm_id)) {
        ret = fail(&f, f.entries[KT_RM].lineno, "this rm is already loaded", "");
    }

    memset(&rm, 0, sizeof(rm));

    for(int k = 0; ret == 0 && k < KT_SIZE; k++) {
        const key_def_t *key = &rm_keys[k];
        const rm_entry_t *how = inherit_entry(&f, (key_type_t)k);

        if(rm_key_is_section((key_type_t)k)) { continue; }

        if(how) {                                   // copy the finished value from the table
            const Rm *src = rm_find(table, rm_number(how->value));
            if(src == NULL) { ret = fail(&f, how->lineno, "inherit: not in the table: ", how->value); break; }
            memcpy((char *)&rm + key->offset, (const char *)src + key->offset, key->size);
            continue;
        }

        const rm_entry_t *e = &f.entries[k];       // or parse the text of the file
        char where[1100];
        if(e->value_type == VT_MISSING && key->mandatory) { ret = fail(&f, 0, "missing mandatory key ", key->name); break; }
        snprintf(where, sizeof(where), "%s:%d", f.path, e->lineno);
        ret = rm_key_parse((key_type_t)k, &rm, (e->value_type == VT_VALUE) ? e->value : "-", where);
    }

    if(ret == 0 && rm_table_add(table, &rm)) { ret = fail(&f, 0, "cannot add to the table", ""); }

    for(int k = 0; k < KT_SIZE; k++) { free(f.entries[k].value); }
    free(f.path);
    return (ret);
}
