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
 * @brief Report the checks of a test, compare numbers, arrays, texts and streams, give a
 *   test the streams, files, numbers and threads it needs, measure the slopes for a gradient,
 *   find calls whose arrays share memory, and run the groups of a test program.
 *
 * Each function that checks something prints one line that starts with [Passed]
 * or [Failed]. It returns 0 when the check passed and 1 when it failed, so a test
 * adds the results up and has failed when the sum isn't 0. unit_test_damaged_texts() and
 * unit_test_shared_memory() make many checks at once, and return how many of them failed. A
 * result that isn't added up is lost: the line says [Failed], and the program passes. Each line
 * is written out at once, so a crash in the next check takes none of them along.
 *
 * The other functions help a test, and print nothing: the test reports what they give. Only
 * unit_test_enter_folder(), unit_test_leave_folder() and unit_test_enter_language() print a line of
 * their own when they fail.
 *
 * Nothing passes by accident. A check fails, and its line says why, when a pointer
 * is NULL, when there is nothing to compare, when an array or a stream is compared with
 * itself, or when a tolerance is negative, infinite or not a number. Only
 * unit_test_text() takes a NULL as something to compare.
 *
 * The numbers in a line have the decimal sign of the language that the program has set with
 * setlocale(), such as "it is 1,5".
 *
 * The library keeps nothing between two calls, but for three pairs of functions:
 * unit_test_keep_errors() keeps the way back to the standard error,
 * unit_test_enter_folder() the way back to the folder before, and
 * unit_test_limit_file_size() the limit before. unit_test_wait_for() keeps whether one of its waits
 * has ended without its number. Only two functions call malloc():
 * unit_test_damaged_texts() takes a block for each copy, which is freed before the next one,
 * and unit_test_shared_memory() takes one for all its arrays. A stream that a function opens holds
 * memory of the C library until it is closed.
 *
 * It is plain C11, but for 16 functions: unit_test_open_pipe(),
 * unit_test_open_unfinished_pipe(), unit_test_keep_errors(), unit_test_take_errors(),
 * unit_test_enter_folder(), unit_test_leave_folder(), unit_test_file_exists(),
 * unit_test_limit_file_size(), unit_test_lift_file_limit(), unit_test_count_open_files(),
 * unit_test_count_inherited_files(), unit_test_wait_for() and unit_test_run_groups(), which counts
 * the open files, need POSIX, unit_test_open_full_disk() needs Linux, and
 * unit_test_open_nearly_full_disk() needs Linux with glibc. unit_test_run_threads() and
 * unit_test_wait_for() need the threads of C11, which a compiler may leave out.
 */

#ifndef TEST_H
#define TEST_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdio.h>

/**
 * Print the result of one check, such as
 * "[Passed] csv_write_record(): a quoted cell.".
 *
 * @param const char *subject
 *   What was checked, such as the function "csv_write_record()".
 * @param int has_passed
 *   0 when the check failed; any other number when it passed.
 * @param const char *name
 *   Which check it was, without a full stop.
 *
 * @return int
 *   0 when the check passed; 1 when it failed, or a text is NULL.
 */
int unit_test_report(const char *subject, int has_passed, const char *name);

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
 * @return int
 *   0 when the check passed; otherwise 1.
 */
int unit_test_value(const char *name, double actual, double expected, double tolerance);

/**
 * Compare a float with the one that is expected, as unit_test_value() does. A failure
 * shows the digits of a float.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param float actual
 *   The number to check.
 * @param float expected
 *   What it has to be.
 * @param float tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return int
 *   0 when the check passed; otherwise 1.
 */
int unit_test_valuef(const char *name, float actual, float expected, float tolerance);

/**
 * Compare a long double with the one that is expected, as unit_test_value() does.
 *
 * Valgrind calculates with 64 bits here, and the largest long double is an infinity there.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param long double actual
 *   The number to check.
 * @param long double expected
 *   What it has to be.
 * @param long double tolerance
 *   The largest difference that passes: 0 or more, and finite.
 *
 * @return int
 *   0 when the check passed; otherwise 1.
 */
int unit_test_valuel(const char *name, long double actual, long double expected, long double tolerance);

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
 * @return int
 *   0 when all of them passed. 1 when one didn't, there is nothing to compare, both are
 *   one array, or a pointer is NULL.
 */
int unit_test_array(const char *name, const double *actual, const double *expected, size_t count, double tolerance);

