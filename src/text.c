/**
 * @file text.c
 * @brief Compare two texts, and show both when they differ.
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "../include/test.h"
#include "check.h"
#include "text.h"

/**
 * The most bytes of a text that a line shows. Two of them fit side by side.
 */
#define SHOWN_LENGTH 60

/**
 * The equal bytes that stay before the difference when a text is cut.
 */
#define LENGTH_BEFORE_DIFFERENCE 20

/** {@inheritdoc} */
void unit_test_print_byte(unsigned char byte) {
  // isprint() would answer by the language of the system.
  if (byte >= 0x20 && byte <= 0x7E) {
    putchar(byte);
    return;
  }
  printf("<%02x>", byte);
}

/**
 * Print a text between quotes, or a part of it with dots where it is cut.
 *
 * @param const char *text
 *   The text; NULL is printed without quotes.
 * @param size_t start
 *   The index of the first byte that is shown.
 */
static void print_text(const char *text, size_t start) {
  if (text == NULL) {
    printf("NULL");
    return;
  }
  printf((start > 0) ? "...\"" : "\"");
  size_t index = start;
  while (text[index] != '\0' && index - start < SHOWN_LENGTH) {
    unit_test_print_byte((unsigned char)text[index]);
    index++;
  }
  printf((text[index] != '\0') ? "\"..." : "\"");
}

/**
 * Print two texts that differ, as the end of a failure's line.
 *
 * @param const char *actual
 *   The text that was checked, or NULL.
 * @param const char *expected
 *   What it had to be, or NULL.
 * @param size_t start
 *   The index of the first byte that is shown of both.
 */
static void print_texts(const char *actual, const char *expected, size_t start) {
  printf("it is ");
  print_text(actual, start);
  printf(", and ");
  print_text(expected, start);
  printf(" is expected.\n");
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
 *   Its index. For two texts that are the same, that of their closing NUL.
 */
static size_t find_text_difference(const char *first, const char *second) {
  size_t index = 0;
  while (first[index] == second[index] && first[index] != '\0') {
    index++;
  }
  return index;
}

/**
 * Find where two texts begin in the line of a failure. Two that fit are shown from their
 * start. Otherwise both begin at the same index, so that the difference stands at the same
 * place in them.
 *
 * @param const char *actual
 *   The text that was checked.
 * @param const char *expected
 *   What it had to be.
 * @param size_t index
 *   The index of the first byte that differs.
 *
 * @return size_t
 *   The index of the first byte that is shown of both.
 */
static size_t find_shown_start(const char *actual, const char *expected, size_t index) {
  size_t actual_length = strlen(actual);
  size_t expected_length = strlen(expected);
  if (actual_length <= SHOWN_LENGTH && expected_length <= SHOWN_LENGTH) {
    return 0;
  }
  return (index > LENGTH_BEFORE_DIFFERENCE) ? index - LENGTH_BEFORE_DIFFERENCE : 0;
}

/** {@inheritdoc} */
int unit_test_text(const char *name, const char *actual, const char *expected) {
  if (unit_test_refuse_name(name) != 0) {
    return 1;
  }
  if (actual == NULL && expected == NULL) {
    return unit_test_pass(name);
  }
  if (actual == NULL || expected == NULL) {
    printf("[Failed] %s: ", name);
    print_texts(actual, expected, 0);
    return 1;
  }
  size_t index = find_text_difference(actual, expected);
  if (actual[index] == expected[index]) {
    return unit_test_pass(name);
  }
  size_t start = find_shown_start(actual, expected, index);
  printf("[Failed] %s: at index %zu, ", name, index);
  print_texts(actual, expected, start);
  return 1;
}
