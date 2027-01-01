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
 * @file shared_memory_unit_tests.c
 * @brief The tests of arrays that share memory, and of marked arrays. The functions that make a
 * mistake are in failures_main.c.
 */

#include <float.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "../include/test.h"
#include "../include/test_arrays.h"
#include "../include/test_long_double.h"
#include "kept_output.h"
#include "shared_memory_unit_tests.h"
#include "system_wrapper.h"

/**
 * The most arrays of a call, and the numbers in each one of such a call.
 */
#define MOST_ARRAYS 16
#define SMALL_COUNT 2

/**
 * How often a call of two arrays is made: once with both apart, and with seven distances.
 */
#define CALLS_FOR_A_PAIR 8

/**
 * The numbers in an array that is large for a test.
 */
#define LARGE_COUNT 10000

/**
 * The room for what a call prints.
 */
#define TEXT_SIZE 2048

/**
 * What the function under test gets, and what it has seen.
 */
struct copy_job {

  /**
   * How many numbers it copies.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * How often it was called.
   *
   * @var size_t call_count.
   */
  size_t call_count;

  /**
   * How often its two arrays were in one place.
   *
   * @var size_t one_place_count.
   */
  size_t one_place_count;

  /**
   * How often a number that it had to copy wasn't between 0 and 1.
   *
   * @var size_t wrong_count.
   */
  size_t wrong_count;
};

/**
 * Count a call of a function that copies numbers.
 *
 * @param struct copy_job *job
 *   The job.
 * @param const void *source
 *   The array to copy.
 * @param const void *target
 *   The place for the copy.
 */
static void count_copy_call(struct copy_job *job, const void *source, const void *target) {
  job->call_count++;
  job->one_place_count += (source == target) ? 1 : 0;
}

/**
 * Tell whether a function that copies numbers has to refuse its two arrays.
 *
 * @param const struct copy_job *job
 *   The job.
 * @param const void *source
 *   The array to copy.
 * @param const void *target
 *   The place for the copy.
 * @param size_t number_size
 *   How many bytes a number has.
 *
 * @return bool
 *   true when they share a number, and don't begin at one place; otherwise false.
 */
static bool has_to_refuse(const struct copy_job *job, const void *source, const void *target, size_t number_size) {
  if (source == target) {
    return false;
  }

  // Both stand in one block, so C lets a program compare their places.
  const unsigned char *source_bytes = source;
  const unsigned char *target_bytes = target;
  size_t size = job->count * number_size;
  return source_bytes < &target_bytes[size] && target_bytes < &source_bytes[size];
}

/**
 * Copy an array of double.
 *
 * @param void *const *arrays
 *   The places of the source and the target.
 * @param void *context
 *   The struct copy_job.
 *
 * @return bool
 *   true when the call is taken; otherwise false.
 */
static bool copy_doubles(void *const *arrays, void *context) {
  struct copy_job *job = context;
  const double *source = arrays[0];
  double *target = arrays[1];
  count_copy_call(job, source, target);
  if (has_to_refuse(job, source, target, sizeof(double))) {
    return false;
  }
  for (size_t i = 0; i < job->count; i++) {
    job->wrong_count += (source[i] > 0.0 && source[i] < 1.0) ? 0 : 1;
    target[i] = source[i];
  }
  return true;
}

/**
 * Copy an array of float.
 *
 * @param void *const *arrays
 *   The places of the source and the target.
 * @param void *context
 *   The struct copy_job.
 *
 * @return bool
 *   true when the call is taken; otherwise false.
 */
static bool copy_floats(void *const *arrays, void *context) {
  struct copy_job *job = context;
  const float *source = arrays[0];
  float *target = arrays[1];
  count_copy_call(job, source, target);
  if (has_to_refuse(job, source, target, sizeof(float))) {
    return false;
  }
  for (size_t i = 0; i < job->count; i++) {
    job->wrong_count += (source[i] > 0.0F && source[i] < 1.0F) ? 0 : 1;
    target[i] = source[i];
  }
  return true;
}

/**
 * Copy an array of long double.
 *
 * @param void *const *arrays
 *   The places of the source and the target.
 * @param void *context
 *   The struct copy_job.
 *
 * @return bool
 *   true when the call is taken; otherwise false.
 */
