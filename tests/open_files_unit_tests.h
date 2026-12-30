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
 * @file open_files_unit_tests.h
 * @brief The tests of counting the open files, and of a group whose files or blocks can't be
 *   counted.
 */

#ifndef OPEN_FILES_UNIT_TESTS_H
#define OPEN_FILES_UNIT_TESTS_H

/**
 * Run the unit tests of unit_test_count_open_files() and of the file count of
 * unit_test_run_groups().
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_open_files_unit_tests(void);

#endif // OPEN_FILES_UNIT_TESTS_H
