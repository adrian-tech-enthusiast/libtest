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

#include <stdbool.h>
#include <stdio.h>
#include "../include/test.h"
#include "check.h"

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
  unit_test_internal_write_out();
  return 1;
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
bool unit_test_internal_is_tolerance(long double tolerance) {
  // Only a finite number less itself is 0. isfinite() would take an infinity for a finite
  // number under Valgrind, which has no long double of its own.
  bool is_finite = (tolerance - tolerance == 0);
  return is_finite && tolerance >= 0;
}

/** {@inheritdoc} */
size_t unit_test_internal_refuse_tolerance(const char *name, long double tolerance) {
  if (!unit_test_internal_is_tolerance(tolerance)) {
    // Valgrind would show an infinite long double as the largest one.
    printf("[Failed] %s: the tolerance has to be a finite number from 0 up, not %g.\n", name, (double)tolerance);
    return unit_test_internal_fail();
  }
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_report(const char *subject, bool has_passed, const char *name) {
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
