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
 * @brief Compare two numbers, with a tolerance or with their signs, and find the right tolerance.
 *   compare_arrays.c takes the same comparisons for each number of an array.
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
   * @var double tolerance.
   */
  double tolerance;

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
  if (unit_test_is_close(comparison->actual, comparison->expected, comparison->tolerance)) {
    return unit_test_internal_pass(name);
  }
  int precision = comparison->precision;
  printf("[Failed] %s: it is %.*g, and %.*g is expected, within %.*g.\n", name, precision, comparison->actual, precision, comparison->expected, precision, comparison->tolerance);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
size_t unit_test_value(const char *name, double actual, double expected, double tolerance) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, tolerance) != 0) {
    return 1;
  }
  const struct comparison comparison = {.actual = actual, .expected = expected, .tolerance = tolerance, .precision = DBL_DECIMAL_DIG};
  return check_comparison(name, &comparison);
}

/** {@inheritdoc} */
size_t unit_test_valuef(const char *name, float actual, float expected, float tolerance) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, tolerance) != 0) {
    return 1;
  }

  // A double holds every float, and rounds their difference less.
  const struct comparison comparison = {.actual = (double)actual, .expected = (double)expected, .tolerance = (double)tolerance, .precision = FLT_DECIMAL_DIG};
  return check_comparison(name, &comparison);
}

/** {@inheritdoc} */
size_t unit_test_valuel(const char *name, long double actual, long double expected, long double tolerance) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, tolerance) != 0) {
    return 1;
  }
  if (unit_test_is_closel(actual, expected, tolerance)) {
    return unit_test_internal_pass(name);
  }
  printf("[Failed] %s: it is %.*Lg, and %.*Lg is expected, within %.*Lg.\n", name, LDBL_DECIMAL_DIG, actual, LDBL_DECIMAL_DIG, expected, LDBL_DECIMAL_DIG, tolerance);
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
bool unit_test_is_close(double actual, double expected, double tolerance) {
  if (!unit_test_internal_is_tolerance(tolerance)) {
    return false;
  }

  // When only the first one is not a number, each comparison below says no.
  if (isnan(expected)) {
    return isnan(actual);
  }

  // The difference of two infinities is not a number, so they are compared first.
  if (actual == expected) {
    return true;
  }
  double difference = fabs(actual - expected);
  return difference <= tolerance;
}

/** {@inheritdoc} */
bool unit_test_is_closel(long double actual, long double expected, long double tolerance) {
  if (!unit_test_internal_is_tolerance(tolerance)) {
    return false;
  }
  if (isnan(expected)) {
    return isnan(actual);
  }
  if (actual == expected) {
    return true;
  }
  long double difference = fabsl(actual - expected);
  return difference <= tolerance;
}

/** {@inheritdoc} */
long double unit_test_tolerance(long double expected, double part) {
  // An infinity minus itself is not a number. isfinite() takes one for a number under Valgrind,
  // where the largest long double is an infinity too.
  long double nothing = expected - expected;
  return (nothing == 0.0L) ? fabsl(expected) * (long double)part : 0.0L;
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
