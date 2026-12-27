/**
 * @file compare_numbers.c
 * @brief Compare two numbers: with a tolerance, or with their signs. compare_arrays.c takes the same
 *   comparison for each number of an array.
 */

#include <float.h>
#include <math.h>
#include <stdio.h>
#include "../include/test.h"
#include "check.h"
#include "compare_numbers.h"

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

/** {@inheritdoc} */
int unit_test_internal_is_close(double actual, double expected, double tolerance) {
  // When only the first one is not a number, each comparison below says no.
  if (isnan(expected)) {
    return isnan(actual) ? 1 : 0;
  }
  // The difference of two infinities is not a number, so they are compared first.
  if (actual == expected) {
    return 1;
  }
  double difference = fabs(actual - expected);
  return difference <= tolerance;
}

/**
 * Tell whether two long doubles differ by a tolerance or less, as unit_test_internal_is_close()
 * does.
 *
 * @param long double actual
 *   The number to check.
 * @param long double expected
 *   What it has to be.
 * @param long double tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return int
 *   1 when they do; otherwise 0.
 */
static int is_closel(long double actual, long double expected, long double tolerance) {
  if (isnan(expected)) {
    return isnan(actual) ? 1 : 0;
  }
  if (actual == expected) {
    return 1;
  }
  long double difference = fabsl(actual - expected);
  return difference <= tolerance;
}

/**
 * Compare two numbers, and print the result.
 *
 * @param const char *name
 *   The name of the check.
 * @param const struct comparison *comparison
 *   The two numbers, and the tolerance.
 *
 * @return int
 *   0 when the check passed; otherwise 1.
 */
static int check_comparison(const char *name, const struct comparison *comparison) {
  if (unit_test_internal_is_close(comparison->actual, comparison->expected, comparison->tolerance)) {
    return unit_test_internal_pass(name);
  }
  int precision = comparison->precision;
  printf("[Failed] %s: it is %.*g, and %.*g is expected, within %.*g.\n", name, precision, comparison->actual, precision, comparison->expected, precision, comparison->tolerance);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
int unit_test_value(const char *name, double actual, double expected, double tolerance) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, tolerance) != 0) {
    return 1;
  }
  const struct comparison comparison = {.actual = actual, .expected = expected, .tolerance = tolerance, .precision = DBL_DECIMAL_DIG};
  return check_comparison(name, &comparison);
}

/** {@inheritdoc} */
int unit_test_valuef(const char *name, float actual, float expected, float tolerance) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, tolerance) != 0) {
    return 1;
  }
  // A double holds every float, and rounds their difference less.
  const struct comparison comparison = {.actual = (double)actual, .expected = (double)expected, .tolerance = (double)tolerance, .precision = FLT_DECIMAL_DIG};
  return check_comparison(name, &comparison);
}

/** {@inheritdoc} */
int unit_test_valuel(const char *name, long double actual, long double expected, long double tolerance) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, tolerance) != 0) {
    return 1;
  }
  if (is_closel(actual, expected, tolerance)) {
    return unit_test_internal_pass(name);
  }
  printf("[Failed] %s: it is %.*Lg, and %.*Lg is expected, within %.*Lg.\n", name, LDBL_DECIMAL_DIG, actual, LDBL_DECIMAL_DIG, expected, LDBL_DECIMAL_DIG, tolerance);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
int unit_test_is_same_number(double first, double second) {
  if (isnan(first) || isnan(second)) {
    return isnan(first) && isnan(second);
  }
  // signbit() gives any number but 0 for a minus.
  int is_first_negative = signbit(first) ? 1 : 0;
  int is_second_negative = signbit(second) ? 1 : 0;
  return first == second && is_first_negative == is_second_negative;
}

/** {@inheritdoc} */
int unit_test_is_same_numberf(float first, float second) {
  // A double holds every float, with its sign.
  return unit_test_is_same_number((double)first, (double)second);
}

/** {@inheritdoc} */
int unit_test_is_same_numberl(long double first, long double second) {
  if (isnan(first) || isnan(second)) {
    return isnan(first) && isnan(second);
  }
  int is_first_negative = signbit(first) ? 1 : 0;
  int is_second_negative = signbit(second) ? 1 : 0;
  return first == second && is_first_negative == is_second_negative;
}
