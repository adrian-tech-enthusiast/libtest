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
 * @file failures_main.c
 * @brief Print the line of each check that passes, and of each that fails. The whole output is
 *   compared with expected/failures.txt.
 */

/**
 * The tests write to one end of a pipe, which C11 doesn't have.
 */
#define _POSIX_C_SOURCE 200809L

#include <float.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../include/test.h"
#include "../include/test_arrays.h"
#include "../include/test_damaged_texts.h"
#include "../include/test_files.h"
#include "../include/test_float.h"
#include "../include/test_long_double.h"
#include "../include/test_surroundings.h"
#include "close_stream.h"

/**
 * The next smaller number than 0.5 for a float.
 */
#define BELOW_HALF (0.5F - (FLT_EPSILON / 4))

/**
 * The longest text that a line shows whole. Each ten bytes begin with a letter of their
 * own: index 25 is the 5 of c.
 */
#define TEXT_OF_60 "a123456789b123456789c123456789d123456789e123456789f123456789"

/**
 * A text with ten bytes more.
 */
#define TEXT_OF_70 TEXT_OF_60 "g123456789"

/**
 * Two numbers and a tolerance. A float holds each of them.
 */
struct value_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number to check.
   *
   * @var float actual.
   */
  float actual;

  /**
   * What it has to be.
   *
   * @var float expected.
   */
  float expected;

  /**
   * The largest difference that passes.
   *
   * @var float tolerance.
   */
  float tolerance;
};

/**
 * Two arrays, how many numbers of them are compared, and a tolerance.
 */
struct array_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The numbers to check.
   *
   * @var const double *actual.
   */
  const double *actual;

  /**
   * What they have to be.
   *
   * @var const double *expected.
   */
  const double *expected;

  /**
   * How many of them are compared.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The largest difference that passes; 0 where only the bits are compared.
   *
   * @var double tolerance.
   */
  double tolerance;
};

/**
 * Two arrays of floats, and how many numbers of them are compared.
 */
struct float_array_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * One array.
   *
   * @var const float *first.
   */
  const float *first;

  /**
   * The other array.
   *
   * @var const float *second.
   */
  const float *second;

  /**
   * How many of them are compared.
   *
   * @var size_t count.
   */
  size_t count;
};

/**
 * Two texts.
 */
struct text_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text to check, or NULL.
   *
   * @var const char *actual.
   */
  const char *actual;

  /**
   * What it has to be, or NULL.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * What two streams hold.
 */
struct stream_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The bytes of the first stream.
   *
   * @var const char *first.
   */
  const char *first;

  /**
   * How many they are.
   *
   * @var size_t first_length.
   */
  size_t first_length;

  /**
   * The bytes of the second stream.
   *
   * @var const char *second.
   */
  const char *second;

  /**
   * How many they are.
   *
   * @var size_t second_length.
   */
  size_t second_length;
};

/**
 * The numbers for the three functions that compare one. None of them is infinite.
 */
static const struct value_case value_cases[] = {
  {"the same number", 2.5F, 2.5F, 0},
  {"the next number", 1 + FLT_EPSILON, 1, 0},
  {"larger by the tolerance", 2.5F, 2, 0.5F},
  {"smaller by the tolerance", 1.5F, 2, 0.5F},
  {"larger by more than the tolerance", 2.5F, 2, BELOW_HALF},
  {"smaller by more than the tolerance", 1.5F, 2, BELOW_HALF},
  {"0.0 and -0.0", 0.0F, -0.0F, 0},
  {"not a number, expected", NAN, NAN, 0},
  {"not a number, expected with the other sign", -NAN, NAN, 0},
  {"not a number, not expected", NAN, 1, FLT_MAX},
  {"a number in place of not a number", 1, NAN, FLT_MAX},
  {"a tolerance of -0.0", 2.5F, 2.5F, -0.0F},
  {"a negative tolerance", 2.5F, 2.5F, -0.5F},
  {"a tolerance that is not a number", 2.5F, 2.5F, NAN},
  {"an infinite tolerance", 2.5F, 2.5F, INFINITY},
  {NULL, 2.5F, 2.5F, 0},
};

/**
 * The same with an infinity in each case. Every type prints the same text for them.
 */
static const struct value_case infinity_cases[] = {
  {"an infinity, expected", INFINITY, INFINITY, 0},
  {"the other infinity", INFINITY, -INFINITY, 1024},
  {"an infinity, not expected", INFINITY, 1, 1024},
  {"a number in place of an infinity", 1, INFINITY, 1024},
};

/**
 * How many cases the two tables have.
 */
#define VALUE_COUNT (sizeof(value_cases) / sizeof(value_cases[0]))
#define INFINITY_COUNT (sizeof(infinity_cases) / sizeof(infinity_cases[0]))

/**
 * Ten bytes that a line shows with four characters each.
 */
#define TEN_LINE_ENDS "\n\n\n\n\n\n\n\n\n\n"

/**
 * The texts, for unit_test_text() and unit_test_stream_text().
 */
static const struct text_case text_cases[] = {
  {"the same text", "id,name", "id,name"},
  {"two empty texts", "", ""},
  {"no text, as expected", NULL, NULL},
  {"the first byte differs", "Id", "id"},
  {"the last byte differs", "id,name", "id,namf"},
  {"the text is longer", "id,name", "id"},
  {"the text is shorter", "id", "id,name"},
  {"an empty text", "", "id"},
  {"nothing was expected", "id", ""},
  {"no text", NULL, "NULL"},
  {"a text where none was expected", "NULL", NULL},
  {"bytes that can't be printed", "a\r\n\t\x1F\x7F\xC3\xBC ~", "a\n"},
  {"a line of 60 bytes is whole", TEXT_OF_60, "a123456789b123456789c123456789d123456789e123456789f12345678"},
  {"one byte more is cut", TEXT_OF_60 "g", "a"},
  {"the first byte of a long text differs", TEXT_OF_70, "b"},
  {"a difference at index 20: both from their start", TEXT_OF_70, "a123456789b123456789!123456789d123456789e123456789f123456789g123456789"},
  {"a difference at index 21: both from index 1", TEXT_OF_70, "a123456789b123456789c!23456789d123456789e123456789f123456789g123456789"},
  {"a long text that ends too early", TEXT_OF_70, TEXT_OF_70 "h123456789i123456789"},
  {"a long text was expected", "a123456789b123456789c123456789", TEXT_OF_70},
  {"a long text where a short one was expected", TEXT_OF_70, "a123456789b123456789c123456789"},
  {"the longest line, with dots on both sides", TEN_LINE_ENDS TEN_LINE_ENDS TEN_LINE_ENDS TEN_LINE_ENDS TEN_LINE_ENDS TEN_LINE_ENDS TEN_LINE_ENDS TEN_LINE_ENDS TEN_LINE_ENDS, TEN_LINE_ENDS TEN_LINE_ENDS TEN_LINE_ENDS TEN_LINE_ENDS "a"},
  {"a long text that goes on behind the expected end", TEXT_OF_70, "a123456789b123456789c123456789d123456789e123456789"},
  {NULL, "id", "id"},
};

