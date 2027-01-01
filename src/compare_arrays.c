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
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "../include/test.h"
#include "check.h"
#include "tolerance.h"

_Static_assert(sizeof(double) == sizeof(uint64_t), "libtest needs a double of 64 bits: a failure shows its bits as a uint64_t");

/**
 * The hexadecimal digits that show all bits of a double.
 */
#define DOUBLE_DIGITS 16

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
 * @return size_t
 *   0 when they can be compared; 1 when one is missing, both are empty, or both are one
 *   array.
 */
static size_t refuse_arrays(const char *name, const void *first, const void *second, size_t count) {
  if (first == NULL || second == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: an array is missing.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  if (count == 0) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: there is nothing to compare.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }

  // Every array is the same as itself, so the check would pass whatever stands in it.
  if (first == second) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: both are the same array, so there is nothing to compare.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  return 0;
}

/**
 * Find the first number that is too far from the one that is expected.
 *
 * @param struct unit_test_tolerance tolerance
 *   The largest difference that passes.
 * @param const double *actual
 *   The numbers to check.
 * @param const double *expected
 *   What they have to be.
 * @param size_t count
 *   How many numbers each array has.
 *
 * @return size_t
 *   Its index; the count when there is none.
 */
static size_t find_far_number(struct unit_test_tolerance tolerance, const double *actual, const double *expected, size_t count) {
  size_t index = 0;
  while (index < count && unit_test_is_close(tolerance, actual[index], expected[index])) {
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
 * @return size_t
 *   Always 1, the result of such a check.
 */
static size_t fail_pair(const char *name, size_t index, const struct different_pair *pair) {
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: at index %zu, %.*g has the bits %0*" PRIx64 ", and %.*g has %0*" PRIx64 ".\n", start->case_name, start->case_end, name, index, DBL_DECIMAL_DIG, pair->numbers[0], DOUBLE_DIGITS, pair->bits[0], DBL_DECIMAL_DIG, pair->numbers[1], DOUBLE_DIGITS, pair->bits[1]);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
size_t unit_test_array(const char *name, const double *actual, const double *expected, size_t count) {
  struct unit_test_tolerance no_difference = unit_test_within(0);
  return unit_test_close_array(name, no_difference, actual, expected, count);
}

/** {@inheritdoc} */
size_t unit_test_close_array(const char *name, struct unit_test_tolerance tolerance, const double *actual, const double *expected, size_t count) {
  if (unit_test_internal_refuse_name(name) != 0 || unit_test_internal_refuse_tolerance(name, &tolerance) != 0) {
    return 1;
  }
  if (refuse_arrays(name, actual, expected, count) != 0) {
    return 1;
  }
  size_t index = find_far_number(tolerance, actual, expected, count);
  if (index == count) {
    return unit_test_internal_pass(name);
  }
  char shown_tolerance[UNIT_TEST_TOLERANCE_SIZE];
  unit_test_internal_show_tolerance(shown_tolerance, &tolerance, (long double)expected[index], DBL_DECIMAL_DIG);
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: at index %zu, it is %.*g, and %.*g is expected%s.\n", start->case_name, start->case_end, name, index, DBL_DECIMAL_DIG, actual[index], DBL_DECIMAL_DIG, expected[index], shown_tolerance);
  return unit_test_internal_fail();
}

/** {@inheritdoc} */
size_t unit_test_identical(const char *name, const double *first, const double *second, size_t count) {
  if (unit_test_internal_refuse_name(name) != 0 || refuse_arrays(name, first, second, count) != 0) {
    return 1;
  }
  size_t index = find_other_bits(first, second, count, sizeof(double));
  if (index == count) {
    return unit_test_internal_pass(name);
  }
  struct different_pair pair = {.numbers = {first[index], second[index]}};
  memcpy(&pair.bits[0], &first[index], sizeof(double));
  memcpy(&pair.bits[1], &second[index], sizeof(double));
  return fail_pair(name, index, &pair);
}

/** {@inheritdoc} */
bool unit_test_are_same_numbers(const double *first, const double *second, size_t count) {
  if (first == NULL || second == NULL) {
    return false;
  }
  if (first == second || count == 0) {
    return false;
  }
  size_t index = 0;
  while (index < count && unit_test_is_same_number(first[index], second[index])) {
    index++;
  }
  return index == count;
}
