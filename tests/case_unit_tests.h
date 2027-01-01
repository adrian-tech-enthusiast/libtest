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
 * @file case_unit_tests.h
 * @brief The tests of the name of a case in the lines that only a unit test can make.
 */

#ifndef CASE_UNIT_TESTS_H
#define CASE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the tests of the name of a case. One of them loses the standard error, as a test of the
 * errors does, so they run behind those.
 *
 * @return size_t
 *   How many checks failed.
 */
size_t run_case_unit_tests(void);

#endif // CASE_UNIT_TESTS_H
