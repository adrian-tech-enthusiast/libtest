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
 * @return int
 *   Always 0, the result of such a check.
 */
int unit_test_internal_pass(const char *name);

/**
 * Write out the line of a check that failed. The caller has printed it.
 *
 * @return int
 *   Always 1, the result of such a check.
 */
int unit_test_internal_fail(void);

/**
 * Print a failure when a check has no name.
 *
 * @param const char *name
 *   The name of the check, or NULL.
 *
 * @return int
 *   0 when there is a name; otherwise 1.
 */
int unit_test_internal_refuse_name(const char *name);

/**
 * Tell whether a tolerance can decide anything. With an infinite one, every number would be close.
 *
 * @param long double tolerance
 *   The tolerance.
 *
 * @return int
 *   1 when it is a finite number from 0 up; otherwise 0.
 */
int unit_test_internal_is_tolerance(long double tolerance);

/**
 * Print a failure when a tolerance can't decide anything.
 *
 * @param const char *name
 *   The name of the check.
 * @param long double tolerance
 *   Its tolerance.
 *
 * @return int
 *   0 when it is a finite number from 0 up; otherwise 1.
 */
int unit_test_internal_refuse_tolerance(const char *name, long double tolerance);

#endif // CHECK_H