/**
 * What the streams hold, for unit_test_streams().
 */
static const struct stream_case stream_cases[] = {
  {"the same bytes", "id\n1\n", 5, "id\n1\n", 5},
  {"the same single byte", "a", 1, "a", 1},
  {"a zero byte and the byte 0xFF inside", "a\0\xFF" "b", 4, "a\0\xFF" "b", 4},
  {"the first byte differs", "abc", 3, "xbc", 3},
  {"the last byte differs", "abc", 3, "ab\n", 3},
  {"a difference after a zero byte", "a\0b", 3, "a\0c", 3},
  {"a zero byte against an end", "a\0", 2, "a", 1},
  {"the byte 0xFF is not the end", "\xFF", 1, "", 0},
  {"the first stream ends first", "ab", 2, "abc", 3},
  {"the second stream ends first", "ab c", 4, "ab", 2},
  {"both are empty", "", 0, "", 0},
};

/**
 * Print what a function returned, below the line that it printed.
 *
 * @param size_t result
 *   What it returned.
 */
static void show(size_t result) {
  printf("  %zu\n", result);
}

/**
 * Print the exit code that some groups gave, below their lines.
 *
 * @param int exit_code
 *   The exit code.
 */
static void show_exit_code(int exit_code) {
  printf("  %d\n", exit_code);
}

/**
 * Read some bytes of a stream, and forget them.
 *
 * @param FILE *stream
 *   The stream, or NULL when it couldn't be opened.
 * @param size_t count
 *   How many bytes.
 */
static void skip_bytes(FILE *stream, size_t count) {
  for (size_t i = 0; stream != NULL && i < count; i++) {
    fgetc(stream);
  }
}

/**
 * Report a check that passed, one that failed, and two without a text.
 */
static void show_reports(void) {
  printf("unit_test_report()\n");
  size_t result = unit_test_report("example_add()", "two numbers", true);
  show(result);
  result = unit_test_report("example_add()", "a sum that is too large", false);
  show(result);
  result = unit_test_report(NULL, "no subject", true);
  show(result);
  result = unit_test_report("example_add()", NULL, true);
  show(result);
}

/**
 * Compare a yes or a no, two whole numbers and a pointer: with what is expected, with something
 * else, and without a name.
 */
static void show_results(void) {
  printf("\nunit_test_bool()\n");
  size_t result = unit_test_bool("a yes", true, true);
  show(result);
  result = unit_test_bool("a no", false, false);
  show(result);
  result = unit_test_bool("a yes, where a no is expected", true, false);
  show(result);
  result = unit_test_bool("a no, where a yes is expected", false, true);
  show(result);
  result = unit_test_bool(NULL, true, true);
  show(result);
  printf("\nunit_test_int()\n");
  result = unit_test_int("the same number", INT_MIN, INT_MIN);
  show(result);
  result = unit_test_int("another number", INT_MIN, INT_MAX);
  show(result);
  result = unit_test_int(NULL, 1, 1);
  show(result);
  printf("\nunit_test_size()\n");
  result = unit_test_size("the same size", 7, 7);
  show(result);
  result = unit_test_size("another size", 7, 5);
  show(result);
  result = unit_test_size(NULL, 1, 1);
  show(result);
  printf("\nunit_test_null()\n");
  result = unit_test_null("no pointer", NULL);
  show(result);
  result = unit_test_null("a pointer", "");
  show(result);
  result = unit_test_null(NULL, NULL);
  show(result);
}

/**
 * Compare the numbers of a table as doubles.
 *
 * @param const struct value_case *cases
 *   The table.
 * @param size_t case_count
 *   How many cases it has.
 */
static void show_doubles(const struct value_case *cases, size_t case_count) {
  for (size_t i = 0; i < case_count; i++) {
    const struct value_case *line = &cases[i];
    struct unit_test_tolerance tolerance = unit_test_within((double)line->tolerance);
    size_t result = unit_test_close_value(line->name, tolerance, (double)line->actual, (double)line->expected);
    show(result);
  }
}

/**
 * Compare the numbers of a table as floats.
 *
 * @param const struct value_case *cases
 *   The table.
 * @param size_t case_count
 *   How many cases it has.
 */
static void show_floats(const struct value_case *cases, size_t case_count) {
  for (size_t i = 0; i < case_count; i++) {
    const struct value_case *line = &cases[i];
    struct unit_test_tolerance tolerance = unit_test_within((double)line->tolerance);
    size_t result = unit_test_close_valuef(line->name, tolerance, line->actual, line->expected);
    show(result);
  }
}

/**
 * Compare the numbers of a table as long doubles.
 *
 * @param const struct value_case *cases
 *   The table.
 * @param size_t case_count
 *   How many cases it has.
 */
static void show_long_doubles(const struct value_case *cases, size_t case_count) {
  for (size_t i = 0; i < case_count; i++) {
    const struct value_case *line = &cases[i];
    struct unit_test_tolerance tolerance = unit_test_within((double)line->tolerance);
    size_t result = unit_test_close_valuel(line->name, tolerance, (long double)line->actual, (long double)line->expected);
    show(result);
  }
}

/**
 * Compare the numbers of both tables as doubles, and two that only a double shows.
 */
static void show_unit_test_value(void) {
  printf("\nunit_test_value()\n");
  show_doubles(value_cases, VALUE_COUNT);
  show_doubles(infinity_cases, INFINITY_COUNT);
  size_t result = unit_test_value("the last digit of a double", 1 + DBL_EPSILON, 1);
  show(result);
  struct unit_test_tolerance largest = unit_test_within(DBL_MAX);
  result = unit_test_close_value("a difference that is too large for a double", largest, DBL_MAX, -DBL_MAX);
  show(result);
  struct unit_test_tolerance quarter = unit_test_within_part(0.25);
  result = unit_test_close_value("a part of the expected number", quarter, 1250.5, -1000);
  show(result);
  result = unit_test_close_value("a part of 0", quarter, 0.25, 0);
  show(result);
  result = unit_test_close_value("a part of an infinity", quarter, 1.5, INFINITY);
  show(result);
  result = unit_test_close_value("a part, and not a number is expected", quarter, 1.5, NAN);
  show(result);
  const struct unit_test_tolerance both = {.distance = 0.5, .part = 0.25};
  result = unit_test_close_value("a distance and a part", both, 1250.75, 1000);
  show(result);
  struct unit_test_tolerance negative_part = unit_test_within_part(-0.25);
  result = unit_test_close_value("a negative part", negative_part, 1.5, 1.5);
  show(result);
  const struct unit_test_tolerance wrong = {.distance = -0.5, .part = -0.25};
  result = unit_test_close_value("a negative distance and a negative part", wrong, 1.5, 1.5);
  show(result);
}

