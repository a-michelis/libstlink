/**
  ******************************************************************************
  * @file             compat.c
  * @brief            Tests of the source compatibility with v1.9.0
  * @copyright        Copyright (c) 2026 stlink-org. All rights reserved.
  * @date             2026-12-21
  * SPDX-License-Identifier: BSD-3-Clause
  *
  * This file is licensed under the BSD 3-Clause License.
  * See the LICENSE file in the project root for full license information.
  ******************************************************************************
  */

/*
 * Register macros installed with v1.9.0 and renamed or removed since are kept
 * as deprecated names. This test uses all of them and compares them with their
 * v1.9.0 values, without any hardware. (The chip description files of v1.9.0
 * are no longer read: the RM and chip files replaced them.)
 */


/* === Private Includes === */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <stlink.h>
#include <chipid.h>
#include <logging.h>
#include <stm32.h>
#include <stm32_flash.h>
#include <stm32_register.h>

#include "test_util.h"


/* === Private Defines === */

// name, value and expected value of a macro
#define MACRO(name, expected) { #name, (uint64_t) (name), (expected) }


/* === Private Structures === */

struct macro_value {
    const char *name;
    uint64_t value;
    uint64_t expected;
};



/* === Variables === */

/* The deprecated macros of v1.9.0 with their v1.9.0 values, except where the
 * v1.9.0 value was wrong and the macro follows the corrected successor. */
static const struct macro_value macros[] = {
    // stm32.h
    MACRO(STM32H7_DBGMCU_APB1HFZ, 0x5c001054),
    MACRO(STM32H7_DBGMCU_APB1HFZ_IWDG_STOP, 18),

    // stm32_register.h
    MACRO(STM32_REG_DBGMCU_CR_L5_U5, 0xe0044004),
    MACRO(STM32_REG_DBGMCU_CR_TRACE_IOEN_L5_U5, 0x10),
    MACRO(STM32_REG_DBGMCU_CR_TRACE_CLKEN_L5_U5, 0x20),

    // stm32_flash.h
    MACRO(STM32_FLASH_Gx_SR_ERROR_MASK, 0x83fa),  // v1.9.0: 0x3fa, without OPTVERR
    MACRO(STM32_FLASH_Lx_REGS_ADDR, 0x40023c00),
    MACRO(STM32_FLASH_Lx_ACR, 0x40023c00),
    MACRO(STM32_FLASH_Lx_PECR, 0x40023c04),
    MACRO(STM32_FLASH_Lx_PDKEYR, 0x40023c08),
    MACRO(STM32_FLASH_Lx_PEKEYR, 0x40023c0c),
    MACRO(STM32_FLASH_Lx_PRGKEYR, 0x40023c10),
    MACRO(STM32_FLASH_Lx_OPTKEYR, 0x40023c14),
    MACRO(STM32_FLASH_Lx_SR, 0x40023c18),
    MACRO(STM32_FLASH_Lx_OBR, 0x40023c1c),
    MACRO(STM32_FLASH_Lx_WRPR, 0x40023c20),
    MACRO(STM32_FLASH_L5_REGS_ADDR, 0x40022000),
    MACRO(STM32_FLASH_L5_ACR, 0x40022000),
    MACRO(STM32_FLASH_L5_NSKEYR, 0x40022008),
    MACRO(STM32_FLASH_L5_OPTKEYR, 0x40022010),
    MACRO(STM32_FLASH_L5_NSSR, 0x40022020),
    MACRO(STM32_FLASH_L5_NSCR, 0x40022028),
    MACRO(STM32_FLASH_L5_ECCR, 0x40022030),
    MACRO(STM32_FLASH_L5_OPTR, 0x40022040),
    MACRO(STM32_FLASH_L5_NSCR_NSPG, 0),
    MACRO(STM32_FLASH_L5_NSCR_NSPER, 1),
    MACRO(STM32_FLASH_L5_NSCR_NSMER1, 2),
    MACRO(STM32_FLASH_L5_NSCR_NSPNB, 3),
    MACRO(STM32_FLASH_L5_NSCR_NSBKER, 11),
    MACRO(STM32_FLASH_L5_NSCR_NSMER2, 15),
    MACRO(STM32_FLASH_L5_NSCR_NSSTRT, 16),
    MACRO(STM32_FLASH_L5_NSCR_NSOPTSTRT, 17),
    MACRO(STM32_FLASH_L5_NSCR_NSEOPIE, 24),
    MACRO(STM32_FLASH_L5_NSCR_NSERRIE, 25),
    MACRO(STM32_FLASH_L5_NSCR_OBL_LAUNCH, 27),
    MACRO(STM32_FLASH_L5_NSCR_OPTLOCK, 30),
    MACRO(STM32_FLASH_L5_NSCR_NSLOCK, 31),
    MACRO(STM32_FLASH_L5_NSSR_NSEOP, 0),
    MACRO(STM32_FLASH_L5_NSSR_NSOPERR, 1),
    MACRO(STM32_FLASH_L5_NSSR_NSPROGERR, 3),
    MACRO(STM32_FLASH_L5_NSSR_NSWRPERR, 4),
    MACRO(STM32_FLASH_L5_NSSR_NSPGAERR, 5),
    MACRO(STM32_FLASH_L5_NSSR_NSSIZERR, 6),
    MACRO(STM32_FLASH_L5_NSSR_NSPGSERR, 7),
    MACRO(STM32_FLASH_L5_NSSR_OPTWERR, 13),       // v1.9.0: 12, OPTWERR is bit 13
    MACRO(STM32_FLASH_L5_NSSR_BSY, 16),
    MACRO(STM32_FLASH_L5_NSSR_ERROR_MASK, 0x20fa),
};

/* === Functions === */

/**
 * @brief  Compare the deprecated macros with their expected values.
 *         Private Helper Function
 * @retval None
 */
static void check_macros(void) {
    for(size_t i = 0; i < sizeof(macros) / sizeof(macros[0]); i++) {
        if(macros[i].value != macros[i].expected) {
            fprintf(stderr, "FAILED: %s is 0x%llx, expected 0x%llx\n", macros[i].name,
                    (unsigned long long)macros[i].value, (unsigned long long)macros[i].expected);
            failures++;
        }
    }

    // the aliases follow their successors
    CHECK(STM32H7_DBGMCU_APB1HFZ == STM32H7_DBGMCU_APB4FZ1);
    CHECK(STM32_REG_DBGMCU_CR_L5_U5 == STM32_REG_DBGMCU_CR_L5_U3_U5);
    CHECK(STM32_FLASH_Lx_REGS_ADDR == STM32_FLASH_L1_REGS_ADDR);
    CHECK(STM32_FLASH_L5_NSSR_OPTWERR == STM32_FLASH_L5_U3_U5_NSSR_OPTWERR);
    CHECK((STM32_FLASH_Gx_SR_ERROR_MASK & ~STM32_FLASH_G0_SR_ERROR_MASK) == 0);
    CHECK((STM32_FLASH_Gx_SR_ERROR_MASK & ~STM32_FLASH_G4_SR_ERROR_MASK) == 0);
    CHECK(STM32_FLASH_TYPE_L5_U5 == STM32_FLASH_TYPE_L5);
}

/**
 * @brief  Run all checks.
 * @retval 0 if all checks passed, 1 otherwise
 */
int32_t main(void) {
    check_macros();

    return (test_result("test-compat", stdout));
}
