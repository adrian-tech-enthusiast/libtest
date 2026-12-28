/**
 * @file lines_unit_tests.c
 * @brief The tests of the lines of checks that fail on several threads at once: each line is whole.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"
#include "kept_output.h"
#include "lines_unit_tests.h"

/**
 * How many threads print at once.
 */
#define THREAD_COUNT 8

/**
 * How many times each thread makes each check. With 100 times, the threads of a busy machine run
 * one after the other, and no two lines can mix.
 */
#define ROUND_COUNT 1000

/**
 * The checks that a thread makes: those whose line has several parts.
 */
#define CHECK_COUNT 3

/**
 * How many lines all threads print.
 */
#define LINE_COUNT (THREAD_COUNT * ROUND_COUNT * CHECK_COUNT)

/**
 * The room for all lines: none of them has 128 characters.
 */
#define OUTPUT_SIZE ((size_t)LINE_COUNT * 128)

/**
 * The line of each check.
 */
static const char *const expected_lines[CHECK_COUNT] = {
  "[Failed] the text: at index 3, it is \"one\", and \"one<0a>\" is expected.\n",
  "[Failed] the bits: at index 1, 2 has the bits 4000000000000000, and 3 has 4008000000000000.\n",
  "[Failed] the streams: at index 1, the first stream has \"b\", and the second has \"<0a>\".\n",
};

/**
 * Make checks that fail, again and again.
 *
 * @param void *argument
 *   Not used: each thread prints the same lines.
 *
 * @return int
 *   0 when every check failed; otherwise 1.
 */
static int fail_checks(void *argument) {
  (void)argument; // The library gives one to every thread.
  const double first_numbers[2] = {1, 2};
  const double second_numbers[2] = {1, 3};
  FILE *first = unit_test_open_text("ab", 2);
  FILE *second = unit_test_open_text("a\n", 2);
  int failure_count = 0;
  for (int i = 0; i < ROUND_COUNT; i++) {
    failure_count += unit_test_text("the text", "one", "one\n");
    failure_count += unit_test_identical("the bits", first_numbers, second_numbers, 2);
    failure_count += unit_test_streams("the streams", first, second);
  }
  if (first != NULL) {
    fclose(first);
  }
  if (second != NULL) {
    fclose(second);
  }
  return (failure_count == ROUND_COUNT * CHECK_COUNT) ? 0 : 1;
}

/**
 * Tell whether a text begins with one of the expected lines.
 *
 * @param const char *text
 *   The text.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
static int begins_with_line(const char *text) {
  for (size_t i = 0; i < CHECK_COUNT; i++) {
    size_t length = strlen(expected_lines[i]);
    if (strncmp(text, expected_lines[i], length) == 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Count the lines of a text that are one of the expected ones.
 *
 * @param const char *text
 *   The text.
 *
 * @return int
 *   How many there are.
 */
static int count_whole_lines(const char *text) {
  int count = 0;
  const char *line = text;
  while (line != NULL && line[0] != '\0') {
    count += begins_with_line(line);
    line = strchr(line, '\n');
    if (line != NULL) {
      line++;
    }
  }
  return count;
}

/** {@inheritdoc} */
int run_lines_unit_tests(void) {
  char *text = malloc(OUTPUT_SIZE);
  if (text == NULL) {
    printf("There is no memory for the lines.\n");
    return EXIT_FAILURE;
  }
  void *arguments[THREAD_COUNT] = {NULL};
  struct kept_output output;
  kept_output_start(&output);
  size_t failed_count = unit_test_run_threads(fail_checks, arguments, THREAD_COUNT);
  kept_output_end(&output, text, OUTPUT_SIZE);
  int whole_count = count_whole_lines(text);
  free(text);
  int failure_count = unit_test_report("the lines", failed_count == 0, "every check on every thread fails");
  failure_count += unit_test_value("the lines of several threads that are whole", whole_count, LINE_COUNT, 0);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