static bool copy_long_doubles(void *const *arrays, void *context) {
  struct copy_job *job = context;
  const long double *source = arrays[0];
  long double *target = arrays[1];
  count_copy_call(job, source, target);
  if (has_to_refuse(job, source, target, sizeof(long double))) {
    return false;
  }
  for (size_t i = 0; i < job->count; i++) {
    job->wrong_count += (source[i] > 0.0L && source[i] < 1.0L) ? 0 : 1;
    target[i] = source[i];
  }
  return true;
}

/**
 * A type of numbers, and the function that copies them.
 */
struct copy_function {

  /**
   * The name of the function.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function.
   *
   * @var unit_test_shared_runner_function run.
   */
  unit_test_shared_runner_function run;

  /**
   * The type.
   *
   * @var enum unit_test_number_type type.
   */
  enum unit_test_number_type type;
};

/**
 * The functions, one for each type.
 */
static const struct copy_function copy_functions[] = {
  {"copy_doubles()", copy_doubles, UNIT_TEST_DOUBLE},
  {"copy_floats()", copy_floats, UNIT_TEST_FLOAT},
  {"copy_long_doubles()", copy_long_doubles, UNIT_TEST_LONG_DOUBLE},
};

/**
 * Check a function that does everything right, with arrays of one size.
 *
 * @param const struct copy_function *function
 *   The function.
 * @param size_t count
 *   How many numbers each array has.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_right_function(const struct copy_function *function, size_t count) {
  const struct unit_test_shared_array arrays[] = {
    {.name = "the source", .count = count},
    {.name = "the target", .count = count, .is_written = true, .in_place_of = "the source"},
  };
  struct copy_job job = {.count = count};
  const struct unit_test_shared_call call = {.name = function->name, .run = function->run, .context = &job, .arrays = arrays, .array_count = 2, .number_type = function->type};
  unit_test_begin_numbered_case("a length of", count);
  size_t failure_count = unit_test_shared_memory(&call);
  failure_count += unit_test_report(function->name, "it gets numbers between 0 and 1", job.wrong_count == 0);

  // With one number, three of the distances are 0.
  size_t one_place_count = (count == 1) ? 3 : 1;
  bool is_count_right = job.call_count == CALLS_FOR_A_PAIR && job.one_place_count == one_place_count;
  failure_count += unit_test_report(function->name, "it is called with each distance", is_count_right);
  unit_test_end_case();
  return failure_count;
}

/**
 * Copy an array of double, with the target as the first array.
 *
 * @param void *const *arrays
 *   The places of the target and the source.
 * @param void *context
 *   The struct copy_job.
 *
 * @return bool
 *   true when the call is taken; otherwise false.
 */
static bool copy_backwards(void *const *arrays, void *context) {
  void *const swapped_arrays[] = {arrays[1], arrays[0]};
  return copy_doubles(swapped_arrays, context);
}

/**
 * Check a list that begins with the array that may stand in the place of the other one.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_target_first(void) {
  static const struct unit_test_shared_array arrays[] = {
    {.name = "the target", .count = 3, .is_written = true, .in_place_of = "the source"},
    {.name = "the source", .count = 3},
  };
  struct copy_job job = {.count = 3};
  const struct unit_test_shared_call call = {.name = "copy_backwards()", .run = copy_backwards, .context = &job, .arrays = arrays, .array_count = 2};
  return unit_test_shared_memory(&call);
}

/**
 * Fill an array with the first number of another one, a little enlarged. The first number is
 * read again for each result, so in one place, the results are wrong, by less than a double
 * can tell.
 *
 * @param void *const *arrays
 *   The places of the source and the target, 3 numbers each.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always true.
 */
static bool enlarge_first(void *const *arrays, void *context) {
  (void)context;
  const long double *source = arrays[0];
  long double *target = arrays[1];
  for (size_t i = 0; i < 3; i++) {
    target[i] = source[0] * (1.0L + (4.0L * LDBL_EPSILON));
  }
  return true;
}

/**
 * Check that a wrong long double is found when a double would be the same. Where a long double
 * has no digits of its own, there is nothing to check.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_last_digits(void) {
  double epsilon = unit_test_long_double_epsilon();
  if (epsilon == DBL_EPSILON) {
    return 0;
  }
  static const struct unit_test_shared_array arrays[] = {
    {.name = "the source", .count = 3},
    {.name = "the target", .count = 3, .is_written = true, .in_place_of = "the source"},
  };
  const struct unit_test_shared_call call = {.name = "enlarge_first()", .run = enlarge_first, .arrays = arrays, .array_count = 2, .number_type = UNIT_TEST_LONG_DOUBLE};
  struct kept_output output;
  char text[TEXT_SIZE];
  kept_output_start(&output);
  size_t result = unit_test_shared_memory(&call);
  kept_output_end(&output, text, sizeof(text));
  size_t failure_count = unit_test_size("unit_test_shared_memory(): the last digits of a long double count", result, 1);
  return failure_count + unit_test_text("the line of a wrong long double", text, "[Failed] enlarge_first(): the source and the target: with both in one place, it is taken, and index 1 of the target isn't the same as with all arrays apart.\n");
}

/**
 * Count the numbers that aren't between 0 and 1, or stand in the arrays twice.
 *
 * @param void *const *arrays
 *   The places of MOST_ARRAYS arrays, SMALL_COUNT numbers each.
 *
 * @return size_t
 *   How many there are.
 */
