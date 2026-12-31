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
 * @file planned_numbers.c
 * @brief Planned numbers in the place of a random generator.
 */

#include <math.h>
#include <stddef.h>
#include "../include/test_numbers.h"

/** {@inheritdoc} */
double unit_test_next_number(void *context) {
  struct unit_test_planned_numbers *plan = context;
  if (plan == NULL) {
    return NAN;
  }
  size_t index = plan->given_count;

  // Also without numbers: otherwise a test would take a function that asks for one that doesn't.
  plan->given_count++;
  if (plan->numbers == NULL || plan->count == 0) {
    return NAN;
  }
  return plan->numbers[index % plan->count];
}
