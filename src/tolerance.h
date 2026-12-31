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
 * @file tolerance.h
 * @brief What a tolerance lets pass, and what the line of a failure says about it.
 */

#ifndef TOLERANCE_H
#define TOLERANCE_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/test.h"

/**
 * The room for what a line says about a tolerance, and a zero byte.
 */
#define UNIT_TEST_TOLERANCE_SIZE 64

/**
 * Print a failure when a tolerance can't decide anything. With an infinite one, every number would
 * be close.
 *
 * @param const char *name
 *   The name of the check.
 * @param const struct unit_test_tolerance *tolerance
 *   Its tolerance.
 *
 * @return size_t
 *   0 when both parts of it are finite numbers from 0 up; otherwise 1.
 */
size_t unit_test_internal_refuse_tolerance(const char *name, const struct unit_test_tolerance *tolerance);

/**
 * Tell whether a tolerance lets a difference pass.
 *
 * @param const struct unit_test_tolerance *tolerance
 *   The tolerance.
 * @param long double difference
 *   The difference between a number and the expected one, without its sign.
 * @param long double expected
 *   The expected number.
 *
 * @return bool
 *   true when it does. false when it doesn't, also for a tolerance that has to be refused.
 */
bool unit_test_internal_is_allowed(const struct unit_test_tolerance *tolerance, long double difference, long double expected);

/**
 * Write what the line of a failure says about a tolerance, such as ", within 0.5".
 *
 * @param char shown[UNIT_TEST_TOLERANCE_SIZE]
 *   Receives it with a zero byte: "" when no difference is allowed.
 * @param const struct unit_test_tolerance *tolerance
 *   The tolerance.
 * @param long double expected
 *   The expected number.
 * @param int precision
 *   How many digits it gets, as many as the numbers beside it: LDBL_DECIMAL_DIG at most.
 */
void unit_test_internal_show_tolerance(char shown[UNIT_TEST_TOLERANCE_SIZE], const struct unit_test_tolerance *tolerance, long double expected, int precision);

#endif // TOLERANCE_H
