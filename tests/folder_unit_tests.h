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
 * @file folder_unit_tests.h
 * @brief The tests of the folder that a group gets for its files.
 */

#ifndef FOLDER_UNIT_TESTS_H
#define FOLDER_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the tests of the folder of a group. They need a program that is in no such folder, and the
 * folder "build".
 *
 * @return size_t
 *   How many checks failed.
 */
size_t run_folder_unit_tests(void);

#endif // FOLDER_UNIT_TESTS_H
