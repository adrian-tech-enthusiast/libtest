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
 * @file shared_call.c
 * @brief The description of a call whose arrays share memory, and what can be wrong with it.
 *   shared_memory.c asks before it makes the call.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../include/test_arrays.h"
#include "check.h"
#include "shared_call.h"

/**
 * The most numbers of an array. All arrays, the place for two of them, and the copies of both
 * need less than 100 times as many, so a size_t can count their bytes.
 */
#define MOST_NUMBERS (SIZE_MAX / sizeof(long double) / 100)

/** {@inheritdoc} */
size_t unit_test_internal_find_number_size(enum unit_test_number_type type) {
  switch (type) {
    case UNIT_TEST_DOUBLE:
      return sizeof(double);
    case UNIT_TEST_FLOAT:
      return sizeof(float);
    case UNIT_TEST_LONG_DOUBLE:
      return sizeof(long double);
    default:
      return 0;
  }
}

/** {@inheritdoc} */
size_t unit_test_internal_find_shared_array(const struct unit_test_shared_call *call, const char *name) {
  size_t index = 0;
  while (index < call->array_count) {
    if (name != NULL && strcmp(call->arrays[index].name, name) == 0) {
      return index;
    }
    index++;
  }
  return index;
}

/**
 * Find what is wrong in the description of an array. Every array has a name already.
 *
 * @param const struct unit_test_shared_call *call
 *   The call.
 * @param size_t index
 *   The index of the array.
 *
 * @return const char*
 *   What is wrong; NULL when nothing is.
 */
static const char* find_array_mistake(const struct unit_test_shared_call *call, size_t index) {
  const struct unit_test_shared_array *array = &call->arrays[index];
  if (array->count == 0 || array->count > MOST_NUMBERS) {
    return "an array has no numbers, or too many";
  }
  size_t same_name = unit_test_internal_find_shared_array(call, array->name);
  if (same_name != index) {
    return "two arrays have one name";
  }
  size_t owner = unit_test_internal_find_shared_array(call, array->in_place_of);
  if (array->in_place_of != NULL && (owner == call->array_count || owner == index)) {
    return "an array stands in the place of one that isn't there";
  }
  return NULL;
}

/**
 * Tell whether every array has a name.
 *
 * @param const struct unit_test_shared_call *call
 *   The call.
 *
 * @return bool
 *   true when it has; otherwise false.
 */
static bool has_every_name(const struct unit_test_shared_call *call) {
  for (size_t i = 0; i < call->array_count; i++) {
    if (call->arrays[i].name == NULL) {
      return false;
    }
  }
  return true;
}

/**
 * Find what is wrong in the description of a call.
 *
 * @param const struct unit_test_shared_call *call
 *   The call, which has a name.
 *
 * @return const char*
 *   What is wrong; NULL when nothing is.
 */
static const char* find_call_mistake(const struct unit_test_shared_call *call) {
  if (call->run == NULL || call->arrays == NULL) {
    return "it has no function, or no arrays";
  }
  if (call->array_count < 2 || call->array_count > UNIT_TEST_SHARED_MOST_ARRAYS) {
    return "it needs 2 to 16 arrays";
  }
  size_t number_size = unit_test_internal_find_number_size(call->number_type);
  if (number_size == 0) {
    return "the type of its numbers isn't known";
  }
  if (!has_every_name(call)) {
    return "an array has no name";
  }
  size_t written_count = 0;
  for (size_t i = 0; i < call->array_count; i++) {
    const char *mistake = find_array_mistake(call, i);
    if (mistake != NULL) {
      return mistake;
    }
    written_count += call->arrays[i].is_written ? 1 : 0;
  }
  return (written_count == 0) ? "it writes no array" : NULL;
}

/** {@inheritdoc} */
size_t unit_test_internal_refuse_shared_call(const struct unit_test_shared_call *call) {
  if (call == NULL || call->name == NULL) {
    return unit_test_internal_fail_with("unit_test_shared_memory(): the call is NULL, or has no name");
  }
  const char *mistake = find_call_mistake(call);
  if (mistake != NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: %s.\n", start->case_name, start->case_end, call->name, mistake);
    return unit_test_internal_fail();
  }
  return 0;
}