static size_t count_bad_numbers(void *const *arrays) {
  double numbers[MOST_ARRAYS * SMALL_COUNT] = {0.0};
  size_t bad_count = 0;
  for (size_t i = 0; i < MOST_ARRAYS * SMALL_COUNT; i++) {
    const double *array = arrays[i / SMALL_COUNT];
    numbers[i] = array[i % SMALL_COUNT];
    bad_count += (numbers[i] > 0.0 && numbers[i] < 1.0) ? 0 : 1;
    for (size_t k = 0; k < i; k++) {
      bad_count += (numbers[k] == numbers[i]) ? 1 : 0;
    }
  }
  return bad_count;
}

/**
 * Add up all arrays but the last one, and write the sums there.
 *
 * @param void *const *arrays
 *   The places of MOST_ARRAYS arrays, SMALL_COUNT numbers each.
 * @param void *context
 *   Receives how many numbers were bad in the first call, a size_t that begins with SIZE_MAX.
 *
 * @return bool
 *   true when the call is taken; false when the last array shares a number with another one.
 */
static bool add_arrays(void *const *arrays, void *context) {
  size_t *bad_count = context;
  if (*bad_count == SIZE_MAX) {
    *bad_count = count_bad_numbers(arrays);
  }
  double *sums = arrays[MOST_ARRAYS - 1];
  double totals[SMALL_COUNT] = {0.0, 0.0};
  for (size_t i = 0; i < MOST_ARRAYS - 1; i++) {
    const double *numbers = arrays[i];
    if (numbers < &sums[SMALL_COUNT] && sums < &numbers[SMALL_COUNT]) {
      return false;
    }
    totals[0] = totals[0] + numbers[0];
    totals[1] = totals[1] + numbers[1];
  }
  sums[0] = totals[0];
  sums[1] = totals[1];
  return true;
}

