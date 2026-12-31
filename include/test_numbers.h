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
 * @file test_numbers.h
 * @brief Give a function planned numbers in the place of random ones, and check the gradient that a
 *   backward pass has calculated.
 */

#ifndef TEST_NUMBERS_H
#define TEST_NUMBERS_H

#include <stddef.h>

/**
 * Numbers that stand in the place of random ones, so that a test knows what a function gets from
 * its generator.
 */
struct unit_test_planned_numbers {

  /**
   * The numbers, in their order.
   *
   * @var const double *numbers.
   */
  const double *numbers;

  /**
   * How many there are.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * How often a number was asked for. It starts at 0, and a test can look at it.
   *
   * @var size_t given_count.
   */
  size_t given_count;
};

/**
 * Give the next planned number. A function that takes a generator, as a function and its context,
 * gets this one and the numbers.
 *
 * After the last number it begins again with the first one.
 *
 * @param void *context
 *   The numbers: a struct unit_test_planned_numbers. Its given_count goes up by 1.
 *
 * @return double
 *   The number; "not a number" when there are no numbers, or a pointer is NULL.
 */
double unit_test_next_number(void *context);

/**
 * A function that calculates one number, mostly a loss, from the values that
 * unit_test_measure_slopes() moves.
 *
 * It finds the values in its context, and gives the same number for the same values each time:
 * a dropout needs the same draws in each call, and a training a learning rate of 0.
 *
 * @param void *context
 *   What the caller of unit_test_measure_slopes() has given.
 *
 * @return double
 *   The number; NAN when it can't be calculated.
 */
typedef double (*unit_test_loss_function)(void *context);

/**
 * Measure how a loss changes with each of some values, to check the gradient that a backward
 * pass has calculated: unit_test_array() compares the two.
 *
 * Each value is moved by one step and by two steps, up and down, and gets its own number back.
 * The slope comes from these four losses. Its error shrinks with the fourth power of the step.
 * But a very small step loses digits: with values around 1, 1e-4 is a good step, and with 1e-6
 * the error is about a hundred times as large.
 *
 *   int status = unit_test_measure_slopes(weights, count, 1e-4, calculate_loss, &network, slopes);
 *   failure_count += unit_test_report("the slopes", status == 0, "can be measured");
 *   failure_count += unit_test_array("the gradient", gradient, slopes, count, 1e-8);
 *
 * A function with a kink, such as max(0, x), has no slope there: no value may lie within two
 * steps of it.
 *
 * @param double *values
 *   The values: weights, or an input. The loss function reads them here.
 * @param size_t count
 *   How many values there are, at least 1.
 * @param double step
 *   How far a value is moved: more than 0, and finite.
 * @param unit_test_loss_function calculate_loss
 *   Calculates the loss. When it also writes a gradient, as a training does, that has to be
 *   another array than the one that is checked, or a copy is checked.
 * @param void *context
 *   What it gets with each call.
 * @param double *slopes_out
 *   Receives a slope for each value.
 *
 * @return int
 *   0 on success. 1 when a slope isn't finite, because a loss is an infinity or NAN, or because
 *   the step is too small to move its value, such as 1e-4 at 1e13; the slope is NAN then, and the
 *   others are right. Also 1 when there is no value, the step is wrong, or a pointer
 *   other than the context is NULL; nothing is written then.
 */
int unit_test_measure_slopes(double *values, size_t count, double step, unit_test_loss_function calculate_loss, void *context, double *slopes_out);

#endif // TEST_NUMBERS_H
