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
 * @file shared_memory.c
 * @brief Let each two arrays of a call share memory, and see what the call does: the check
 *   unit_test_shared_memory().
 *
 * shared_call.c refuses a wrong description first, and shared_room.c has the arrays.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test_arrays.h"
#include "check.h"
#include "shared_call.h"
#include "shared_room.h"

/**
 * How many distances two arrays are tried with.
 */
#define DISTANCE_COUNT 7

/**
 * The room for the words of a place that stand between two names. The longest ones are
 * " at index ", a number and " of ".
 */
#define BETWEEN_SIZE 40

/**
 * The words of a line that say where something stands, in three parts. An array may have a name
 * of any length, so a part that can be a name points to it.
 */
struct place_words {

  /**
   * The first words, such as the name of an array.
   *
   * @var const char *start.
   */
  const char *start;

  /**
   * The words behind them, such as " at index 3 of ".
   *
   * @var char between[BETWEEN_SIZE].
   */
  char between[BETWEEN_SIZE];

  /**
   * The name of the array at the end, or an empty text.
   *
   * @var const char *end.
   */
  const char *end;
};

/**
 * What a call has to do when two of its arrays stand together. unit_test_shared_memory() has the
 * same rules in its header, in the same order.
 */
enum wanted_outcome {

  /**
   * It is refused, and leaves every number as it was.
   */
  OUTCOME_REFUSED,

  /**
   * It is taken. Nothing says which numbers it has to write: it reads others than with all arrays
   * apart.
   */
  OUTCOME_TAKEN,

  /**
   * It is taken, and writes the same numbers as with all arrays apart.
   */
  OUTCOME_SAME_RESULTS,
};

/**
 * Make the call, and tell whether the function refuses it.
 *
 * @param const struct shared_room *room
 *   The room, with its arrays in their places. The copy of its numbers is made before the call.
 *
 * @return bool
 *   true when the call was refused; false when it was taken.
 */
static bool is_call_refused(const struct shared_room *room) {
  memcpy(room->wanted, room->numbers, room->count * room->number_size);
  void *arrays[UNIT_TEST_SHARED_MOST_ARRAYS] = {NULL};
  for (size_t i = 0; i < room->call->array_count; i++) {
    arrays[i] = &room->numbers[room->starts[i] * room->number_size];
  }
  return !room->call->run(arrays, room->call->context);
}

/**
 * Find the words for a number that is wrong after a call.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param size_t place
 *   The place of the number in the room.
 *
 * @return struct place_words
 *   The words, such as "index 3 of the sums".
 */
static struct place_words name_number(const struct shared_room *room, size_t place) {
  size_t index = unit_test_internal_find_array_at(room, place);
  if (index == room->call->array_count) {
    return (struct place_words){.start = "a number", .between = " outside of its arrays", .end = ""};
  }
  struct place_words words = {.start = "index", .end = room->call->arrays[index].name};

  // BETWEEN_SIZE has room for each number.
  (void)snprintf(words.between, BETWEEN_SIZE, " %zu of ", place - room->starts[index]);
  return words;
}

/**
 * Find the words for what is wrong with a number after a call.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param size_t place
 *   The place of the number in the room.
 * @param bool is_refused
 *   true when the call was refused, otherwise false.
 *
 * @return const char*
 *   The words.
 */
static const char* describe_change(const struct shared_room *room, size_t place, bool is_refused) {
  size_t index = unit_test_internal_find_array_at(room, place);
  bool is_input = index == room->call->array_count || !room->call->arrays[index].is_written;
  return (is_refused || is_input) ? "has changed" : "isn't the same as with all arrays apart";
}

/**
 * Make the call with all arrays apart, and keep its results.
 *
 * @param struct shared_room *room
 *   The room.
 *
 * @return size_t
 *   0 when the call did right; otherwise 1.
 */
