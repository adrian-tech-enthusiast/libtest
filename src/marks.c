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
 * @file marks.c
 * @brief Mark an array before a call, and count what the call has changed in it.
 */

#include <stdbool.h>
#include <stddef.h>
#include "../include/test_arrays.h"

/**
 * The byte of the mark. As a double, a float or an int, its repetition is a number that no
 * calculation of a test gives: -2.5e-127, -2.9e-16 and -1515870811.
 */
#define MARK 0xA5

/** {@inheritdoc} */
void unit_test_mark_values(void *values, size_t count, size_t value_size) {
  if (values == NULL) {
    return;
  }
  unsigned char *bytes = values;
  for (size_t i = 0; i < count * value_size; i++) {
    bytes[i] = MARK;
  }
}

/**
 * Tell whether a value still has its mark.
 *
 * @param const unsigned char *bytes
 *   The bytes of the value.
 * @param size_t size
 *   The number of its bytes.
 *
 * @return bool
 *   true when it has; otherwise false.
 */
static bool is_marked(const unsigned char *bytes, size_t size) {
  for (size_t i = 0; i < size; i++) {
    if (bytes[i] != MARK) {
      return false;
    }
  }
  return true;
}

/** {@inheritdoc} */
size_t unit_test_count_changes(const void *values, size_t count, size_t value_size) {
  if (values == NULL || count == 0 || value_size == 0) {
    return 1;
  }
  const unsigned char *bytes = values;
  size_t change_count = 0;
  for (size_t i = 0; i < count; i++) {
    change_count += is_marked(&bytes[i * value_size], value_size) ? 0 : 1;
  }
  return change_count;
}
