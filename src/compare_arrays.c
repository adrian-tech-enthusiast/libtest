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
 * @file compare_arrays.c
 * @brief Compare two arrays of numbers, with a tolerance or bit by bit, and show the first number
 *   that differs.
 */

#include <float.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include "../include/test.h"
#include "check.h"

_Static_assert(sizeof(double) == sizeof(uint64_t), "libtest needs a double of 64 bits: a failure shows its bits as a uint64_t");
_Static_assert(sizeof(float) == sizeof(uint32_t), "libtest needs a float of 32 bits: a failure shows its bits as a uint32_t");

/**
 * The hexadecimal digits that show all bits of a double.
 */
#define DOUBLE_DIGITS 16

/**
 * The hexadecimal digits that show all bits of a float.
 */
#define FLOAT_DIGITS 8

/**
 * Two numbers whose bits differ, as a failure shows them.
 */
struct different_pair {

  /**
   * The number of each array.
   *
   * @var double numbers[2].
   */
  double numbers[2];

  /**
   * Their bits.
   *
   * @var uint64_t bits[2].
   */
  uint64_t bits[2];

  /**
   * The digits that tell any two numbers of their type apart.
   *
   * @var int precision.
   */
  int precision;

  /**
   * The hexadecimal digits of the bits.
   *
   * @var int digit_count.
   */
  int digit_count;
};

/**
 * Print a failure when two arrays can't be compared.
 *
 * @param const char *name
 *   The name of the check.
 * @param const void *first
 *   One array, or NULL.
 * @param const void *second
 *   The other array, or NULL.
 * @param size_t count
 *   How many numbers each one has.
 *
 * @return int
 *   0 when they can be compared; 1 when one is missing, both are empty, or both are one
 *   array.
 */
static int refuse_arrays(const char *name, const void *first, const void *second, size_t count) {
  if (first == NULL || second == NULL) {
    printf("[Failed] %s: an array is missing.\n", name);
    return unit_test_internal_fail();
  }
  if (count == 0) {
    printf("[Failed] %s: there is nothing to compare.\n", name);
    return unit_test_internal_fail();
  }

  // Every array is the same as itself, so the check would pass whatever stands in it.
  if (first == second) {
    printf("[Failed] %s: both are the same array, so there is nothing to compare.\n", name);
    return unit_test_internal_fail();
  }
  return 0;
}

/**
 * Find the first number that is too far from the one that is expected.
 *
 * @param const double *actual
 *   The numbers to check.
 * @param const double *expected
 *   What they have to be.
 * @param size_t count
 *   How many numbers each array has.
 * @param double tolerance
 *   The largest difference that passes.
 *
 * @return size_t
 *   Its index; the count when there is none.
 */
static size_t find_far_number(const double *actual, const double *expected, size_t count, double tolerance) {
  size_t index = 0;
  while (index < count && unit_test_is_close(actual[index], expected[index], tolerance)) {
    index++;
  }
  return index;
}

/**
 * Find the first number whose bits differ.
 *
 * @param const void *first
 *   One array.
 * @param const void *second
 *   The other array.
 * @param size_t count
 *   How many numbers each array has.
 * @param size_t size
 *   How many bytes a number has.
 *
 * @return size_t
 *   Its index; the count when there is none.
 */
static size_t find_other_bits(const void *first, const void *second, size_t count, size_t size) {
  const unsigned char *first_bytes = first;
  const unsigned char *second_bytes = second;
  size_t index = 0;
  while (index < count && memcmp(&first_bytes[index * size], &second_bytes[index * size], size) == 0) {
    index++;
  }
  return index;
}

/**
 * Print the failure of two arrays, with the first two numbers whose bits differ.
 *
 * @param const char *name
 *   The name of the check.
 * @param size_t index
 *   Where they stand in their arrays.
 * @param const struct different_pair *pair
 *   The two numbers.
 *
 * @return int
 *   Always 1, the result of such a check.
 */
static int fail_pair(const char *name, size_t index, const struct different_pair *pair) {
  int precision = pair->precision;
  int digit_count = pair->digit_count;
  printf("[Failed] %s: at index %zu, %.*g has the bits %0*" PRIx64 ", and %.*g has %0*" PRIx64 ".\n", name, index, precision, pair->numbers[0], digit_count, pair->bits[0], precision, pair->numbers[1], digit_count, pair->bits[1]);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
int unit_test_array(const char *name, const double *actual, const double *expected, size_t count, double tolerance) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, tolerance) != 0) {
    return 1;
  }
  if (refuse_arrays(name, actual, expected, count) != 0) {
    return 1;
  }
  size_t index = find_far_number(actual, expected, count, tolerance);
  if (index == count) {
    return unit_test_internal_pass(name);
  }
  printf("[Failed] %s: at index %zu, it is %.*g, and %.*g is expected, within %.*g.\n", name, index, DBL_DECIMAL_DIG, actual[index], DBL_DECIMAL_DIG, expected[index], DBL_DECIMAL_DIG, tolerance);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
int unit_test_identical(const char *name, const double *first, const double *second, size_t count) {
  if (unit_test_internal_refuse_name(name) != 0 || refuse_arrays(name, first, second, count) != 0) {
    return 1;
  }
  size_t index = find_other_bits(first, second, count, sizeof(double));
  if (index == count) {
    return unit_test_internal_pass(name);
  }
  struct different_pair pair = {.numbers = {first[index], second[index]}, .precision = DBL_DECIMAL_DIG, .digit_count = DOUBLE_DIGITS};
  memcpy(&pair.bits[0], &first[index], sizeof(double));
  memcpy(&pair.bits[1], &second[index], sizeof(double));
  return fail_pair(name, index, &pair);
}

/** {@inheritdoc} */
int unit_test_identicalf(const char *name, const float *first, const float *second, size_t count) {
  if (unit_test_internal_refuse_name(name) != 0 || refuse_arrays(name, first, second, count) != 0) {
    return 1;
  }
  size_t index = find_other_bits(first, second, count, sizeof(float));
  if (index == count) {
    return unit_test_internal_pass(name);
  }
  uint32_t bits[2] = {0, 0};
  memcpy(&bits[0], &first[index], sizeof(float));
  memcpy(&bits[1], &second[index], sizeof(float));
  const struct different_pair pair = {.numbers = {(double)first[index], (double)second[index]}, .bits = {bits[0], bits[1]}, .precision = FLT_DECIMAL_DIG, .digit_count = FLOAT_DIGITS};
  return fail_pair(name, index, &pair);
}

/** {@inheritdoc} */
int unit_test_are_same_numbers(const double *first, const double *second, size_t count) {
  if (first == NULL || second == NULL) {
    return 0;
  }
  if (first == second || count == 0) {
    return 0;
  }
  size_t index = 0;
  while (index < count && unit_test_is_same_number(first[index], second[index])) {
    index++;
  }
  return index == count;
}
