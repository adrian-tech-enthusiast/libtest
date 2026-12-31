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
 * @file file_unit_tests.h
 * @brief The tests of writing a file, and of telling what one holds.
 */

#ifndef FILE_UNIT_TESTS_H
#define FILE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the tests of the files. They make theirs in the folder of the program.
 *
 * @return size_t
 *   How many checks failed.
 */
size_t run_file_unit_tests(void);

#endif // FILE_UNIT_TESTS_H
