/**
  ******************************************************************************
  * @file             rm_parser.h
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
 * Turns .rm files into Rm structs. The keys and how each is read are
 * private to rm_parser.c.
 */

#ifndef RM_PARSER_H
#define RM_PARSER_H

#include "rm.h"

/* Read every *.rm file in dir (its number comes from its rm line), resolve
 * inheritance and load them.
 *   inherit NNNN              every section from RM NNNN
 *   <section> inherit NNNN    that section (e.g. "flash.lock inherit 0433")
 *   <key> inherit NNNN        that one key
 * A key written in the file always wins; otherwise the nearest section
 * above it that inherits decides. The order of the lines does not matter.
 * 0 on success; on error a message with file and line goes to stderr. */
STLINK_LOCAL
int rm_load_dir(const char *dir, RmTable *table);

/* Load one more file into a loaded table. Its inherit lines may only name
 * RMs already in the table. Nothing is added if the file cannot be read, has
 * no rm line, has an rm number already in the table, or inherits from an RM
 * that is not in it. The table may move: pointers from rm_find() are not
 * valid after this call. 0 on success. */
STLINK_LOCAL
int rm_load_file(RmTable *table, const char *path);

/* Set one key ("flash.lock.kind", "-" for not applicable) in rm. Used for the
 * rm.* overrides of a chip file; where is "file:line". */
STLINK_LOCAL
int rm_apply(Rm *rm, const char *key, const char *value, const char *where);

#endif /* RM_PARSER_H */
