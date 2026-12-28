/**
 * @file shared_memory.c
 * @brief Let each two arrays of a call share memory, and see what the call does: the check
 *   unit_test_shared_memory().
 *
 * shared_call.c refuses a wrong description first, and shared_room.c has the arrays.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"
#include "check.h"
#include "shared_call.h"
#include "shared_room.h"

/**
 * How many distances two arrays are tried with.
 */
#define DISTANCE_COUNT 7

/**
 * Make the call.
 *
 * @param const struct shared_room *room
 *   The room, with its arrays in their places. The copy of its numbers is made before the call.
 *
 * @return int
 *   0 when the call was taken; 1 when it was refused.
 */
static int run_call(const struct shared_room *room) {
  memcpy(room->wanted, room->numbers, room->count * room->number_size);
  void *arrays[SHARED_MOST_ARRAYS] = {NULL};
  for (size_t i = 0; i < room->call->array_count; i++) {
    arrays[i] = &room->numbers[room->starts[i] * room->number_size];
  }
  int status = room->call->run(arrays, room->call->context);
  return status != 0;
}

/**
 * Print which number is wrong after a call, as the end of a line.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param size_t place
 *   The place of the number in the room.
 * @param int is_refused
 *   1 when the call was refused, otherwise 0.
 */
static void print_wrong_number(const struct shared_room *room, size_t place, int is_refused) {
  size_t index = unit_test_internal_find_array_at(room, place);
  if (index == room->call->array_count) {
    printf("a number outside of its arrays has changed.\n");
    return;
  }
  const struct unit_test_shared_array *array = &room->call->arrays[index];
  printf("index %zu of %s ", place - room->starts[index], array->name);
  if (is_refused != 0 || array->is_written == 0) {
    printf("has changed.\n");
  } else {
    printf("isn't the same as with all arrays apart.\n");
  }
}

/**
 * Make the call with all arrays apart, and keep its results.
 *
 * @param struct shared_room *room
 *   The room.
 *
 * @return int
 *   0 when the call did right; otherwise 1.
 */
static int check_apart(struct shared_room *room) {
  unit_test_internal_place_apart(room);
  if (run_call(room) != 0) {
    printf("[Failed] %s: with all arrays apart, it is refused, and has to be taken.\n", room->call->name);
    return unit_test_internal_fail();
  }
  unit_test_internal_want_any_results(room);
  size_t wrong_place = unit_test_internal_find_wrong_number(room);
  if (wrong_place != room->count) {
    printf("[Failed] %s: with all arrays apart, it is taken, and ", room->call->name);
    print_wrong_number(room, wrong_place, 0);
    return unit_test_internal_fail();
  }
  memcpy(room->results, room->numbers, room->apart_count * room->number_size);
  return 0;
}

/**
 * Tell whether two arrays share a number, and aren't meant to stand in one place. Then the
 * numbers of one array stand in the other one.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return int
 *   1 when they do; otherwise 0.
 */
static int is_mixed(const struct shared_room *room, const struct placement *placement) {
  size_t owner = unit_test_internal_find_owner(room, placement);
  if (owner != room->call->array_count) {
    return 0;
  }
  ptrdiff_t first_count = (ptrdiff_t)room->call->arrays[placement->first].count;
  ptrdiff_t second_count = (ptrdiff_t)room->call->arrays[placement->second].count;
  return placement->distance > -second_count && placement->distance < first_count;
}

/**
 * Tell whether a call has to be refused: it would write into an array that it still reads, or
 * twice into one place.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return int
 *   1 when it has to; otherwise 0.
 */
static int needs_refusal(const struct shared_room *room, const struct placement *placement) {
  const struct unit_test_shared_array *arrays = room->call->arrays;
  if (arrays[placement->first].is_written == 0 && arrays[placement->second].is_written == 0) {
    return 0;
  }
  return is_mixed(room, placement);
}

/**
 * Print the start of the line of a failure, with the two arrays and how they stand.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 */
static void print_placement(const struct shared_room *room, const struct placement *placement) {
  const struct unit_test_shared_array *first = &room->call->arrays[placement->first];
  const struct unit_test_shared_array *second = &room->call->arrays[placement->second];
  printf("[Failed] %s: %s and %s: ", room->call->name, first->name, second->name);
  if (placement->distance == 0) {
    printf("with both in one place, ");
    return;
  }

  // The one that begins later stands in the other one, or right behind it.
  const struct unit_test_shared_array *later = (placement->distance > 0) ? second : first;
  const struct unit_test_shared_array *earlier = (placement->distance > 0) ? first : second;
  size_t index = (size_t)((placement->distance > 0) ? placement->distance : -placement->distance);
  if (index == earlier->count) {
    printf("with %s right behind %s, ", later->name, earlier->name);
  } else {
    printf("with %s at index %zu of %s, ", later->name, index, earlier->name);
  }
}

/**
 * Compare the room with what it has to hold after a call that was refused or taken rightly.
 *
 * @param const struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 * @param int is_refused
 *   1 when the call was refused, otherwise 0.
 *
 * @return int
 *   0 when each number is right. 1 when one isn't, and its line is printed.
 */
static int check_numbers(const struct shared_room *room, const struct placement *placement, int is_refused) {
  // A refused call leaves every number as it was, and that is wanted already.
  if (is_refused == 0) {
    if (is_mixed(room, placement)) {
      unit_test_internal_want_any_results(room);
    } else {
      unit_test_internal_want_same_results(room);
    }
  }
  size_t wrong_place = unit_test_internal_find_wrong_number(room);
  if (wrong_place == room->count) {
    return 0;
  }
  print_placement(room, placement);
  printf("it is %s, and ", (is_refused != 0) ? "refused" : "taken");
  print_wrong_number(room, wrong_place, is_refused);
  return unit_test_internal_fail();
}

/**
 * Make the call with two arrays at a distance. It prints a line for a failure only.
 *
 * @param struct shared_room *room
 *   The room.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return int
 *   0 when the call did right; otherwise 1.
 */
static int check_placement(struct shared_room *room, const struct placement *placement) {
  unit_test_internal_place_pair(room, placement);
  int is_refused = run_call(room);
  int is_refusal_wanted = needs_refusal(room, placement);
  if (is_refused == is_refusal_wanted) {
    return check_numbers(room, placement, is_refused);
  }
  print_placement(room, placement);
  printf("%s.\n", (is_refused != 0) ? "it is refused, and has to be taken" : "it is taken, and has to be refused");
  return unit_test_internal_fail();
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
 * @return int
 *   0 when the call did right with each distance; otherwise 1.
 */
static int check_pair(struct shared_room *room, size_t first, size_t second) {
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
  printf("[Passed] %s: %s and %s.\n", room->call->name, arrays[first].name, arrays[second].name);
  unit_test_internal_write_out();
  return 0;
}

/** {@inheritdoc} */
int unit_test_shared_memory(const struct unit_test_shared_call *call) {
  if (unit_test_internal_refuse_shared_call(call) != 0) {
    return 1;
  }
  struct shared_room room = unit_test_internal_start_room(call);
  if (room.numbers == NULL) {
    printf("[Failed] %s: no memory for its arrays.\n", call->name);
    return unit_test_internal_fail();
  }
  int failure_count = check_apart(&room);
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
