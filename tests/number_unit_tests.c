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
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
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
   * 1 when they are the same; otherwise 0.
   *
   * @var int is_same.
   */
  int is_same;
};

/**
 * The pairs.
 */
static const struct pair_case pair_cases[] = {
  {"a number and itself", 1.5F, 1.5F, 1},
  {"two numbers", 1.5F, 2.5F, 0},
  {"a number and the next one", 1, 1 + FLT_EPSILON, 0},
  {"a number and its negative", 1.5F, -1.5F, 0},
  {"0.0 and 0.0", 0.0F, 0.0F, 1},
  {"-0.0 and -0.0", -0.0F, -0.0F, 1},
  {"0.0 and -0.0", 0.0F, -0.0F, 0},
  {"-0.0 and 0.0", -0.0F, 0.0F, 0},
  {"an infinity and itself", INFINITY, INFINITY, 1},
  {"the two infinities", INFINITY, -INFINITY, 0},
  {"not a number, twice", NAN, NAN, 1},
  {"not a number, with two signs", NAN, -NAN, 1},
  {"not a number, and a number", NAN, 1.5F, 0},
  {"a number, and not a number", 1.5F, NAN, 0},
};

/**
 * Check the three functions with each pair.
 *
 * @return int
 *   How many checks failed.
 */
static int check_pairs(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(pair_cases) / sizeof(pair_cases[0]); i++) {
    const struct pair_case *line = &pair_cases[i];
    int is_same = unit_test_is_same_number((double)line->first, (double)line->second);
    failure_count += unit_test_report("unit_test_is_same_number()", is_same == line->is_same, line->name);
    is_same = unit_test_is_same_numberf(line->first, line->second);
    failure_count += unit_test_report("unit_test_is_same_numberf()", is_same == line->is_same, line->name);
    is_same = unit_test_is_same_numberl((long double)line->first, (long double)line->second);
    failure_count += unit_test_report("unit_test_is_same_numberl()", is_same == line->is_same, line->name);
  }
  int is_same = unit_test_is_same_number(1, 1 + DBL_EPSILON);
  failure_count += unit_test_report("unit_test_is_same_number()", is_same == 0, "the last digit of a double");
  return failure_count;
}

/**
 * Check that a long double keeps the digits that a double doesn't have. Where they don't
 * exist, there is nothing to check.
 *
 * @return int
 *   How many checks failed.
 */
static int check_long_doubles(void) {
  double epsilon = unit_test_long_double_epsilon();
  if (epsilon == DBL_EPSILON) {
    printf("A long double has only the digits of a double here, so its last ones are not checked.\n");
    return 0;
  }
  int is_same = unit_test_is_same_numberl(1, 1 + LDBL_EPSILON);
  int failure_count = unit_test_report("unit_test_is_same_numberl()", is_same == 0, "the last digit of a long double");

  // As a double, the difference would be as large as the tolerance.
  int is_close = unit_test_is_closel(1 + LDBL_EPSILON, 0, 1);
  failure_count += unit_test_report("unit_test_is_closel()", is_close == 0, "a difference whose last digit a double would lose");

  // It is a little more than half a step of a double above 1. A double would round it
  // up to the whole step, which is more than the tolerance.
  long double above_half = 1 + ((long double)DBL_EPSILON / 2) + LDBL_EPSILON;
  failure_count += unit_test_valuel("unit_test_valuel(): a difference that a double would round", above_half, 1, (long double)DBL_EPSILON * 0.75L);
  return failure_count;
}

/**
 * Two numbers, a tolerance, and whether they are close. A double holds each of them.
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
   * @var double tolerance.
   */
  double tolerance;

  /**
   * 1 when they are close; otherwise 0.
   *
   * @var int is_close.
   */
  int is_close;
};

/**
 * The pairs with a tolerance.
 */
