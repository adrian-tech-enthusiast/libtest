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
 * @file damaged_unit_tests.c
 * @brief The tests of the damaged copies of a text.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include "../include/test.h"
#include "../include/test_damaged_texts.h"
#include "../src/check.h"
#include "damaged_unit_tests.h"
#include "kept_output.h"
#include "system_wrapper.h"

/**
 * What the lines of the function start with.
 */
#define DAMAGED "unit_test_damaged_texts()"

/**
 * The most copies that the recording reader keeps.
 */
#define MAX_RECORDED 40

/**
 * The room for what a call prints.
 */
#define TEXT_SIZE 1024

/**
 * One copy as the recording reader saw it.
 */
struct recorded_copy {

  /**
   * How many bytes the copy has.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The bytes of the copy, up to four: the longest copy of a text of 3 bytes.
   *
   * @var char bytes[4].
   */
  char bytes[4];
};

/**
 * Every copy that the recording reader saw, in the order it saw them.
 */
struct recorded_calls {

  /**
   * How many copies were seen.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The copies, in order.
   *
   * @var struct recorded_copy copies[MAX_RECORDED].
   */
  struct recorded_copy copies[MAX_RECORDED];
};

/**
 * Count the calls, and take every copy.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   A size_t count of the calls, or NULL.
 *
 * @return bool
 *   Always true.
 */
static bool count_calls(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  if (context != NULL) {
    size_t *count = context;
    (*count)++;
  }
  return true;
}

/**
 * Keep a copy of each text that it is given.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   A struct recorded_calls.
 *
 * @return bool
 *   Always true.
 */
static bool record_copy(const char *text, size_t length, void *context) {
  struct recorded_calls *recorded = context;
  if (recorded->count < MAX_RECORDED) {
    struct recorded_copy *copy = &recorded->copies[recorded->count];
    copy->length = length;
    size_t kept_length = (length < sizeof(copy->bytes)) ? length : sizeof(copy->bytes);
    memcpy(copy->bytes, text, kept_length);
    recorded->count++;
  }
  return true;
}

/**
 * Check the number of calls for a text of 3 bytes, counted by hand: 3 shorter
 * beginnings, 3 times 8 replacements, 3 omissions, 3 duplications and the text
 * as it is, which is 34. An empty text has only the text as it is. The byte 255 is one of
 * the replacements, so a text of this byte has 7 of them, and 11 calls in all.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_call_counts(void) {
  size_t count = 0;
  size_t result = unit_test_damaged_texts("a text of 3 bytes", "abc", 3, count_calls, &count);
  size_t failure_count = unit_test_size(DAMAGED ": 34 calls for a text of 3 bytes", count, 34);
  failure_count += unit_test_size(DAMAGED ": a good reader passes", result, 0);
  count = 0;
  result = unit_test_damaged_texts("an empty text", "", 0, count_calls, &count);
  failure_count += unit_test_size(DAMAGED ": 1 call for an empty text", count, 1);
  failure_count += unit_test_size(DAMAGED ": an empty text passes", result, 0);
  count = 0;
  result = unit_test_damaged_texts("the byte 255", "\xFF", 1, count_calls, &count);
  failure_count += unit_test_report(DAMAGED, "11 calls for the byte 255: it isn't replaced by itself", result == 0 && count == 11);
  return failure_count;
}

/**
 * Compare the block of a copy with its length: the copy is the last block that the
 * library asked for.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   true when the block has no byte more than the copy; otherwise false.
 */
static bool compare_block(const char *text, size_t length, void *context) {
  (void)text;
  (void)context;
  size_t block_size = system_wrapper_malloc_size();
  return block_size == length;
}

/**
 * Check that each copy has a block of exactly its length. With a byte more, a sanitizer
 * wouldn't see a reader that looks one byte too far.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_exact_blocks(void) {
  size_t result = unit_test_damaged_texts("the blocks", "abc", 3, compare_block, NULL);
  return unit_test_size(DAMAGED ": each copy has a block of its exact length", result, 0);
}

/**
 * One copy of the text "abc", and what it shows.
 */
