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
 * @file check.c
 * @brief The line of a check: of a result that a test has found itself, and of every other check of
 *   the library.
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include "../include/test.h"
#include "check.h"

/**
 * How many failures the checks have printed. Several threads may make checks at the same time.
 */
static atomic_size_t printed_failure_count = 0;

/**
 * The size of what follows the name of a case: a space, the digits of the largest number, ": "
 * and the end of the text.
 */
#define CASE_END_SIZE 24

/**
 * What stands in the place of a name that is NULL.
 */
#define CASE_WITHOUT_NAME "a case without a name"

/**
 * What follows the name of the open case. Only the thread that begins and ends the cases writes
 * it, while no other thread runs.
 */
static char case_end[CASE_END_SIZE] = "";

/**
 * What each line of a check starts with.
 */
static struct unit_test_line_start line_start = {.case_name = "", .case_end = case_end};

/**
 * Whether a case is open.
 */
static bool is_case_open = false;

/**
 * Whether the open case has a name.
 */
static bool has_case_name = false;

/** {@inheritdoc} */
void unit_test_internal_write_out(void) {
  // A failure changes no result: the check is decided, and a line about it would be lost too.
  (void)fflush(stdout);
}

/** {@inheritdoc} */
const struct unit_test_line_start* unit_test_internal_start_line(void) {
  return &line_start;
}

/** {@inheritdoc} */
size_t unit_test_internal_refuse_case(const char *name) {
  if (!is_case_open || has_case_name) {
    return 0;
  }
  return unit_test_internal_fail_named(name, "the case has no name");
}

/** {@inheritdoc} */
size_t unit_test_internal_pass(const char *name) {
  if (unit_test_internal_refuse_case(name) != 0) {
    return 1;
  }
  printf("[Passed] %s%s%s.\n", line_start.case_name, line_start.case_end, name);
  unit_test_internal_write_out();
  return 0;
}

/**
 * Begin a case.
 *
 * @param const char *name
 *   Its name, or NULL.
 */
static void begin_case(const char *name) {
  is_case_open = true;
  has_case_name = (name != NULL);
  line_start.case_name = has_case_name ? name : CASE_WITHOUT_NAME;
}

/** {@inheritdoc} */
void unit_test_begin_case(const char *name) {
  begin_case(name);
  (void)snprintf(case_end, sizeof(case_end), ": "); // It has room for more.
}

/** {@inheritdoc} */
void unit_test_begin_numbered_case(const char *name, size_t number) {
  begin_case(name);
  (void)snprintf(case_end, sizeof(case_end), " %zu: ", number); // It has room for the largest number.
}

/** {@inheritdoc} */
bool unit_test_internal_end_open_case(void) {
  bool was_open = is_case_open;
  is_case_open = false;
  line_start.case_name = "";
  case_end[0] = '\0';
  return was_open;
}

/** {@inheritdoc} */
void unit_test_end_case(void) {
  // Without a case there is nothing to end, and that is no mistake.
  (void)unit_test_internal_end_open_case();
}

/** {@inheritdoc} */
size_t unit_test_internal_fail(void) {
  atomic_fetch_add(&printed_failure_count, 1);
  unit_test_internal_write_out();
  return 1;
}

/** {@inheritdoc} */
size_t unit_test_internal_fail_with(const char *text) {
  printf("[Failed] %s%s%s.\n", line_start.case_name, line_start.case_end, text);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
size_t unit_test_internal_fail_named(const char *name, const char *text) {
  printf("[Failed] %s%s%s: %s.\n", line_start.case_name, line_start.case_end, name, text);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
size_t unit_test_internal_count_failures(void) {
  return atomic_load(&printed_failure_count);
}

/** {@inheritdoc} */
void unit_test_internal_take_back_failures(size_t count) {
  atomic_fetch_sub(&printed_failure_count, count);
}

/** {@inheritdoc} */
size_t unit_test_internal_refuse_name(const char *name) {
  if (name == NULL) {
    return unit_test_internal_fail_with("a check has no name");
  }
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_report(const char *subject, const char *name, bool has_passed) {
  if (subject == NULL || name == NULL) {
    return unit_test_internal_fail_with("unit_test_report(): the check has no subject or no name");
  }
  if (!has_passed) {
    printf("[Failed] %s%s%s: %s.\n", line_start.case_name, line_start.case_end, subject, name);
    return unit_test_internal_fail();
  }
  if (unit_test_internal_refuse_case(name) != 0) {
    return 1;
  }
  printf("[Passed] %s%s%s: %s.\n", line_start.case_name, line_start.case_end, subject, name);
  unit_test_internal_write_out();
  return 0;
}
