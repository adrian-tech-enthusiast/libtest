#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "../include/test.h"
#include "text.h"
#include "value.h"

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
  if ((byte >= 0x20) && (byte <= 0x7E)) {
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
  while ((text[index] != '\0') && (index - start < SHOWN_LENGTH)) {
    unit_test_print_byte((unsigned char)text[index]);
    index++;
  }
  printf((text[index] != '\0') ? "\"..." : "\"");
}

/**
 * Print the failure of two texts.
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

/** {@inheritdoc} */
int unit_test_text(const char *name, const char *actual, const char *expected) {
  if (unit_test_refuse(name, 0) != 0) {
    return 1;
  }
  if ((actual == NULL) && (expected == NULL)) {
    printf("[Passed] %s.\n", name);
    return 0;
  }
  if ((actual == NULL) || (expected == NULL)) {
    printf("[Failed] %s: ", name);
    print_texts(actual, expected, 0);
    return 1;
  }
  size_t index = 0;
  while ((actual[index] == expected[index]) && (actual[index] != '\0')) {
    index++;
  }
  if (actual[index] == expected[index]) {
    printf("[Passed] %s.\n", name);
    return 0;
  }

  // Two texts that fit are shown from their start. Otherwise both begin at the same
  // index, so that the difference stands at the same place in them.
  size_t actual_length = strlen(actual);
  size_t expected_length = strlen(expected);
  size_t start = 0;
  if (((actual_length > SHOWN_LENGTH) || (expected_length > SHOWN_LENGTH)) && (index > LENGTH_BEFORE_DIFFERENCE)) {
    start = index - LENGTH_BEFORE_DIFFERENCE;
  }
  printf("[Failed] %s: at index %zu, ", name, index);
  print_texts(actual, expected, start);
  return 1;
}