/**
 * Compare the numbers of both tables as floats, and two that only a float shows.
 */
static void show_unit_test_valuef(void) {
  printf("\nunit_test_valuef()\n");
  show_floats(value_cases, VALUE_COUNT);
  show_floats(infinity_cases, INFINITY_COUNT);
  size_t result = unit_test_valuef("the last digit of a float", 1 + FLT_EPSILON, 1);
  show(result);
  struct unit_test_tolerance largest = unit_test_within((double)FLT_MAX);
  result = unit_test_close_valuef("a difference that is too large for a float", largest, FLT_MAX, -FLT_MAX);
  show(result);
}

/**
 * Compare the numbers of both tables as long doubles.
 */
static void show_unit_test_valuel(void) {
  printf("\nunit_test_valuel()\n");
  show_long_doubles(value_cases, VALUE_COUNT);
  size_t result = unit_test_valuel("the last digit of a double", 1 + (long double)DBL_EPSILON, 1);
  show(result);

  // Valgrind has no infinite long double. A double prints the same lines there.
  double epsilon = unit_test_long_double_epsilon();
  if (epsilon < DBL_EPSILON) {
    show_long_doubles(infinity_cases, INFINITY_COUNT);
  } else {
    show_doubles(infinity_cases, INFINITY_COUNT);
  }
}

/**
 * Compare arrays with a tolerance.
 */
static void show_arrays(void) {
  const double numbers[] = {1, 2, NAN};
  const double same_numbers[] = {1, 2, NAN};
  const double close_numbers[] = {1.5, 1.5, NAN};
  const double other_numbers[] = {1, 2.75, 3};
  const double first_numbers[] = {4, 2, NAN};
  const struct array_case cases[] = {
    {"the same numbers", numbers, same_numbers, 3, 0},
    {"the same array twice", numbers, numbers, 3, 0},
    {"the same array of one number", numbers, numbers, 1, 0},
    {"two parts of one array", numbers, &numbers[1], 1, 1},
    {"each one within the tolerance", close_numbers, numbers, 3, 0.5},
    {"the first of two differences", other_numbers, numbers, 3, 0.5},
    {"a difference behind the end", other_numbers, numbers, 1, 0.5},
    {"a difference in the first number", first_numbers, numbers, 3, 0.5},
    {"a difference in the last number", numbers, other_numbers, 3, 0.75},
    {"nothing to check", NULL, numbers, 3, 0},
    {"nothing expected", numbers, NULL, 3, 0},
    {"no numbers", numbers, numbers, 0, 0},
    {"a negative tolerance", numbers, same_numbers, 3, -0.5},
    {NULL, numbers, same_numbers, 3, 0},
  };
  printf("\nunit_test_array()\n");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct unit_test_tolerance tolerance = unit_test_within(cases[i].tolerance);
    size_t result = unit_test_close_array(cases[i].name, tolerance, cases[i].actual, cases[i].expected, cases[i].count);
    show(result);
  }
  size_t result = unit_test_array("the same numbers, without a tolerance", numbers, same_numbers, 3);
  show(result);
  result = unit_test_array("a difference, without a tolerance", numbers, other_numbers, 3);
  show(result);
  struct unit_test_tolerance quarter = unit_test_within_part(0.25);
  result = unit_test_close_array("a part of each number", quarter, other_numbers, numbers, 2);
  show(result);
}

/**
 * Compare the bits of arrays of doubles.
 */
static void show_identical(void) {
  const double numbers[] = {0.0, 1, NAN};
  const double same_numbers[] = {0.0, 1, NAN};
  const double other_numbers[] = {0.0, 1 + DBL_EPSILON, 2};
  const double signs[] = {-0.0, 1, -NAN};
  const struct array_case cases[] = {
    {"the same bits", numbers, same_numbers, 3, 0},
    {"the same array twice", numbers, numbers, 3, 0},
    {"the same array of one number", numbers, numbers, 1, 0},
    {"the first of two differences", numbers, other_numbers, 3, 0},
    {"a difference behind the end", numbers, other_numbers, 1, 0},
    {"0.0 and -0.0", numbers, signs, 3, 0},
    {"not a number, with two signs", &numbers[1], &signs[1], 2, 0},
    {"no first array", NULL, numbers, 3, 0},
    {"no second array", numbers, NULL, 3, 0},
    {"no numbers", numbers, numbers, 0, 0},
    {NULL, numbers, same_numbers, 3, 0},
  };
  printf("\nunit_test_identical()\n");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    size_t result = unit_test_identical(cases[i].name, cases[i].actual, cases[i].expected, cases[i].count);
    show(result);
  }
}

/**
 * Compare the texts with unit_test_text().
 */
static void show_texts(void) {
  printf("\nunit_test_text()\n");
  for (size_t i = 0; i < sizeof(text_cases) / sizeof(text_cases[0]); i++) {
    size_t result = unit_test_text(text_cases[i].name, text_cases[i].actual, text_cases[i].expected);
    show(result);
  }
}

/**
 * Compare a stream that holds a text with another text.
 *
 * @param const struct text_case *line
 *   The two texts.
 */
static void show_stream_text(const struct text_case *line) {
  FILE *stream = unit_test_open_text(line->actual);
  size_t result = unit_test_stream_text(line->name, stream, line->expected);
  show(result);
  close_stream(stream);
}

/**
 * Compare the same texts with unit_test_stream_text(). The lines are the same too, but
 * where a text is missing.
 */
static void show_stream_texts(void) {
  printf("\nunit_test_stream_text()\n");
  for (size_t i = 0; i < sizeof(text_cases) / sizeof(text_cases[0]); i++) {
    show_stream_text(&text_cases[i]);
  }
}

/**
 * Compare a text with a stream that has a zero byte, and with a pipe that can't go back.
 */
