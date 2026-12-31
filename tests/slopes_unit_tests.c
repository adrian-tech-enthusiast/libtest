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
 * @file slopes_unit_tests.c
 * @brief The tests of the slopes for a gradient.
 */

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "../include/test_arrays.h"
#include "../include/test_numbers.h"
#include "slopes_unit_tests.h"

/**
 * What the lines of these tests start with.
 */
#define SLOPES "unit_test_measure_slopes()"

/**
 * How many values the loss of these tests has.
 */
#define VALUE_COUNT 3

/**
 * How many losses are calculated for each value.
 */
#define LOSSES_PER_VALUE ((size_t)4)

/**
 * The derivatives of the loss for the values 0.7, -1.3 and 0.4: 2 * x * y, x * x, and
 * -2 * z / (1 + z * z) to the power of 2.
 */
#define FIRST_DERIVATIVE (2 * 0.7 * -1.3)
#define SECOND_DERIVATIVE (0.7 * 0.7)
#define THIRD_DERIVATIVE (-2 * 0.4 / (1.16 * 1.16))

/**
 * What a loss is calculated from, and which one is no finite number.
 */
struct loss_context {

  /**
   * The values.
   *
   * @var const double *values.
   */
  const double *values;

  /**
   * How many losses were calculated.
   *
   * @var size_t call_count.
   */
  size_t call_count;

  /**
   * The first loss that is replaced, counted from 1; 0 for none.
   *
   * @var size_t first_replaced.
   */
  size_t first_replaced;

  /**
   * How many losses in a row are replaced.
   *
   * @var size_t replaced_count.
   */
  size_t replaced_count;

  /**
   * What stands in their place.
   *
   * @var double replacement.
   */
  double replacement;
};

/**
 * Calculate a loss of three values: x * x * y + 1 / (1 + z * z).
 *
 * @param void *context
 *   The struct loss_context.
 *
 * @return double
 *   The loss, or what the context has in its place.
 */
static double calculate_loss(void *context) {
  struct loss_context *loss = context;
  loss->call_count++;
  size_t end = loss->first_replaced + loss->replaced_count;
  if (loss->first_replaced > 0 && loss->call_count >= loss->first_replaced && loss->call_count < end) {
    return loss->replacement;
  }
  const double *values = loss->values;
  return (values[0] * values[0] * values[1]) + (1 / (1 + (values[2] * values[2])));
}

/**
 * Calculate the fifth power of a number.
 *
 * @param void *context
 *   The number, a double.
 *
 * @return double
 *   The power.
 */
static double calculate_fifth_power(void *context) {
  const double *number = context;
  return *number * *number * *number * *number * *number;
}

/**
 * Give a loss that doesn't depend on any value, and needs no context.
 *
 * @param void *context
 *   NULL.
 *
 * @return double
 *   2 when the context is NULL; otherwise NAN.
 */
static double give_constant(void *context) {
  return (context == NULL) ? 2.0 : (double)NAN;
}

