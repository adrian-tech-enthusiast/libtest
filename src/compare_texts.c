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
 * @file compare_texts.c
 * @brief Compare two texts, and show both around their first difference. compare_streams.c shows a
 *   stream and its text in the same way.
 */

#include <stdio.h>
#include <string.h>
#include "../include/test.h"
#include "check.h"
#include "compare_texts.h"

/**
 * The equal bytes that stay before the difference when a text is cut.
 */
#define LENGTH_BEFORE_DIFFERENCE 20

/**
 * The room for the bytes of a text as a line shows them, and a zero byte.
 */
#define SHOWN_SIZE (UNIT_TEST_SHOWN_LENGTH * (UNIT_TEST_SHOWN_BYTE_SIZE - 1) + 1)

/**
 * The room for them between two quotes, with three dots on each side.
 */
#define QUOTED_SIZE (SHOWN_SIZE + 8)

/** {@inheritdoc} */
size_t unit_test_internal_show_byte(char *shown, unsigned char byte) {
  // isprint() would answer by the language of the system.
  if (byte >= 0x20 && byte <= 0x7E) {
    shown[0] = (char)byte;
    shown[1] = '\0';
    return 1;
  }

  // Every byte has two digits, so the length is known.
  (void)snprintf(shown, UNIT_TEST_SHOWN_BYTE_SIZE, "<%02x>", byte);
  return UNIT_TEST_SHOWN_BYTE_SIZE - 1;
}

/** {@inheritdoc} */
size_t unit_test_internal_find_shown_start(size_t longest_length, size_t index) {
  if (longest_length <= UNIT_TEST_SHOWN_LENGTH || index <= LENGTH_BEFORE_DIFFERENCE) {
    return 0;
  }
  return index - LENGTH_BEFORE_DIFFERENCE;
}

/**
 * Write a text between quotes, or a part of it with dots where it is cut.
 *
 * @param char quoted[QUOTED_SIZE]
 *   Receives it with a zero byte.
 * @param const struct shown_text *text
 *   The text. One that is missing is written as NULL, without quotes.
 * @param size_t start
 *   The index of its first byte. Above 0, the text is cut before it.
 */
static void quote_text(char quoted[QUOTED_SIZE], const struct shown_text *text, size_t start) {
  if (text->bytes == NULL) {
    memcpy(quoted, "NULL", sizeof("NULL"));
    return;
  }
  char shown[SHOWN_SIZE] = "";
  size_t shown_length = 0;
  for (size_t i = 0; i < text->length && i < UNIT_TEST_SHOWN_LENGTH; i++) {
    shown_length += unit_test_internal_show_byte(&shown[shown_length], (unsigned char)text->bytes[i]);
  }
  const char *dots_before = (start > 0) ? "..." : "";
  const char *dots_behind = (text->length > UNIT_TEST_SHOWN_LENGTH) ? "..." : "";

  // QUOTED_SIZE has room for all of it.
  (void)snprintf(quoted, QUOTED_SIZE, "%s\"%s\"%s", dots_before, shown, dots_behind);
}

/** {@inheritdoc} */
size_t unit_test_internal_fail_texts(const char *name, const struct text_difference *difference) {
  char actual[QUOTED_SIZE];
  char expected[QUOTED_SIZE];
  quote_text(actual, &difference->actual, difference->start);
  quote_text(expected, &difference->expected, difference->start);
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: at index %zu, it is %s, and %s is expected.\n", start->case_name, start->case_end, name, difference->index, actual, expected);
  return unit_test_internal_fail();
}

/**
 * Give a whole text to be shown.
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return struct shown_text
 *   The text from its first byte.
 */
static struct shown_text show_from_start(const char *text) {
  struct shown_text shown = {.bytes = text};
  if (text != NULL) {
    shown.length = strlen(text);
  }
  return shown;
}

/**
 * Print the failure of two texts of which one is missing.
 *
 * @param const char *name
 *   The name of the check.
 * @param const char *actual
 *   The text that was checked, or NULL.
 * @param const char *expected
 *   What it had to be, or NULL.
 *
 * @return size_t
 *   Always 1, the result of such a check.
 */
static size_t fail_missing_text(const char *name, const char *actual, const char *expected) {
  const struct shown_text shown_actual = show_from_start(actual);
  const struct shown_text shown_expected = show_from_start(expected);
  char quoted_actual[QUOTED_SIZE];
  char quoted_expected[QUOTED_SIZE];
  quote_text(quoted_actual, &shown_actual, 0);
  quote_text(quoted_expected, &shown_expected, 0);

  // There is no index: a text that is missing has no byte that differs.
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%s%s: it is %s, and %s is expected.\n", start->case_name, start->case_end, name, quoted_actual, quoted_expected);
  return unit_test_internal_fail();
}

/**
 * Find the first byte that differs in two texts.
 *
 * @param const char *first
 *   One text.
 * @param const char *second
 *   The other text.
 *
 * @return size_t
 *   Its index. For two texts that are the same, that of their closing zero byte.
 */
static size_t find_text_difference(const char *first, const char *second) {
  size_t index = 0;
  while (first[index] == second[index] && first[index] != '\0') {
    index++;
  }
  return index;
}

/** {@inheritdoc} */
size_t unit_test_text(const char *name, const char *actual, const char *expected) {
  if (unit_test_internal_refuse_name(name) != 0) {
    return 1;
  }
  if (actual == NULL && expected == NULL) {
    return unit_test_internal_pass(name);
  }
  if (actual == NULL || expected == NULL) {
    return fail_missing_text(name, actual, expected);
  }
  size_t index = find_text_difference(actual, expected);
  if (actual[index] == expected[index]) {
    return unit_test_internal_pass(name);
  }
  size_t actual_length = strlen(actual);
  size_t expected_length = strlen(expected);
  size_t longest_length = (actual_length > expected_length) ? actual_length : expected_length;
  size_t start = unit_test_internal_find_shown_start(longest_length, index);
  const struct text_difference difference = {
    .index = index,
    .start = start,
    .actual = {.bytes = &actual[start], .length = actual_length - start},
    .expected = {.bytes = &expected[start], .length = expected_length - start},
  };
  return unit_test_internal_fail_texts(name, &difference);
}