static void show_special_stream_texts(void) {
  FILE *stream = unit_test_open_bytes("a\0b", 3);
  size_t result = unit_test_stream_bytes("a zero byte is a byte like any other", stream, "a\0c", 3);
  show(result);
  result = unit_test_stream_bytes("the same stream again, from its start", stream, "a\0b", 3);
  show(result);
  result = unit_test_stream_text("only the zero byte is too much", stream, "a");
  show(result);
  close_stream(stream);

  stream = unit_test_open_pipe("xabc");
  skip_bytes(stream, 1);
  result = unit_test_stream_text("a pipe is read from where it is", stream, "abd");
  show(result);
  close_stream(stream);
}

/**
 * Compare a text with streams that can't be read to their end.
 */
static void show_unreadable_stream_texts(void) {
  // The read behind the text fails, so nobody knows what the stream has there.
  int writing_end = -1;
  FILE *stream = unit_test_open_unfinished_pipe("abc", &writing_end);
  size_t result = unit_test_stream_text("a read error behind the text", stream, "abc");
  show(result);
  result = unit_test_stream_text("the stream that failed", stream, "");
  show(result);
  close_stream(stream);
  close(writing_end);

  stream = unit_test_open_unfinished_pipe("abc", &writing_end);
  result = unit_test_stream_text("a read error behind the difference", stream, "axc");
  show(result);
  close_stream(stream);
  close(writing_end);

  // A folder can be opened, and fails when it is read.
  stream = fopen("/", "rb");
  result = unit_test_stream_text("a folder", stream, "");
  show(result);
  close_stream(stream);
}

/**
 * Compare the streams of the table.
 */
static void show_streams(void) {
  printf("\nunit_test_streams()\n");
  for (size_t i = 0; i < sizeof(stream_cases) / sizeof(stream_cases[0]); i++) {
    const struct stream_case *line = &stream_cases[i];
    FILE *first = unit_test_open_bytes(line->first, line->first_length);
    FILE *second = unit_test_open_bytes(line->second, line->second_length);
    size_t result = unit_test_streams(line->name, first, second);
    show(result);
    close_stream(first);
    close_stream(second);
  }
}

/**
 * Compare two files that were read before: both go back to their start.
 */
static void show_used_files(void) {
  FILE *first = unit_test_open_text("abc");
  FILE *second = unit_test_open_text("abd");
  skip_bytes(first, 1);
  skip_bytes(second, 3);
  size_t result = unit_test_streams("two files, from their start up to c and d", first, second);
  show(result);
  result = unit_test_streams("the same two files again", first, second);
  show(result);
  close_stream(first);
  close_stream(second);
}

/**
 * Compare two pipes that were read before: both go on from where they are.
 */
static void show_used_pipes(void) {
  FILE *first = unit_test_open_pipe("xxabc");
  FILE *second = unit_test_open_pipe("yabd");
  skip_bytes(first, 2);
  skip_bytes(second, 1);
  size_t result = unit_test_streams("two pipes, from where they are up to c and d", first, second);
  show(result);
  result = unit_test_streams("both pipes are at their end now", first, second);
  show(result);
  close_stream(first);
  close_stream(second);
}

/**
 * Compare a file with a folder, which can be opened, and fails when it is read.
 */
static void show_unreadable_streams(void) {
  FILE *file = unit_test_open_text("abc");
  FILE *folder = fopen("/", "rb");
  size_t result = unit_test_streams("the first is a folder", folder, file);
  show(result);
  result = unit_test_streams("the first failed before", folder, file);
  show(result);
  result = unit_test_streams("the second failed before", file, folder);
  show(result);
  clearerr(folder);
  result = unit_test_streams("the second is a folder", file, folder);
  show(result);
  FILE *empty = unit_test_open_text("");
  clearerr(folder);
  result = unit_test_streams("a folder and an empty file", folder, empty);
  show(result);
  close_stream(file);
  close_stream(folder);
  close_stream(empty);
}

/**
 * Compare streams that are missing, or one with itself.
 */
static void show_refused_streams(void) {
  FILE *file = unit_test_open_text("abc");
  size_t result = unit_test_streams("no first stream", NULL, file);
  show(result);
  result = unit_test_streams("no second stream", file, NULL);
  show(result);

  // Read in turns, its bytes would be two times "ab".
  FILE *twice = unit_test_open_text("aabb");
  result = unit_test_streams("the same stream twice", twice, twice);
  show(result);
  result = unit_test_streams(NULL, file, twice);
  show(result);
  close_stream(file);
  close_stream(twice);
}

/**
 * The blocks that the groups say are in use. SIZE_MAX says that nobody can count them.
 */
static size_t used_blocks = 5;

/**
 * The file that one group leaves open, and that another one closes.
 */
static FILE *left_open_file = NULL;

/**
 * Run a group whose checks pass, and that gives every block back.
 *
 * @return size_t
 *   0.
 */
static size_t run_good_group(void) {
  printf("A good group runs.\n");
  return 0;
}

/**
 * Run a group with three checks that fail.
 *
 * @return size_t
 *   3.
 */
static size_t run_failing_group(void) {
  printf("A failing group runs.\n");
  return 3;
}

/**
 * Run a group that leaves two blocks.
 *
 * @return size_t
 *   0.
 */
static size_t run_leaking_group(void) {
  used_blocks += 2;
  return 0;
}

/**
 * Run a group with a check that fails, and that leaves a block.
 *
 * @return size_t
 *   1.
 */
static size_t run_failing_and_leaking_group(void) {
  used_blocks++;
  return 1;
}

/**
 * Run a group that frees three blocks of somebody else.
 *
 * @return size_t
 *   0.
 */
static size_t run_freeing_group(void) {
  used_blocks -= 3;
  return 0;
}

/**
 * Run a group that opens a file and forgets to close it.
 *
 * @return size_t
 *   0.
 */
static size_t run_file_leaving_group(void) {
  left_open_file = tmpfile();
  return 0;
}

/**
 * Run a group that closes a file that was open before it.
 *
 * @return size_t
 *   0.
 */
static size_t run_file_closing_group(void) {
  close_stream(left_open_file);
  left_open_file = NULL;
  return 0;
}

/**
 * Run a group after which nobody can count the blocks any more.
 *
 * @return size_t
 *   0.
 */
static size_t run_counter_stopping_group(void) {
  used_blocks = SIZE_MAX;
  return 0;
}

/**
 * Run a group after which the blocks can be counted again.
 *
 * @return size_t
 *   0.
 */
static size_t run_counter_starting_group(void) {
  used_blocks = 5;
  return 0;
}

/**
 * Give the number that the caller keeps.
 *
 * @param const void *context
 *   The number, a size_t.
 *
 * @return size_t
 *   The number.
 */
