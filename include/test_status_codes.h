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
 * @file test_status_codes.h
 * @brief What a search for a file can answer, and a sentence for each answer.
 *
 * The checks of this library give no status, but the number of their failures.
 */

#ifndef TEST_STATUS_CODES_H
#define TEST_STATUS_CODES_H

/**
 * What unit_test_find_file() found.
 */
enum unit_test_find_status {

  /**
   * Nothing has the path.
   */
  UNIT_TEST_NOT_FOUND = 0,

  /**
   * Something has it.
   */
  UNIT_TEST_FOUND = 1,

  /**
   * Nobody knows, because the system can't look.
   */
  UNIT_TEST_SEARCH_FAILED = 2,
};

/**
 * Give the sentence for an answer, for unit_test_text() or a message.
 *
 * @param enum unit_test_find_status status
 *   The answer.
 *
 * @return const char*
 *   The sentence, in English and with its point. It stays as long as the program. A number that is
 *   no answer has a sentence too, and never gives NULL.
 */
const char* unit_test_find_status_text(enum unit_test_find_status status);

#endif // TEST_STATUS_CODES_H
