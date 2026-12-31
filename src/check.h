/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file check.h
 * @brief What every check of the library shares: its refusals, and the end of its line.
 */

#ifndef CHECK_H
#define CHECK_H

#include <stddef.h>

/**
 * Write out the lines that are printed. When the output goes through a pipe, they would
 * wait in a buffer, and a crash would take them along.
 */
void unit_test_internal_write_out(void);

/**
 * Print the line of a check that passed, and write it out.
 *
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   Always 0, the result of such a check.
 */
size_t unit_test_internal_pass(const char *name);

/**
 * Count the line of a check that failed, and write it out. The caller has printed it.
 *
 * @return size_t
 *   Always 1, the result of such a check.
 */
size_t unit_test_internal_fail(void);

/**
 * Tell how many failures the checks of all threads have printed since the program began.
 * unit_test_run_groups() asks before and after a group, and so finds a failure that the group
 * doesn't give back.
 *
 * @return size_t
 *   The number of these lines.
 */
size_t unit_test_internal_count_failures(void);

/**
 * Take printed failures back, as if their checks had never run. Only the library's own tests call
 * it: they make checks fail on purpose, compare the lines, and give no failure to their group.
 *
 * @param size_t count
 *   How many failures go: at most as many as were printed.
 */
void unit_test_internal_take_back_failures(size_t count);

/**
 * Print a failure when a check has no name.
 *
 * @param const char *name
 *   The name of the check, or NULL.
 *
 * @return size_t
 *   0 when there is a name; otherwise 1.
 */
size_t unit_test_internal_refuse_name(const char *name);

#endif // CHECK_H