static size_t count_blocks(const void *context) {
  const size_t *block_count = context;
  return *block_count;
}

/**
 * Run groups that pass, with and without a count of the blocks.
 */
static void show_good_groups(void) {
  const struct unit_test_group groups[] = {
    {"the first good group", run_good_group, NULL},
    {"the second good group", run_good_group, NULL},
  };
  printf("\nunit_test_run_groups()\n");
  int exit_code = unit_test_run_groups(groups, 2);
  show_exit_code(exit_code);
  exit_code = unit_test_run_counted_groups(groups, 2, count_blocks, &used_blocks);
  show_exit_code(exit_code);
  exit_code = unit_test_run_groups(groups, 1);
  show_exit_code(exit_code);
}

/**
 * Run groups that fail, or that leave blocks. Each one behind a bad group still runs, and
 * has only its own mistakes.
 */
static void show_bad_groups(void) {
  const struct unit_test_group groups[] = {
    {"it fails", run_failing_group, NULL},
    {"it leaves two blocks", run_leaking_group, NULL},
    {"it is good", run_good_group, NULL},
    {"it fails and leaves one", run_failing_and_leaking_group, NULL},
    {"it frees three", run_freeing_group, NULL},
    {"it is good again", run_good_group, NULL},
  };
  int exit_code = unit_test_run_counted_groups(groups, 6, count_blocks, &used_blocks);
  show_exit_code(exit_code);
  exit_code = unit_test_run_groups(&groups[1], 2);
  show_exit_code(exit_code);
  const struct unit_test_group last_groups[] = {
    {"it is good", run_good_group, NULL},
    {"the last one fails", run_failing_group, NULL},
  };
  exit_code = unit_test_run_groups(last_groups, 2);
  show_exit_code(exit_code);
}

/**
 * Run a group that leaves a file, and one that closes it. The file doesn't count for the
 * good group between them.
 */
static void show_file_groups(void) {
  const struct unit_test_group groups[] = {
    {"it leaves a file", run_file_leaving_group, NULL},
    {"it is good after a file", run_good_group, NULL},
  };
  int exit_code = unit_test_run_counted_groups(groups, 2, count_blocks, &used_blocks);
  show_exit_code(exit_code);
  const struct unit_test_group closing_group = {"it closes a file", run_file_closing_group, NULL};
  exit_code = unit_test_run_groups(&closing_group, 1);
  show_exit_code(exit_code);
}

/**
 * Run groups whose blocks can't be counted: only after the group, before and after it,
 * where the two numbers are the same and prove nothing, and only before it.
 */
static void show_uncounted_groups(void) {
  const struct unit_test_group groups[] = {
    {"the counter stops", run_counter_stopping_group, NULL},
    {"the counter has stopped", run_good_group, NULL},
    {"the counter starts again", run_counter_starting_group, NULL},
  };
  int exit_code = unit_test_run_counted_groups(groups, 3, count_blocks, &used_blocks);
  show_exit_code(exit_code);
}

/**
 * Run groups that are missing, or miss a part.
 */
static void show_refused_groups(void) {
  const struct unit_test_group groups[] = {
    {NULL, run_good_group, NULL},
    {"it has no function", NULL, NULL},
    {"it is good", run_good_group, NULL},
  };
  int exit_code = unit_test_run_groups(NULL, 1);
  show_exit_code(exit_code);
  exit_code = unit_test_run_groups(groups, 0);
  show_exit_code(exit_code);
  exit_code = unit_test_run_groups(groups, 3);
  show_exit_code(exit_code);
}

/**
 * Run a group with two checks that fail, which loses the failure of the first one.
 *
 * @return size_t
 *   1.
 */
static size_t run_forgetful_group(void) {
  (void)unit_test_int("the first check of a forgetful group", 1, 2); // The mistake that it shows.
  return unit_test_int("its second check", 2, 3);
}

/**
 * Run a group that gives the failure of its check back.
 *
 * @return size_t
 *   1.
 */
static size_t run_honest_group(void) {
  return unit_test_int("the only check of an honest group", 1, 2);
}

/**
 * Run a group that gives more failures than its checks print, as after a program that it started.
 *
 * @return size_t
 *   3.
 */
static size_t run_generous_group(void) {
  size_t failure_count = unit_test_int("the only check of a generous group", 1, 2);
  return failure_count + 2;
}

/**
 * Run groups that give another number of failures than their checks print. The good group behind
 * them has nothing to do with it.
 */
static void show_lost_failures(void) {
  const struct unit_test_group groups[] = {
    {"it loses a failure", run_forgetful_group, NULL},
    {"it gives its failure back", run_honest_group, NULL},
    {"it gives three for one line", run_generous_group, NULL},
    {"it is good behind them", run_good_group, NULL},
  };
  int exit_code = unit_test_run_groups(groups, 4);
  show_exit_code(exit_code);
  exit_code = unit_test_run_counted_groups(groups, 1, count_blocks, &used_blocks);
  show_exit_code(exit_code);
}

/**
 * Run groups with a count of blocks, and nobody who counts them. Then run none, and one without a
 * function.
 */
static void show_refused_counts(void) {
  const struct unit_test_group groups[] = {
    {"it is good, and nobody counts", run_good_group, NULL},
    {"it has no function, and nobody counts", NULL, NULL},
  };
  printf("\nunit_test_run_counted_groups()\n");
  int exit_code = unit_test_run_counted_groups(groups, 2, NULL, NULL);
  show_exit_code(exit_code);
  exit_code = unit_test_run_counted_groups(NULL, 2, count_blocks, &used_blocks);
  show_exit_code(exit_code);
  exit_code = unit_test_run_counted_groups(groups, 0, count_blocks, &used_blocks);
  show_exit_code(exit_code);
}

/**
 * Run a group that has no folder to go to.
 */
static void show_missing_folder(void) {
  const struct unit_test_group group = {"it has no folder to go to", run_good_group, "no-such-folder"};
  int exit_code = unit_test_run_groups(&group, 1);
  show_exit_code(exit_code);
}

/**
 * Take every text.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always true.
 */
static bool accept_every_text(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  (void)context;
  return true;
}

/**
 * The calls that a reader fails, counted from 1.
 */
struct failing_calls {

  /**
   * The first one.
   *
   * @var size_t first.
   */
  size_t first;

  /**
   * The last one.
   *
   * @var size_t last.
   */
  size_t last;

  /**
   * How many calls there were.
   *
   * @var size_t count.
   */
  size_t count;
};

/**
 * Take a text, or fail it, by the number of the call.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   The struct failing_calls.
 *
 * @return bool
 *   false for the calls that fail; otherwise true.
 */
