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
 * @file slopes.c
 * @brief Measure how a loss changes with each of some values, to check a gradient.
 *
 * The slope at a place is the difference between two losses near it, divided by the way between
 * them. Two more losses, twice as far away, take the largest part of the error out of it.
 */

#include <math.h>
#include <stddef.h>
#include "../include/test_numbers.h"

/**
 * Calculate the loss with another number in the place of a value.
 *
 * @param double *value
 *   The value. It keeps the number.
 * @param double number
 *   The number.
 * @param unit_test_loss_function calculate_loss
 *   Calculates the loss.
 * @param void *context
 *   What it gets.
 *
 * @return double
 *   The loss.
 */
static double find_loss_at(double *value, double number, unit_test_loss_function calculate_loss, void *context) {
  *value = number;
  return calculate_loss(context);
}

/**
 * Measure how the loss changes with one value, which has its own number again at the end.
 *
 * @param double *value
 *   The value.
 * @param double step
 *   How far it is moved.
 * @param unit_test_loss_function calculate_loss
 *   Calculates the loss.
 * @param void *context
 *   What it gets.
 *
 * @return double
 *   The slope; it isn't finite when a loss isn't.
 */
static double measure_slope(double *value, double step, unit_test_loss_function calculate_loss, void *context) {
  double number = *value;
  double number_above = number + step;
  double number_below = number - step;

  // A step that moves nothing gives the same loss each time, and that would look like a slope of 0.
  if (number_above == number || number_below == number) {
    return (double)NAN;
  }
  double loss_above = find_loss_at(value, number_above, calculate_loss, context);
  double loss_below = find_loss_at(value, number_below, calculate_loss, context);
  double loss_far_above = find_loss_at(value, number + (2.0 * step), calculate_loss, context);
  double loss_far_below = find_loss_at(value, number - (2.0 * step), calculate_loss, context);
  *value = number;
  double near_difference = loss_above - loss_below;
  double far_difference = loss_far_above - loss_far_below;

  // The third power of the step falls out of this sum, and the fourth one is the first that stays.
  return ((8.0 * near_difference) - far_difference) / (12.0 * step);
}

/** {@inheritdoc} */
int unit_test_measure_slopes(double *values, size_t count, double step, unit_test_loss_function calculate_loss, void *context, double *slopes_out) {
  if (values == NULL || calculate_loss == NULL || slopes_out == NULL) {
    return 1;
  }

  // "Not a number" isn't above 0 either.
  if (count == 0 || !(step > 0.0) || !isfinite(step)) {
    return 1;
  }
  int status = 0;
  for (size_t i = 0; i < count; i++) {
    slopes_out[i] = measure_slope(&values[i], step, calculate_loss, context);
    status = isfinite(slopes_out[i]) ? status : 1;
  }
  return status;
}
