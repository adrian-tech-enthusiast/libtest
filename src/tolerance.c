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
 * @file tolerance.c
 * @brief How far a number may be from the one that is expected: a distance, a part of the expected
 *   number, or both.
 */

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "../include/test.h"
#include "check.h"
#include "tolerance.h"

/** {@inheritdoc} */
struct unit_test_tolerance unit_test_within(double distance) {
  return (struct unit_test_tolerance){.distance = distance};
}

/** {@inheritdoc} */
struct unit_test_tolerance unit_test_within_part(double part) {
  return (struct unit_test_tolerance){.part = part};
}

/**
 * Tell whether a number can say how large a difference may be.
 *
 * @param double number
 *   The distance or the part of a tolerance.
 *
 * @return bool
 *   true when it is a finite number from 0 up.
 */
static bool is_usable(double number) {
  return isfinite(number) && number >= 0;
}

/** {@inheritdoc} */
size_t unit_test_internal_refuse_tolerance(const char *name, const struct unit_test_tolerance *tolerance) {
  bool is_distance_usable = is_usable(tolerance->distance);
  if (is_distance_usable && is_usable(tolerance->part)) {
    return 0;
  }
  double wrong_number = is_distance_usable ? tolerance->part : tolerance->distance;
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: the tolerance has to be a finite number from 0 up, not %g.\n", start->case_name, start->case_end, name, wrong_number);
  return unit_test_internal_fail();
}

/**
 * Give the largest difference that passes.
 *
 * @param const struct unit_test_tolerance *tolerance
 *   The tolerance.
 * @param long double expected
 *   The expected number.
 *
 * @return long double
 *   The distance, and the part of the expected number when that one is finite.
 */
static long double find_largest_difference(const struct unit_test_tolerance *tolerance, long double expected) {
  long double distance = (long double)tolerance->distance;

  // An infinity minus itself is not a number. isfinite() takes one for a number under Valgrind,
  // where the largest long double is an infinity too.
  long double nothing = expected - expected;
  return (nothing == 0.0L) ? distance + (fabsl(expected) * (long double)tolerance->part) : distance;
}

/** {@inheritdoc} */
bool unit_test_internal_is_allowed(const struct unit_test_tolerance *tolerance, long double difference, long double expected) {
  if (!is_usable(tolerance->distance) || !is_usable(tolerance->part)) {
    return false;
  }

  // The largest difference can be an infinity, when it is too large for its type. An infinite
  // number isn't close to a finite one then, either.
  bool is_finite = (difference - difference == 0);
  return is_finite && difference <= find_largest_difference(tolerance, expected);
}

/** {@inheritdoc} */
void unit_test_internal_show_tolerance(char shown[UNIT_TEST_TOLERANCE_SIZE], const struct unit_test_tolerance *tolerance, long double expected, int precision) {
  if (tolerance->distance == 0 && tolerance->part == 0) {
    shown[0] = '\0';
    return;
  }
  long double largest_difference = find_largest_difference(tolerance, expected);

  // gcc has to see that the digits have an end: it refuses the call below otherwise.
  int shown_precision = (precision < LDBL_DECIMAL_DIG) ? precision : LDBL_DECIMAL_DIG;

  // UNIT_TEST_TOLERANCE_SIZE has room for the digits of a long double, which has the most.
  (void)snprintf(shown, UNIT_TEST_TOLERANCE_SIZE, ", within %.*Lg", shown_precision, largest_difference);
}
