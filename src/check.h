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

#include <stdbool.h>
#include <stddef.h>

/**
 * What stands between "[Failed] " or "[Passed] " and the name of a check: the name of the open case
 * and what follows it, or two empty texts. Each line of a check is printed by one call of printf(),
 * so that the lines of several threads stay whole.
 */
struct unit_test_line_start {

  /**
   * The name of the case; an empty text without one.
   *
   * @var const char *case_name.
   */
  const char *case_name;

  /**
   * What follows it: ": ", with the number of the case before it when it has one.
   *
   * @var const char *case_end.
   */
  const char *case_end;
};

/**
 * Give what a line of a check starts with.
 *
 * @return const struct unit_test_line_start*
 *   The two texts. They change when a case begins or ends.
 */
const struct unit_test_line_start* unit_test_internal_start_line(void);

/**
 * Print the line of a failure that has nothing to fill in, and count it.
 *
 * @param const char *text
 *   What is wrong, without the full stop, such as "unit_test_report(): the check has no name".
 *
 * @return size_t
 *   1, for the caller to give back.
 */
size_t unit_test_internal_fail_with(const char *text);

/**
 * Print the line of a failed check whose text has nothing to fill in, and count it.
 *
 * @param const char *name
 *   The name of the check.
 * @param const char *text
 *   What is wrong, without the full stop, such as "the path is missing".
 *
 * @return size_t
 *   1, for the caller to give back.
 */
size_t unit_test_internal_fail_named(const char *name, const char *text);

/**
 * Print a failure in the place of a passed check, when the open case has no name.
 *
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   1 when it printed the failure; 0 when the check may pass.
 */
size_t unit_test_internal_refuse_case(const char *name);

/**
 * Tell whether a case is open.
 *
 * @return bool
 *   true when one is; otherwise false.
 */
bool unit_test_internal_is_case_open(void);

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
 * Count the line of a failure, and write it out. The caller has printed it, and gives no number
 * of failures back.
 */
void unit_test_internal_add_failure(void);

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