/**
 * Check that two arrays hold the same bits, as two runs with the same input have to.
 *
 * 0.0 and -0.0 differ here, and so do two that are "not a number" with different
 * bits. The line of a failure has the first difference. An array can't be compared with
 * itself. There is no such function for a long double, because some of its bytes are no
 * part of the number: unit_test_is_same_numberl() compares two of them.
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
 * @return int
 *   0 when all of them are identical. 1 when two differ, there is nothing to compare,
 *   both are one array, or a pointer is NULL.
 */
int unit_test_identical(const char *name, const double *first, const double *second, size_t count);

/**
 * Check that two arrays of floats hold the same bits, as unit_test_identical() does.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const float *first
 *   One array.
 * @param const float *second
 *   The other array.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 *
 * @return int
 *   0 when all of them are identical. 1 when two differ, there is nothing to compare,
 *   both are one array, or a pointer is NULL.
 */
int unit_test_identicalf(const char *name, const float *first, const float *second, size_t count);

/**
 * Tell whether two numbers have the same value and the same sign, without printing
 * anything. So 0.0 and -0.0 differ. Two that are "not a number" are the same,
 * whatever their signs are.
 *
 * @param double first
 *   One number.
 * @param double second
 *   The other number.
 *
 * @return int
 *   1 when they are the same; otherwise 0.
 */
int unit_test_is_same_number(double first, double second);

/**
 * Tell whether two floats are the same, as unit_test_is_same_number() does.
 *
 * @param float first
 *   One number.
 * @param float second
 *   The other number.
 *
 * @return int
 *   1 when they are the same; otherwise 0.
 */
int unit_test_is_same_numberf(float first, float second);

/**
 * Tell whether two long doubles are the same, as unit_test_is_same_number() does.
 * memcmp() can't tell this, because some of their bytes are no part of the number.
 *
 * @param long double first
 *   One number.
 * @param long double second
 *   The other number.
 *
 * @return int
 *   1 when they are the same; otherwise 0.
 */
int unit_test_is_same_numberl(long double first, long double second);

/**
 * Tell whether two arrays hold the same numbers, by the rule of unit_test_is_same_number(),
 * without printing anything. It is for a test with several arrays in one check;
 * unit_test_identical() shows where two arrays differ.
 *
 * @param const double *first
 *   One array.
 * @param const double *second
 *   The other array.
 * @param size_t count
 *   How many numbers each array has, at least 1.
 *
 * @return int
 *   1 when all of them are the same. 0 when two differ, there is nothing to compare, both are
 *   one array, or a pointer is NULL.
 */
int unit_test_are_same_numbers(const double *first, const double *second, size_t count);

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
 * @return int
 *   1 when it is; otherwise 0, also for "not a number" where another one is expected, and for a
 *   tolerance that unit_test_value() refuses.
 */
int unit_test_is_close(double actual, double expected, double tolerance);

/**
 * Tell whether a long double is close to the expected one, as unit_test_is_close() does.
 *
 * @param long double actual
 *   The number to check.
 * @param long double expected
 *   What it has to be.
 * @param long double tolerance
 *   The largest difference that is close: 0 or more, and finite.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
int unit_test_is_closel(long double actual, long double expected, long double tolerance);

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
 * Give the distance from 1 to the next long double, as the program really calculates.
 *
 * Mostly this is LDBL_EPSILON. Valgrind calculates a long double with the digits of a double,
 * and there it is DBL_EPSILON. So a test can ask for the digits that are there, and leave out
 * a check that needs more:
 *
 *   int has_long_digits = unit_test_long_double_epsilon() < DBL_EPSILON;
 *
 * @return double
 *   The distance.
 */
double unit_test_long_double_epsilon(void);

/**
 * Compare a text with the one that is expected.
 *
 * The line of a failure shows both, and the index of the first byte that differs:
 *
 *   [Failed] the header: at index 3, it is "id,name<0a>", and "id;name<0a>" is expected.
 *
 * - **A byte that isn't printable ASCII** stands there as <0a>, with its two
 *   hexadecimal digits. So the line of a failure is always one line.
 * - **When one of the two is longer than 60 bytes,** both start 20 bytes before the
 *   difference and show 60 at most, with three dots where something is left out.
 * - **NULL stands without quotes,** so it can't be taken for the text "NULL".
 * - **The same address twice is no mistake here,** as it is for arrays: two equal texts
 *   in the source can have one address, and a function may give back the pointer that it
 *   got.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param const char *actual
 *   The text to check, or NULL.
 * @param const char *expected
 *   What it has to be. With NULL, the check passes when there is no text.
 *
 * @return int
 *   0 when both are the same text, or both are NULL; otherwise 1.
 */
