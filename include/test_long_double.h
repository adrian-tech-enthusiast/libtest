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
 * @file test_long_double.h
 * @brief Compare a long double with the one that is expected.
 *
 * Each comparison does the same as the one in test.h without the l at its end. There is none for
 * the bits of two arrays, because some bytes of a long double are no part of the number.
 *
 * Valgrind calculates with 64 bits here, and the largest long double is an infinity there.
 */

#ifndef TEST_LONG_DOUBLE_H
#define TEST_LONG_DOUBLE_H

#include <stdbool.h>
#include <stddef.h>
#include "test.h"

/**
 * Compare a long double with the one that is expected, as unit_test_value() does.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param long double actual
 *   The number to check.
 * @param long double expected
 *   What it has to be.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_valuel(const char *name, long double actual, long double expected);

/**
 * Compare a long double with the one that is expected, as unit_test_close_value() does.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param struct unit_test_tolerance tolerance
 *   The largest difference that passes.
 * @param long double actual
 *   The number to check.
 * @param long double expected
 *   What it has to be.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_close_valuel(const char *name, struct unit_test_tolerance tolerance, long double actual, long double expected);

/**
 * Tell whether two long doubles are the same, as unit_test_is_same_number() does. memcmp() can't
 * tell this, because some of their bytes are no part of the number.
 *
 * @param long double first
 *   One number.
 * @param long double second
 *   The other number.
 *
 * @return bool
 *   true when they are the same.
 */
bool unit_test_is_same_numberl(long double first, long double second);

/**
 * Tell whether a long double is close to the expected one, as unit_test_is_close() does.
 *
 * @param struct unit_test_tolerance tolerance
 *   The largest difference that is close.
 * @param long double actual
 *   The number to check.
 * @param long double expected
 *   What it has to be.
 *
 * @return bool
 *   true when it is close. false when it isn't, also for a tolerance that the check refuses.
 */
bool unit_test_is_closel(struct unit_test_tolerance tolerance, long double actual, long double expected);

/**
 * Give the distance from 1 to the next long double, as the program really calculates.
 *
 * Mostly this is LDBL_EPSILON. Valgrind calculates a long double with the digits of a double, and
 * there it is DBL_EPSILON. So a test can ask for the digits that are there, and leave out a check
 * that needs more:
 *
 *   bool has_long_digits = (unit_test_long_double_epsilon() < DBL_EPSILON);
 *
 * @return double
 *   The distance.
 */
double unit_test_long_double_epsilon(void);

#endif // TEST_LONG_DOUBLE_H
