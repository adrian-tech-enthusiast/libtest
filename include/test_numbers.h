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
 * @brief Give a function planned numbers in the place of random ones.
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

#endif // TEST_NUMBERS_H
