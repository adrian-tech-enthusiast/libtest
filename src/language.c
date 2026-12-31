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
 * @brief Set the program to a language in which numbers look different, and back.
 */

#include <limits.h>
#include <locale.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "../include/test.h"
#include "../include/test_surroundings.h"
#include "check.h"

/**
 * Room for 0.5 in any language: two digits, the decimal sign, and the closing zero byte.
 */
#define HALF_SIZE (MB_LEN_MAX + 3)

/** {@inheritdoc} */
size_t unit_test_enter_language(const char *language, const char *half) {
  // Without a language, setlocale() only says which one is set.
  if (language == NULL) {
    unit_test_leave_language();
    printf("[Failed] unit_test_enter_language(): the language is missing.\n");
    return unit_test_internal_fail();
  }
  if (setlocale(LC_ALL, language) == NULL) {
    unit_test_leave_language();
    return unit_test_report(language, false, "this machine has the language");
  }
  char text[HALF_SIZE];
  (void)snprintf(text, sizeof(text), "%.1f", 0.5); // The room is enough for each language.
  if (half != NULL && strcmp(text, half) == 0) {
    return 0;
  }
  unit_test_leave_language();
  return unit_test_text(language, text, half);
}

/** {@inheritdoc} */
void unit_test_leave_language(void) {
  (void)setlocale(LC_ALL, "C"); // Every machine has this one.
}