static bool fail_some_calls(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  struct failing_calls *calls = context;
  calls->count++;
  return calls->count < calls->first || calls->count > calls->last;
}

/**
 * The calls that fail for the text "abc", which has 34 copies: 3 shorter beginnings,
 * 8 replacements of each byte, 3 omissions, 3 duplications and the text as it is.
 */
static const struct failing_calls damaged_cases[] = {
  {1, 1, 0}, // Cut to nothing.
  {3, 3, 0}, // Cut to 2 bytes.
  {4, 11, 0}, // Each replacement of the first byte.
  {27, 27, 0}, // The last replacement of the last byte.
  {29, 29, 0}, // The middle byte left out.
  {33, 33, 0}, // The last byte twice.
  {34, 34, 0}, // The text as it is.
  {1, 10, 0}, // As many as there are lines for.
  {1, 11, 0}, // One more.
};

/**
 * Give a reader damaged copies of a text.
 */
static void show_damaged_texts(void) {
  printf("\nunit_test_damaged_texts()\n");
  size_t result = unit_test_damaged_texts("a CSV table", "id\n", 3, accept_every_text, NULL);
  show(result);
  for (size_t i = 0; i < sizeof(damaged_cases) / sizeof(damaged_cases[0]); i++) {
    struct failing_calls calls = damaged_cases[i];
    result = unit_test_damaged_texts("a CSV table", "abc", 3, fail_some_calls, &calls);
    show(result);
  }
  result = unit_test_damaged_texts(NULL, "ab", 2, accept_every_text, NULL);
  show(result);
  result = unit_test_damaged_texts("a CSV table", "ab", 2, NULL, NULL);
  show(result);
  result = unit_test_damaged_texts("a CSV table", NULL, 2, accept_every_text, NULL);
  show(result);
  result = unit_test_damaged_texts("a CSV table", NULL, 0, accept_every_text, NULL);
  show(result);
}

/**
 * What a function with arrays does wrong.
 */
enum array_mistake {

  /**
   * Nothing.
   */
  ARRAY_MISTAKE_NONE,

  /**
   * It refuses every call.
   */
  ARRAY_MISTAKE_REFUSES_ALL,

  /**
   * It compares only where the arrays begin.
   */
  ARRAY_MISTAKE_LOOKS_AT_STARTS,

  /**
   * It forgets to compare the gain with the output.
   */
  ARRAY_MISTAKE_FORGETS_PAIR,

  /**
   * It writes the first number before it compares anything.
   */
  ARRAY_MISTAKE_WRITES_FIRST,

  /**
   * It refuses arrays that stand side by side.
   */
  ARRAY_MISTAKE_REFUSES_NEIGHBORS,

  /**
   * It refuses the output in the place of the input.
   */
  ARRAY_MISTAKE_REFUSES_ONE_PLACE,

  /**
   * It reads the first number of the input again, after it was written over.
   */
  ARRAY_MISTAKE_READS_TWICE,

  /**
   * It refuses two arrays that it only reads.
   */
  ARRAY_MISTAKE_REFUSES_READING,

  /**
   * It writes a number behind the last array.
   */
  ARRAY_MISTAKE_WRITES_BEHIND,

  /**
   * It writes over the last number of the gain.
   */
  ARRAY_MISTAKE_WRITES_GAIN,

  /**
   * It writes over the first number of the input.
   */
  ARRAY_MISTAKE_WRITES_INPUT,

  /**
   * How many there are.
   */
  ARRAY_MISTAKE_COUNT,
};

/**
 * The names of the mistakes.
 */
static const char *const array_mistake_names[ARRAY_MISTAKE_COUNT] = {"scale() without a mistake", "scale() that refuses all", "scale() that looks at the starts", "scale() that forgets a pair", "scale() that writes first", "scale() that refuses neighbors", "scale() that refuses one place", "scale() that reads twice", "scale() that refuses shared reading", "scale() that writes behind", "scale() that writes the gain", "scale() that writes the input"};

/**
 * The arrays of the function. The numbers of all of them are different, or there is one more
 * array between two with the same number.
 */
static const struct unit_test_shared_array scale_arrays[] = {
  {.name = "the input", .count = 3},
  {.name = "the gain", .count = 2},
  {.name = "the output", .count = 3, .is_written = true, .in_place_of = "the input"},
  {.name = "the sum", .count = 1, .is_written = true},
};

/**
 * Tell whether two arrays share a number, as a function with a mistake sees it.
 *
 * @param enum array_mistake mistake
 *   The mistake.
 * @param void *const *arrays
 *   The places of all arrays.
 * @param size_t first
 *   The index of the one array.
 * @param size_t second
 *   The index of the other array.
 *
 * @return bool
 *   true when they do; otherwise false.
 */
static bool are_seen_as_shared(enum array_mistake mistake, void *const *arrays, size_t first, size_t second) {
  const double *first_start = arrays[first];
  const double *second_start = arrays[second];
  if (mistake == ARRAY_MISTAKE_LOOKS_AT_STARTS) {
    return first_start == second_start;
  }

  // All arrays stand in one block, so C lets a program compare their places.
  const double *first_end = &first_start[scale_arrays[first].count];
  const double *second_end = &second_start[scale_arrays[second].count];
  if (mistake == ARRAY_MISTAKE_REFUSES_NEIGHBORS) {
    return first_start <= second_end && second_start <= first_end;
  }
  return first_start < second_end && second_start < first_end;
}

/**
 * Tell whether a function with a mistake takes its arrays.
 *
 * @param enum array_mistake mistake
 *   The mistake.
 * @param void *const *arrays
 *   The places of the input, the gain, the output and the sum.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool are_arrays_taken(enum array_mistake mistake, void *const *arrays) {
  if (mistake == ARRAY_MISTAKE_REFUSES_ALL) {
    return false;
  }
  if (mistake == ARRAY_MISTAKE_REFUSES_READING && are_seen_as_shared(mistake, arrays, 0, 1)) {
    return false;
  }
  if (mistake != ARRAY_MISTAKE_FORGETS_PAIR && are_seen_as_shared(mistake, arrays, 1, 2)) {
    return false;
  }
  bool is_one_place = (arrays[0] == arrays[2]);
  if (is_one_place && mistake == ARRAY_MISTAKE_REFUSES_ONE_PLACE) {
    return false;
  }
  if (!is_one_place && are_seen_as_shared(mistake, arrays, 0, 2)) {
    return false;
  }
  for (size_t i = 0; i < 3; i++) {
    if (are_seen_as_shared(mistake, arrays, i, 3)) {
      return false;
    }
  }
  return true;
}

/**
 * Write where a function may not write, when that is its mistake.
 *
 * @param enum array_mistake mistake
 *   The mistake.
 * @param void *const *arrays
 *   The places of the input, the gain, the output and the sum.
 */