struct copy_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number of the call that gets the copy, counted from 1. Two kinds of damage can
   * make the same copy, and the number tells them apart.
   *
   * @var size_t call.
   */
  size_t call;

  /**
   * The bytes of the copy.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * How many bytes it has.
   *
   * @var size_t expected_length.
   */
  size_t expected_length;
};

/**
 * Each kind of damage at the first, a middle and the last byte, and each replacement of the
 * first byte.
 */
static const struct copy_case copy_cases[] = {
  {"a shorter beginning of 0 bytes", 1, "", 0},
  {"a shorter beginning of 1 byte", 2, "a", 1},
  {"a shorter beginning of 2 bytes", 3, "ab", 2},
  {"a zero byte at the first byte", 4, "\0bc", 3},
  {"a line end at the first byte", 5, "\nbc", 3},
  {"a space at the first byte", 6, " bc", 3},
  {"a double quote at the first byte", 7, "\"bc", 3},
  {"a comma at the first byte", 8, ",bc", 3},
  {"a hyphen at the first byte", 9, "-bc", 3},
  {"a replacement at the first byte", 10, "9bc", 3},
  {"the byte 255 at the first byte", 11, "\xFF" "bc", 3},
  {"a replacement at a middle byte", 18, "a9c", 3},
  {"a replacement at the last byte", 26, "ab9", 3},
  {"an omission at the first byte", 28, "bc", 2},
  {"an omission at a middle byte", 29, "ac", 2},
  {"an omission at the last byte", 30, "ab", 2},
  {"a duplication at the first byte", 31, "aabc", 4},
  {"a duplication at a middle byte", 32, "abbc", 4},
  {"a duplication at the last byte", 33, "abcc", 4},
  {"the text as it is comes last", 34, "abc", 3},
};

/**
 * Tell whether a call got the copy that it has to get.
 *
 * @param const struct recorded_calls *recorded
 *   The copies, in their order.
 * @param const struct copy_case *line
 *   The call and its copy.
 *
 * @return bool
 *   true when it did; otherwise false.
 */
static bool is_copy_right(const struct recorded_calls *recorded, const struct copy_case *line) {
  if (recorded->count < line->call) {
    return false;
  }
  const struct recorded_copy *copy = &recorded->copies[line->call - 1];
  return copy->length == line->expected_length && memcmp(copy->bytes, line->expected, copy->length) == 0;
}

/**
 * Check that each call gets its copy, in the order that the header gives.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_each_damage(void) {
  // Without a zero byte behind it, a sanitizer sees a copy that takes one byte too many.
  const char text[] = {'a', 'b', 'c'};
  struct recorded_calls recorded = {0};
  size_t result = unit_test_damaged_texts("each kind of damage", text, sizeof(text), record_copy, &recorded);
  size_t failure_count = unit_test_size(DAMAGED ": the recording reader passes", result, 0);
  failure_count += unit_test_size(DAMAGED ": 34 copies were recorded", recorded.count, 34);
  for (size_t i = 0; i < sizeof(copy_cases) / sizeof(copy_cases[0]); i++) {
    bool is_right = is_copy_right(&recorded, &copy_cases[i]);
    failure_count += unit_test_report(DAMAGED, copy_cases[i].name, is_right);
  }
  return failure_count;
}

/**
 * Do wrong with every copy.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always false.
 */
static bool fail_every_copy(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  (void)context;
  return false;
}

/**
 * Give a reader every damaged copy of a text, and keep the lines.
 *
 * @param const char *text
 *   The text, without a zero byte inside.
 * @param unit_test_reader_function reader
 *   The reader.
 * @param void *context
 *   What it gets.
 * @param char lines[TEXT_SIZE]
 *   Receives the lines. The name of the check is "a text".
 *
 * @return size_t
 *   What unit_test_damaged_texts() gives.
 */
static size_t damage_quietly(const char *text, unit_test_reader_function reader, void *context, char lines[TEXT_SIZE]) {
  size_t length = strlen(text);
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_damaged_texts("a text", text, length, reader, context);
  kept_output_end(&output, lines, TEXT_SIZE);
  return result;
}