int unit_test_text(const char *name, const char *actual, const char *expected);

/**
 * Mark an array before a call, to see afterwards what the call has changed in it.
 *
 * Each byte gets the same value, 0xA5. As a double, a float or an int, that is a number that no
 * test expects.
 *
 * @param void *values
 *   The array. It may have values of any type. NULL does nothing.
 * @param size_t count
 *   How many values it has.
 * @param size_t value_size
 *   How many bytes a value has, such as sizeof(double).
 */
void unit_test_mark_values(void *values, size_t count, size_t value_size);

/**
 * Count the values that have lost the mark of unit_test_mark_values(). It prints nothing.
 *
 * @param const void *values
 *   The array.
 * @param size_t count
 *   How many values it has.
 * @param size_t value_size
 *   How many bytes a value has, as for unit_test_mark_values().
 *
 * @return size_t
 *   How many values have another byte than their mark. 1 when the array is NULL, or there is
 *   nothing to look at: a check that wants 0 fails then.
 */
size_t unit_test_count_changes(const void *values, size_t count, size_t value_size);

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
  UNIT_TEST_FLOAT,

  /**
   * long double.
   */
  UNIT_TEST_LONG_DOUBLE,
};

/**
 * A function that calls the tested one with its arrays at given places. It has to give the
 * same results each time it finds the same numbers in them.
 *
 * @param void *const *arrays
 *   Where the arrays begin, in the order of their list. They hold numbers between 0 and 1.
 * @param void *context
 *   The context of the struct unit_test_shared_call.
 *
 * @return int
 *   0 when the tested function took the call; any other number when it refused it.
 */
typedef int (*unit_test_shared_runner_function)(void *const *arrays, void *context);

/**
 * An array of a call, for unit_test_shared_memory(). A field that is left out is 0 or NULL.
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
   * 0 when the call only reads the array; any other number when it writes it, also when it
   * reads it too.
   *
   * @var int is_written.
   */
  int is_written;

  /**
   * The name of an array in whose place this one may stand, such as "the input" for an output
   * that may be written over it. NULL when there is none.
   *
   * @var const char *in_place_of.
   */
  const char *in_place_of;
};

/**
 * A call of a function that takes arrays, for unit_test_shared_memory().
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
   * The list of all arrays that the call reads or writes, also those that stand in an object
   * of the caller.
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
 * Check that a function refuses a call whose arrays share memory, where it would write a
 * result over a number that it still needs, and takes every other call.
 *
 * Each two arrays are tried in one place, with the start of one at the second and at the last
 * number of the other one, in both orders, and side by side, in both orders:
 *
 * - **Two that share a number, and one of them is written:** the call has to be refused, and
 *   to leave every number as it was.
 * - **Two that share a number, and are only read:** the call has to be taken.
 * - **Two in one place, and in_place_of allows it:** the call has to be taken, and to write the
 *   same numbers as with all arrays apart.
 * - **Two side by side:** the same.
 *
 * A call that is taken may not change a number in an array that is only read, or outside of its
 * arrays. The function allocates one block, and frees it.
 *
 * There is one line for each two arrays. A function that compares only where its arrays begin
 * gives the second one:
 *
 *   [Passed] dense_layer_forward(): the input and the output.
 *   [Failed] dense_layer_forward(): the bias and the output: with the output at index 1 of
 *   the bias, it is taken, and has to be refused.
 *
 * @param const struct unit_test_shared_call *call
 *   The call.
 *
 * @return int
 *   How many of the lines are failures. 1 when the call isn't right with all arrays apart, its
 *   description is wrong, the memory is missing, or a pointer is NULL.
 */
int unit_test_shared_memory(const struct unit_test_shared_call *call);

/**
 * Open a temporary file that holds a text, to test a function that reads.
 *
 * It can be read, written and wound back, and it is gone when it is closed.
 *
 * @param const char *text
 *   The text. It may have zero bytes inside.
 * @param size_t length
 *   The length of the text; 0 for an empty file.
 *
 * @return FILE*
 *   The file, at its start, which the caller closes; NULL when the text is NULL or
 *   the file can't be made.
 */
