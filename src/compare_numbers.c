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
 * @file compare_numbers.c
 * @brief Compare two numbers, with a tolerance or with their signs. compare_arrays.c takes the same
 *   comparisons for each number of an array.
 */

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "../include/test_float.h"
#include "../include/test_long_double.h"
#include "check.h"
#include "tolerance.h"

/**
 * A comparison of two numbers, as a failure shows it.
 */
struct comparison {

  /**
   * The number to check.
   *
   * @var double actual.
   */
  double actual;

  /**
   * What it has to be.
   *
   * @var double expected.
   */
  double expected;

  /**
   * The largest difference that passes.
   *
   * @var struct unit_test_tolerance tolerance.
   */
  struct unit_test_tolerance tolerance;

  /**
   * The digits that tell any two numbers of their type apart.
   *
   * @var int precision.
   */
  int precision;
};

/**
 * Compare two numbers, and print the result.
 *
 * @param const char *name
 *   The name of the check.
 * @param const struct comparison *comparison
 *   The two numbers, and the tolerance.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
static size_t check_comparison(const char *name, const struct comparison *comparison) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, &comparison->tolerance) != 0) {
    return 1;
  }
  if (unit_test_is_close(comparison->tolerance, comparison->actual, comparison->expected)) {
    return unit_test_internal_pass(name);
  }
  int precision = comparison->precision;
  char shown_tolerance[UNIT_TEST_TOLERANCE_SIZE];
  unit_test_internal_show_tolerance(shown_tolerance, &comparison->tolerance, (long double)comparison->expected, precision);
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: it is %.*g, and %.*g is expected%s.\n", start->case_name, start->case_end, name, precision, comparison->actual, precision, comparison->expected, shown_tolerance);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
size_t unit_test_value(const char *name, double actual, double expected) {
  struct unit_test_tolerance no_difference = unit_test_within(0);
  return unit_test_close_value(name, no_difference, actual, expected);
}

/** {@inheritdoc} */
size_t unit_test_close_value(const char *name, struct unit_test_tolerance tolerance, double actual, double expected) {
  const struct comparison comparison = {.actual = actual, .expected = expected, .tolerance = tolerance, .precision = DBL_DECIMAL_DIG};
  return check_comparison(name, &comparison);
}

/** {@inheritdoc} */
size_t unit_test_valuef(const char *name, float actual, float expected) {
  struct unit_test_tolerance no_difference = unit_test_within(0);
  return unit_test_close_valuef(name, no_difference, actual, expected);
}

/** {@inheritdoc} */
size_t unit_test_close_valuef(const char *name, struct unit_test_tolerance tolerance, float actual, float expected) {
  // A double holds every float, and rounds their difference less.
  const struct comparison comparison = {.actual = (double)actual, .expected = (double)expected, .tolerance = tolerance, .precision = FLT_DECIMAL_DIG};
  return check_comparison(name, &comparison);
}

/** {@inheritdoc} */
size_t unit_test_valuel(const char *name, long double actual, long double expected) {
  struct unit_test_tolerance no_difference = unit_test_within(0);
  return unit_test_close_valuel(name, no_difference, actual, expected);
}

/** {@inheritdoc} */
size_t unit_test_close_valuel(const char *name, struct unit_test_tolerance tolerance, long double actual, long double expected) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, &tolerance) != 0) {
    return 1;
  }
  if (unit_test_is_closel(tolerance, actual, expected)) {
    return unit_test_internal_pass(name);
  }
  char shown_tolerance[UNIT_TEST_TOLERANCE_SIZE];
  unit_test_internal_show_tolerance(shown_tolerance, &tolerance, expected, LDBL_DECIMAL_DIG);
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: it is %.*Lg, and %.*Lg is expected%s.\n", start->case_name, start->case_end, name, LDBL_DECIMAL_DIG, actual, LDBL_DECIMAL_DIG, expected, shown_tolerance);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
bool unit_test_is_same_number(double first, double second) {
  if (isnan(first) || isnan(second)) {
    return isnan(first) && isnan(second);
  }

  bool is_first_negative = signbit(first);
  bool is_second_negative = signbit(second);
  return first == second && is_first_negative == is_second_negative;
}

/** {@inheritdoc} */
bool unit_test_is_same_numberf(float first, float second) {
  // A double holds every float, with its sign.
  return unit_test_is_same_number((double)first, (double)second);
}

/** {@inheritdoc} */
bool unit_test_is_same_numberl(long double first, long double second) {
  if (isnan(first) || isnan(second)) {
    return isnan(first) && isnan(second);
  }
  bool is_first_negative = signbit(first);
  bool is_second_negative = signbit(second);
  return first == second && is_first_negative == is_second_negative;
}

/** {@inheritdoc} */
bool unit_test_is_close(struct unit_test_tolerance tolerance, double actual, double expected) {
  // When only the first one is not a number, their difference isn't one either.
  bool are_both_nan = isnan(actual) && isnan(expected);

  // The difference of two infinities is not a number.
  bool is_same = are_both_nan || actual == expected;
  double difference = is_same ? 0 : fabs(actual - expected);
  return unit_test_internal_is_allowed(&tolerance, (long double)difference, (long double)expected);
}

/** {@inheritdoc} */
bool unit_test_is_closel(struct unit_test_tolerance tolerance, long double actual, long double expected) {
  bool are_both_nan = isnan(actual) && isnan(expected);
  bool is_same = are_both_nan || actual == expected;
  long double difference = is_same ? 0 : fabsl(actual - expected);
  return unit_test_internal_is_allowed(&tolerance, difference, expected);
}

/** {@inheritdoc} */
double unit_test_long_double_epsilon(void) {
  // The number comes from a text: gcc would work the sum out itself, with all digits.
  long double one = strtold("1", NULL);
  double distance = DBL_EPSILON;

  // Half of the right distance is rounded away.
  while (one + ((long double)distance / 2.0L) > one) {
    distance /= 2.0;
  }
  return distance;
}
