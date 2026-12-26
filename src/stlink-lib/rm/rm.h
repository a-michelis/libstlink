/**
  ******************************************************************************
  * @file             rm.h
  * @brief            What a reference manual says, as one struct per RM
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
 * What a reference manual says, as one struct per RM. The sections below follow
 * the order of the keys in an .rm file (the .rm files in config/rm).
 *
 * A table of these is built once from the RM files by rm_parser.c. At connect the chip file
 * picks an entry, its rm.* overrides are applied to a copy, and the stlink
 * context keeps that copy (sl->rm). Every operation reads from it.
 *
 * A value that does not apply ("-" in the files) is 0, RM_NO_BIT, NULL or
 * the *_NONE value of its enum.
 */

#ifndef RM_RM_H
#define RM_RM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "stlink_api.h"
#include "stm32.h"                      /* enum stm32_flash_type */

/// @cond
typedef struct _stlink stlink_t;   /* as in stlink.h */
/// @endcond

/**
 * @addtogroup api_chipid
 * @{
 */


// =========================================================================================
// === RM number (rm) ======================================================================
// =========================================================================================

/** The RM number as read from the file ("rm 0433" -> 433). Not an enum: an RM
 *  added as a new .rm file works without a change to the code. */
typedef uint16_t RmNumber;

#define RM_UNKNOWN 0                    ///< no RM: an RM number is never 0


// =========================================================================================
// === common types ========================================================================
// =========================================================================================

#define RM_NO_BIT (-1)                  ///< a bit the controller does not have

/** A register field, "bits pos+width-1:pos". */
typedef struct {
    uint8_t pos;                        ///< lowest bit
    uint8_t width;                      ///< number of bits, 0: no such field
} BitField;


// =========================================================================================
// === device data (device.*) ==============================================================
// =========================================================================================

/** Memory map of the device (device.* keys). */
typedef struct {
    uint32_t flash_size_reg;            ///< address of the flash size register
    uint32_t flash_pagesize;            ///< page (or smallest sector) size in bytes
    uint32_t sram_size;                 ///< SRAM size in bytes
    uint32_t bootrom_base;              ///< system memory (bootloader ROM) address
    uint32_t bootrom_size;              ///< system memory size in bytes
    uint32_t option_base;               ///< option bytes address, 0: none
    uint32_t option_size;               ///< option bytes size in bytes
    uint32_t otp_base;                  ///< OTP area address, 0: none
    uint32_t otp_size;                  ///< OTP area size in bytes
    bool     dualbank;                  ///< flash in two banks (until mass erase and program are mapped)
} DeviceRm;


// =========================================================================================
// === bank data (flash.bank*) =============================================================
// =========================================================================================

/** Registers of one flash bank (flash.bank1.*, flash.bank2.*, flash.secure.*); 0: the controller has none. */
typedef struct {
    uint32_t cr;                        ///< FLASH_CR   control (PECR on L0/L1, COMMAND on WB0)
    uint32_t sr;                        ///< FLASH_SR   status (IRQRAW on WB0)
    uint32_t keyr;                      ///< FLASH_KEYR unlock keys (PEKEYR on L0/L1)
    uint32_t ar;                        ///< FLASH_AR   address (F0/F1/F3, ADDRESS on WB0)
    uint32_t ccr;                       ///< error clear register (H7, H5, C5), 0: clear in SR
} FlashBankRegs;


// =========================================================================================
// === status data (flash.status.*) ========================================================
// =========================================================================================

/** Bits of the flash status register (flash.status.*). */
typedef struct {
    uint32_t busy_mask;                 ///< SR bits set while busy: BSY, CFGBSY, WBNE ...
    uint32_t ready_mask;                ///< SR bits set when done (WB0: CMDDONE)
    uint32_t error_mask;                ///< SR error flags
    uint32_t wrperr_mask;               ///< SR write protection error
    uint32_t progerr_mask;              ///< SR write to a location that is not erased
    uint32_t pgaerr_mask;               ///< SR invalid address or alignment
} FlashStatus;


// =========================================================================================
// === lock data (flash.lock.*) ============================================================
// =========================================================================================

/** How the flash is unlocked. */
typedef enum {
    UNLOCK_NONE,                        ///< the flash has no lock (WB0)
    UNLOCK_KEYR,                        ///< two keys into KEYR, LOCK bit in CR
    UNLOCK_PECR,                        ///< PEKEYR, then PRGKEYR, lock bits in PECR (L0/L1)
} UnlockKind;

/** The flash lock (flash.lock.*). */
typedef struct {
    UnlockKind kind;                    ///< how the flash is unlocked
    uint32_t   key1;                    ///< first key for KEYR (PEKEYR on L0/L1)
    uint32_t   key2;                    ///< second key for KEYR (PEKEYR on L0/L1)
    uint32_t   prgkeyr;                 ///< L0/L1: program memory key register
    uint32_t   prgkey1;                 ///< L0/L1: first key for prgkeyr
    uint32_t   prgkey2;                 ///< L0/L1: second key for prgkeyr
    int8_t     lock_bit;                ///< LOCK in CR (PELOCK on L0/L1), or RM_NO_BIT
    bool       per_bank;                ///< bank 2 has its own KEYR and LOCK
} FlashLock;


// =========================================================================================
// === option lock data (flash.option.*) ===================================================
// =========================================================================================

/** The option byte lock (flash.option.*). */
typedef struct {
    uint32_t cr;                        ///< register with the option lock bit, 0: no option bytes
    uint32_t keyr;                      ///< option key register
    int8_t   lock_bit;                  ///< the option lock bit in cr, or RM_NO_BIT
    bool     write_enable;              ///< the bit enables writing (F0/F1/F3 OPTWRE) instead of locking
} FlashOption;