/**
 * Check what a reader that fails counts for its group: each line of a copy, and not more than the
 * check gives back. An empty text has one copy, and a text of 2 bytes has 23, of which 10 get a
 * line.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_counted_copies(void) {
  size_t count_before = unit_test_internal_count_failures();
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_damaged_texts("a text", "", 0, fail_every_copy, NULL);
  size_t one_count = unit_test_internal_count_failures() - count_before;
  result += unit_test_damaged_texts("a text", "ab", 2, fail_every_copy, NULL);
  size_t line_count = unit_test_internal_count_failures() - count_before;
  char lines[TEXT_SIZE];
  kept_output_end(&output, lines, TEXT_SIZE);
  size_t failure_count = unit_test_size(DAMAGED ": the copies of two texts fail", result, 24);
  failure_count += unit_test_size(DAMAGED ": the line of one copy is counted for the group", one_count, 1);
  return failure_count + unit_test_size(DAMAGED ": each line of a copy is counted, and nothing else", line_count, 11);
}

/**
 * Check that more than ten failures are all counted, and that ten lines are
 * not mistaken for the total. For a text of 2 bytes there are 2 shorter
 * beginnings, 2 times 8 replacements, 2 omissions, 2 duplications and the text
 * as it is: 23 failures. A number below 0 is a failure like any other.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_more_than_ten_failures(void) {
  int status = 2;
  char lines[TEXT_SIZE];
  size_t result = damage_quietly("ab", fail_every_copy, &status, lines);
  size_t failure_count = unit_test_size(DAMAGED ": 23 failures for a text of 2 bytes", result, 23);
  const char *total = strstr(lines, "23 failures");
  failure_count += unit_test_text("the line behind the ten failures", total, "23 failures in all.\n");
  status = -1;
  result = damage_quietly("ab", fail_every_copy, &status, lines);
  return failure_count + unit_test_size(DAMAGED ": 23 failures from a reader that returns -1", result, 23);
}

/**
 * A copy for which there is no memory.
 */
struct missing_memory_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number of its call of malloc(), counted from 1.
   *
   * @var size_t call.
   */
  size_t call;
};

/**
 * The first copy of each kind, and the last one.
 */
static const struct missing_memory_case missing_memory_cases[] = {
  {"no memory for a shorter beginning: one failure, and the run stops", 1},
  {"no memory for a replacement: one failure, and the run stops", 4},
  {"no memory for an omission: one failure, and the run stops", 28},
  {"no memory for a duplication: one failure, and the run stops", 31},
  {"no memory for the text as it is: one failure, and the run stops", 34},
};

