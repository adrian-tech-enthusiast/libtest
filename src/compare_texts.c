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

/** {@inheritdoc} */
void unit_test_internal_print_byte(unsigned char byte) {
  // isprint() would answer by the language of the system.
  if (byte >= 0x20 && byte <= 0x7E) {
    putchar(byte);
    return;
  }
  printf("<%02x>", byte);
}

/** {@inheritdoc} */
size_t unit_test_internal_find_shown_start(size_t longest_length, size_t index) {
  if (longest_length <= UNIT_TEST_SHOWN_LENGTH || index <= LENGTH_BEFORE_DIFFERENCE) {
    return 0;
  }
  return index - LENGTH_BEFORE_DIFFERENCE;
}

/**
 * Print a text between quotes, or a part of it with dots where it is cut.
 *
 * @param const struct shown_text *text
 *   The text; one without bytes is printed as NULL, without quotes.
 * @param size_t start
 *   The index of its first byte. Above 0, the text is cut before it.
 */
static void print_text(const struct shown_text *text, size_t start) {
  if (text->bytes == NULL) {
    printf("NULL");
    return;
  }
  printf((start > 0) ? "...\"" : "\"");
  for (size_t i = 0; i < text->length && i < UNIT_TEST_SHOWN_LENGTH; i++) {
    unit_test_internal_print_byte((unsigned char)text->bytes[i]);
  }
  printf((text->length > UNIT_TEST_SHOWN_LENGTH) ? "\"..." : "\"");
}

/**
 * Print two texts that differ, as the end of a failure's line.
 *
 * @param const struct text_difference *difference
 *   What is shown of them.
 */
static void print_texts(const struct text_difference *difference) {
  printf("it is ");
  print_text(&difference->actual, difference->start);
  printf(", and ");
  print_text(&difference->expected, difference->start);
  printf(" is expected.\n");
}

/** {@inheritdoc} */
int unit_test_internal_fail_texts(const char *name, const struct text_difference *difference) {
  printf("[Failed] %s: at index %zu, ", name, difference->index);
  print_texts(difference);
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
 * @return int
 *   Always 1, the result of such a check.
 */
static int fail_missing_text(const char *name, const char *actual, const char *expected) {
  struct text_difference difference = {.index = 0};
  difference.actual = show_from_start(actual);
  difference.expected = show_from_start(expected);

  // There is no index: a text that is missing has no byte that differs.
  printf("[Failed] %s: ", name);
  print_texts(&difference);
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
int unit_test_text(const char *name, const char *actual, const char *expected) {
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