// =========================================================================================
// === page erase data (flash.erase_page.*) ================================================
// =========================================================================================

/** The flash controller, see struct FlashRm. */
typedef struct FlashRm FlashRm;

/** Where a flash address lies. */
typedef struct {
    int      bank;                      ///< 1 or 2
    uint32_t index;                     ///< page or sector number inside the bank
} Location;

/** Maps a flash address to its bank and page or sector; returns 0 on success. */
typedef int (*MapFn)(stlink_t *sl, uint32_t addr, Location *loc);

/** The page erase procedure: cr_erase_page, l0_l1_erase_page or wb0_erase_page; returns 0 on success. */
typedef int (*EraseImpl)(stlink_t *sl, uint32_t addr, const FlashRm *f);

/** How the page or sector to erase is selected. */
typedef enum {
    SELECT_NONE,                        ///< no select in CR (L0/L1, WB0)
    BY_ADDRESS,                         ///< page address into AR (F0/F1/F3)
    BY_SECTOR,                          ///< sector number into SNB, with SER
    BY_PAGE,                            ///< page number into PNB, with PER
} Select;

/** Page erase (flash.erase_page.*). */
typedef struct {
    EraseImpl impl;                     ///< the procedure, NULL: not implemented yet

    Select    select;                   ///< how the page or sector is selected
    int8_t    enable_bit;               ///< PER or SER, or RM_NO_BIT
    BitField  index;                    ///< SNB or PNB
    int8_t    bank_bit;                 ///< BKER / NSBKER / BKSEL, or RM_NO_BIT
    uint32_t  clear_with_select;        ///< CR bits cleared in the same write
    bool      enable_first;             ///< PER in its own write before the number
    int8_t    start_bit;                ///< STRT or START, or RM_NO_BIT
    uint32_t  command;                  ///< WB0: the erase command code
    uint32_t  clear_after;              ///< CR bits cleared after the erase

    MapFn     map;                      ///< NULL: the procedure needs no map
} FlashErasePage;


// =========================================================================================
// === program and mass erase data (flash.program.*, flash.mass_erase.*) ===================
// =========================================================================================

/** Programming (flash.program.*). */
typedef struct {
    int8_t   pg_bit;                    ///< PG in CR, or RM_NO_BIT
} FlashProgram;

/** Mass erase (flash.mass_erase.*). */
typedef struct {
    uint32_t mask;                      ///< CR bits that start a mass erase (MER, MER1|MER2, BER)
} FlashMassErase;


// =========================================================================================
// === flash (flash.*) =====================================================================
// =========================================================================================

/** The flash controller (flash.* keys). */
struct FlashRm {
    enum stm32_flash_type type;         ///< the flash controller family the code branches on

    FlashBankRegs  bank[2];             ///< bank[1].cr == 0: one register set
    FlashBankRegs  secure;              ///< L5/U3/U5: secure cr, sr, keyr; 0: none
    uint32_t       secure_error_mask;   ///< L5/U3/U5: error flags of the secure sr
    FlashStatus    status;              ///< status register bits
    FlashLock      lock;                ///< flash lock
    FlashOption    option;              ///< option byte lock

    FlashErasePage erase_page;          ///< page erase
    FlashProgram   program;             ///< programming
    FlashMassErase mass_erase;          ///< mass erase
};


// =========================================================================================
// === trace data (trace.*) ================================================================
// =========================================================================================

/** The SWO trace port, see struct TraceRm. */
typedef struct TraceRm TraceRm;

/** The trace port setup: tpiu, h7_swo, h7_swo_swtf; NULL: no SWO. Returns 0 on success. */
typedef int (*TracePortImpl)(stlink_t *sl, const TraceRm *t, uint32_t prescaler);

/** The SWO trace port (trace.* keys). */
struct TraceRm {
    TracePortImpl port_impl;            ///< the procedure, NULL: not implemented yet
    uint32_t      port_base;            ///< TPIU, or SWO on H7; 0: no trace port
    uint32_t      port_funnel;          ///< SWTF on H7, 0: none

    uint32_t      dbgmcu_cr;            ///< DBGMCU_CR of this family
    uint32_t      dbgmcu_set;           ///< bits set to enable trace
    uint32_t      dbgmcu_clear;         ///< bits cleared first (TRACE_MODE)
};


// =========================================================================================
// === the RM ==============================================================================
// =========================================================================================

/** One reference manual: what the library knows about a family of chips. */
typedef struct {
    RmNumber id;                        ///< the RM number
    DeviceRm device;                    ///< memory map
    FlashRm  flash;                     ///< flash controller
    TraceRm  trace;                     ///< SWO trace port
    /* option_bytes: added when mapped */
} Rm;


// =========================================================================================
// === the table (rm.c) =====================================================================
// =========================================================================================

/** A table of RMs. */
typedef struct {
    Rm     *rm;                         ///< loaded RMs, in load order
    size_t  count;                      ///< number of RMs in rm
} RmTable;

/**
 * @brief  The RM with that number.
 * @param  table the table
 * @param  id    the RM number
 * @retval the RM, NULL if it is not in the table
 */
STLINK_API
const Rm *rm_find(const RmTable *table, RmNumber id);

/**
 * @brief  Add a copy of a ready-made RM, built by the program or by the parser.
 * @param  table the table
 * @param  rm    the RM to copy
 * @retval 0 on success, -1 (table unchanged) if rm->id is RM_UNKNOWN or already in the table
 * @note   The table may move: pointers from rm_find() are not valid after this call.
 */
STLINK_API
int rm_table_add(RmTable *table, const Rm *rm);

/**
 * @brief  Free the RMs of a table and empty it.
 * @param  table the table
 */
STLINK_API
void rm_table_free(RmTable *table);

/** @} */

#endif /* RM_RM_H */