static size_t check_apart(struct shared_room *room) {
  unit_test_internal_place_apart(room);
  if (is_call_refused(room)) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: with all arrays apart, it is refused, and has to be taken.\n", start->case_name, start->case_end, room->call->name);
    return unit_test_internal_fail();
  }
  unit_test_internal_want_any_results(room);
  size_t wrong_place = unit_test_internal_find_wrong_number(room);
  if (wrong_place != room->count) {
    const struct place_words number = name_number(room, wrong_place);
    const char *change = describe_change(room, wrong_place, false);
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: with all arrays apart, it is taken, and %s%s%s %s.\n", start->case_name, start->case_end, room->call->name, number.start, number.between, number.end, change);
    return unit_test_internal_fail();
  }
  memcpy(room->results, room->numbers, room->apart_count * room->number_size);
  return 0;
}

/**
 * Find what a call has to do when two of its arrays stand at a distance.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return enum wanted_outcome
 *   What it has to do.
 */
static enum wanted_outcome find_wanted_outcome(const struct shared_room *room, const struct placement *placement) {
  const struct unit_test_shared_array *first = &room->call->arrays[placement->first];
  const struct unit_test_shared_array *second = &room->call->arrays[placement->second];
  bool do_share = placement->distance > -(ptrdiff_t)second->count && placement->distance < (ptrdiff_t)first->count;

  // In one place, and in_place_of allows it.
  size_t owner = unit_test_internal_find_owner(room, placement);
  bool is_allowed = (owner != room->call->array_count);
  bool is_mixed = do_share && !is_allowed;
  if (is_mixed && (first->is_written || second->is_written)) {
    return OUTCOME_REFUSED;
  }
  if (is_mixed) {
    return OUTCOME_TAKEN;
  }
  return OUTCOME_SAME_RESULTS;
}

/**
 * Find the words for how two arrays stand.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return struct place_words
 *   The words, such as "the sums at index 3 of the numbers".
 */
static struct place_words name_placement(const struct shared_room *room, const struct placement *placement) {
  if (placement->distance == 0) {
    return (struct place_words){.start = "both", .between = " in one place", .end = ""};
  }

  // The one that begins later stands in the other one, or right behind it.
  const struct unit_test_shared_array *first = &room->call->arrays[placement->first];
  const struct unit_test_shared_array *second = &room->call->arrays[placement->second];
  const struct unit_test_shared_array *later = (placement->distance > 0) ? second : first;
  const struct unit_test_shared_array *earlier = (placement->distance > 0) ? first : second;
  size_t index = (size_t)((placement->distance > 0) ? placement->distance : -placement->distance);
  struct place_words words = {.start = later->name, .between = " right behind ", .end = earlier->name};
  if (index != earlier->count) {
    // BETWEEN_SIZE has room for each number.
    (void)snprintf(words.between, BETWEEN_SIZE, " at index %zu of ", index);
  }
  return words;
}

/**
 * Print the failure of a call with two arrays at a distance.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 * @param bool is_refused
 *   true when the call was refused, otherwise false. The other one was wanted.
 *
 * @return size_t
 *   Always 1, the result of such a check.
 */
static size_t fail_answer(const struct shared_room *room, const struct placement *placement, bool is_refused) {
  const struct unit_test_shared_array *arrays = room->call->arrays;
  const struct place_words words = name_placement(room, placement);
  const char *answer = is_refused ? "it is refused, and has to be taken" : "it is taken, and has to be refused";
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: %s and %s: with %s%s%s, %s.\n", start->case_name, start->case_end, room->call->name, arrays[placement->first].name, arrays[placement->second].name, words.start, words.between, words.end, answer);
  return unit_test_internal_fail();
}

/**
 * Print the failure of a call that gave the right answer, and left a wrong number.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 * @param bool is_refused
 *   true when the call was refused, otherwise false.
 * @param size_t wrong_place
 *   The place of the number in the room.
 *
 * @return size_t
 *   Always 1, the result of such a check.
 */