FILE* unit_test_open_text(const char *text, size_t length);

/**
 * Open a stream that gives a text and can't go back, as the standard input often
 * can't. It needs POSIX.
 *
 * The whole text is written before anybody reads, so it has to fit into a pipe.
 *
 * @param const char *text
 *   The text. It may have zero bytes inside.
 * @param size_t length
 *   The length of the text, at most PIPE_BUF of <limits.h>: 4096 on Linux, and 512
 *   or more on every system.
 *
 * @return FILE*
 *   The end to read from, which the caller closes; NULL when the text is NULL or
 *   too long, or the pipe can't be made.
 */
FILE* unit_test_open_pipe(const char *text, size_t length);

/**
 * Open a stream that gives a text and then fails, to test a function that has to
 * tell a read error from the end of a file. It needs POSIX.
 *
 * It is a pipe whose writing end stays open: the read after the text fails with
 * EAGAIN, and finds no end. When clearerr() was called and more text was written to
 * the other end, the stream goes on with that.
 *
 * @param const char *text
 *   The text. It may have zero bytes inside.
 * @param size_t length
 *   The length of the text, at most PIPE_BUF of <limits.h>. With 0, the first read
 *   fails.
 * @param int *writing_end
 *   Receives the end to write to. The caller closes it with close(), after the stream:
 *   when it is closed before, the text has an ordinary end.
 *
 * @return FILE*
 *   The end to read from, which the caller closes; NULL when a pointer is NULL, the
 *   text is too long, or the pipe can't be made. Nothing is open then.
 */
FILE* unit_test_open_unfinished_pipe(const char *text, size_t length, int *writing_end);

/**
 * Open a stream to a disk that is full, to test a function that writes. It needs
 * the file /dev/full of Linux.
 *
 * The stream has a buffer, so what doesn't fit into it fails at once, and the rest
 * when it is flushed or closed. After setvbuf() with _IONBF, each write fails.
 *
 * @return FILE*
 *   The stream, which the caller closes; NULL when there is no such file. It never
 *   makes one.
 */
FILE* unit_test_open_full_disk(void);

/**
 * Open a stream to a disk that fills up in the middle of a file, to test a function
 * that writes several parts, such as a header and then rows. It needs the file
 * /dev/full of Linux, and the buffer of glibc.
 *
 * - **The stream takes as many bytes as it has room for,** in one write or in many,
 *   and the first write that needs more fails.
 * - **Nothing reaches the disk.** So fflush() and fclose() fail too, also when there
 *   was room for everything.
 * - **After a failure, the buffer is empty,** and the stream takes buffer_size bytes
 *   again, which are lost. So a function that forgets to look at one result can get
 *   good ones after it. ferror() still tells the failure.
 *
 * @param char *buffer
 *   The memory for the buffer. The stream uses it until it is closed.
 * @param size_t buffer_size
 *   Its size, which has to be larger than room.
 * @param size_t room
 *   How many bytes the stream takes. With 0, the first byte fails.
 *
 * @return FILE*
 *   The stream, which the caller closes; NULL when the buffer is NULL or not larger
 *   than room, or there is no such file. It never makes one.
 */
FILE* unit_test_open_nearly_full_disk(char *buffer, size_t buffer_size, size_t room);

/**
 * Tell whether a stream holds a text and nothing else, without printing anything.
 *
 * It reads from the start, also when the stream was just written. A stream that
 * can't go back is read from where it is. unit_test_stream_text() also shows what the
 * stream holds.
 *
 * A stream that failed before is refused: when a write is lost, what is left can be the
 * text that is expected. A test that goes back itself does so with fseek(), because
 * rewind() and clearerr() forget the failure.
 *
 * So a 0 has several reasons. A test that expects one asks first whether there is a
 * stream: one that couldn't be opened gives a 0 too.
 *
 * @param FILE *stream
 *   The stream, which can be read. It is at its end when the answer is 1.
 * @param const char *expected
 *   The text. It may have zero bytes inside.
 * @param size_t length
 *   The length of the text.
 *
 * @return int
 *   1 when it does; 0 when it doesn't, can't be read, failed before, or a pointer is
 *   NULL.
 */
int unit_test_stream_holds(FILE *stream, const char *expected, size_t length);