static const struct close_case close_cases[] = {
  {"the same number, and the tolerance 0", 1.5, 1.5, 0, 1},
  {"another number, and the tolerance 0", 1.5, 1.25, 0, 0},
  {"a difference below the tolerance", 1.5, 1.25, 0.5, 1},
  {"a difference as large as the tolerance", 1.5, 1.25, 0.25, 1},
  {"a difference above the tolerance", 1.5, 1, 0.25, 0},
  {"a number below the expected one by the tolerance", 1, 1.25, 0.25, 1},
  {"a number below the expected one by more", 1, 1.5, 0.25, 0},
  {"the two zeros", 0.0, -0.0, 0, 1},
  {"not a number, twice", NAN, NAN, 0, 1},
  {"not a number, where a number is expected", NAN, 1.5, 100, 0},
  {"a number, where none is expected", 1.5, NAN, 100, 0},
  {"an infinity and itself", INFINITY, INFINITY, 0, 1},
  {"the two infinities", INFINITY, -INFINITY, 100, 0},
  {"an infinity, where a number is expected", INFINITY, 1.5, 100, 0},
  {"a number, where an infinity is expected", 1.5, INFINITY, 100, 0},
  {"an infinite tolerance", 1.5, 1.5, INFINITY, 0},
  {"an infinite tolerance, and an infinity where a number is expected", INFINITY, 1.5, INFINITY, 0},
  {"a tolerance below 0", 1.5, 1.5, -0.25, 0},
  {"a tolerance that isn't a number", 1.5, 1.5, NAN, 0},
  {"a tolerance that isn't a number, and not a number twice", NAN, NAN, NAN, 0},
};

/**
 * Check both functions with each pair.
 *
 * @return int
 *   How many checks failed.
 */
static int check_close_numbers(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(close_cases) / sizeof(close_cases[0]); i++) {
    const struct close_case *line = &close_cases[i];
    int is_close = unit_test_is_close(line->actual, line->expected, line->tolerance);
    failure_count += unit_test_report("unit_test_is_close()", is_close == line->is_close, line->name);
    is_close = unit_test_is_closel((long double)line->actual, (long double)line->expected, (long double)line->tolerance);
    failure_count += unit_test_report("unit_test_is_closel()", is_close == line->is_close, line->name);
  }
  return failure_count;
}

/**
 * Check the arrays that are the same, and those that differ or can't show anything.
 *
 * @return int
 *   How many checks failed.
 */
static int check_same_arrays(void) {
  const double numbers[] = {1.5, -0.0, NAN, INFINITY};
  const double same_numbers[] = {1.5, -0.0, NAN, INFINITY};
  const double other_zero[] = {1.5, 0.0, NAN, INFINITY};
  const double other_end[] = {1.5, -0.0, NAN, DBL_MAX};
  int are_same = unit_test_are_same_numbers(numbers, same_numbers, 4);
  int failure_count = unit_test_report(ARE_SAME, are_same != 0, "a zero with its sign, not a number, and an infinity");
  are_same = unit_test_are_same_numbers(numbers, other_zero, 4);
  failure_count += unit_test_report(ARE_SAME, are_same == 0, "a zero with another sign");
  are_same = unit_test_are_same_numbers(numbers, other_end, 4);
  failure_count += unit_test_report(ARE_SAME, are_same == 0, "the last number differs");
  are_same = unit_test_are_same_numbers(numbers, other_end, 3);
  failure_count += unit_test_report(ARE_SAME, are_same != 0, "the number behind the count isn't compared");
  are_same = unit_test_are_same_numbers(numbers, same_numbers, 0);
  failure_count += unit_test_report(ARE_SAME, are_same == 0, "no numbers");
  are_same = unit_test_are_same_numbers(numbers, numbers, 4);
  failure_count += unit_test_report(ARE_SAME, are_same == 0, "an array and itself");
  are_same = unit_test_are_same_numbers(NULL, same_numbers, 4);
  failure_count += unit_test_report(ARE_SAME, are_same == 0, "no first array");
  are_same = unit_test_are_same_numbers(numbers, NULL, 4);
  return failure_count + unit_test_report(ARE_SAME, are_same == 0, "no second array");
}

/**
 * Check the tolerance that is a part of the expected number.
 *
 * @return int
 *   How many checks failed.
 */
