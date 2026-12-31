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
 * @file test_float.h
 * @brief Compare a float with the one that is expected.
 *
 * Each function does the same as the one in test.h without the f at its end, and a failure shows
 * the digits of a float.
 */

#ifndef TEST_FLOAT_H
#define TEST_FLOAT_H

#include <stdbool.h>
#include <stddef.h>
#include "test.h"

/**
 * Compare a float with the one that is expected, as unit_test_value() does.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param float actual
 *   The number to check.
 * @param float expected
 *   What it has to be.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_valuef(const char *name, float actual, float expected);

/**
 * Compare a float with the one that is expected, as unit_test_close_value() does.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param struct unit_test_tolerance tolerance
 *   The largest difference that passes.
 * @param float actual
 *   The number to check.
 * @param float expected
 *   What it has to be.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_close_valuef(const char *name, struct unit_test_tolerance tolerance, float actual, float expected);

/**
 * Tell whether two floats are the same, as unit_test_is_same_number() does.
 *
 * @param float first
 *   One number.
 * @param float second
 *   The other number.
 *
 * @return bool
 *   true when they are the same.
 */
bool unit_test_is_same_numberf(float first, float second);

#endif // TEST_FLOAT_H
