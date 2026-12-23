#include <float.h>
#include <math.h>
#include <stdio.h>
#include "../include/test.h"
#include "value.h"

/** {@inheritdoc} */
int unit_test_is_close(double actual, double expected, double tolerance) {
  // When only the first one is not a number, each comparison below says no.
  if (isnan(expected) != 0) {
    return isnan(actual) != 0;
  }
  // The difference of two infinities is not a number, so they are compared first.
  if (actual == expected) {
    return 1;
  }
  double difference = fabs(actual - expected);
  return difference <= tolerance;
}

/**
 * Tell whether two long doubles differ by a tolerance or less.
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
  if (isnan(expected) != 0) {
    return isnan(actual) != 0;
  }
  if (actual == expected) {
    return 1;
  }
  long double difference = fabsl(actual - expected);
  return difference <= tolerance;
}

/** {@inheritdoc} */
int unit_test_refuse(const char *name, double tolerance) {
  if (name == NULL) {
    printf("[Failed] a check has no name.\n");
    return 1;
  }
  if ((isfinite(tolerance) == 0) || (tolerance < 0)) {
    printf("[Failed] %s: the tolerance has to be a finite number from 0 up, not %g.\n", name, tolerance);
    return 1;
  }
  return 0;
}

/**
 * Print the result of comparing one double, or one float.
 *
 * @param const char *name
 *   The name of the check.
 * @param int has_passed
 *   1 when it passed; otherwise 0.
 * @param double actual
 *   The number that was checked.
 * @param double expected
 *   What it had to be.
 * @param double tolerance
 *   The largest difference that passes.
 * @param int precision
 *   The digits that tell any two numbers of their type apart.
 *
 * @return int
 *   0 when it passed; otherwise 1.
 */
static int report_value(const char *name, int has_passed, double actual, double expected, double tolerance, int precision) {
  if (has_passed != 0) {
    printf("[Passed] %s.\n", name);
    return 0;
  }
  printf("[Failed] %s: it is %.*g, and %.*g is expected, within %.*g.\n", name, precision, actual, precision, expected, precision, tolerance);
  return 1;
}

/** {@inheritdoc} */
int unit_test_value(const char *name, double actual, double expected, double tolerance) {
  if (unit_test_refuse(name, tolerance) != 0) {
    return 1;
  }
  int is_close = unit_test_is_close(actual, expected, tolerance);
  return report_value(name, is_close, actual, expected, tolerance, DBL_DECIMAL_DIG);
}

/** {@inheritdoc} */
int unit_test_valuef(const char *name, float actual, float expected, float tolerance) {
  if (unit_test_refuse(name, (double)tolerance) != 0) {
    return 1;
  }
  // A double holds every float, and rounds their difference less.
  int is_close = unit_test_is_close((double)actual, (double)expected, (double)tolerance);
  return report_value(name, is_close, (double)actual, (double)expected, (double)tolerance, FLT_DECIMAL_DIG);
}

/** {@inheritdoc} */
int unit_test_valuel(const char *name, long double actual, long double expected, long double tolerance) {
  if (unit_test_refuse(name, 0) != 0) {
    return 1;
  }
  if ((isfinite(tolerance) == 0) || (tolerance < 0)) {
    printf("[Failed] %s: the tolerance has to be a finite number from 0 up, not %Lg.\n", name, tolerance);
    return 1;
  }
  int is_close = is_closel(actual, expected, tolerance);
  if (is_close == 0) {
    printf("[Failed] %s: it is %.*Lg, and %.*Lg is expected, within %.*Lg.\n", name, LDBL_DECIMAL_DIG, actual, LDBL_DECIMAL_DIG, expected, LDBL_DECIMAL_DIG, tolerance);
    return 1;
  }
  printf("[Passed] %s.\n", name);
  return 0;
}

/** {@inheritdoc} */
int unit_test_is_same_number(double first, double second) {
  if (isnan(first) != 0) {
    return isnan(second) != 0;
  }
  int is_first_negative = (signbit(first) != 0);
  int is_second_negative = (signbit(second) != 0);
  return (first == second) && (is_first_negative == is_second_negative);
}

/** {@inheritdoc} */
int unit_test_is_same_numberf(float first, float second) {
  // A double holds every float, with its sign.
  return unit_test_is_same_number((double)first, (double)second);
}

/** {@inheritdoc} */
int unit_test_is_same_numberl(long double first, long double second) {
  if (isnan(first) != 0) {
    return isnan(second) != 0;
  }
  int is_first_negative = (signbit(first) != 0);
  int is_second_negative = (signbit(second) != 0);
  return (first == second) && (is_first_negative == is_second_negative);
}
