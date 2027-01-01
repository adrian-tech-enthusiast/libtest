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
 * @file compare_streams.c
 * @brief Compare a stream with a text, or with another stream. file.c asks it what a file holds.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "../include/test_files.h"
#include "check.h"
#include "compare_texts.h"

/**
 * How many bytes of a stream are read from a difference on: one more than a line shows,
 * which tells whether the line leaves something out.
 */
#define REST_SIZE (UNIT_TEST_SHOWN_LENGTH + 1)

/**
 * The room for what a line says of the next byte of a stream: has "<0a>" at most.
 */
#define NEXT_BYTE_SIZE (UNIT_TEST_SHOWN_BYTE_SIZE + 6)

/**
 * Where two streams stop being the same.
 */
struct stream_difference {

  /**
   * How many bytes both have before it.
   *
   * @var size_t index.
   */
  size_t index;

  /**
   * The next byte of the first stream; EOF when it has none.
   *
   * @var int first_byte.
   */
  int first_byte;

  /**
   * The next byte of the second stream; EOF when it has none.
   *
   * @var int second_byte.
   */
  int second_byte;
};

/**
 * Go back to the start of a stream. One that can't go back, such as a pipe, stays where
 * it is.
 *
 * @param FILE *stream
 *   The stream.
 *
 * @return int
 *   0 on success, also for a stream that can't go back. 1 when an earlier read or write
 *   of the stream failed: it doesn't hold what it was given.
 */
static int go_to_start(FILE *stream) {
  // It writes out what waits in the buffer. It can't go back in a pipe, and that is no
  // failure. rewind() would take the mark of an earlier failure away.
  (void)fseek(stream, 0, SEEK_SET);
  return (ferror(stream) != 0) ? 1 : 0;
}

/**
 * Read the bytes of a stream that are the same as those of a text.
 *
 * @param FILE *stream
 *   The stream. The next read gives the first byte that differs.
 * @param const char *expected
 *   The text.
 * @param size_t length
 *   Its length.
 *
 * @return size_t
 *   How many there are; the length when the stream begins with the whole text.
 */
static size_t skip_equal_bytes(FILE *stream, const char *expected, size_t length) {
  size_t index = 0;
  int byte = fgetc(stream);
  while (index < length && byte == (unsigned char)expected[index]) {
    index++;
    byte = fgetc(stream);
  }

  // At the end of the stream it is EOF, and ungetc() has nothing to give back.
  (void)ungetc(byte, stream);
  return index;
}

/** {@inheritdoc} */
bool unit_test_has_stream_bytes(FILE *stream, const char *expected, size_t length) {
  if (stream == NULL || expected == NULL || go_to_start(stream) != 0) {
    return false;
  }
  size_t index = skip_equal_bytes(stream, expected, length);

  // An error gives EOF too. A folder can be opened, and fails only here.
  return index == length && fgetc(stream) == EOF && ferror(stream) == 0;
}

/**
 * Go back to the start of a stream that a check reads, and print a failure when the
 * stream failed before.
 *
 * @param const char *name
 *   The name of the check.
 * @param FILE *stream
 *   The stream. One that can't go back stays where it is.
 * @param const char *subject
 *   How the line names the stream.
 *
 * @return size_t
 *   0 on success; 1 when an earlier read or write of the stream failed.
 */
static size_t restart_stream(const char *name, FILE *stream, const char *subject) {
  if (go_to_start(stream) != 0) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: an earlier read or write of %s failed.\n", start->case_name, start->case_end, name, subject);
    return unit_test_internal_fail();
  }
  return 0;
}

/**
 * Print a failure when a stream can't be compared with a text.
 *
 * @param const char *name
 *   The name of the check.
 * @param const FILE *stream
 *   The stream, or NULL.
 * @param const char *expected
 *   The text, or NULL.
 *
 * @return size_t
 *   0 when they can be compared; 1 when one is missing.
 */
static size_t refuse_stream_text(const char *name, const FILE *stream, const char *expected) {
  if (stream == NULL || expected == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the %s is missing.\n", start->case_name, start->case_end, name, (stream == NULL) ? "stream" : "expected text");
    return unit_test_internal_fail();
  }
  return 0;
}

/**
 * Print the failure of a stream that doesn't hold a text.
 *
 * @param const char *name
 *   The name of the check.
 * @param size_t index
 *   How many bytes both have before they differ.
 * @param const struct shown_text *rest
 *   What the stream has from there on, REST_SIZE bytes at most.
 * @param const struct shown_text *expected
 *   The whole text.
 *
 * @return size_t
 *   Always 1, the result of such a check.
 */
static size_t fail_stream_text(const char *name, size_t index, const struct shown_text *rest, const struct shown_text *expected) {
  size_t stream_length = index + rest->length;
  size_t longest_length = (stream_length > expected->length) ? stream_length : expected->length;
  size_t start = unit_test_internal_find_shown_start(longest_length, index);

  // The line shows the equal bytes and the rest as one text. There are UNIT_TEST_SHOWN_LENGTH equal
  // bytes at most: in a longer text, the line starts later.
  char shown[UNIT_TEST_SHOWN_LENGTH + REST_SIZE];
  size_t equal_length = index - start;
  memcpy(shown, &expected->bytes[start], equal_length);
  memcpy(&shown[equal_length], rest->bytes, rest->length);
  const struct text_difference difference = {
    .index = index,
    .start = start,
    .actual = {.bytes = shown, .length = equal_length + rest->length},
    .expected = {.bytes = &expected->bytes[start], .length = expected->length - start},
  };
  return unit_test_internal_fail_texts(name, &difference);
}