/**
 * Compare what a stream holds with the text that is expected.
 *
 * It reads as unit_test_stream_holds() does: from the start when the stream can go back.
 * The line of a failure shows both texts as unit_test_text() does, up to 60 bytes of
 * each:
 *
 *   [Failed] the table: at index 3, it is "id,1<0a>", and "id;1<0a>" is expected.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param FILE *stream
 *   The stream, which can be read. It is at its end when the check passes.
 * @param const char *expected
 *   The text. It may have zero bytes inside.
 * @param size_t length
 *   The length of the text. With 0, the check passes when the stream is empty.
 *
 * @return int
 *   0 when the stream holds this text and nothing else. 1 when it doesn't, can't be read
 *   to its end, failed before, or a pointer is NULL.
 */
int unit_test_stream_text(const char *name, FILE *stream, const char *expected, size_t length);

/**
 * Compare what two streams hold, such as the results of two runs.
 *
 * It reads as unit_test_stream_holds() does: from the start when a stream can go back.
 * The line of a failure shows the first difference, as two bytes or as the end of one
 * stream:
 *
 *   [Failed] two runs: at index 3, the first stream has "<0a>", and the second has "7".
 *
 * Two streams with nothing to read are a failure: a test that wrote nothing would pass
 * otherwise. So is the same stream given twice.
 *
 * @param const char *name
 *   Which check it is, without a full stop.
 * @param FILE *first
 *   One stream, which can be read. It is at its end when the check passes.
 * @param FILE *second
 *   The other one.
 *
 * @return int
 *   0 when both hold the same bytes. 1 when they differ, there is nothing to compare,
 *   both are one stream, a stream can't be read to its end or failed before, or a pointer
 *   is NULL.
 */
int unit_test_streams(const char *name, FILE *first, FILE *second);

/**
 * Write a file with some bytes, for a function that takes a path.
 *
 * @param const char *path
 *   The file. What it held before is lost, and the caller removes it in the end.
 * @param const char *bytes
 *   What it has to hold. It may have zero bytes inside.
 * @param size_t length
 *   How many bytes there are; 0 for an empty file.
 *
 * @return int
 *   0 on success; 1 when a pointer is NULL, or the file can't be written whole. A part of
 *   it can be there then.
 */
int unit_test_write_file(const char *path, const char *bytes, size_t length);

/**
 * Tell whether a file holds some bytes and nothing else, without printing anything.
 *
 * A test that expects a 0 asks first whether the file is there: one that is missing gives
 * a 0 too.
 *
 * @param const char *path
 *   The file.
 * @param const char *bytes
 *   What it has to hold. It may have zero bytes inside.
 * @param size_t length
 *   How many bytes there are.
 *
 * @return int
 *   1 when it does; 0 when it doesn't, can't be read, or a pointer is NULL.
 */
int unit_test_file_holds(const char *path, const char *bytes, size_t length);

/**
 * Tell whether something has this path: a file, a folder, or a link, also one that leads
 * nowhere. It prints nothing, and needs POSIX.
 *
 * @param const char *path
 *   The path.
 *
 * @return int
 *   1 when something has it, and 0 when nothing does. A path below a file is 0 too. -1 when
 *   the system can't look, as in a folder that the program may not enter, or the path is NULL.
 *   So a test compares the result with 1 or with 0: a file that has to be gone isn't gone
 *   because nobody could look.
 */
int unit_test_file_exists(const char *path);

/**
 * Let no file grow above a size, to test what a program does on a full disk: a write fails
 * with EFBIG there. unit_test_lift_file_limit() ends it. Both need POSIX.
 *
 * It holds for the whole process and each file it writes, also for one that takes its results.
 * So a test prints nothing in between. A file that is larger already stays as it is.
 *
 * @param size_t size
 *   How many bytes a file may have.
 *
 * @return int
 *   0 on success; 1 when a limit is set already, or the system refuses it.
 */
int unit_test_limit_file_size(size_t size);

/**
 * Set the size that a file may have back to what it was before unit_test_limit_file_size(). errno
 * stays as it is, so that a test can look at the reason of its call afterwards.
 *
 * @return int
 *   0 on success; 1 when no limit is set, or the system refuses it.
 */
int unit_test_lift_file_limit(void);