static size_t fail_number(const struct shared_room *room, const struct placement *placement, bool is_refused, size_t wrong_place) {
  const struct unit_test_shared_array *arrays = room->call->arrays;
  const struct place_words words = name_placement(room, placement);
  const struct place_words number = name_number(room, wrong_place);
  const char *answer = is_refused ? "refused" : "taken";
  const char *change = describe_change(room, wrong_place, is_refused);
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: %s and %s: with %s%s%s, it is %s, and %s%s%s %s.\n", start->case_name, start->case_end, room->call->name, arrays[placement->first].name, arrays[placement->second].name, words.start, words.between, words.end, answer, number.start, number.between, number.end, change);
  return unit_test_internal_fail();
}

/**
 * Compare the room with what it has to hold after a call that did what it had to do.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 * @param enum wanted_outcome outcome
 *   What the call had to do.
 *
 * @return size_t
 *   0 when each number is right. 1 when one isn't, and its line is printed.
 */
static size_t check_numbers(const struct shared_room *room, const struct placement *placement, enum wanted_outcome outcome) {
  // A refused call leaves every number as it was, and that is wanted already.
  if (outcome == OUTCOME_TAKEN) {
    unit_test_internal_want_any_results(room);
  }
  if (outcome == OUTCOME_SAME_RESULTS) {
    unit_test_internal_want_same_results(room);
  }
  size_t wrong_place = unit_test_internal_find_wrong_number(room);
  if (wrong_place == room->count) {
    return 0;
  }
  return fail_number(room, placement, outcome == OUTCOME_REFUSED, wrong_place);
}

/**
 * Make the call with two arrays at a distance. It prints a line for a failure only.
 *
 * @param struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return size_t
 *   0 when the call did right; otherwise 1.
 */
static size_t check_placement(struct shared_room *room, const struct placement *placement) {
  unit_test_internal_place_pair(room, placement);
  bool is_refused = is_call_refused(room);
  enum wanted_outcome outcome = find_wanted_outcome(room, placement);
  bool is_refusal_wanted = (outcome == OUTCOME_REFUSED);
  if (is_refused != is_refusal_wanted) {
    return fail_answer(room, placement, is_refused);
  }
  return check_numbers(room, placement, outcome);
}

/**
 * Try two arrays with each distance that can make a difference, and print the line of the two.
 *
 * @param struct shared_room *room
 *   The room.
 * @param size_t first
 *   The index of the one array.
 * @param size_t second
 *   The index of the other array.
 *
 * @return size_t
 *   0 when the call did right with each distance; otherwise 1.
 */
static size_t check_pair(struct shared_room *room, size_t first, size_t second) {
  const struct unit_test_shared_array *arrays = room->call->arrays;
  ptrdiff_t first_count = (ptrdiff_t)arrays[first].count;
  ptrdiff_t second_count = (ptrdiff_t)arrays[second].count;

  // One place, one number behind the other start, one number in common, and side by side.
  const ptrdiff_t distances[DISTANCE_COUNT] = {0, 1, -1, first_count - 1, 1 - second_count, first_count, -second_count};
  for (size_t i = 0; i < DISTANCE_COUNT; i++) {
    const struct placement placement = {.first = first, .second = second, .distance = distances[i]};
    if (check_placement(room, &placement) != 0) {
      return 1;
    }
  }
  if (unit_test_internal_refuse_case(room->call->name) != 0) {
    return 1;
  }
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Passed] %s%s%s: %s and %s.\n", start->case_name, start->case_end, room->call->name, arrays[first].name, arrays[second].name);
  unit_test_internal_write_out();
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_shared_memory(const struct unit_test_shared_call *call) {
  if (unit_test_internal_refuse_shared_call(call) != 0) {
    return 1;
  }
  struct shared_room room = unit_test_internal_start_room(call);
  if (room.numbers == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: no memory for its arrays.\n", start->case_name, start->case_end, call->name);
    return unit_test_internal_fail();
  }
  size_t failure_count = check_apart(&room);
  if (failure_count == 0) {
    for (size_t second = 1; second < call->array_count; second++) {
      for (size_t first = 0; first < second; first++) {
        failure_count += check_pair(&room, first, second);
      }
    }
  }
  free(room.numbers);
  return failure_count;
}
