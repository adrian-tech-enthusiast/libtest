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
 * @file compare_results.c
 * @brief Compare what a call has given: a yes or a no, a whole number, or no pointer.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "../include/test.h"
#include "check.h"

/** {@inheritdoc} */
size_t unit_test_bool(const char *name, bool actual, bool expected) {
  if (unit_test_internal_refuse_name(name) != 0) {
    return 1;
  }
  if (actual != expected) {
    const char *actual_text = actual ? "true" : "false";
    const char *expected_text = expected ? "true" : "false";
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: it is %s, and %s is expected.\n", start->case_name, start->case_end, name, actual_text, expected_text);
    return unit_test_internal_fail();
  }
  return unit_test_internal_pass(name);
}

/** {@inheritdoc} */
size_t unit_test_int(const char *name, int actual, int expected) {
  if (unit_test_internal_refuse_name(name) != 0) {
    return 1;
  }
  if (actual != expected) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: it is %d, and %d is expected.\n", start->case_name, start->case_end, name, actual, expected);
    return unit_test_internal_fail();
  }
  return unit_test_internal_pass(name);
}

/** {@inheritdoc} */
size_t unit_test_size(const char *name, size_t actual, size_t expected) {
  if (unit_test_internal_refuse_name(name) != 0) {
    return 1;
  }
  if (actual != expected) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: it is %zu, and %zu is expected.\n", start->case_name, start->case_end, name, actual, expected);
    return unit_test_internal_fail();
  }
  return unit_test_internal_pass(name);
}

/** {@inheritdoc} */
size_t unit_test_null(const char *name, const void *pointer) {
  if (unit_test_internal_refuse_name(name) != 0) {
    return 1;
  }
  if (pointer != NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the pointer isn't NULL.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  return unit_test_internal_pass(name);
}