/**
 * Keep what the program writes to the standard error from here on, to test the
 * message of one call, or that there is none. unit_test_take_errors() gives it, and
 * brings the standard error back. Both need POSIX.
 *
 * - **What was printed before,** and still waits in a buffer, goes to the standard
 *   error first.
 * - **Each call makes a file of its own,** such as errors-a1b2c3. So two runs of a test
 *   at the same time don't disturb each other.
 * - **When the program ends in between,** as after a crash, the file stays. The
 *   report of a sanitizer stands in it then, and not on the screen.
 * - **No other thread may write errors** in between: they would land in the file too.
 * - **A program that the test starts** in between writes its errors to the file. It
 *   doesn't get the way back.
 *
 * @param const char *folder
 *   The folder for the file, such as the one of the build. When its path doesn't begin at
 *   the root, the program has to be in the same folder when it takes the errors.
 *
 * @return int
 *   0 on success. 1 when the folder is NULL or an empty text, errors are kept already,
 *   the standard error is closed, what waits in its buffer can't be written, the file
 *   can't be made, or the system refuses to put it in the place of the standard error.
 *   The standard error stays as it is then.
 */
int unit_test_keep_errors(const char *folder);

/**
 * Bring the standard error back, and give what was written to it since
 * unit_test_keep_errors(). It isn't shown again: a test prints the text when it isn't
 * the right one. The file is removed.
 *
 * @param char *text
 *   Receives as much of the errors as it has room for. It always ends with a zero
 *   byte, and it is empty after a -1.
 * @param size_t size
 *   The room of the text, with its zero byte: at least 1.
 *
 * @return long
 *   How many bytes were written. When that is size or more, the text is cut. -1 when
 *   nothing is kept, the text is NULL, the size is 0, or the file can't be written
 *   and read to its end. The standard error is back then too, unless the system
 *   refuses it: in that case the errors are still kept.
 */
long unit_test_take_errors(char *text, size_t size);

/**
 * Make a folder with a name of its own, such as tests-a1b2c3, and go there, so that two
 * runs of the tests at the same time don't disturb each other's files. It needs POSIX.
 *
 * From here on, a path that doesn't begin at the root is one in this folder. A test that
 * reads a file of its repository does so before, or by a path from the root.
 *
 * A failure prints a line; a success prints nothing. A test program calls it before its
 * first group, and ends when it fails: the tests would write their files where they are.
 *
 * When the program ends before unit_test_leave_folder(), as after a crash, the folder stays,
 * with everything that the tests wrote. The next run makes its own.
 *
 * @param const char *parent
 *   The folder in which it is made, such as the one of the build.
 *
 * @return int
 *   0 on success. 1 when the parent is NULL, the program has entered a folder already, or
 *   no folder can be made there. The program stays where it is then.
 */
int unit_test_enter_folder(const char *parent);

/**
 * Go back to the folder before unit_test_enter_folder(), and check that no test has left
 * a file or a folder behind. It needs POSIX.
 *
 * The folder is removed. When something is left in it, it stays, and the line of the
 * failure has its path.
 *
 * @return int
 *   0 when the folder was empty. 1 when something is left there, the folder can't be
 *   removed, no folder was entered, or there is no way back.
 */
int unit_test_leave_folder(void);

/**
 * Numbers that stand in the place of random ones, so that a test knows what a function
 * gets from its generator.
 */
struct unit_test_planned_numbers {

  /**
   * The numbers, in their order.
   *
   * @var const double *numbers.
   */
  const double *numbers;

  /**
   * How many there are.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * How often a number was asked for. It starts at 0, and a test can look at it.
   *
   * @var size_t given_count.
   */
  size_t given_count;
};

/**
 * Give the next planned number. A function that takes a generator, as a function and its
 * context, gets this one and the numbers.
 *
 * After the last number it begins again with the first one.
 *
 * @param void *planned
 *   The numbers: a struct unit_test_planned_numbers. Its given_count goes up by 1.
 *
 * @return double
 *   The number; "not a number" when there are no numbers, or a pointer is NULL.
 */
double unit_test_next_number(void *planned);

/**
 * Set the program to a language in which numbers look different, and check that 0.5 does. A
 * failure prints a line. unit_test_leave_language() ends it.
 *
 * A machine without the language is a failure, and no reason to leave the tests out: nobody
 * would notice that they don't run.
 *
 * No other thread may run in between: the language belongs to the whole program.
 *
 * @param const char *language
 *   The language, as setlocale() takes it, such as "es_ES.utf8".
 * @param const char *half
 *   How it writes 0.5, such as "0,5".
 *
 * @return int
 *   0 on success. 1 when the machine doesn't have the language, it writes 0.5 in another way,
 *   or a pointer is NULL. The program is set to "C" then.
 */