/**
 * Check that no memory for a copy stops the run with one failure. The reader gets the
 * copies before it, and none after it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_memory(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(missing_memory_cases) / sizeof(missing_memory_cases[0]); i++) {
    const struct missing_memory_case *line = &missing_memory_cases[i];
    size_t count = 0;
    char lines[TEXT_SIZE];
    system_wrapper_fail_nth_malloc(line->call);
    size_t result = damage_quietly("abc", count_calls, &count, lines);
    system_wrapper_fail_nth_malloc(0);
    failure_count += unit_test_text(line->name, lines, "[Failed] a text: no memory for a damaged copy.\n");
    failure_count += unit_test_report(DAMAGED, line->name, result == 1 && count == line->call - 1);
  }
  return failure_count;
}

/**
 * Check a run in which the reader did wrong with 11 copies before there was no memory for
 * the next one: all of them count.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_memory_after_failures(void) {
  int status = 1;
  char lines[TEXT_SIZE];
  system_wrapper_fail_nth_malloc(12);
  size_t result = damage_quietly("abc", fail_every_copy, &status, lines);
  system_wrapper_fail_nth_malloc(0);
  size_t failure_count = unit_test_size(DAMAGED ": 11 failures, and one for the missing memory", result, 12);
  const char last_lines[] = "[Failed] a text: no memory for a damaged copy.\n[Failed] a text: 12 failures in all.\n";
  const char *end = strstr(lines, "[Failed] a text: no memory");
  return failure_count + unit_test_text("the end of a run without memory", end, last_lines);
}

/**
 * Check that a missing pointer gives one failure and no call to the reader.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_null_arguments(void) {
  size_t count = 0;
  struct kept_output output;
  kept_output_start(&output);
  size_t without_name = unit_test_damaged_texts(NULL, "abc", 3, count_calls, &count);
  size_t without_reader = unit_test_damaged_texts("a NULL reader", "abc", 3, NULL, &count);
  size_t without_text = unit_test_damaged_texts("a NULL text", NULL, 3, count_calls, &count);
  size_t without_empty_text = unit_test_damaged_texts("a NULL text without a length", NULL, 0, count_calls, &count);
  char lines[TEXT_SIZE];
  kept_output_end(&output, lines, sizeof(lines));
  size_t failure_count = unit_test_size(DAMAGED ": a NULL name", without_name, 1);
  failure_count += unit_test_size(DAMAGED ": a NULL reader", without_reader, 1);
  failure_count += unit_test_size(DAMAGED ": a NULL text with a length", without_text, 1);
  failure_count += unit_test_size(DAMAGED ": a NULL text with a length of 0", without_empty_text, 1);
  failure_count += unit_test_size(DAMAGED ": the reader was not called", count, 0);
  const char expected_lines[] = "[Failed] unit_test_damaged_texts(): a pointer is NULL.\n[Failed] unit_test_damaged_texts(): a pointer is NULL.\n[Failed] unit_test_damaged_texts(): a pointer is NULL.\n[Failed] unit_test_damaged_texts(): a pointer is NULL.\n";
  failure_count += unit_test_text("the lines of the calls with a NULL", lines, expected_lines);
  return failure_count;
}

/**
 * The room for a copy in read_line(), with bytes left behind it.
 */
#define LINE_ROOM 8

/**
 * Look for the line end of a text, as the reader of a file does. The text stands in a
 * larger block here, with line ends behind it: a search that goes too far finds one of
 * them, in memory that is the test's own.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   How many bytes behind the text the search goes, a size_t: 0 when it is right.
 *
 * @return bool
 *   true when it did right; false when a byte behind the text was taken for its line end.
 */
static bool read_line(const char *text, size_t length, void *context) {
  const size_t *bytes_too_far = context;
  char block[LINE_ROOM];
  memset(block, '\n', sizeof(block));
  memcpy(block, text, length);
  size_t search_end = length + *bytes_too_far;
  size_t line_end = 0;
  while (line_end < search_end && block[line_end] != '\n') {
    line_end++;
  }
  return line_end < length || line_end >= search_end;
}

/**
 * Check that the damaged copies find a mistake that the right text doesn't: a search
 * that goes one byte too far. For "id\n", these copies have no line end: 3 shorter
 * beginnings, the 7 with another last byte, and the one without it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_planted_mistake(void) {
  size_t bytes_too_far = 0;
  size_t result = unit_test_damaged_texts("a right search", "id\n", 3, read_line, &bytes_too_far);
  size_t failure_count = unit_test_size(DAMAGED ": a right reader passes", result, 0);
  bytes_too_far = 1;
  bool is_right = read_line("id\n", 3, &bytes_too_far);
  failure_count += unit_test_report(DAMAGED, "the right text doesn't show the mistake", is_right);
  char lines[TEXT_SIZE];
  result = damage_quietly("id\n", read_line, &bytes_too_far, lines);
  failure_count += unit_test_size(DAMAGED ": the 11 copies without a line end show it", result, 11);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_damaged_unit_tests(void) {
  size_t failure_count = check_call_counts();
  failure_count += check_exact_blocks();
  failure_count += check_each_damage();
  failure_count += check_more_than_ten_failures();
  failure_count += check_counted_copies();
  failure_count += check_missing_memory();
  failure_count += check_missing_memory_after_failures();
  failure_count += check_null_arguments();
  failure_count += check_planted_mistake();
  return failure_count;
}
