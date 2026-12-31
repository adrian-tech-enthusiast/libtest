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
 * @file number_unit_tests.c
 * @brief The tests of the numbers: whether two are the same or close, how close they have to be,
 *   the long doubles, and the planned ones.
 */

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "../include/test_float.h"
#include "../include/test_long_double.h"
#include "../include/test_numbers.h"
#include "number_unit_tests.h"

/**
 * What the lines about whole arrays start with.
 */
#define ARE_SAME "unit_test_are_same_numbers()"

/**
 * Two numbers, and whether they are the same. A float holds each of them.
 */
struct pair_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * One number.
   *
   * @var float first.
   */
  float first;

  /**
   * The other number.
   *
   * @var float second.
   */
  float second;

  /**
   * true when they are the same; otherwise false.
   *
   * @var bool is_same.
   */
  bool is_same;
};

/**
 * The pairs.
 */
static const struct pair_case pair_cases[] = {
  {"a number and itself", 1.5F, 1.5F, true},
  {"two numbers", 1.5F, 2.5F, false},
  {"a number and the next one", 1, 1 + FLT_EPSILON, false},
  {"a number and its negative", 1.5F, -1.5F, false},
  {"0.0 and 0.0", 0.0F, 0.0F, true},
  {"-0.0 and -0.0", -0.0F, -0.0F, true},
  {"0.0 and -0.0", 0.0F, -0.0F, false},
  {"-0.0 and 0.0", -0.0F, 0.0F, false},
  {"an infinity and itself", INFINITY, INFINITY, true},
  {"the two infinities", INFINITY, -INFINITY, false},
  {"not a number, twice", NAN, NAN, true},
  {"not a number, with two signs", NAN, -NAN, true},
  {"not a number, and a number", NAN, 1.5F, false},
  {"a number, and not a number", 1.5F, NAN, false},
};

/**
 * Check the three functions with each pair.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_pairs(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(pair_cases) / sizeof(pair_cases[0]); i++) {
    const struct pair_case *line = &pair_cases[i];
    bool is_same = unit_test_is_same_number((double)line->first, (double)line->second);
    failure_count += unit_test_report("unit_test_is_same_number()", line->name, is_same == line->is_same);
    is_same = unit_test_is_same_numberf(line->first, line->second);
    failure_count += unit_test_report("unit_test_is_same_numberf()", line->name, is_same == line->is_same);
    is_same = unit_test_is_same_numberl((long double)line->first, (long double)line->second);
    failure_count += unit_test_report("unit_test_is_same_numberl()", line->name, is_same == line->is_same);
  }
  bool is_same = unit_test_is_same_number(1, 1 + DBL_EPSILON);
  failure_count += unit_test_report("unit_test_is_same_number()", "the last digit of a double", !is_same);
  return failure_count;
}

/**
 * Check that a long double keeps the digits that a double doesn't have. Where they don't
 * exist, there is nothing to check.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_long_doubles(void) {
  double epsilon = unit_test_long_double_epsilon();
  if (epsilon == DBL_EPSILON) {
    printf("A long double has only the digits of a double here, so its last ones are not checked.\n");
    return 0;
  }
  bool is_same = unit_test_is_same_numberl(1, 1 + LDBL_EPSILON);
  size_t failure_count = unit_test_report("unit_test_is_same_numberl()", "the last digit of a long double", !is_same);

  // Twice the largest one is an infinity, which doesn't let another one pass.
  struct unit_test_tolerance twice = unit_test_within_part(2);
  bool is_infinity_close = unit_test_is_closel(twice, (long double)INFINITY, LDBL_MAX);
  failure_count += unit_test_report("unit_test_is_closel()", "an infinity, where twice the largest long double would pass", !is_infinity_close);

  // As a double, the difference would be as large as the tolerance.
  struct unit_test_tolerance one = unit_test_within(1);
  bool is_close = unit_test_is_closel(one, 1 + LDBL_EPSILON, 0);
  failure_count += unit_test_report("unit_test_is_closel()", "a difference whose last digit a double would lose", !is_close);

  // It is a little more than half a step of a double above 1. A double would round it
  // up to the whole step, which is more than the tolerance.
  long double above_half = 1 + ((long double)DBL_EPSILON / 2) + LDBL_EPSILON;
  struct unit_test_tolerance below_step = unit_test_within(DBL_EPSILON * 0.75);
  failure_count += unit_test_close_valuel("unit_test_close_valuel(): a difference that a double would round", below_step, above_half, 1);
  return failure_count;
}

/**
 * Two numbers, a tolerance, and whether they are close. A double holds each number.
 */
