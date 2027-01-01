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
 * Each check prints one line that starts with [Passed] or [Failed]. A failure shows both sides:
 *
 *   [Failed] a quoted cell: the length: it is 7, and 5 is expected.
 *
 * One rule holds for the whole library: a function that can fail gives the number of its failures
 * as a size_t, and has printed a line for each of them. A test adds them up, and gives the sum to
 * its group. When a result gets lost on the way, unit_test_run_groups() notices it: a group fails
 * when it gives fewer failures than its checks have printed. Each line is written out at once, so a
 * crash in the next check takes none of them along.
 *
 * A question gives a bool and prints nothing, such as unit_test_is_close().
 *
 * Nothing passes by accident. A check fails, and its line says why, when a pointer is NULL, when
 * there is nothing to compare, when an array or a stream is compared with itself, or when a
 * tolerance is negative, infinite or not a number. Only unit_test_text() and unit_test_null() take
 * a NULL as something to compare.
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
 * - test_surroundings.h: another language, a limit for files, and the standard error
 * - test_threads.h: several threads at the same time
 *
 * This header is plain C11, but for the two functions that run groups: they need POSIX, to count
 * the open files and to make a folder. The library counts the printed failures of all threads, so
 * it needs the atomics of C11, which a compiler may leave out.
 */

#ifndef TEST_H
#define TEST_H

#include <stdbool.h>
#include <stddef.h>

/**
 * How far a number may be from the one that is expected. unit_test_within() and
 * unit_test_within_part() make one.
 *
 * It is a type of its own because a tolerance and an expected number are both a double: when they
 * changed places, a check would pass that has to fail. One with only zeros asks for exactly the
 * expected number.
 */
struct unit_test_tolerance {

  /**
   * The largest difference that passes: 0 or more, and finite.
   *
   * @var double distance.
   */
  double distance;

  /**
   * What is added to it, as a part of the expected number: 0 or more, and finite. Nothing is added
   * when the expected number is an infinity or "not a number".
   *
   * @var double part.
   */
  double part;
};

/**
 * Allow a difference that is the same for each expected number.
 *
 * @param double distance
 *   The largest difference that passes, such as 1e-12: 0 or more, and finite.
 *
 * @return struct unit_test_tolerance
 *   The tolerance. A check that gets a wrong one fails, and its line says so.
 */
struct unit_test_tolerance unit_test_within(double distance);

/**
 * Allow a difference that grows with the expected number.
 *
 * A result that is rounded a few times is right to a part of its own size: with the part
 * 4 * DBL_EPSILON, the expected number 1000 allows 1000 times as much as 1 does. When 0 is
 * expected, only 0 passes.
 *
 * @param double part
 *   The part of the expected number: 0 or more, and finite.
 *
 * @return struct unit_test_tolerance
 *   The tolerance. A check that gets a wrong one fails, and its line says so.
 */
struct unit_test_tolerance unit_test_within_part(double part);

/**
 * Print the result of one check that no other function of this library can make, such as
 * "[Passed] csv_write_record(): a quoted cell.".
 *
 * The line of a failure can't show what came out. So a test that compares two values takes one of
 * the functions below.
 *
 * @param const char *subject
 *   What was checked, such as the function "csv_write_record()".
 * @param const char *name
 *   Which check it was, without a full stop.
 * @param bool has_passed
 *   true when it passed.
 *
 * @return size_t
 *   0 when the check passed; 1 when it failed, or a text is NULL.
 */
size_t unit_test_report(const char *subject, const char *name, bool has_passed);

/**
 * Start a case, such as a row of a table. Each line that follows begins with its name, until the
 * next case starts or unit_test_end_case() is called:
 *
 *   for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
 *     unit_test_begin_case(cases[i].name);
 *     size_t length = st_length(cases[i].text);
 *     failure_count += unit_test_size("the length", length, cases[i].length);
 *   }
 *   unit_test_end_case();
 *
 * This gives "[Passed] a quoted cell: the length.". A group that ends with an open case fails, so
 * no name stands before the checks of another group.
 *
 * The name belongs to the whole program: a check of another thread has it too, and no thread begins
 * or ends a case while others run.
 *
 * @param const char *name
 *   The name, without a full stop. It has to stay where it is until the case ends. When it is
 *   NULL, each check of the case fails.
 */
