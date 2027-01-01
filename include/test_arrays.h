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
 * @file test_arrays.h
 * @brief See what a call has written into an array, and find calls whose arrays share memory.
 *
 * unit_test_shared_memory() takes one block of memory for all its arrays, and frees it.
 */

#ifndef TEST_ARRAYS_H
#define TEST_ARRAYS_H

#include <stdbool.h>
#include <stddef.h>

/**
 * Mark an array before a call, to see afterwards what the call has changed in it.
 *
 * Each byte gets the same value, 0xA5. As a double, that is a number that no test expects.
 *
 * @param double *values
 *   The array. NULL does nothing.
 * @param size_t count
 *   How many numbers it has.
 */
void unit_test_mark_doubles(double *values, size_t count);

/**
 * Count the numbers that have lost the mark of unit_test_mark_doubles(). This count isn't one of
 * failures, and it prints nothing:
 *
 *   size_t changed_count = unit_test_count_changed_doubles(sums, COUNT);
 *   failure_count += unit_test_size("a refused call writes nothing", changed_count, 0);
 *
 * @param const double *values
 *   The array.
 * @param size_t count
 *   How many numbers it has.
 *
 * @return size_t
 *   How many numbers have another byte than their mark. SIZE_MAX of <stdint.h> when the array is
 *   NULL, or there is nothing to look at. So each array gets a check of its own: in a sum of two
 *   counts, this number could become a small one.
 */
size_t unit_test_count_changed_doubles(const double *values, size_t count);

/**
 * Mark memory of any other type, such as a struct or an array of characters, as
 * unit_test_mark_doubles() does.
 *
 * @param void *memory
 *   The memory. NULL does nothing.
 * @param size_t size
 *   Its size in bytes, such as sizeof(result).
 */
void unit_test_mark_bytes(void *memory, size_t size);

/**
 * Count the bytes that have lost the mark of unit_test_mark_bytes(), as
 * unit_test_count_changed_doubles() counts numbers.
 *
 * @param const void *memory
 *   The memory.
 * @param size_t size
 *   Its size in bytes.
 *
 * @return size_t
 *   How many bytes have changed. SIZE_MAX of <stdint.h> when the memory is NULL, or there is
 *   nothing to look at, as for unit_test_count_changed_doubles().
 */
size_t unit_test_count_changed_bytes(const void *memory, size_t size);

/**
 * The types of numbers that unit_test_shared_memory() knows.
 */
enum unit_test_number_type {

  /**
   * double, also when a struct leaves the type out.
   */
  UNIT_TEST_DOUBLE = 0,

  /**
   * float.
   */
  UNIT_TEST_FLOAT = 1,

  /**
   * long double.
   */
  UNIT_TEST_LONG_DOUBLE = 2,
};

/**
 * A function that calls the tested one with its arrays at given places. It has to give the same
 * results each time it finds the same numbers in them.
 *
 * @param void *const *arrays
 *   Where the arrays begin, in the order of their list. They hold numbers between 0 and 1.
 * @param void *context
 *   The context of the struct unit_test_shared_call.
 *
 * @return bool
 *   true when the tested function took the call; false when it refused it.
 */
typedef bool (*unit_test_shared_runner_function)(void *const *arrays, void *context);

/**
 * An array of a call, for unit_test_shared_memory().
 */
struct unit_test_shared_array {

  /**
   * What it is, such as "the output". Each array of a call has a name of its own.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * How many numbers it has, at least 1.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * true when the call writes the array, also when it reads it too. false when it only reads it.
   *
   * @var bool is_written.
   */
  bool is_written;

  /**
   * The name of an array in whose place this one may stand, such as "the input" for an output that
   * may be written over it. NULL when there is none.
   *
   * @var const char *in_place_of.
   */
  const char *in_place_of;
};

/**
 * A call of a function that takes arrays, for unit_test_shared_memory(), which refuses one whose
 * fields are left out.
 */
struct unit_test_shared_call {

  /**
   * The name of the function, such as "dense_layer_forward()".
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function that makes the call.
   *
   * @var unit_test_shared_runner_function run.
   */
  unit_test_shared_runner_function run;

  /**
   * What it gets with each call; may be NULL.
   *
   * @var void *context.
   */
  void *context;

  /**
   * The list of all arrays that the call reads or writes, also those that stand in an object of the
   * caller.
   *
   * @var const struct unit_test_shared_array *arrays.
   */
  const struct unit_test_shared_array *arrays;

  /**
   * How many arrays there are, from 2 to 16.
   *
   * @var size_t array_count.
   */
  size_t array_count;

  /**
   * The type of the numbers in all of them.
   *
   * @var enum unit_test_number_type number_type.
   */
  enum unit_test_number_type number_type;
};

/**
 * Check that a function refuses a call whose arrays share memory, where it would write a result
 * over a number that it still needs, and takes every other call.
 *
 * Each two arrays are tried in one place, with the start of one at the second and at the last
 * number of the other one, in both orders, and side by side, in both orders:
 *
 * - Two that share a number, and one of them is written: the call has to be refused, and to leave
 *   every number as it was.
 * - Two that share a number, and are only read: the call has to be taken.
 * - Two in one place, and in_place_of allows it: the call has to be taken, and to write the same
 *   numbers as with all arrays apart.
 * - Two side by side: the same.
 *
 * A call that is taken may not change a number in an array that is only read, or outside of its
 * arrays.
 *
 * There is one line for each two arrays. A function that compares only where its arrays begin gives
 * the second one:
 *
 *   [Passed] dense_layer_forward(): the input and the output.
 *   [Failed] dense_layer_forward(): the bias and the output: with the output at index 1 of
 *   the bias, it is taken, and has to be refused.
 *
 * @param const struct unit_test_shared_call *call
 *   The call.
 *
 * @return size_t
 *   How many of the lines are failures. 1 when the call isn't right with all arrays apart, its
 *   description is wrong, the memory is missing, or a pointer is NULL.
 */
size_t unit_test_shared_memory(const struct unit_test_shared_call *call);

#endif // TEST_ARRAYS_H