/** {@inheritdoc} */
size_t unit_test_stream_text(const char *name, FILE *stream, const char *expected) {
  size_t length = (expected != NULL) ? strlen(expected) : 0;
  return unit_test_stream_bytes(name, stream, expected, length);
}

/** {@inheritdoc} */
size_t unit_test_stream_bytes(const char *name, FILE *stream, const char *expected, size_t length) {
  if (unit_test_internal_refuse_name(name) != 0 || refuse_stream_text(name, stream, expected) != 0) {
    return 1;
  }
  if (restart_stream(name, stream, "the stream") != 0) {
    return 1;
  }
  size_t index = skip_equal_bytes(stream, expected, length);
  char rest[REST_SIZE] = "";
  size_t rest_length = fread(rest, 1, REST_SIZE, stream);
  if (ferror(stream) != 0) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: at index %zu, the stream can't be read.\n", start->case_name, start->case_end, name, index + rest_length);
    return unit_test_internal_fail();
  }
  if (index == length && rest_length == 0) {
    return unit_test_internal_pass(name);
  }
  const struct shown_text shown_rest = {.bytes = rest, .length = rest_length};
  const struct shown_text whole_text = {.bytes = expected, .length = length};
  return fail_stream_text(name, index, &shown_rest, &whole_text);
}

/**
 * Print a failure when two streams can't be compared.
 *
 * @param const char *name
 *   The name of the check.
 * @param const FILE *first
 *   One stream, or NULL.
 * @param const FILE *second
 *   The other stream, or NULL.
 *
 * @return size_t
 *   0 when they can be compared; 1 when one is missing, or both are one stream.
 */
static size_t refuse_streams(const char *name, const FILE *first, const FILE *second) {
  if (first == NULL || second == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the %s stream is missing.\n", start->case_name, start->case_end, name, (first == NULL) ? "first" : "second");
    return unit_test_internal_fail();
  }

  // It would give its bytes in turns, and "aabb" would pass.
  if (first == second) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: both are the same stream, so there is nothing to compare.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  return 0;
}

/**
 * Read two streams up to their first difference, or to the end of both.
 *
 * @param FILE *first
 *   One stream.
 * @param FILE *second
 *   The other stream.
 *
 * @return struct stream_difference
 *   Where they differ. For two streams that are the same, both bytes are EOF.
 */
static struct stream_difference find_stream_difference(FILE *first, FILE *second) {
  struct stream_difference difference = {.index = 0};
  difference.first_byte = fgetc(first);
  difference.second_byte = fgetc(second);
  while (difference.first_byte == difference.second_byte && difference.first_byte != EOF) {
    difference.index++;
    difference.first_byte = fgetc(first);
    difference.second_byte = fgetc(second);
  }
  return difference;
}

/**
 * Write what a line says of the next byte of a stream: the byte between quotes, or that the
 * stream ends.
 *
 * @param char next[NEXT_BYTE_SIZE]
 *   Receives it with a zero byte.
 * @param int byte
 *   What fgetc() gave: the byte, or EOF at the end.
 */
static void describe_next_byte(char next[NEXT_BYTE_SIZE], int byte) {
  if (byte == EOF) {
    memcpy(next, "ends", sizeof("ends"));
    return;
  }
  char shown[UNIT_TEST_SHOWN_BYTE_SIZE];
  (void)unit_test_internal_show_byte(shown, (unsigned char)byte); // Its zero byte says how long it is.

  // NEXT_BYTE_SIZE has room for all of it.
  (void)snprintf(next, NEXT_BYTE_SIZE, "has \"%s\"", shown);
}

/**
 * Print the failure of two streams: where they differ, and what each one has there.
 *
 * @param const char *name
 *   The name of the check.
 * @param const struct stream_difference *difference
 *   The first difference.
 *
 * @return size_t
 *   Always 1, the result of such a check.
 */
static size_t fail_streams(const char *name, const struct stream_difference *difference) {
  char first[NEXT_BYTE_SIZE];
  char second[NEXT_BYTE_SIZE];
  describe_next_byte(first, difference->first_byte);
  describe_next_byte(second, difference->second_byte);
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: at index %zu, the first stream %s, and the second %s.\n", start->case_name, start->case_end, name, difference->index, first, second);
  return unit_test_internal_fail();
}

/**
 * Tell whether a stream stopped at a read error, and not at its end.
 *
 * @param FILE *stream
 *   The stream.
 * @param int byte
 *   What fgetc() gave.
 *
 * @return bool
 *   true when it did; otherwise false.
 */
static bool is_read_error(FILE *stream, int byte) {
  return byte == EOF && ferror(stream) != 0;
}

/** {@inheritdoc} */
size_t unit_test_streams(const char *name, FILE *first, FILE *second) {
  if (unit_test_internal_refuse_name(name) != 0 || refuse_streams(name, first, second) != 0) {
    return 1;
  }
  if (restart_stream(name, first, "the first stream") != 0 || restart_stream(name, second, "the second stream") != 0) {
    return 1;
  }
  struct stream_difference difference = find_stream_difference(first, second);
  bool has_first_error = is_read_error(first, difference.first_byte);
  bool has_second_error = is_read_error(second, difference.second_byte);
  if (has_first_error || has_second_error) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: at index %zu, the %s stream can't be read.\n", start->case_name, start->case_end, name, difference.index, has_first_error ? "first" : "second");
    return unit_test_internal_fail();
  }
  if (difference.first_byte != difference.second_byte) {
    return fail_streams(name, &difference);
  }
  if (difference.index == 0) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: there is nothing to compare.\n", start->case_name, start->case_end, name);
    return unit_test_internal_fail();
  }
  return unit_test_internal_pass(name);
}