struct close_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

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
   * The largest difference that is close.
   *
   * @var struct unit_test_tolerance tolerance.
   */
  struct unit_test_tolerance tolerance;

  /**
   * true when they are close; otherwise false.
   *
   * @var bool is_close.
   */
  bool is_close;
};

/**
 * The pairs with a tolerance.
 */
static const struct close_case close_cases[] = {
  {"the same number, and the tolerance 0", 1.5, 1.5, {0, 0}, true},
  {"another number, and the tolerance 0", 1.5, 1.25, {0, 0}, false},
  {"a difference below the tolerance", 1.5, 1.25, {0.5, 0}, true},
  {"a difference as large as the tolerance", 1.5, 1.25, {0.25, 0}, true},
  {"a difference above the tolerance", 1.5, 1, {0.25, 0}, false},
  {"a number below the expected one by the tolerance", 1, 1.25, {0.25, 0}, true},
  {"a number below the expected one by more", 1, 1.5, {0.25, 0}, false},
  {"the two zeros", 0.0, -0.0, {0, 0}, true},
  {"not a number, twice", NAN, NAN, {0, 0}, true},
  {"not a number, where a number is expected", NAN, 1.5, {100, 0}, false},
  {"a number, where none is expected", 1.5, NAN, {100, 0}, false},
  {"an infinity and itself", INFINITY, INFINITY, {0, 0}, true},
  {"the two infinities", INFINITY, -INFINITY, {100, 0}, false},
  {"an infinity, where a number is expected", INFINITY, 1.5, {100, 0}, false},
  {"a number, where an infinity is expected", 1.5, INFINITY, {100, 0}, false},
  {"an infinite tolerance", 1.5, 1.5, {INFINITY, 0}, false},
  {"an infinite tolerance, and an infinity where a number is expected", INFINITY, 1.5, {INFINITY, 0}, false},
  {"a tolerance below 0", 1.5, 1.5, {-0.25, 0}, false},
  {"a tolerance that isn't a number", 1.5, 1.5, {NAN, 0}, false},
  {"a tolerance that isn't a number, and not a number twice", NAN, NAN, {NAN, 0}, false},
  {"a quarter more than 1000", 1250, 1000, {0, 0.25}, true},
  {"a little more than that", 1250.5, 1000, {0, 0.25}, false},
  {"a quarter less than -1000", -1250, -1000, {0, 0.25}, true},
  {"a little less than that", -1250.5, -1000, {0, 0.25}, false},
  {"a part of 0", 0.25, 0, {0, 0.25}, false},
  {"a distance and a part are added", 1250.5, 1000, {0.5, 0.25}, true},
  {"a little more than both", 1250.75, 1000, {0.5, 0.25}, false},
  {"not a number twice, and a part", NAN, NAN, {0, 0.25}, true},
  {"an infinity and itself, and a part", INFINITY, INFINITY, {0, 0.25}, true},
  {"a number, where an infinity is expected, and a part", 1.5, INFINITY, {0, 0.25}, false},
  {"an infinity, where twice the largest double would pass", INFINITY, DBL_MAX, {0, 2}, false},
  {"an infinite part", 1.5, 1.5, {0, INFINITY}, false},
  {"a part below 0", 1.5, 1.5, {0, -0.25}, false},
  {"a part that isn't a number", 1.5, 1.5, {0, NAN}, false},
};

