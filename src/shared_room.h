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
 * @file shared_room.h
 * @brief The room in which the arrays of a call stand, apart or two of them together, and what it
 *   has to hold after the call.
 */

#ifndef SHARED_ROOM_H
#define SHARED_ROOM_H

#include <stddef.h>
#include "../include/test_arrays.h"
#include "shared_call.h"

/**
 * The room for all arrays of a call. All counts and starts are in numbers, not in bytes.
 */
struct shared_room {

  /**
   * The call.
   *
   * @var const struct unit_test_shared_call *call.
   */
  const struct unit_test_shared_call *call;

  /**
   * How many bytes a number has.
   *
   * @var size_t number_size.
   */
  size_t number_size;

  /**
   * How many numbers the first part of the room has: all arrays with their gaps.
   *
   * @var size_t apart_count.
   */
  size_t apart_count;

  /**
   * How many numbers the largest array has.
   *
   * @var size_t largest_count.
   */
  size_t largest_count;

  /**
   * How many numbers the room has.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The numbers of the room, which the call reads and writes.
   *
   * @var unsigned char *numbers.
   */
  unsigned char *numbers;

  /**
   * What they have to be after the call.
   *
   * @var unsigned char *wanted.
   */
  unsigned char *wanted;

  /**
   * What the numbers of the first part were after the call with all arrays apart.
   *
   * @var unsigned char *results.
   */
  unsigned char *results;

  /**
   * Where each array begins in the room.
   *
   * @var size_t starts[UNIT_TEST_SHARED_MOST_ARRAYS].
   */
  size_t starts[UNIT_TEST_SHARED_MOST_ARRAYS];
};

/**
 * Two arrays of a call, and how they stand.
 */
struct placement {

  /**
   * The index of the one array.
   *
   * @var size_t first.
   */
  size_t first;

  /**
   * The index of the other array.
   *
   * @var size_t second.
   */
  size_t second;

  /**
   * How many numbers behind the start of the first array the second one begins; below 0, it
   * begins before it.
   *
   * @var ptrdiff_t distance.
   */
  ptrdiff_t distance;
};

/**
 * Take the memory of a room: its numbers, a copy of them, and the results.
 *
 * @param const struct unit_test_shared_call *call
 *   The call, whose description is right.
 *
 * @return struct shared_room
 *   The room. Its numbers are NULL when the memory is missing; otherwise the caller frees
 *   them, and nothing else.
 */
struct shared_room unit_test_internal_start_room(const struct unit_test_shared_call *call);

/**
 * Give each array its own part of the room, and fill it.
 *
 * @param struct shared_room *room
 *   The room.
 */
void unit_test_internal_place_apart(struct shared_room *room);

/**
 * Find which of two arrays gives its place to the other one.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return size_t
 *   The index of the array whose numbers are read in the one place. The number of arrays when
 *   the two don't stand in one place, or may not stand there.
 */
size_t unit_test_internal_find_owner(const struct shared_room *room, const struct placement *placement);

/**
 * Let two arrays stand with their distance, and all others apart, and fill them.
 *
 * @param struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 */
void unit_test_internal_place_pair(struct shared_room *room, const struct placement *placement);

/**
 * Want the results of the call with all arrays apart in each array that is written.
 *
 * @param const struct shared_room *room
 *   The room.
 */
void unit_test_internal_want_same_results(const struct shared_room *room);

/**
 * Take what the call wrote as right, because nothing says what it has to be.
 *
 * @param const struct shared_room *room
 *   The room.
 */
void unit_test_internal_want_any_results(const struct shared_room *room);

/**
 * Find the first number of the room that isn't what it has to be.
 *
 * @param const struct shared_room *room
 *   The room, after the call.
 *
 * @return size_t
 *   Its place in the room; the size of the room when each number is right.
 */
size_t unit_test_internal_find_wrong_number(const struct shared_room *room);

/**
 * Find the array to which a number of the room belongs.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param size_t place
 *   The place of the number in the room.
 *
 * @return size_t
 *   The index of the array; the number of arrays when it belongs to none.
 */
size_t unit_test_internal_find_array_at(const struct shared_room *room, size_t place);

#endif // SHARED_ROOM_H
