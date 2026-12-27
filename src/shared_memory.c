/**
 * @file shared_memory.c
 * @brief Let each two arrays of a call share memory, and see what the call does.
 *
 * All arrays stand in one room. At its start, each one has a part of its own, with a gap behind
 * it. Then comes a place for two arrays, where one can begin anywhere in the other one or stand
 * right beside it.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"
#include "check.h"

/**
 * The most arrays of a call.
 */
#define MOST_ARRAYS 16

/**
 * The size of the room for two arrays, in arrays of the largest size: one in the middle, and
 * one before it or behind it.
 */
#define PAIR_PARTS 3

/**
 * How many numbers stay free behind an array. A function that writes behind it writes there.
 */
#define GAP 1

/**
 * How many distances two arrays are tried with.
 */
#define DISTANCE_COUNT 7

/**
 * What one run of unit_test_shared_memory() has to give each of its helpers. All counts and
 * starts are in numbers, not in bytes.
 */
struct shared_run {

  /**
   * The call.
   *
   * @var const struct unit_test_array_call *call.
   */
  const struct unit_test_array_call *call;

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
   * @var size_t room_count.
   */
  size_t room_count;

  /**
   * The room, in which the call works.
   *
   * @var unsigned char *room.
   */
  unsigned char *room;

  /**
   * What the room has to hold after the call.
   *
   * @var unsigned char *wanted.
   */
  unsigned char *wanted;

  /**
   * What the first part of the room held after the call with all arrays apart.
   *
   * @var unsigned char *results.
   */
  unsigned char *results;