/**
 * Check the slopes of a loss against its derivatives.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_known_slopes(void) {
  double values[VALUE_COUNT] = {0.7, -1.3, 0.4};
  const double same_values[VALUE_COUNT] = {0.7, -1.3, 0.4};
  struct loss_context loss = {.values = values};
  double slopes[VALUE_COUNT] = {99, 99, 99};
  int status = unit_test_measure_slopes(values, VALUE_COUNT, 1e-4, calculate_loss, &loss, slopes);
  bool is_right = status == 0 && loss.call_count == VALUE_COUNT * LOSSES_PER_VALUE;
  size_t failure_count = unit_test_report(SLOPES, "four losses for each value", is_right);
  const double derivatives[VALUE_COUNT] = {FIRST_DERIVATIVE, SECOND_DERIVATIVE, THIRD_DERIVATIVE};
  struct unit_test_tolerance tolerance = unit_test_within(1e-10);
  failure_count += unit_test_close_array("unit_test_measure_slopes(): the derivatives of a loss", tolerance, slopes, derivatives, VALUE_COUNT);
  return failure_count + unit_test_identical("unit_test_measure_slopes(): each value has its own bits again", values, same_values, VALUE_COUNT);
}

/**
 * Check that the error is the one of four losses. For x to the power of 5, it is 4 times the
 * fourth power of the step: with 0.5 it is 0.25. Two losses would give 7.5625 here.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_error_of_step(void) {
  double number = 1;
  double slope = 99;
  int status = unit_test_measure_slopes(&number, 1, 0.5, calculate_fifth_power, &number, &slope);
  size_t failure_count = unit_test_int(SLOPES ": a step of 0.5", status, 0);
  failure_count += unit_test_value("unit_test_measure_slopes(): the slope 5, less the error of this step", slope, 4.75);
  number = -0.0;
  status = unit_test_measure_slopes(&number, 1, 0.5, give_constant, NULL, &slope);
  bool is_same = unit_test_is_same_number(number, -0.0);
  failure_count += unit_test_report(SLOPES, "no context, and a zero keeps its sign", status == 0 && is_same);
  return failure_count + unit_test_value("unit_test_measure_slopes(): a loss that never changes", slope, 0);
}

/**
 * Check one measurement in which some losses of the second value aren't finite.
 *
 * @param const char *name
 *   What the case shows.
 * @param size_t first_place
 *   The first of its four losses that isn't finite, from 1.
 * @param size_t count
 *   How many of them aren't.
 * @param double replacement
 *   What they are.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_replaced_losses(const char *name, size_t first_place, size_t count, double replacement) {
  double values[VALUE_COUNT] = {0.7, -1.3, 0.4};
  const double same_values[VALUE_COUNT] = {0.7, -1.3, 0.4};
  struct loss_context loss = {.values = values, .first_replaced = LOSSES_PER_VALUE + first_place, .replaced_count = count, .replacement = replacement};
  double slopes[VALUE_COUNT] = {99, 99, 99};
  int status = unit_test_measure_slopes(values, VALUE_COUNT, 1e-4, calculate_loss, &loss, slopes);
  struct unit_test_tolerance tolerance = unit_test_within(1e-10);
  bool is_first_right = unit_test_is_close(tolerance, slopes[0], FIRST_DERIVATIVE);
  bool is_last_right = unit_test_is_close(tolerance, slopes[2], THIRD_DERIVATIVE);
  bool are_same = unit_test_are_same_numbers(values, same_values, VALUE_COUNT);
  bool is_noticed = status == 1 && !isfinite(slopes[1]);
  bool are_others_right = is_first_right && is_last_right && are_same;
  return unit_test_report(SLOPES, name, is_noticed && are_others_right);
}

/**
 * Check losses that aren't finite, at each of the four places of a value.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_infinite_losses(void) {
  size_t failure_count = check_replaced_losses("one step up, the loss isn't a number", 1, 1, NAN);
  failure_count += check_replaced_losses("one step down, the loss isn't a number", 2, 1, NAN);
  failure_count += check_replaced_losses("two steps up, the loss isn't a number", 3, 1, NAN);
  failure_count += check_replaced_losses("two steps down, the loss isn't a number", 4, 1, NAN);
  failure_count += check_replaced_losses("one step up, the loss is infinite", 1, 1, INFINITY);
  failure_count += check_replaced_losses("one step down, the loss is infinite", 2, 1, INFINITY);
  failure_count += check_replaced_losses("two steps up, the loss is infinite", 3, 1, INFINITY);
  failure_count += check_replaced_losses("two steps down, the loss is infinite", 4, 1, INFINITY);

  // The differences of the same infinity must not look like a loss that never changes.
  return failure_count + check_replaced_losses("all four losses are the same infinity", 1, 4, INFINITY);
}

/**
 * Measure the slope of one large number, whose loss never changes.
 *
 * @param double number
 *   The number.
 * @param double step
 *   The step.
 * @param int expected_status
 *   What the measurement has to give. With 1, the slope has to be NAN.
 * @param const char *name
 *   What the case shows.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_large_number(double number, double step, int expected_status, const char *name) {
  double value = number;
  double slope = 99;
  int status = unit_test_measure_slopes(&value, 1, step, give_constant, NULL, &slope);
  double expected_slope = (expected_status == 0) ? 0.0 : (double)NAN;
  struct unit_test_tolerance no_difference = unit_test_within(0);
  bool is_slope_right = unit_test_is_close(no_difference, slope, expected_slope);
  bool is_same = unit_test_is_same_number(value, number);
  return unit_test_report(SLOPES, name, status == expected_status && is_slope_right && is_same);
}

/**
 * Check numbers that are so large that a step moves them nowhere. Around 2 to the power of 43, the
 * next larger double is 2 to the power of -9 away, and the next smaller one half of that.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_small_steps(void) {
  size_t failure_count = check_large_number(1e13, 1e-4, 1, "a step that is too small for its number");
  failure_count += check_large_number(0x1p43, 0x1p-10, 1, "a step that moves a number only down");
  failure_count += check_large_number(-0x1p43, 0x1p-10, 1, "a step that moves a number only up");
  return failure_count + check_large_number(0x1p43, 0x1p-9, 0, "a step to the next number");
}

/**
 * One wrong call.
 */
