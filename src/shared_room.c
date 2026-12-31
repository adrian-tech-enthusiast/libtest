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
 * @file shared_room.c
 * @brief The room in which the arrays of a call stand, apart or two of them together, and what it
 *   has to hold after the call. shared_memory.c makes the calls in it.
 *
 * At the start of the room, each array has a part of its own, with a gap behind it. Then comes a
 * place for two arrays, where one can begin anywhere in the other one or stand right beside it.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"
#include "../include/test_arrays.h"
#include "../include/test_float.h"
#include "../include/test_long_double.h"
#include "shared_call.h"
#include "shared_room.h"

/**
 * The size of the room for two arrays, in arrays of the largest size: one in the middle, and
 * one before it or behind it.
 */
#define PAIR_PARTS 3

/**
 * How many numbers stay free behind an array. A function that writes behind it writes there.
 */
#define GAP 1

/** {@inheritdoc} */
struct shared_room unit_test_internal_start_room(const struct unit_test_shared_call *call) {
  struct shared_room room = {.call = call};
  room.number_size = unit_test_internal_find_number_size(call->number_type);
  for (size_t i = 0; i < call->array_count; i++) {
    size_t count = call->arrays[i].count;
    room.apart_count += count + GAP;
    room.largest_count = (count > room.largest_count) ? count : room.largest_count;
  }
  room.count = room.apart_count + (PAIR_PARTS * room.largest_count) + GAP;
  size_t room_size = room.count * room.number_size;
  room.numbers = malloc((2 * room_size) + (room.apart_count * room.number_size));
  if (room.numbers != NULL) {
    room.wanted = &room.numbers[room_size];
    room.results = &room.wanted[room_size];
  }
  return room;
}

/**
 * Write a number into the room.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param size_t place
 *   The place of the number in the room.
 * @param double number
 *   The number.
 */
static void write_number(const struct shared_room *room, size_t place, double number) {
  void *target = &room->numbers[place * room->number_size];
  if (room->call->number_type == UNIT_TEST_FLOAT) {
    float *float_target = target;
    *float_target = (float)number;
  } else if (room->call->number_type == UNIT_TEST_LONG_DOUBLE) {
    long double *long_target = target;
    *long_target = (long double)number;
  } else {
    double *double_target = target;
    *double_target = number;
  }
}

/**
 * Tell whether the room holds the number that it has to hold at a place.
 *
 * @param const struct shared_room *room
 *   The room, after the call.
 * @param size_t place
 *   The place of the number in the room.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool is_number_right(const struct shared_room *room, size_t place) {
  const void *actual = &room->numbers[place * room->number_size];
  const void *wanted = &room->wanted[place * room->number_size];
  if (room->call->number_type == UNIT_TEST_FLOAT) {
    const float *actual_float = actual;
    const float *wanted_float = wanted;
    return unit_test_is_same_numberf(*actual_float, *wanted_float);
  }
  if (room->call->number_type == UNIT_TEST_LONG_DOUBLE) {
    const long double *actual_long = actual;
    const long double *wanted_long = wanted;
    return unit_test_is_same_numberl(*actual_long, *wanted_long);
  }
  const double *actual_double = actual;
  const double *wanted_double = wanted;
  return unit_test_is_same_number(*actual_double, *wanted_double);
}

/**
 * Fill an array with numbers between 0 and 1, which depend on the array and the index only.
 *
 * @param const struct shared_room *room
 *   The room, with the start of the array.
 * @param size_t index
 *   The index of the array.
 */
static void fill_array(const struct shared_room *room, size_t index) {
  for (size_t i = 0; i < room->call->arrays[index].count; i++) {
    double divisor = (double)((i * UNIT_TEST_SHARED_MOST_ARRAYS) + index + 2);
    write_number(room, room->starts[index] + i, 1.0 / divisor);
  }
}

/** {@inheritdoc} */
void unit_test_internal_place_apart(struct shared_room *room) {
  // The bytes of a long double that are no part of its number get a value here, too.
  memset(room->numbers, 0, room->count * room->number_size);
  size_t start = 0;
  for (size_t i = 0; i < room->call->array_count; i++) {
    room->starts[i] = start;
    fill_array(room, i);
    start += room->call->arrays[i].count + GAP;
  }
}

/** {@inheritdoc} */
size_t unit_test_internal_find_owner(const struct shared_room *room, const struct placement *placement) {
  const struct unit_test_shared_array *arrays = room->call->arrays;
  size_t no_owner = room->call->array_count;
  if (placement->distance != 0) {
    return no_owner;
  }
  size_t owner = unit_test_internal_find_shared_array(room->call, arrays[placement->second].in_place_of);
  if (owner == placement->first) {
    return owner;
  }
  owner = unit_test_internal_find_shared_array(room->call, arrays[placement->first].in_place_of);
  return (owner == placement->second) ? owner : no_owner;
}

/** {@inheritdoc} */
void unit_test_internal_place_pair(struct shared_room *room, const struct placement *placement) {
  unit_test_internal_place_apart(room);
  size_t middle = room->apart_count + room->largest_count;
  room->starts[placement->first] = middle;
  room->starts[placement->second] = (size_t)((ptrdiff_t)middle + placement->distance);
  fill_array(room, placement->first);
  fill_array(room, placement->second);

  // In one place, the numbers that are read count.
  size_t owner = unit_test_internal_find_owner(room, placement);
  if (owner != room->call->array_count) {
    fill_array(room, owner);
  }
}

/** {@inheritdoc} */
void unit_test_internal_want_same_results(const struct shared_room *room) {
  size_t start = 0;
  for (size_t i = 0; i < room->call->array_count; i++) {
    const struct unit_test_shared_array *array = &room->call->arrays[i];
    if (array->is_written) {
      memcpy(&room->wanted[room->starts[i] * room->number_size], &room->results[start * room->number_size], array->count * room->number_size);
    }
    start += array->count + GAP;
  }
}

/** {@inheritdoc} */
void unit_test_internal_want_any_results(const struct shared_room *room) {
  for (size_t i = 0; i < room->call->array_count; i++) {
    const struct unit_test_shared_array *array = &room->call->arrays[i];
    size_t start = room->starts[i] * room->number_size;
    if (array->is_written) {
      memcpy(&room->wanted[start], &room->numbers[start], array->count * room->number_size);
    }
  }
}

/** {@inheritdoc} */
size_t unit_test_internal_find_wrong_number(const struct shared_room *room) {
  size_t place = 0;
  while (place < room->count && is_number_right(room, place)) {
    place++;
  }
  return place;
}

/** {@inheritdoc} */
size_t unit_test_internal_find_array_at(const struct shared_room *room, size_t place) {
  size_t found = room->call->array_count;
  for (size_t i = 0; i < room->call->array_count; i++) {
    bool is_inside = place >= room->starts[i] && place - room->starts[i] < room->call->arrays[i].count;

    // Where two arrays share the number, the one that is written is to blame.
    if (is_inside && (found == room->call->array_count || room->call->arrays[i].is_written)) {
      found = i;
    }
  }
  return found;
}
