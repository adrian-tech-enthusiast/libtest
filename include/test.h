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
 * @file test.h
 * @brief Print the line of each check, compare what came out with what is expected, and run the
 *   groups of a test program.
 *
 * Each check prints one line that starts with [Passed] or [Failed].
 *
 * One rule holds for the whole library: a check gives the number of its failures as a size_t, and
 * has printed a line for each of them, so that a test can add them up. Each line is written out at
 * once, so a crash in the next check takes none of them along.
 *
 * A question gives a bool and prints nothing, such as unit_test_is_close().
 *
 * Nothing passes by accident. A check fails, and its line says why, when a pointer is NULL, when
 * there is nothing to compare, when an array or a stream is compared with itself, or when a
 * tolerance is negative, infinite or not a number. Only unit_test_text() takes a NULL as something
 * to compare.
 *
 * The numbers in a line have the decimal sign of the language that the program has set with
 * setlocale(), such as "it is 1,5".
 *
 * The other headers of the library:
 *
 * - test_arrays.h: what a call wrote into an array, and arrays that share memory
 * - test_damaged_texts.h: a reader that gets every damaged copy of a text
 * - test_files.h: streams and files with a text, and disks that are full
 * - test_float.h and test_long_double.h: the comparisons for these two types
 * - test_numbers.h: numbers in the place of random ones, and the gradient of a loss
 * - test_surroundings.h: a folder, another language, a limit for files, and the
 *   standard error
 * - test_threads.h: several threads at the same time
 *
 * This header is plain C11, but for unit_test_run_groups(): it needs POSIX, to count the open
 * files.
 */

#ifndef TEST_H
#define TEST_H

#include <stdbool.h>
#include <stddef.h>

/**
 * Print the result of one check, such as
 * "[Passed] csv_write_record(): a quoted cell.".
 *
 * @param const char *subject
 *   What was checked, such as the function "csv_write_record()".
 * @param bool has_passed
 *   true when it passed.
 * @param const char *name
 *   Which check it was, without a full stop.
 *
 * @return size_t
 *   0 when the check passed; 1 when it failed, or a text is NULL.
 */
size_t unit_test_report(const char *subject, bool has_passed, const char *name);

/**
 * Compare a text with the one that is expected.
 *
 * The line of a failure shows both, and the index of the first byte that differs:
 *
 *   [Failed] the header: at index 3, it is "id,name<0a>", and "id;name<0a>" is expected.
 *
 * - A byte that isn't printable ASCII stands there as <0a>, with its two hexadecimal digits. So
 *   the line of a failure is always one line.
 * - When one of the two is longer than 60 bytes, both start 20 bytes before the difference and
 *   show 60 at most, with three dots where something is left out.
 * - NULL stands without quotes, so it can't be taken for the text "NULL".
 * - The same address twice is no mistake here, as it is for arrays: two equal texts in the source
 *   can have one address, and a function may give back the pointer that it got.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const char *actual
 *   The text to check, or NULL.
 * @param const char *expected
 *   What it has to be. With NULL, the check passes when there is no text.
 *
 * @return size_t
 *   0 when both are the same text, or both are NULL; otherwise 1.
 */
size_t unit_test_text(const char *name, const char *actual, const char *expected);

/**
 * Compare a number with the one that is expected.
 *
 * It passes when the two differ by the tolerance or less. A tolerance of 0 asks for
 * exactly this number, where 0.0 and -0.0 are the same. An infinity is only as
 * large as itself, and "not a number" passes only where it is expected.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param double actual
 *   The number to check.
 * @param double expected
 *   What it has to be.
 * @param double tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_value(const char *name, double actual, double expected, double tolerance);

/**
 * Compare each number of an array with the one that is expected, by the rules of
 * unit_test_value(). The line of a failure has the first one that differs. An array
 * can't be compared with itself: the check would pass whatever stands in it.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const double *actual
 *   The numbers to check.
 * @param const double *expected
 *   What they have to be.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 * @param double tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return size_t
 *   0 when all of them passed. 1 when one didn't, there is nothing to compare, both are
 *   one array, or a pointer is NULL.
 */
size_t unit_test_array(const char *name, const double *actual, const double *expected, size_t count, double tolerance);

/**
 * Check that two arrays hold the same bits, as two runs with the same input have to.
 *
 * 0.0 and -0.0 differ here, and so do two that are "not a number" with different bits. The line of
 * a failure has the first difference. An array can't be compared with itself.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const double *first
 *   One array.
 * @param const double *second
 *   The other array.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 *
 * @return size_t
 *   0 when all of them are identical. 1 when two differ, there is nothing to compare, both are one
 *   array, or a pointer is NULL.
 */