struct refused_case {

  /**
   * What is wrong with it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The step.
   *
   * @var double step.
   */
  double step;

  /**
   * How many values there are.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * What is NULL: 1 for the values, 2 for the function, 3 for the slopes; 0 for none.
   *
   * @var int missing.
   */
  int missing;
};

/**
 * Check that wrong calls are refused before a loss is calculated.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refusals(void) {
  const struct refused_case cases[] = {
    {"no values", 1e-4, VALUE_COUNT, 1},
    {"no function", 1e-4, VALUE_COUNT, 2},
    {"no room for the slopes", 1e-4, VALUE_COUNT, 3},
    {"a count of 0", 1e-4, 0, 0},
    {"a step of 0", 0, VALUE_COUNT, 0},
    {"a step below 0", -1e-4, VALUE_COUNT, 0},
    {"a step that is infinite", INFINITY, VALUE_COUNT, 0},
    {"a step that isn't a number", NAN, VALUE_COUNT, 0},
  };
  double values[VALUE_COUNT] = {0.7, -1.3, 0.4};
  const double same_values[VALUE_COUNT] = {0.7, -1.3, 0.4};
  struct loss_context loss = {.values = values};
  double slopes[VALUE_COUNT];
  unit_test_mark_values(slopes, VALUE_COUNT, sizeof(slopes[0]));
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct refused_case *line = &cases[i];
    double *given_values = (line->missing == 1) ? NULL : values;
    unit_test_loss_function function = (line->missing == 2) ? NULL : calculate_loss;
    double *given_slopes = (line->missing == 3) ? NULL : slopes;
    int status = unit_test_measure_slopes(given_values, line->count, line->step, function, &loss, given_slopes);
    failure_count += unit_test_report(SLOPES, line->name, status == 1 && loss.call_count == 0);
  }
  size_t change_count = unit_test_count_changes(slopes, VALUE_COUNT, sizeof(slopes[0]));
  failure_count += unit_test_size(SLOPES ": a refused call writes no slope", change_count, 0);
  return failure_count + unit_test_identical("unit_test_measure_slopes(): a refused call leaves the values", values, same_values, VALUE_COUNT);
}

/** {@inheritdoc} */
int run_slopes_unit_tests(void) {
  size_t failure_count = check_known_slopes();
  failure_count += check_error_of_step();
  failure_count += check_infinite_losses();
  failure_count += check_small_steps();
  failure_count += check_refusals();
  if (failure_count > 0) {
    printf("%zu checks of the slopes failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
