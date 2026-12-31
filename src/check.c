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

/** {@inheritdoc} */
void unit_test_internal_write_out(void) {
  // A failure changes no result: the check is decided, and a line about it would be lost too.
  (void)fflush(stdout);
}

/** {@inheritdoc} */
size_t unit_test_internal_pass(const char *name) {
  printf("[Passed] %s.\n", name);
  unit_test_internal_write_out();
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_internal_fail(void) {
  atomic_fetch_add(&printed_failure_count, 1);
  unit_test_internal_write_out();
  return 1;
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
    printf("[Failed] a check has no name.\n");
    return unit_test_internal_fail();
  }
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_report(const char *subject, const char *name, bool has_passed) {
  if (subject == NULL || name == NULL) {
    printf("[Failed] unit_test_report(): the check has no subject or no name.\n");
    return unit_test_internal_fail();
  }
  if (!has_passed) {
    printf("[Failed] %s: %s.\n", subject, name);
    return unit_test_internal_fail();
  }
  printf("[Passed] %s: %s.\n", subject, name);
  unit_test_internal_write_out();
  return 0;
}
