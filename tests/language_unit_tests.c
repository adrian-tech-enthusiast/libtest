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
 * @brief The tests of setting the program to another language.
 */

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"
#include "../include/test_surroundings.h"
#include "kept_output.h"
#include "language_unit_tests.h"

/**
 * What the lines of the two functions start with.
 */
#define ENTER "unit_test_enter_language()"
#define LEAVE "unit_test_leave_language()"

/**
 * Room for a number as a text.
 */
#define TEXT_SIZE 32

/**
 * Room for the line of a check.
 */
#define LINE_SIZE 128

/**
 * Check one language: numbers look different in it, and as before when it ends.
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
  size_t status = unit_test_enter_language(language, half);
  char inside[TEXT_SIZE];
  (void)snprintf(inside, sizeof(inside), "%.1f", 0.5);
  unit_test_leave_language();
  char outside[TEXT_SIZE];
  (void)snprintf(outside, sizeof(outside), "%.1f", 0.5);
  size_t failure_count = unit_test_report(ENTER, status == 0, language);
  failure_count += unit_test_text(language, inside, half);
  int order = strcmp(outside, "0.5");
  return failure_count + unit_test_report(LEAVE, order == 0, language);
}

/**
 * Check that a call without a language ends the one that is set.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_language(void) {
  size_t failure_count = unit_test_enter_language("es_ES.utf8", "0,5");
  struct kept_output output;
  kept_output_start(&output);
  size_t status = unit_test_enter_language(NULL, "0,5");
  char line[LINE_SIZE];
  kept_output_end(&output, line, sizeof(line));
  char number[TEXT_SIZE];
  (void)snprintf(number, sizeof(number), "%.1f", 0.5);
  unit_test_leave_language();
  failure_count += unit_test_report(ENTER, status == 1, "a missing language is refused");
  failure_count += unit_test_text("the line of a missing language", line, "[Failed] unit_test_enter_language(): the language is missing.\n");
  return failure_count + unit_test_text("the program is set to C behind it", number, "0.5");
}

/** {@inheritdoc} */
int run_language_unit_tests(void) {
  size_t failure_count = check_language("C", "0.5");
  failure_count += check_language("es_ES.utf8", "0,5");

  // Its decimal sign has two bytes.
  failure_count += check_language("ps_AF.utf8", "0\xD9\xAB" "5");
  failure_count += check_missing_language();
  const char *name = setlocale(LC_ALL, NULL);
  int order = strcmp(name, "C");
  failure_count += unit_test_report(LEAVE, order == 0, "every part of the language is the one of the start");
  if (failure_count > 0) {
    printf("%zu checks of the language failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
