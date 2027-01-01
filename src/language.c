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
 * @file language.c
 * @brief Run checks in a language in which numbers look different.
 */

#include <limits.h>
#include <locale.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"
#include "../include/test_surroundings.h"
#include "check.h"

/**
 * Room for 0.5 in any language: two digits, the decimal sign, and the closing zero byte.
 */
#define HALF_SIZE (MB_LEN_MAX + 3)

/**
 * Print a failure when checks can't run in a language.
 *
 * @param const char *language
 *   The language, or NULL.
 * @param const char *half
 *   How it writes 0.5, or NULL.
 * @param unit_test_checks_function run_checks
 *   The checks, or NULL.
 *
 * @return size_t
 *   0 when they are all there; otherwise 1.
 */
static size_t refuse_language(const char *language, const char *half, unit_test_checks_function run_checks) {
  // Without a language, setlocale() only says which one is set.
  if (language == NULL || half == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%sunit_test_in_language(): the %s is missing.\n", start->case_name, start->case_end, (language == NULL) ? "language" : "text of 0.5");
    return unit_test_internal_fail();
  }
  if (run_checks == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: the function with the checks is missing.\n", start->case_name, start->case_end, language);
    return unit_test_internal_fail();
  }
  return 0;
}

/**
 * Set the language, run the checks when it writes 0.5 in the right way, and set the earlier one
 * again.
 *
 * @param const char *language
 *   The language.
 * @param const char *half
 *   How it writes 0.5.
 * @param const char *earlier_language
 *   The one that the program had before.
 * @param unit_test_checks_function run_checks
 *   The checks.
 * @param void *context
 *   What they get.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_in_language(const char *language, const char *half, const char *earlier_language, unit_test_checks_function run_checks, void *context) {
  if (setlocale(LC_ALL, language) == NULL) {
    return unit_test_report(language, "this machine has the language", false);
  }
  char text[HALF_SIZE];
  (void)snprintf(text, sizeof(text), "%.1f", 0.5); // The room is enough for each language.
  bool is_right_half = (strcmp(text, half) == 0);
  size_t failure_count = is_right_half ? run_checks(context) : unit_test_text(language, text, half);
  if (setlocale(LC_ALL, earlier_language) == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: there is no way back to the language \"%s\".\n", start->case_name, start->case_end, language, earlier_language);
    failure_count += unit_test_internal_fail();
  }
  return failure_count;
}

/** {@inheritdoc} */
size_t unit_test_in_language(const char *language, const char *half, unit_test_checks_function run_checks, void *context) {
  if (refuse_language(language, half, run_checks) != 0) {
    return 1;
  }

  // The next call of setlocale() may write over the name that this one gives.
  const char *set_language = setlocale(LC_ALL, NULL);
  size_t size = strlen(set_language) + 1;
  char *earlier_language = malloc(size);
  if (earlier_language == NULL) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s: there is no memory for the name of the earlier language.\n", start->case_name, start->case_end, language);
    return unit_test_internal_fail();
  }
  memcpy(earlier_language, set_language, size);
  size_t failure_count = check_in_language(language, half, earlier_language, run_checks, context);
  free(earlier_language);
  return failure_count;
}