/**
 * Check both functions with each pair.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_close_numbers(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(close_cases) / sizeof(close_cases[0]); i++) {
    const struct close_case *line = &close_cases[i];
    bool is_close = unit_test_is_close(line->tolerance, line->actual, line->expected);
    failure_count += unit_test_report("unit_test_is_close()", line->name, is_close == line->is_close);
    is_close = unit_test_is_closel(line->tolerance, (long double)line->actual, (long double)line->expected);
    failure_count += unit_test_report("unit_test_is_closel()", line->name, is_close == line->is_close);
  }
  return failure_count;
}

/**
 * Check the arrays that are the same, and those that differ or can't show anything.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_same_arrays(void) {
  const double numbers[] = {1.5, -0.0, NAN, INFINITY};
  const double same_numbers[] = {1.5, -0.0, NAN, INFINITY};
  const double other_zero[] = {1.5, 0.0, NAN, INFINITY};
  const double other_end[] = {1.5, -0.0, NAN, DBL_MAX};
  bool are_same = unit_test_are_same_numbers(numbers, same_numbers, 4);
  size_t failure_count = unit_test_report(ARE_SAME, "a zero with its sign, not a number, and an infinity", are_same);
  are_same = unit_test_are_same_numbers(numbers, other_zero, 4);
  failure_count += unit_test_report(ARE_SAME, "a zero with another sign", !are_same);
  are_same = unit_test_are_same_numbers(numbers, other_end, 4);
  failure_count += unit_test_report(ARE_SAME, "the last number differs", !are_same);
  are_same = unit_test_are_same_numbers(numbers, other_end, 3);
  failure_count += unit_test_report(ARE_SAME, "the number behind the count isn't compared", are_same);
  are_same = unit_test_are_same_numbers(numbers, same_numbers, 0);
  failure_count += unit_test_report(ARE_SAME, "no numbers", !are_same);
  are_same = unit_test_are_same_numbers(numbers, numbers, 4);
  failure_count += unit_test_report(ARE_SAME, "an array and itself", !are_same);
  are_same = unit_test_are_same_numbers(NULL, same_numbers, 4);
  failure_count += unit_test_report(ARE_SAME, "no first array", !are_same);
  are_same = unit_test_are_same_numbers(numbers, NULL, 4);
  return failure_count + unit_test_report(ARE_SAME, "no second array", !are_same);
}

/**
 * Check the two functions that make a tolerance: each one fills its own field, and the other one
 * is 0.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_tolerances(void) {
  struct unit_test_tolerance tolerance = unit_test_within(0.25);
  size_t failure_count = unit_test_value("unit_test_within(): the distance", tolerance.distance, 0.25);
  failure_count += unit_test_value("unit_test_within(): no part", tolerance.part, 0);
  tolerance = unit_test_within_part(0.25);
  failure_count += unit_test_value("unit_test_within_part(): no distance", tolerance.distance, 0);
  return failure_count + unit_test_value("unit_test_within_part(): the part", tolerance.part, 0.25);
}

/**
 * Check the distance to the next long double: 1 and the distance are more than 1, and 1 and half
 * of it are rounded back to 1.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_long_double_epsilon(void) {
  // The number comes from a text: gcc would work the sums out itself, with all digits.
  long double one = strtold("1", NULL);
  long double epsilon = (long double)unit_test_long_double_epsilon();
  long double next = one + epsilon;
  long double rounded = one + (epsilon / 2);
  bool is_right = next > one && rounded == one;
  return unit_test_report("unit_test_long_double_epsilon()", "it is the distance from 1 to the next long double", is_right);
}

/**
 * Check the planned numbers: their order, the start from the first one again, and how
 * often one was asked for.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_planned_numbers(void) {
  const double numbers[] = {0.25, 0.75, 0.5};
  struct unit_test_planned_numbers planned = {.numbers = numbers, .count = 3};
  double given[7];
  for (size_t i = 0; i < 7; i++) {
    given[i] = unit_test_next_number(&planned);
  }
  const double expected[] = {0.25, 0.75, 0.5, 0.25, 0.75, 0.5, 0.25};
  size_t failure_count = unit_test_identical("unit_test_next_number(): the numbers in their order, again and again", given, expected, 7);
  return failure_count + unit_test_size("unit_test_next_number(): each number is counted", planned.given_count, 7);
}

/**
 * Check a plan without numbers, and one that is missing.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_numbers(void) {
  const double numbers[] = {0.25};
  struct unit_test_planned_numbers empty = {.numbers = numbers, .count = 0};
  double number = unit_test_next_number(&empty);
  bool is_nan = isnan(number);
  size_t failure_count = unit_test_report("unit_test_next_number()", "a count of 0 gives not a number, and is counted", is_nan && empty.given_count == 1);
  struct unit_test_planned_numbers missing = {.numbers = NULL, .count = 3};
  number = unit_test_next_number(&missing);
  is_nan = isnan(number);
  failure_count += unit_test_report("unit_test_next_number()", "numbers that are missing give not a number, and are counted", is_nan && missing.given_count == 1);
  number = unit_test_next_number(NULL);
  is_nan = isnan(number);
  failure_count += unit_test_report("unit_test_next_number()", "no plan gives not a number", is_nan);
  return failure_count;
}

/** {@inheritdoc} */
int run_number_unit_tests(void) {
  size_t failure_count = check_pairs();
  failure_count += check_same_arrays();
  failure_count += check_close_numbers();
  failure_count += check_tolerances();
  failure_count += check_long_double_epsilon();
  failure_count += check_long_doubles();
  failure_count += check_planned_numbers();
  failure_count += check_missing_numbers();
  if (failure_count > 0) {
    printf("%zu checks failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
