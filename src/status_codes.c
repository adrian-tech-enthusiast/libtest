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
 * @file status_codes.c
 * @brief The sentence for each answer of a search for a file.
 */

#include "../include/test_status_codes.h"

/** {@inheritdoc} */
const char* unit_test_find_status_text(enum unit_test_find_status status) {
  switch (status) {
    case UNIT_TEST_NOT_FOUND:
      return "Nothing has the path.";
    case UNIT_TEST_FOUND:
      return "Something has the path.";
    case UNIT_TEST_SEARCH_FAILED:
      return "Nobody knows, because the system can't look.";
    default:
      return "This number is no answer of a search.";
  }
}