int unit_test_enter_language(const char *language, const char *half);

/**
 * Set the program back to "C", the language in which each program starts.
 */
void unit_test_leave_language(void);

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
 *   What unit_test_run_groups() got for it, such as a counter.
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
 * Count how many files the process has open, with the three standard streams.
 *
 * Each file number from 0 up to the limit that sysconf(_SC_OPEN_MAX) gives, and
 * at most 65536, is asked about with fcntl(). The lowest free number alone isn't enough: a
 * file with a higher one could stay open behind it. It needs POSIX.
 *
 * Another thread can have a file open for a moment, such as the one with which
 * AddressSanitizer watches a memory limit. So the files are counted until two counts
 * in a row give the same number.
 *
 * @return int
 *   How many files are open; -1 when the limit can't be found out, or when ten counts never
 *   gave the same number twice in a row.
 */
int unit_test_count_open_files(void);

/**
 * Count the open files that a program would get when this one started it: those without
 * FD_CLOEXEC, with the three standard streams.
 *
 * A test counts before a file is opened and while it is open. The rules of
 * unit_test_count_open_files() hold for it too, also the one for other threads.
 *
 * @return int
 *   How many there are; -1 when the limit can't be found out, or when ten counts never gave
 *   the same number twice in a row.
 */
int unit_test_count_inherited_files(void);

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
 * @param size_t group_count
 *   How many there are.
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
int unit_test_run_groups(const struct unit_test_group *groups, size_t group_count, unit_test_block_counter_function count_blocks, const void *context);

/**
 * A function that takes a text, or refuses it as it should, such as a reader of a file format. It
 * is given the text, and only the text, and must not keep it.
 *
 * @param const char *text
 *   The text, in a block of exactly length bytes, with no zero byte behind it. It may hold zero
 *   bytes inside.
 * @param size_t length
 *   How many bytes the text has.
 * @param void *context
 *   What unit_test_damaged_texts() got for it.
 *
 * @return int
 *   0 when it did right: it took the text, or it refused it as it should. Any other number is a
 *   failed check.
 */
typedef int (*unit_test_reader_function)(const char *text, size_t length, void *context);

/**
 * Give a reader every damaged copy of a text, and then the text as it is, and report each copy that
 * it did wrong with. A damaged copy has one byte changed, missing or doubled, or the text cut
 * short:
 *
 * - every shorter beginning, from no byte to all but one;
 * - each byte replaced, one at a time, by a zero byte, a line end, a space, a double quote, a
 *   comma, a hyphen, the digit 9 and the byte 255, never by itself;
 * - each byte left out;
 * - each byte twice.
 *
 * The reader is called once for each damaged copy, in that order, and then once for the text as it
 * is. Each copy is a block of exactly its length in bytes, without a zero byte behind it, so a
 * reader that looks one byte too far is seen by AddressSanitizer and Valgrind. A caller that needs
 * a zero byte or a file has to make its own. The block is freed after the reader returns.
 *
 * The copy without a byte is a block of 0 bytes. C lets malloc() give NULL for it; the usual
 * systems give a block. With a malloc() that doesn't, the check fails and says that there is no
 * memory.
 *
 * A failure line names the damage and its place, such as
 *
 *   [Failed] a CSV table: byte 17 replaced by a zero byte.
 *
 * The first byte is byte 0.
 *
 * At most ten such lines are printed; when there are more, one line follows with their number in
 * all. When there is no failure, one [Passed] line is printed.
 *
 * @param const char *name
 *   Which check it is, without a full stop, such as "a CSV table".
 * @param const char *text
 *   The text. It may hold zero bytes inside.
 * @param size_t length
 *   How many bytes the text has; 0 for an empty text.
 * @param unit_test_reader_function reader
 *   The function that takes a text, or refuses it as it should.
 * @param void *context
 *   What the reader gets on every call; may be NULL.
 *
 * @return int
 *   The number of failures, so 0 when every copy was taken or refused as it should be. A copy for
 *   which no memory was left is one more failure, and the copies behind it aren't tried. 1 when a
 *   pointer is NULL.
 */