static void write_wrongly(enum array_mistake mistake, void *const *arrays) {
  double *input = arrays[0];
  double *gain = arrays[1];
  double *sum = arrays[3];
  if (mistake == ARRAY_MISTAKE_WRITES_BEHIND) {
    sum[1] = 9.0;
  }
  if (mistake == ARRAY_MISTAKE_WRITES_GAIN) {
    gain[1] = 9.0;
  }
  if (mistake == ARRAY_MISTAKE_WRITES_INPUT) {
    input[0] = 9.0;
  }
}

/**
 * Multiply three numbers with a gain, add them up, and make a mistake.
 *
 * @param void *const *arrays
 *   The places of the input, the gain, the output and the sum.
 * @param void *context
 *   The mistake: an enum array_mistake.
 *
 * @return bool
 *   true when the call is taken; false when it is refused.
 */
static bool scale(void *const *arrays, void *context) {
  const enum array_mistake *mistake = context;
  const double *input = arrays[0];
  const double *gain = arrays[1];
  double *output = arrays[2];
  double *sum = arrays[3];
  if (*mistake == ARRAY_MISTAKE_WRITES_FIRST) {
    output[0] = 9.0;
  }
  if (!are_arrays_taken(*mistake, arrays)) {
    return false;
  }
  double total = 0.0;
  for (size_t i = 0; i < 3; i++) {
    size_t read_index = (*mistake == ARRAY_MISTAKE_READS_TWICE) ? 0 : i;
    output[i] = input[read_index] * gain[i % 2];
    total = total + output[i];
  }
  sum[0] = total;
  write_wrongly(*mistake, arrays);
  return true;
}

/**
 * Fill an array with twice the first number of another one. The first number is read again for
 * each result, so the function gives other numbers when both stand in one place.
 *
 * @param void *const *arrays
 *   The places of the output and the input, 3 numbers each.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always true.
 */
static bool repeat_first(void *const *arrays, void *context) {
  (void)context;
  double *output = arrays[0];
  const double *input = arrays[1];
  for (size_t i = 0; i < 3; i++) {
    output[i] = 2.0 * input[0];
  }
  return true;
}

/**
 * Do the same as repeat_first() with floats.
 *
 * @param void *const *arrays
 *   The places of the output and the input, 3 numbers each.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always true.
 */
static bool repeat_first_float(void *const *arrays, void *context) {
  (void)context;
  float *output = arrays[0];
  const float *input = arrays[1];
  for (size_t i = 0; i < 3; i++) {
    output[i] = 2.0F * input[0];
  }
  return true;
}

/**
 * Do the same as repeat_first() with long doubles.
 *
 * @param void *const *arrays
 *   The places of the output and the input, 3 numbers each.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always true.
 */
static bool repeat_first_long(void *const *arrays, void *context) {
  (void)context;
  long double *output = arrays[0];
  const long double *input = arrays[1];
  for (size_t i = 0; i < 3; i++) {
    output[i] = 2.0L * input[0];
  }
  return true;
}

/**
 * The arrays of these functions: the one that is written stands first.
 */
static const struct unit_test_shared_array repeat_arrays[] = {
  {.name = "the output", .count = 3, .is_written = true, .in_place_of = "the input"},
  {.name = "the input", .count = 3},
};

/**
 * One of them for each type of numbers.
 */
static const struct unit_test_shared_call repeat_calls[] = {
  {.name = "repeat_first()", .run = repeat_first, .arrays = repeat_arrays, .array_count = 2, .number_type = UNIT_TEST_DOUBLE},
  {.name = "repeat_first_float()", .run = repeat_first_float, .arrays = repeat_arrays, .array_count = 2, .number_type = UNIT_TEST_FLOAT},
  {.name = "repeat_first_long()", .run = repeat_first_long, .arrays = repeat_arrays, .array_count = 2, .number_type = UNIT_TEST_LONG_DOUBLE},
};

/**
 * Let the arrays of a function share memory, with each mistake that it can make.
 */
static void show_shared_memory(void) {
  printf("\nunit_test_shared_memory()\n");
  for (int i = 0; i < ARRAY_MISTAKE_COUNT; i++) {
    enum array_mistake mistake = (enum array_mistake)i;
    const struct unit_test_shared_call call = {.name = array_mistake_names[i], .run = scale, .context = &mistake, .arrays = scale_arrays, .array_count = 4};
    size_t result = unit_test_shared_memory(&call);
    show(result);
  }
  for (size_t i = 0; i < sizeof(repeat_calls) / sizeof(repeat_calls[0]); i++) {
    size_t result = unit_test_shared_memory(&repeat_calls[i]);
    show(result);
  }
}

/**
 * Lists of arrays in which something is wrong.
 */
static const struct unit_test_shared_array wrong_arrays[][3] = {
  {{.count = 3}, {.name = "the output", .count = 3, .is_written = true}, {.name = "the sum", .count = 1}},
  {{.name = "the input", .count = 3}, {.count = 3, .is_written = true}, {.name = "the sum", .count = 1}},
  {{.name = "the input", .count = 3}, {.name = "the output", .count = 0, .is_written = true}, {.name = "the sum", .count = 1}},
  {{.name = "the input", .count = 3}, {.name = "the output", .count = SIZE_MAX, .is_written = true}, {.name = "the sum", .count = 1}},
  {{.name = "the input", .count = 3}, {.name = "the output", .count = 3, .is_written = true}, {.name = "the input", .count = 1}},
  {{.name = "the input", .count = 3}, {.name = "the output", .count = 3, .is_written = true, .in_place_of = "the gain"}, {.name = "the sum", .count = 1}},
  {{.name = "the input", .count = 3}, {.name = "the output", .count = 3, .is_written = true, .in_place_of = "the output"}, {.name = "the sum", .count = 1}},
  {{.name = "the input", .count = 3}, {.name = "the gain", .count = 3}, {.name = "the sum", .count = 1}},
};

/**
 * Give descriptions of a call that are wrong. The function itself is never called.
 */