size_t unit_test_identical(const char *name, const double *first, const double *second, size_t count);

/**
 * Tell whether two numbers have the same value and the same sign. So 0.0 and -0.0 differ. Two that
 * are "not a number" are the same, whatever their signs are.
 *
 * @param double first
 *   One number.
 * @param double second
 *   The other number.
 *
 * @return bool
 *   true when they are the same.
 */
bool unit_test_is_same_number(double first, double second);

/**
 * Tell whether two arrays hold the same numbers, by the rule of unit_test_is_same_number(). It is
 * for a test with several arrays in one check; unit_test_identical() shows where two arrays differ.
 *
 * @param const double *first
 *   One array.
 * @param const double *second
 *   The other array.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 *
 * @return bool
 *   true when all of them are the same. false when two differ, there is nothing to compare, both
 *   are one array, or a pointer is NULL.
 */
bool unit_test_are_same_numbers(const double *first, const double *second, size_t count);

/**
 * Tell whether a number is as close to the expected one as unit_test_value() asks for, without
 * printing anything. It is for a check that counts, or that looks at several numbers at once.
 *
 * @param double actual
 *   The number to check.
 * @param double expected
 *   What it has to be.
 * @param double tolerance
 *   The largest difference that is close: 0 or more, and finite.
 *
 * @return bool
 *   true when it is; otherwise false, also for "not a number" where another one is expected, and
 *   for a tolerance that unit_test_value() refuses.
 */
bool unit_test_is_close(double actual, double expected, double tolerance);

/**
 * Calculate how far a result may be from the expected number, as a part of that number. It is
 * the tolerance for unit_test_value(), and for its forms for a float and a long double.
 *
 * A result that is rounded a few times is right to a part of its own size: with the part
 * 4 * DBL_EPSILON, the expected number 1000 allows 1000 times as much as 1 does.
 *
 * @param long double expected
 *   The number that is expected.
 * @param double part
 *   The part of it: 0 or more, and finite. 0 asks for exactly this number.
 *
 * @return long double
 *   The tolerance, 0 or more. It is 0 when the expected number is 0, an infinity or "not a
 *   number": only this number itself is right then.
 */
long double unit_test_tolerance(long double expected, double part);

/**
 * A function that runs one group of tests, such as run_parser_unit_tests().
 *
 * @return int
 *   EXIT_SUCCESS when every check passed; any other number when one failed.
 */
typedef int (*unit_test_group_function)(void);

/**
 * A function that says how many blocks of memory are in use.
 *
 * @param const void *context
 *   What unit_test_run_counted_groups() got for it, such as a counter.
 *
 * @return size_t
 *   The number of blocks; SIZE_MAX of <stdint.h> when it can't be found out.
 */
typedef size_t (*unit_test_block_counter_function)(const void *context);

/**
 * A group of tests.
 */
struct unit_test_group {

  /**
   * What the group tests, without a full stop.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function that runs it.
   *
   * @var unit_test_group_function run.
   */
  unit_test_group_function run;
};

/**
 * Run the groups of a test program one after the other, and print a line for each
 * after its own checks.
 *
 * A group fails when a check of it failed, or when it leaves another number of blocks
 * in use than there were before it, or another number of files open. The line says
 * how many:
 *
 *   [Failed] the parser: every check passed; blocks left: 0; files left open: 1.
 *
 * The other groups run too, so that one run shows every group that has a mistake. The
 * blocks and files that one leaves don't count for those after it. When the number of
 * blocks or of open files can't be found out, the group fails too, because nothing is
 * proven then.
 *
 * @param const struct unit_test_group *groups
 *   The groups, in the order in which they run.
 * @param size_t count
 *   The number of groups.
 * @param unit_test_block_counter_function count_blocks
 *   The function that counts the blocks in use, such as
 *   allocator_counter_blocks_of_context() of liballocator. NULL when only the checks and
 *   the open files count.
 * @param const void *context
 *   What that function gets; may be NULL.
 *
 * @return int
 *   EXIT_SUCCESS when every group passed. EXIT_FAILURE when one failed, has no name or
 *   no function, or when there is no group. main() can return it.
 */
int unit_test_run_groups(const struct unit_test_group *groups, size_t count, unit_test_block_counter_function count_blocks, const void *context);

#endif // TEST_H
