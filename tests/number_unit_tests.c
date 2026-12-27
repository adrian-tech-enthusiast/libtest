/**
 * @file number_unit_tests.c
 * @brief The tests of the numbers: whether two are the same, the long doubles, and the planned ones.
 */

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "number_unit_tests.h"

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
 * Tell whether a long double has more digits than a double here. Valgrind calculates with 64
 * bits, and so do some machines.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
static int has_long_digits(void) {
  // The number comes from a text: gcc would work the sum out itself, with all digits.
  long double one = strtold("1", NULL);
  long double next = one + LDBL_EPSILON;
  return next > one;
}

/**
 * Check that a long double keeps the digits that a double doesn't have. Where they don't
 * exist, there is nothing to check.
 *
 * @return int
 *   How many checks failed.
 */
static int check_long_doubles(void) {
  if (!has_long_digits()) {
    printf("A long double has only the digits of a double here, so its last ones are not checked.\n");
    return 0;
  }
  int is_same = unit_test_is_same_numberl(1, 1 + LDBL_EPSILON);
  int failure_count = unit_test_report("unit_test_is_same_numberl()", is_same == 0, "the last digit of a long double");
  // It is a little more than half a step of a double above 1. A double would round it
  // up to the whole step, which is more than the tolerance.
  long double above_half = 1 + ((long double)DBL_EPSILON / 2) + LDBL_EPSILON;
  failure_count += unit_test_valuel("unit_test_valuel(): a difference that a double would round", above_half, 1, (long double)DBL_EPSILON * 0.75L);
  return failure_count;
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
  failure_count += check_long_doubles();
  failure_count += check_planned_numbers();
  failure_count += check_missing_numbers();
  if (failure_count > 0) {
    printf("%d checks failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