static void show_wrong_descriptions(void) {
  printf("\nunit_test_shared_memory(), with a wrong description\n");
  size_t result = unit_test_shared_memory(NULL);
  show(result);
  const struct unit_test_shared_call right_call = {.name = "scale()", .run = scale, .arrays = scale_arrays, .array_count = 4};
  struct unit_test_shared_call calls[] = {right_call, right_call, right_call, right_call, right_call, right_call};
  calls[0].name = NULL;
  calls[1].run = NULL;
  calls[2].arrays = NULL;
  calls[3].array_count = 1;
  calls[4].array_count = 17;
  calls[5].number_type = (enum unit_test_number_type)3;
  for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++) {
    result = unit_test_shared_memory(&calls[i]);
    show(result);
  }
  for (size_t i = 0; i < sizeof(wrong_arrays) / sizeof(wrong_arrays[0]); i++) {
    struct unit_test_shared_call call = right_call;
    call.arrays = wrong_arrays[i];
    call.array_count = 3;
    result = unit_test_shared_memory(&call);
    show(result);
  }
}

/**
 * Say that the checks of a language run.
 *
 * @param void *context
 *   Isn't used.
 *
 * @return size_t
 *   Always 0.
 */
static size_t show_checks(void *context) {
  (void)context;
  printf("  the checks run\n");
  return 0;
}

/**
 * Run checks in a language that can't be set, that writes 0.5 in another way, and in the right one.
 * Afterwards, the program has the language of its start.
 */
static void show_refused_languages(void) {
  const char *const languages[][2] = {
    {"xx_XX.utf8", "0.5"},
    {NULL, "0.5"},
    {"C", "0,5"},
    {"es_ES.utf8", "0.5"},
    {"es_ES.utf8", NULL},
    {"es_ES.utf8", "0,5"},
  };
  printf("\nunit_test_in_language()\n");
  for (size_t i = 0; i < sizeof(languages) / sizeof(languages[0]); i++) {
    size_t result = unit_test_in_language(languages[i][0], languages[i][1], show_checks, NULL);
    show(result);
    const char *name = setlocale(LC_ALL, NULL);
    printf("  the language is \"%s\"\n", name);
  }
  size_t result = unit_test_in_language("C", "0.5", NULL, NULL);
  show(result);
}

/**
 * Show each check that compares something.
 */
static void show_comparisons(void) {
  show_reports();
  show_results();
  show_unit_test_value();
  show_unit_test_valuef();
  show_unit_test_valuel();
  show_arrays();
  show_identical();
  show_texts();
  show_stream_texts();
  show_special_stream_texts();
  show_unreadable_stream_texts();
  show_streams();
  show_used_files();
  show_used_pipes();
  show_unreadable_streams();
  show_refused_streams();
}

/**
 * Show each check that calls a function of the test.
 */
static void show_calls(void) {
  show_damaged_texts();
  show_shared_memory();
  show_wrong_descriptions();
  show_refused_languages();
}

/**
 * Show every check once more within a case: each line starts with the name of the case. Then
 * show a case with a number, a case without a name, in which each check fails, and that the
 * name is gone behind the end of a case.
 */
static void show_cases(void) {
  printf("\nunit_test_begin_case()\n");
  unit_test_begin_case("a quoted cell");
  show_comparisons();
  show_calls();
  printf("\nunit_test_begin_numbered_case()\n");
  unit_test_begin_numbered_case("random step", 17);
  show_reports();
  unit_test_begin_numbered_case("random step", SIZE_MAX);
  show_reports();
  printf("\nunit_test_begin_case(), without a name\n");
  unit_test_begin_case(NULL);
  show_reports();
  show_results();
  show_shared_memory();
  unit_test_begin_numbered_case(NULL, 3);
  show_reports();
  printf("\nunit_test_begin_case(), behind a case without a name\n");
  unit_test_begin_case("a plain cell");
  show_reports();
  printf("\nunit_test_end_case()\n");
  unit_test_end_case();
  show_reports();
  unit_test_end_case();
  show_reports();
}

/**
 * Run a group that ends within a case.
 *
 * @return size_t
 *   0.
 */
static size_t run_case_leaving_group(void) {
  unit_test_begin_case("a case that never ends");
  return unit_test_size("the length", 2, 2);
}

/**
 * Run a group that ends within a case, and in which a check failed.
 *
 * @return size_t
 *   1.
 */
static size_t run_failing_case_group(void) {
  unit_test_begin_numbered_case("a step that never ends", 4);
  return unit_test_size("the length", 2, 3);
}

/**
 * Run a group that ends its last case.
 *
 * @return size_t
 *   0.
 */
static size_t run_case_ending_group(void) {
  unit_test_begin_case("the first row");
  size_t failure_count = unit_test_size("the length", 2, 2);
  unit_test_begin_case("the second row");
  failure_count += unit_test_size("the length", 3, 3);
  unit_test_end_case();
  return failure_count;
}

/**
 * Run groups that end within a case. Each fails, and the name of its case stands neither in
 * its own line nor before the checks of the next group. A group that ends its last case passes.
 */
static void show_open_cases(void) {
  const struct unit_test_group groups[] = {
    {"a group that ends within a case", run_case_leaving_group, NULL},
    {"a group with a check of its own", run_forgetful_group, NULL},
    {"a group that fails within a case", run_failing_case_group, NULL},
    {"a group that ends its last case", run_case_ending_group, NULL},
  };
  printf("\na group that ends within a case\n");
  int exit_code = unit_test_run_groups(groups, 4);
  show_exit_code(exit_code);
  show_reports();
  exit_code = unit_test_run_counted_groups(groups, 1, count_blocks, &used_blocks);
  show_exit_code(exit_code);
  exit_code = unit_test_run_groups(&groups[3], 1);
  show_exit_code(exit_code);
}

/**
 * Run groups within a case: the run fails with a line of its own and ends the case, and the
 * group in it passes. A run without groups says both things that are wrong with it.
 */
static void show_runs_within_cases(void) {
  const struct unit_test_group group = {"a group that ends its last case", run_case_ending_group, NULL};
  printf("\na run that begins within a case\n");
  unit_test_begin_case("a row with a run");
  int exit_code = unit_test_run_groups(&group, 1);
  show_exit_code(exit_code);
  show_reports();
  unit_test_begin_numbered_case("a row with a run", 2);
  exit_code = unit_test_run_counted_groups(NULL, 0, count_blocks, &used_blocks);
  show_exit_code(exit_code);
  show_reports();
}

/**
 * Call every function that prints, also with what has to fail. The output is
 * compared with expected/failures.txt.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
int main(void) {
  show_comparisons();
  show_good_groups();
  show_bad_groups();
  show_file_groups();
  show_uncounted_groups();
  show_refused_groups();
  show_lost_failures();
  show_missing_folder();
  show_refused_counts();
  show_calls();
  show_cases();
  show_open_cases();
  show_runs_within_cases();
  return EXIT_SUCCESS;
}
