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
 * @file group_unit_tests.h
 * @brief The tests of the failures that a group has to give back.
 */

#ifndef GROUP_UNIT_TESTS_H
#define GROUP_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the tests of the count of printed failures, with which unit_test_run_groups() finds a
 * failure that a group doesn't give back.
 *
 * @return size_t
 *   How many checks failed.
 */
size_t run_group_unit_tests(void);

#endif // GROUP_UNIT_TESTS_H
