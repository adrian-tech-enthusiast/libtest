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
 * @file language_unit_tests.c
 * @brief The tests of running checks in another language.
 */

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"
#include "../include/test_surroundings.h"
#include "kept_output.h"
#include "language_unit_tests.h"
#include "system_wrapper.h"

/**
 * What the lines of the function start with.
 */
#define LANGUAGE "unit_test_in_language()"

/**
 * Room for a number as a text.
 */
#define TEXT_SIZE 32

/**
 * Room for the line of a check.
 */
#define LINE_SIZE 128

/**
 * Write 0.5 as the language of the program does.
 *
 * @param void *context
 *   Receives the text: TEXT_SIZE bytes.
 *
 * @return size_t
 *   Always 3, as if three checks had failed.
 */
static size_t write_half(void *context) {
  char *text = context;
  (void)snprintf(text, TEXT_SIZE, "%.1f", 0.5);
  return 3;
}

/**
 * Check one language: numbers look different in it, and as before when it ends. The failures of its
 * checks come back.
 *
 * @param const char *language
 *   The language.
 * @param const char *half
 *   How it writes 0.5.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_language(const char *language, const char *half) {
  char inside[TEXT_SIZE] = "";
  size_t result = unit_test_in_language(language, half, write_half, inside);
  char outside[TEXT_SIZE];
  (void)snprintf(outside, sizeof(outside), "%.1f", 0.5);
  int order = strcmp(outside, "0.5");
  size_t failure_count = unit_test_report(LANGUAGE, language, result == 3 && order == 0);
  return failure_count + unit_test_text(language, inside, half);
}

/**
 * Run a check in one more language, and write 0.5 behind it.
 *
 * @param void *context
 *   Receives the text: TEXT_SIZE bytes.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_inner_language(void *context) {
  char inside[TEXT_SIZE] = "";
  size_t result = unit_test_in_language("C", "0.5", write_half, inside);
  size_t failure_count = unit_test_size(LANGUAGE ": a language inside another one", result, 3);
  failure_count += unit_test_text("the number in the inner language", inside, "0.5");
  (void)write_half(context); // Its answer is a planned one.
  return failure_count;
}

/**
 * Check that the earlier language comes back, whatever it was: another one, and one for the
 * numbers alone, whose name is a long list.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_earlier_languages(void) {
  char number[TEXT_SIZE] = "";
  size_t failure_count = unit_test_in_language("es_ES.utf8", "0,5", check_inner_language, number);
  failure_count += unit_test_text("the outer language is back", number, "0,5");
  const char *spanish = setlocale(LC_NUMERIC, "es_ES.utf8");
  size_t result = unit_test_in_language("C", "0.5", write_half, number);
  failure_count += unit_test_report(LANGUAGE, "a program with another language for the numbers alone", spanish != NULL && result == 3);
  (void)write_half(number); // Its answer is a planned one.
  failure_count += unit_test_text("this language is back", number, "0,5");
  const char *messages = setlocale(LC_CTYPE, NULL);
  failure_count += unit_test_text("the language of the letters stays as it was", messages, "C");
  (void)setlocale(LC_ALL, "C"); // Every machine has this one.
  return failure_count;
}

/**
 * Let the next call of setlocale() fail.
 *
 * @param void *context
 *   Isn't used.
 *
 * @return size_t
 *   Always 0.
 */
static size_t lose_way_back(void *context) {
  (void)context;
  system_wrapper_fail(SYSTEM_CALL_SETLOCALE);
  return 0;
}

/**
 * Check a way back that is missing, and a name for which there is no memory.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_system_failures(void) {
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_in_language("es_ES.utf8", "0,5", lose_way_back, NULL);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  char line[LINE_SIZE];
  kept_output_end(&output, line, sizeof(line));
  (void)setlocale(LC_ALL, "C"); // Every machine has this one.
  size_t failure_count = unit_test_size(LANGUAGE ": there is no way back", result, 1);
  failure_count += unit_test_text("the line of a missing way back", line, "[Failed] es_ES.utf8: there is no way back to the language \"C\".\n");

  char number[TEXT_SIZE] = "";
  kept_output_start(&output);
  system_wrapper_fail_nth_malloc(1);
  result = unit_test_in_language("es_ES.utf8", "0,5", write_half, number);
  system_wrapper_fail_nth_malloc(0);
  kept_output_end(&output, line, sizeof(line));
  failure_count += unit_test_report(LANGUAGE, "without memory, the checks don't run", result == 1 && number[0] == '\0');
  return failure_count + unit_test_text("the line of missing memory", line, "[Failed] es_ES.utf8: there is no memory for the name of the earlier language.\n");
}

/** {@inheritdoc} */
int run_language_unit_tests(void) {
  size_t failure_count = check_language("C", "0.5");
  failure_count += check_language("es_ES.utf8", "0,5");

  // Its decimal sign has two bytes.
  failure_count += check_language("ps_AF.utf8", "0\xD9\xAB" "5");
  failure_count += check_earlier_languages();
  failure_count += check_system_failures();
  const char *name = setlocale(LC_ALL, NULL);
  failure_count += unit_test_text(LANGUAGE ": every part of the language is the one of the start", name, "C");
  if (failure_count > 0) {
    printf("%zu checks of the language failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
