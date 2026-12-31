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
 * @file shared_call.h
 * @brief The description of a call whose arrays share memory, and what can be wrong with it.
 */

#ifndef SHARED_CALL_H
#define SHARED_CALL_H

#include <stddef.h>
#include "../include/test_arrays.h"

/**
 * The most arrays of a call.
 */
#define UNIT_TEST_SHARED_MOST_ARRAYS 16

/**
 * Find how many bytes a number of a call has.
 *
 * @param enum unit_test_number_type type
 *   The type of the numbers.
 *
 * @return size_t
 *   The number of bytes; 0 for a type that isn't known.
 */
size_t unit_test_internal_find_number_size(enum unit_test_number_type type);

/**
 * Find an array by its name.
 *
 * @param const struct unit_test_shared_call *call
 *   The call.
 * @param const char *name
 *   The name, or NULL.
 *
 * @return size_t
 *   The index of the first array with this name; the number of arrays when there is none.
 */
size_t unit_test_internal_find_shared_array(const struct unit_test_shared_call *call, const char *name);

/**
 * Print a failure when the description of a call is wrong.
 *
 * @param const struct unit_test_shared_call *call
 *   The call, or NULL.
 *
 * @return size_t
 *   0 when it is right; otherwise 1.
 */
size_t unit_test_internal_refuse_shared_call(const struct unit_test_shared_call *call);

#endif // SHARED_CALL_H