/**
 * Check a call with as many arrays as there may be: it has 120 pairs.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_most_arrays(void) {
  char names[MOST_ARRAYS][SMALL_COUNT] = {{'\0'}};
  struct unit_test_shared_array arrays[MOST_ARRAYS];
  for (size_t i = 0; i < MOST_ARRAYS; i++) {
    names[i][0] = (char)('a' + (char)i);
    arrays[i] = (struct unit_test_shared_array){.name = names[i], .count = SMALL_COUNT};
  }
  arrays[MOST_ARRAYS - 1].is_written = true;
  size_t bad_count = SIZE_MAX;
  const struct unit_test_shared_call call = {.name = "add_arrays()", .run = add_arrays, .context = &bad_count, .arrays = arrays, .array_count = MOST_ARRAYS};
  size_t failure_count = unit_test_shared_memory(&call);
  return failure_count + unit_test_size("add_arrays(): it gets another number between 0 and 1 at each place", bad_count, 0);
}

/**
 * Check what happens without memory: one line says it, and the function isn't called.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_memory(void) {
  static const struct unit_test_shared_array arrays[] = {
    {.name = "the source", .count = 3},
    {.name = "the target", .count = 3, .is_written = true, .in_place_of = "the source"},
  };
  struct copy_job job = {.count = 3};
  const struct unit_test_shared_call call = {.name = "copy_doubles()", .run = copy_doubles, .context = &job, .arrays = arrays, .array_count = 2};
  struct kept_output output;
  char text[TEXT_SIZE];
  kept_output_start(&output);
  system_wrapper_fail_nth_malloc(1);
  size_t result = unit_test_shared_memory(&call);
  system_wrapper_fail_nth_malloc(0);
  kept_output_end(&output, text, sizeof(text));
  size_t failure_count = unit_test_report("unit_test_shared_memory()", "without memory, it fails and calls nothing", result == 1 && job.call_count == 0);
  return failure_count + unit_test_text("the line without memory", text, "[Failed] copy_doubles(): no memory for its arrays.\n");
}

/**
 * Check the marks of an array of three numbers: a change of any byte is seen, and only a whole
 * number counts.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_marked_doubles(void) {
  double numbers[4] = {1.0, 1.0, 1.0, 1.0};
  unit_test_mark_doubles(numbers, 3);
  size_t failure_count = unit_test_value("unit_test_mark_doubles(): it writes nothing behind the array", numbers[3], 1.0);
  size_t changed_count = unit_test_count_changed_doubles(numbers, 3);
  unit_test_begin_case("unit_test_count_changed_doubles()");
  failure_count += unit_test_size("a marked array has no change", changed_count, 0);
  changed_count = unit_test_count_changed_doubles(numbers, 4);
  failure_count += unit_test_size("a number without a mark is a change", changed_count, 1);
  size_t missed_count = 0;
  unsigned char *bytes = (unsigned char *)numbers;
  for (size_t i = 0; i < 3 * sizeof(double); i++) {
    unsigned char mark = bytes[i];
    bytes[i] = (unsigned char)(mark ^ 1U);
    changed_count = unit_test_count_changed_doubles(numbers, 3);
    missed_count += (changed_count == 1) ? 0 : 1;
    bytes[i] = mark;
  }
  failure_count += unit_test_size("a change of any byte is one change", missed_count, 0);
  numbers[0] = 0.0;
  numbers[2] = 0.0;
  changed_count = unit_test_count_changed_doubles(numbers, 3);
  failure_count += unit_test_size("two numbers are two changes", changed_count, 2);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check the marks of some bytes, where each byte counts by itself.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_marked_bytes(void) {
  char text[] = "abcdef";
  unit_test_mark_bytes(text, 5);
  size_t failure_count = unit_test_text("unit_test_mark_bytes(): it writes nothing behind the bytes", &text[5], "f");
  size_t changed_count = unit_test_count_changed_bytes(text, 5);
  unit_test_begin_case("unit_test_count_changed_bytes()");
  failure_count += unit_test_size("marked bytes have no change", changed_count, 0);
  changed_count = unit_test_count_changed_bytes(text, 6);
  failure_count += unit_test_size("a byte without a mark is a change", changed_count, 1);
  text[0] = 'x';
  text[4] = 'x';
  changed_count = unit_test_count_changed_bytes(text, 5);
  failure_count += unit_test_size("the first byte and the last one are two changes", changed_count, 2);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check the marks with nothing to look at: a test that wants no change has to fail, and a test
 * that wants one change too.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_values(void) {
  double number = 1.0;
  unit_test_mark_doubles(NULL, 1);
  unit_test_mark_bytes(NULL, 1);
  unit_test_mark_doubles(&number, 0);
  unit_test_mark_bytes(&number, 0);
  size_t failure_count = unit_test_value("nothing to mark gets no mark", number, 1.0);
  unit_test_mark_doubles(&number, 1);
  size_t changed_count = unit_test_count_changed_doubles(NULL, 1);
  failure_count += unit_test_size("unit_test_count_changed_doubles(): NULL is no count", changed_count, SIZE_MAX);
  changed_count = unit_test_count_changed_doubles(&number, 0);
  failure_count += unit_test_size("unit_test_count_changed_doubles(): no numbers are no count", changed_count, SIZE_MAX);
  changed_count = unit_test_count_changed_bytes(NULL, 1);
  failure_count += unit_test_size("unit_test_count_changed_bytes(): NULL is no count", changed_count, SIZE_MAX);
  changed_count = unit_test_count_changed_bytes(&number, 0);
  return failure_count + unit_test_size("unit_test_count_changed_bytes(): no bytes are no count", changed_count, SIZE_MAX);
}

/** {@inheritdoc} */
size_t run_shared_memory_unit_tests(void) {
  static const size_t counts[] = {1, 2, 3, LARGE_COUNT};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(copy_functions) / sizeof(copy_functions[0]); i++) {
    for (size_t k = 0; k < sizeof(counts) / sizeof(counts[0]); k++) {
      failure_count += check_right_function(&copy_functions[i], counts[k]);
    }
  }
  failure_count += check_target_first();
  failure_count += check_last_digits();
  failure_count += check_most_arrays();
  failure_count += check_missing_memory();
  failure_count += check_marked_doubles();
  failure_count += check_marked_bytes();
  failure_count += check_missing_values();
  return failure_count;
}