static int check_tolerance(void) {
  long double tolerance = unit_test_tolerance(1000, 0.25);
  int failure_count = unit_test_valuel("unit_test_tolerance(): a quarter of 1000", tolerance, 250, 0);
  tolerance = unit_test_tolerance(-1000, 0.25);
  failure_count += unit_test_valuel("unit_test_tolerance(): a quarter of -1000", tolerance, 250, 0);
  tolerance = unit_test_tolerance(1000, 0);
  failure_count += unit_test_valuel("unit_test_tolerance(): the part 0", tolerance, 0, 0);
  tolerance = unit_test_tolerance(0, 0.25);
  failure_count += unit_test_valuel("unit_test_tolerance(): the number 0", tolerance, 0, 0);
  tolerance = unit_test_tolerance((long double)INFINITY, 0.25);
  failure_count += unit_test_valuel("unit_test_tolerance(): an infinity", tolerance, 0, 0);
  tolerance = unit_test_tolerance((long double)-INFINITY, 0.25);
  failure_count += unit_test_valuel("unit_test_tolerance(): the negative infinity", tolerance, 0, 0);
  tolerance = unit_test_tolerance((long double)NAN, 0.25);
  return failure_count + unit_test_valuel("unit_test_tolerance(): not a number", tolerance, 0, 0);
}

/**
 * Check the distance to the next long double: 1 and the distance are more than 1, and 1 and half
 * of it are rounded back to 1.
 *
 * @return int
 *   How many checks failed.
 */
static int check_long_double_epsilon(void) {
  // The number comes from a text: gcc would work the sums out itself, with all digits.
  long double one = strtold("1", NULL);
  long double epsilon = (long double)unit_test_long_double_epsilon();
  long double next = one + epsilon;
  long double rounded = one + (epsilon / 2);
  int is_right = next > one && rounded == one;
  return unit_test_report("unit_test_long_double_epsilon()", is_right, "it is the distance from 1 to the next long double");
}

/**
 * Check the planned numbers: their order, the start from the first one again, and how
 * often one was asked for.
 *
 * @return int
 *   How many checks failed.
 */
static int check_planned_numbers(void) {
  const double numbers[] = {0.25, 0.75, 0.5};
  struct unit_test_planned_numbers planned = {.numbers = numbers, .count = 3};
  double given[7];
  for (size_t i = 0; i < 7; i++) {
    given[i] = unit_test_next_number(&planned);
  }
  const double expected[] = {0.25, 0.75, 0.5, 0.25, 0.75, 0.5, 0.25};
  int failure_count = unit_test_identical("unit_test_next_number(): the numbers in their order, again and again", given, expected, 7);
  return failure_count + unit_test_report("unit_test_next_number()", planned.given_count == 7, "each number is counted");
}

/**
 * Check a plan without numbers, and one that is missing.
 *
 * @return int
 *   How many checks failed.
 */
static int check_missing_numbers(void) {
  const double numbers[] = {0.25};
  struct unit_test_planned_numbers empty = {.numbers = numbers, .count = 0};
  double number = unit_test_next_number(&empty);
  int is_nan = isnan(number);
  int failure_count = unit_test_report("unit_test_next_number()", is_nan != 0 && empty.given_count == 1, "a count of 0 gives not a number, and is counted");
  struct unit_test_planned_numbers missing = {.numbers = NULL, .count = 3};
  number = unit_test_next_number(&missing);
  is_nan = isnan(number);
  failure_count += unit_test_report("unit_test_next_number()", is_nan != 0 && missing.given_count == 1, "numbers that are missing give not a number, and are counted");
  number = unit_test_next_number(NULL);
  is_nan = isnan(number);
  failure_count += unit_test_report("unit_test_next_number()", is_nan != 0, "no plan gives not a number");
  return failure_count;
}

/** {@inheritdoc} */
int run_number_unit_tests(void) {
  int failure_count = check_pairs();
  failure_count += check_same_arrays();
  failure_count += check_close_numbers();
  failure_count += check_tolerance();
  failure_count += check_long_double_epsilon();
  failure_count += check_long_doubles();
  failure_count += check_planned_numbers();
  failure_count += check_missing_numbers();
  if (failure_count > 0) {
    printf("%d checks failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