void unit_test_begin_case(const char *name);

/**
 * Start a case that has a number, such as "random step 17", as unit_test_begin_case() does.
 *
 * @param const char *name
 *   The name in front of the number, such as "random step". It has to stay where it is until the
 *   case ends. When it is NULL, each check of the case fails.
 * @param size_t number
 *   The number.
 */
void unit_test_begin_numbered_case(const char *name, size_t number);

/**
 * End the case. Without one, it does nothing.
 */
void unit_test_end_case(void);

/**
 * Compare a yes or a no with the one that is expected, such as the answer to a question whose
 * right answer stands in a table.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param bool actual
 *   The answer to check.
 * @param bool expected
 *   What it has to be.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_bool(const char *name, bool actual, bool expected);

/**
 * Compare an int with the one that is expected, such as an exit code or an errno.
 *
 * A status isn't an int: unit_test_text() compares its sentence.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param int actual
 *   The number to check.
 * @param int expected
 *   What it has to be.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_int(const char *name, int actual, int expected);

/**
 * Compare a count, a size or an index with the one that is expected.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param size_t actual
 *   The number to check.
 * @param size_t expected
 *   What it has to be.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_size(const char *name, size_t actual, size_t expected);

/**
 * Check that a pointer is NULL, as after a call that has to be refused.
 *
 * The line of a failure doesn't show the address, because it is another one in each run.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const void *pointer
 *   The pointer.
 *
 * @return size_t
 *   0 when it is NULL; otherwise 1.
 */
size_t unit_test_null(const char *name, const void *pointer);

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
 * It is also the check for a status, whose sentence says more than its number:
 *
 *   const char *text = csv_status_text(status);
 *   const char *right = csv_status_text(CSV_OK);
 *   failure_count += unit_test_text("a quoted cell", text, right);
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
 * Compare a number with the one that is expected, and allow no difference.
 *
 * 0.0 and -0.0 are the same here. An infinity is only as large as itself, and "not a number" passes
 * only where it is expected.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param double actual
 *   The number to check.
 * @param double expected
 *   What it has to be.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_value(const char *name, double actual, double expected);

/**
 * Compare a number with the one that is expected, and allow a small difference. The rules of
 * unit_test_value() hold for an infinity and for "not a number".
 *
 *   struct unit_test_tolerance tolerance = unit_test_within(1e-12);
 *   failure_count += unit_test_close_value("the loss", tolerance, loss, 0.25);
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param struct unit_test_tolerance tolerance
 *   The largest difference that passes.
 * @param double actual
 *   The number to check.
 * @param double expected
 *   What it has to be.
 *
 * @return size_t
 *   0 when the check passed; otherwise 1.
 */
size_t unit_test_close_value(const char *name, struct unit_test_tolerance tolerance, double actual, double expected);

/**
 * Compare each number of an array with the one that is expected, as unit_test_value() does. The
 * line of a failure has the first one that differs.
 *
 * An array can't be compared with itself: the check would pass whatever stands in it.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const double *actual
 *   The numbers to check.
 * @param const double *expected
 *   What they have to be.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 *
 * @return size_t
 *   0 when all of them passed. 1 when one didn't, there is nothing to compare, both are one array,
 *   or a pointer is NULL.
 */
size_t unit_test_array(const char *name, const double *actual, const double *expected, size_t count);

/**
 * Compare each number of an array with the one that is expected, as unit_test_close_value() does.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param struct unit_test_tolerance tolerance
 *   The largest difference that passes, for each number.
 * @param const double *actual
 *   The numbers to check.
 * @param const double *expected
 *   What they have to be.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 *
 * @return size_t
 *   0 when all of them passed. 1 when one didn't, there is nothing to compare, both are one array,
 *   or a pointer is NULL.
 */
