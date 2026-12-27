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
 *   The number of checks that failed.
 */
static int check_pairs(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(pair_cases) / sizeof(pair_cases[0]); i++) {
    const struct pair_case *line = &pair_cases[i];
    int is_same = unit_test_is_same_number((double)line->first, (double)line->second);
    failures += unit_test_report("unit_test_is_same_number()", (is_same == line->is_same), line->name);
    is_same = unit_test_is_same_numberf(line->first, line->second);
    failures += unit_test_report("unit_test_is_same_numberf()", (is_same == line->is_same), line->name);
    is_same = unit_test_is_same_numberl((long double)line->first, (long double)line->second);
    failures += unit_test_report("unit_test_is_same_numberl()", (is_same == line->is_same), line->name);
  }
  int is_same = unit_test_is_same_number(1, 1 + DBL_EPSILON);
  failures += unit_test_report("unit_test_is_same_number()", (is_same == 0), "the last digit of a double");
  return failures;
}

/**
 * Check that a long double keeps the digits that a double doesn't have. Valgrind
 * calculates with 64 bits, where they don't exist, so nothing is checked there.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_long_doubles(void) {
  if (getenv("UNDER_VALGRIND") != NULL) {
    printf("Valgrind has no long double of its own, so its last digits are not checked.\n");
    return 0;
  }
  int is_same = unit_test_is_same_numberl(1, 1 + LDBL_EPSILON);
  int failures = unit_test_report("unit_test_is_same_numberl()", (is_same == 0), "the last digit of a long double");
  // It is a little more than half a step of a double above 1. A double would round it
  // up to the whole step, which is more than the tolerance.
  long double above_half = 1 + ((long double)DBL_EPSILON / 2) + LDBL_EPSILON;
  failures += unit_test_valuel("unit_test_valuel(): a difference that a double would round", above_half, 1, (long double)DBL_EPSILON * 0.75L);
  return failures;
}

/**
 * Check the planned numbers: their order, the start from the first one again, and how
 * often one was asked for.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_planned_numbers(void) {
  const double numbers[] = {0.25, 0.75, 0.5};
  struct unit_test_planned_numbers planned = {.numbers = numbers, .count = 3};
  double given[7];
  for (size_t i = 0; i < 7; i++) {
    given[i] = unit_test_next_number(&planned);
  }
  const double expected[] = {0.25, 0.75, 0.5, 0.25, 0.75, 0.5, 0.25};
  int failures = unit_test_identical("unit_test_next_number(): the numbers in their order, again and again", given, expected, 7);
  failures += unit_test_report("unit_test_next_number()", planned.given_count == 7, "each number is counted");

  struct unit_test_planned_numbers empty = {.numbers = numbers, .count = 0};
  double number = unit_test_next_number(&empty);
  int is_nan = isnan(number);
  failures += unit_test_report("unit_test_next_number()", is_nan != 0 && empty.given_count == 1, "a count of 0 gives not a number, and is counted");
  struct unit_test_planned_numbers missing = {.numbers = NULL, .count = 3};
  number = unit_test_next_number(&missing);
  is_nan = isnan(number);
  failures += unit_test_report("unit_test_next_number()", is_nan != 0 && missing.given_count == 1, "numbers that are missing give not a number, and are counted");
  number = unit_test_next_number(NULL);
  is_nan = isnan(number);
  failures += unit_test_report("unit_test_next_number()", is_nan, "no plan gives not a number");
  return failures;
}

/** {@inheritdoc} */
int run_number_unit_tests(void) {
  int failures = check_pairs();
  failures += check_long_doubles();
  failures += check_planned_numbers();
  if (failures > 0) {
    printf("%d checks failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