int unit_test_damaged_texts(const char *name, const char *text, size_t length, unit_test_reader_function reader, void *context);

/**
 * A function that calculates one number, mostly a loss, from the values that
 * unit_test_measure_slopes() moves.
 *
 * It finds the values in its context, and gives the same number for the same values each time:
 * a dropout needs the same draws in each call, and a training a learning rate of 0.
 *
 * @param void *context
 *   What the caller of unit_test_measure_slopes() has given.
 *
 * @return double
 *   The number; NAN when it can't be calculated.
 */
typedef double (*unit_test_loss_function)(void *context);

/**
 * Measure how a loss changes with each of some values, to check the gradient that a backward
 * pass has calculated: unit_test_array() compares the two.
 *
 * Each value is moved by one step and by two steps, up and down, and gets its own number back.
 * The slope comes from these four losses. Its error shrinks with the fourth power of the step.
 * But a very small step loses digits: with values around 1, 1e-4 is a good step, and with 1e-6
 * the error is about a hundred times as large.
 *
 *   int status = unit_test_measure_slopes(weights, count, 1e-4, calculate_loss, &network, slopes);
 *   failure_count += unit_test_report("the slopes", status == 0, "can be measured");
 *   failure_count += unit_test_array("the gradient", gradient, slopes, count, 1e-8);
 *
 * A function with a kink, such as max(0, x), has no slope there: no value may lie within two
 * steps of it.
 *
 * @param double *values
 *   The values: weights, or an input. The loss function reads them here.
 * @param size_t count
 *   How many values there are, at least 1.
 * @param double step
 *   How far a value is moved: more than 0, and finite.
 * @param unit_test_loss_function calculate_loss
 *   Calculates the loss. When it also writes a gradient, as a training does, that has to be
 *   another array than the one that is checked, or a copy is checked.
 * @param void *context
 *   What it gets with each call.
 * @param double *slopes_out
 *   Receives a slope for each value.
 *
 * @return int
 *   0 on success. 1 when a slope isn't finite, because a loss is an infinity or NAN, or because
 *   the step is too small to move its value, such as 1e-4 at 1e13; the slope is NAN then, and the
 *   others are right. Also 1 when there is no value, the step is wrong, or a pointer
 *   other than the context is NULL; nothing is written then.
 */
int unit_test_measure_slopes(double *values, size_t count, double step, unit_test_loss_function calculate_loss, void *context, double *slopes_out);

/**
 * What one thread of unit_test_run_threads() runs.
 *
 * @param void *argument
 *   Its own argument.
 *
 * @return int
 *   0 when its part of the test went well; anything else is a failure.
 */
typedef int (*unit_test_thread_function)(void *argument);

/**
 * The most threads that unit_test_run_threads() starts.
 */
#define UNIT_TEST_MOST_THREADS 64

/**
 * Run a function on several threads at the same time, and wait for all of them.
 *
 * No thread begins before the last one has started. Otherwise the first one would often be
 * through before the second one starts, and the test would never see two at once. It needs the
 * threads of C11.
 *
 * @param unit_test_thread_function function
 *   The function.
 * @param void *const *arguments
 *   An argument for each thread. One of them may be NULL.
 * @param size_t count
 *   How many threads there are, from 1 to UNIT_TEST_MOST_THREADS.
 *
 * @return size_t
 *   How many threads failed: they couldn't start, or gave something else than 0. The others run
 *   also when one can't start. 1 when the count is wrong, or a pointer is NULL; no thread runs
 *   then.
 */
size_t unit_test_run_threads(unit_test_thread_function function, void *const *arguments, size_t count);

/**
 * Wait until a number that other threads count up is large enough, for 60 seconds at most.
 *
 * With a mistake in the tested code, the other threads may never come. A loop of the test's own
 * would hang then, and nobody would see which check it was. This wait ends, and the test reports
 * the 0 as a failed check. After that every other wait in the program lasts a second at most, so
 * such a mistake costs little more than a minute in all.
 *
 * It needs the threads and the atomics of C11, and a clock of POSIX.
 *
 * @param const atomic_int *number
 *   The number. For a flag, wait until it is 1.
 * @param int expected
 *   What it has to reach.
 *
 * @return int
 *   1 when the number is that large or larger. 0 when it wasn't in time, the clock can't be read,
 *   or the number is NULL.
 */
int unit_test_wait_for(const atomic_int *number, int expected);

#endif // TEST_H