size_t unit_test_close_array(const char *name, struct unit_test_tolerance tolerance, const double *actual, const double *expected, size_t count);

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
 * Tell whether unit_test_close_value() would pass. It is for a check that counts, or that looks at
 * several numbers at once.
 *
 * @param struct unit_test_tolerance tolerance
 *   The largest difference that is close.
 * @param double actual
 *   The number to check.
 * @param double expected
 *   What it has to be.
 *
 * @return bool
 *   true when it is close. false when it isn't, also for a tolerance that the check refuses.
 */
bool unit_test_is_close(struct unit_test_tolerance tolerance, double actual, double expected);

/**
 * A function that runs one group of tests, such as run_parser_unit_tests().
 *
 * @return size_t
 *   The number of its failures: the sum of what its checks gave.
 */
typedef size_t (*unit_test_group_function)(void);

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

  /**
   * Where the group gets a new folder for its files, such as "build". NULL when it needs none.
   *
   * The new folder has a name of its own, such as build/tests-a1b2c3, and the program is in it
   * while the group runs. So two runs at the same time don't disturb each other, and a path that
   * doesn't begin at the root is one in this folder. When the group ends, the folder has to be
   * empty and is removed: a file that is left there is a failure, and stays. After a crash, all of
   * it stays.
   *
   * @var const char *folder.
   */
  const char *folder;
};

/**
 * Run the groups of a test program one after the other, and print a line for each after its own
 * checks. It is all that the main() of a program does:
 *
 *   int main(void) {
 *     static const struct unit_test_group groups[] = {
 *       {"the scale", run_scale_unit_tests, NULL},
 *       {"the report", run_report_unit_tests, "build"},
 *     };
 *     return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
 *   }
 *
 * A group fails when a check of it failed, also when it doesn't give that failure back. It fails
 * when it leaves another number of files open than there were before it, when it leaves something
 * in its folder, or when it ends within a case. The line says what it was:
 *
 *   [Failed] the parser: every check passed; files left open: 1.
 *
 * The other groups run too, so that one run shows every group that has a mistake. The files that
 * one leaves open don't count for those after it. When the open files can't be counted, or the
 * folder can't be made, the group fails too, because nothing is proven then.
 *
 * A group may run groups itself. All lines of such a run count as one failure for the group around
 * it, which gives that failure back from the exit code:
 *
 *   int status = unit_test_run_groups(groups, 2);
 *   failure_count += (status == EXIT_SUCCESS) ? 0 : 1;
 *
 * A check of the exit code, such as unit_test_int(), would count the run a second time: it prints a
 * failure of its own, and the line of the group says then that a failure wasn't given back. A run
 * that begins within a case fails too, and ends the case, so that no group has the name of a row
 * before its checks.
 *
 * A program that asks for memory uses unit_test_run_counted_groups(), or the function of its
 * library for memory that calls it.
 *
 * @param const struct unit_test_group *groups
 *   The groups, in the order in which they run.
 * @param size_t count
 *   The number of groups.
 *
 * @return int
 *   The exit code for main(): EXIT_SUCCESS when every group passed. EXIT_FAILURE when one failed,
 *   has no name or no function, or when there is no group.
 */
int unit_test_run_groups(const struct unit_test_group *groups, size_t count);

/**
 * Run the groups of a test program, as unit_test_run_groups() does, and count the blocks of memory
 * too. A group that leaves another number of blocks in use than there were before it fails.
 *
 * @param const struct unit_test_group *groups
 *   The groups, in the order in which they run.
 * @param size_t count
 *   The number of groups.
 * @param unit_test_block_counter_function count_blocks
 *   The function that counts the blocks in use. With NULL, each group fails, because nothing is
 *   proven then.
 * @param const void *context
 *   What that function gets; may be NULL.
 *
 * @return int
 *   The exit code for main(), as for unit_test_run_groups().
 */
int unit_test_run_counted_groups(const struct unit_test_group *groups, size_t count, unit_test_block_counter_function count_blocks, const void *context);

#endif // TEST_H