  /**
   * Where each array begins in the room.
   *
   * @var size_t starts[MOST_ARRAYS].
   */
  size_t starts[MOST_ARRAYS];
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
 * Find how many bytes a number of a call has.
 *
 * @param enum unit_test_number_type type
 *   The type of the numbers.
 *
 * @return size_t
 *   The number of bytes; 0 for a type that isn't known.
 */
static size_t find_number_size(enum unit_test_number_type type) {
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

/**
 * Find an array by its name.
 *
 * @param const struct unit_test_array_call *call
 *   The call.
 * @param const char *name
 *   The name, or NULL.
 *
 * @return size_t
 *   The index of the first array with this name; the number of arrays when there is none.
 */
static size_t find_array(const struct unit_test_array_call *call, const char *name) {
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
 * @param const struct unit_test_array_call *call
 *   The call.
 * @param size_t index
 *   The index of the array.
 *
 * @return const char*
 *   What is wrong; NULL when nothing is.
 */
static const char *find_array_mistake(const struct unit_test_array_call *call, size_t index) {
  const struct unit_test_call_array *array = &call->arrays[index];
  // So many numbers that no size_t could count the bytes of the room and its copies.
  size_t most_numbers = SIZE_MAX / sizeof(long double) / (size_t)(4 * (MOST_ARRAYS + PAIR_PARTS));
  if (array->count == 0 || array->count > most_numbers) {
    return "an array has no numbers, or too many";
  }
  size_t same_name = find_array(call, array->name);
  if (same_name != index) {
    return "two arrays have one name";
  }
  size_t owner = find_array(call, array->in_place_of);
  if (array->in_place_of != NULL && (owner == call->array_count || owner == index)) {
    return "an array stands in the place of one that isn't there";
  }
  return NULL;
}

/**
 * Tell whether every array has a name.
 *
 * @param const struct unit_test_array_call *call
 *   The call.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
static int has_every_name(const struct unit_test_array_call *call) {
  for (size_t i = 0; i < call->array_count; i++) {
    if (call->arrays[i].name == NULL) {
      return 0;
    }
  }
  return 1;
}

/**
 * Find what is wrong in the description of a call.
 *
 * @param const struct unit_test_array_call *call
 *   The call, which has a name.
 *
 * @return const char*
 *   What is wrong; NULL when nothing is.
 */
static const char *find_call_mistake(const struct unit_test_array_call *call) {
  if (call->run == NULL || call->arrays == NULL) {
    return "it has no function, or no arrays";
  }
  if (call->array_count < 2 || call->array_count > MOST_ARRAYS) {
    return "it needs 2 to 16 arrays";
  }
  size_t number_size = find_number_size(call->number_type);
  if (number_size == 0) {
    return "the type of its numbers isn't known";
  }
  if (!has_every_name(call)) {
    return "an array has no name";
  }
  int written_count = 0;
  for (size_t i = 0; i < call->array_count; i++) {
    const char *mistake = find_array_mistake(call, i);
    if (mistake != NULL) {
      return mistake;
    }
    written_count += (call->arrays[i].is_written != 0) ? 1 : 0;
  }
  return (written_count == 0) ? "it writes no array" : NULL;
}

/**
 * Print a failure when the description of a call is wrong.
 *
 * @param const struct unit_test_array_call *call
 *   The call, or NULL.
 *
 * @return int
 *   0 when it is right; otherwise 1.
 */
static int refuse_call(const struct unit_test_array_call *call) {
  if (call == NULL || call->name == NULL) {
    printf("[Failed] unit_test_shared_memory(): the call is NULL, or has no name.\n");
    return unit_test_fail();
  }
  const char *mistake = find_call_mistake(call);
  if (mistake != NULL) {
    printf("[Failed] %s: %s.\n", call->name, mistake);
    return unit_test_fail();
  }
  return 0;
}

/**
 * Take the memory of a run: the room, its copy, and the results.
 *
 * @param const struct unit_test_array_call *call
 *   The call, whose description is right.
 *
 * @return struct shared_run
 *   The run. Its room is NULL when the memory is missing; otherwise the caller frees it.
 */
static struct shared_run start_run(const struct unit_test_array_call *call) {
  struct shared_run run = {.call = call};
  run.number_size = find_number_size(call->number_type);
  for (size_t i = 0; i < call->array_count; i++) {
    size_t count = call->arrays[i].count;
    run.apart_count += count + GAP;
    run.largest_count = (count > run.largest_count) ? count : run.largest_count;
  }
  run.room_count = run.apart_count + (PAIR_PARTS * run.largest_count) + GAP;
  size_t room_size = run.room_count * run.number_size;
  run.room = malloc((2 * room_size) + (run.apart_count * run.number_size));
  if (run.room != NULL) {
    run.wanted = &run.room[room_size];
    run.results = &run.wanted[room_size];
  }
  return run;
}

/**
 * Write a number into the room.
 *
 * @param const struct shared_run *run
 *   The run.
 * @param size_t place
 *   The place of the number in the room.
 * @param double number
 *   The number.
 */
static void write_number(const struct shared_run *run, size_t place, double number) {
  void *target = &run->room[place * run->number_size];
  if (run->call->number_type == UNIT_TEST_FLOAT) {
    float *float_target = target;
    *float_target = (float)number;
  } else if (run->call->number_type == UNIT_TEST_LONG_DOUBLE) {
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
 * @param const struct shared_run *run
 *   The run, after its call.
 * @param size_t place
 *   The place of the number in the room.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
static int is_number_right(const struct shared_run *run, size_t place) {
  const void *actual = &run->room[place * run->number_size];
  const void *wanted = &run->wanted[place * run->number_size];
  if (run->call->number_type == UNIT_TEST_FLOAT) {
    const float *actual_float = actual;
    const float *wanted_float = wanted;
    return unit_test_is_same_numberf(*actual_float, *wanted_float);
  }
  if (run->call->number_type == UNIT_TEST_LONG_DOUBLE) {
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
 * @param const struct shared_run *run
 *   The run, with the start of the array.
 * @param size_t index
 *   The index of the array.
 */
static void fill_array(const struct shared_run *run, size_t index) {
  for (size_t i = 0; i < run->call->arrays[index].count; i++) {
    double divisor = (double)((i * MOST_ARRAYS) + index + 2);
    write_number(run, run->starts[index] + i, 1.0 / divisor);
  }
}

/**
 * Give each array its own part of the room, and fill it.
 *
 * @param struct shared_run *run
 *   The run.
 */
static void place_apart(struct shared_run *run) {
  // The bytes of a long double that are no part of its number get a value here, too.
  memset(run->room, 0, run->room_count * run->number_size);
  size_t start = 0;
  for (size_t i = 0; i < run->call->array_count; i++) {
    run->starts[i] = start;
    fill_array(run, i);
    start += run->call->arrays[i].count + GAP;
  }
}

/**
 * Find which of two arrays gives its place to the other one.
 *
 * @param const struct shared_run *run
 *   The run.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return size_t
 *   The index of the array whose numbers are read in the one place. The number of arrays when
 *   the two don't stand in one place, or may not stand there.
 */
static size_t find_owner(const struct shared_run *run, const struct placement *placement) {
  const struct unit_test_call_array *arrays = run->call->arrays;
  size_t no_owner = run->call->array_count;
  if (placement->distance != 0) {
    return no_owner;
  }
  size_t owner = find_array(run->call, arrays[placement->second].in_place_of);
  if (owner == placement->first) {
    return owner;
  }
  owner = find_array(run->call, arrays[placement->first].in_place_of);
  return (owner == placement->second) ? owner : no_owner;
}

/**
 * Let two arrays stand with their distance, and all others apart, and fill them.
 *
 * @param struct shared_run *run
 *   The run.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 */
static void place_pair(struct shared_run *run, const struct placement *placement) {
  place_apart(run);
  size_t middle = run->apart_count + run->largest_count;
  run->starts[placement->first] = middle;
  run->starts[placement->second] = (size_t)((ptrdiff_t)middle + placement->distance);
  fill_array(run, placement->first);
  fill_array(run, placement->second);
  // In one place, the numbers that are read count.
  size_t owner = find_owner(run, placement);
  if (owner != run->call->array_count) {
    fill_array(run, owner);
  }
}

/**
 * Make the call.
 *
 * @param const struct shared_run *run
 *   The run, with its arrays in their places. The copy of the room is made before the call.
 *
 * @return int
 *   1 when the call was refused; otherwise 0.
 */
static int run_call(const struct shared_run *run) {
  memcpy(run->wanted, run->room, run->room_count * run->number_size);
  void *arrays[MOST_ARRAYS] = {NULL};
  for (size_t i = 0; i < run->call->array_count; i++) {
    arrays[i] = &run->room[run->starts[i] * run->number_size];
  }
  int status = run->call->run(arrays, run->call->context);
  return status != 0;
}

/**
 * Want the results of the call with all arrays apart in each array that is written.
 *
 * @param const struct shared_run *run
 *   The run.
 */
static void want_same_results(const struct shared_run *run) {
  size_t start = 0;
  for (size_t i = 0; i < run->call->array_count; i++) {
    const struct unit_test_call_array *array = &run->call->arrays[i];
    if (array->is_written != 0) {
      memcpy(&run->wanted[run->starts[i] * run->number_size], &run->results[start * run->number_size], array->count * run->number_size);
    }
    start += array->count + GAP;
  }
}

/**
 * Take what the call wrote as right, because nothing says what it has to be.
 *
 * @param const struct shared_run *run
 *   The run.
 */
static void want_any_results(const struct shared_run *run) {
  for (size_t i = 0; i < run->call->array_count; i++) {
    const struct unit_test_call_array *array = &run->call->arrays[i];
    size_t start = run->starts[i] * run->number_size;
    if (array->is_written != 0) {
      memcpy(&run->wanted[start], &run->room[start], array->count * run->number_size);
    }
  }
}

/**
 * Find the first number of the room that isn't what it has to be.
 *
 * @param const struct shared_run *run
 *   The run, after its call.
 *
 * @return size_t
 *   Its place in the room; the size of the room when each number is right.
 */
static size_t find_wrong_number(const struct shared_run *run) {
  size_t place = 0;
  while (place < run->room_count && is_number_right(run, place)) {
    place++;
  }
  return place;
}

/**
 * Find the array to which a number of the room belongs.
 *
 * @param const struct shared_run *run
 *   The run.
 * @param size_t place
 *   The place of the number in the room.
 *
 * @return size_t
 *   The index of the array; the number of arrays when it belongs to none.
 */
static size_t find_array_at(const struct shared_run *run, size_t place) {
  size_t found = run->call->array_count;
  for (size_t i = 0; i < run->call->array_count; i++) {
    int is_inside = place >= run->starts[i] && place - run->starts[i] < run->call->arrays[i].count;
    // Where two arrays share the number, the one that is written is to blame.
    if (is_inside == 1 && (found == run->call->array_count || run->call->arrays[i].is_written != 0)) {
      found = i;
    }
  }
  return found;
}

/**
 * Print which number is wrong after a call, as the end of a line.
 *
 * @param const struct shared_run *run
 *   The run.
 * @param size_t place
 *   The place of the number in the room.
 * @param int is_refused
 *   1 when the call was refused, otherwise 0.
 */
static void print_wrong_number(const struct shared_run *run, size_t place, int is_refused) {
  size_t index = find_array_at(run, place);
  if (index == run->call->array_count) {
    printf("a number outside of its arrays has changed.\n");
    return;
  }
  const struct unit_test_call_array *array = &run->call->arrays[index];
  printf("index %zu of %s ", place - run->starts[index], array->name);
  if (is_refused == 1 || array->is_written == 0) {
    printf("has changed.\n");
  } else {
    printf("isn't the same as with all arrays apart.\n");
  }
}

/**
 * Make the call with all arrays apart, and keep its results.
 *
 * @param struct shared_run *run
 *   The run.
 *
 * @return int
 *   0 when the call did right; otherwise 1.
 */
static int check_apart(struct shared_run *run) {
  place_apart(run);
  if (run_call(run) != 0) {
    printf("[Failed] %s: with all arrays apart, it is refused, and has to be taken.\n", run->call->name);
    return unit_test_fail();
  }
  want_any_results(run);
  size_t wrong_place = find_wrong_number(run);
  if (wrong_place != run->room_count) {
    printf("[Failed] %s: with all arrays apart, it is taken, and ", run->call->name);
    print_wrong_number(run, wrong_place, 0);
    return unit_test_fail();
  }
  memcpy(run->results, run->room, run->apart_count * run->number_size);
  return 0;
}

/**
 * Tell whether two arrays share a number, and aren't meant to stand in one place. Then the
 * numbers of one array stand in the other one.
 *
 * @param const struct shared_run *run
 *   The run.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return int
 *   1 when they do; otherwise 0.
 */
static int is_mixed(const struct shared_run *run, const struct placement *placement) {
  size_t owner = find_owner(run, placement);
  if (owner != run->call->array_count) {
    return 0;
  }
  ptrdiff_t first_count = (ptrdiff_t)run->call->arrays[placement->first].count;
  ptrdiff_t second_count = (ptrdiff_t)run->call->arrays[placement->second].count;
  return placement->distance > -second_count && placement->distance < first_count;
}

/**
 * Tell whether a call has to be refused: it would write into an array that it still reads, or
 * twice into one place.
 *
 * @param const struct shared_run *run
 *   The run.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return int
 *   1 when it has to; otherwise 0.
 */
static int needs_refusal(const struct shared_run *run, const struct placement *placement) {
  const struct unit_test_call_array *arrays = run->call->arrays;
  if (arrays[placement->first].is_written == 0 && arrays[placement->second].is_written == 0) {
    return 0;
  }
  return is_mixed(run, placement);
}

/**
 * Print the start of the line of a failure, with the two arrays and how they stand.
 *
 * @param const struct shared_run *run
 *   The run.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 */
static void print_placement(const struct shared_run *run, const struct placement *placement) {
  const struct unit_test_call_array *first = &run->call->arrays[placement->first];
  const struct unit_test_call_array *second = &run->call->arrays[placement->second];
  printf("[Failed] %s: %s and %s: ", run->call->name, first->name, second->name);
  if (placement->distance == 0) {
    printf("with both in one place, ");
    return;
  }
  // The one that begins later stands in the other one, or right behind it.
  const struct unit_test_call_array *later = (placement->distance > 0) ? second : first;
  const struct unit_test_call_array *earlier = (placement->distance > 0) ? first : second;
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
 * @param const struct shared_run *run
 *   The run.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 * @param int is_refused
 *   1 when the call was refused, otherwise 0.
 *
 * @return int
 *   0 when each number is right. 1 when one isn't, and its line is printed.
 */
static int check_numbers(const struct shared_run *run, const struct placement *placement, int is_refused) {
  // A refused call leaves every number as it was, and that is wanted already.
  if (is_refused == 0) {
    if (is_mixed(run, placement)) {
      want_any_results(run);
    } else {
      want_same_results(run);
    }
  }
  size_t wrong_place = find_wrong_number(run);
  if (wrong_place == run->room_count) {
    return 0;
  }
  print_placement(run, placement);
  printf("it is %s, and ", (is_refused == 1) ? "refused" : "taken");
  print_wrong_number(run, wrong_place, is_refused);
  return unit_test_fail();
}

/**
 * Make the call with two arrays at a distance. It prints a line for a failure only.
 *
 * @param struct shared_run *run
 *   The run.
 * @param const struct placement *placement
 *   The two arrays, and their distance.
 *
 * @return int
 *   0 when the call did right; otherwise 1.
 */
static int check_placement(struct shared_run *run, const struct placement *placement) {
  place_pair(run, placement);
  int is_refused = run_call(run);
  int is_refusal_wanted = needs_refusal(run, placement);
  if (is_refused == is_refusal_wanted) {
    return check_numbers(run, placement, is_refused);
  }
  print_placement(run, placement);
  printf("%s.\n", (is_refused == 1) ? "it is refused, and has to be taken" : "it is taken, and has to be refused");
  return unit_test_fail();
}

/**
 * Try two arrays with each distance that can make a difference, and print the line of the two.
 *
 * @param struct shared_run *run
 *   The run.
 * @param size_t first
 *   The index of the one array.
 * @param size_t second
 *   The index of the other array.
 *
 * @return int
 *   0 when the call did right with each distance; otherwise 1.
 */
static int check_pair(struct shared_run *run, size_t first, size_t second) {
  const struct unit_test_call_array *arrays = run->call->arrays;
  ptrdiff_t first_count = (ptrdiff_t)arrays[first].count;
  ptrdiff_t second_count = (ptrdiff_t)arrays[second].count;
  // One place, one number behind the other start, one number in common, and side by side.
  const ptrdiff_t distances[DISTANCE_COUNT] = {0, 1, -1, first_count - 1, 1 - second_count, first_count, -second_count};
  for (size_t i = 0; i < DISTANCE_COUNT; i++) {
    const struct placement placement = {.first = first, .second = second, .distance = distances[i]};
    if (check_placement(run, &placement) != 0) {
      return 1;
    }
  }
  printf("[Passed] %s: %s and %s.\n", run->call->name, arrays[first].name, arrays[second].name);
  unit_test_write_out();
  return 0;
}

/** {@inheritdoc} */
int unit_test_shared_memory(const struct unit_test_array_call *call) {
  if (refuse_call(call) != 0) {
    return 1;
  }
  struct shared_run run = start_run(call);
  if (run.room == NULL) {
    printf("[Failed] %s: no memory for its arrays.\n", call->name);
    return unit_test_fail();
  }
  int failure_count = check_apart(&run);
  if (failure_count == 0) {
    for (size_t second = 1; second < call->array_count; second++) {
      for (size_t first = 0; first < second; first++) {
        failure_count += check_pair(&run, first, second);
      }
    }
  }
  free(run.room);
  return failure_count;
}
