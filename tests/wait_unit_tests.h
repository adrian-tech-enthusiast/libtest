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
 * @file wait_unit_tests.h
 * @brief The tests of the wait for another thread.
 */

#ifndef WAIT_UNIT_TESTS_H
#define WAIT_UNIT_TESTS_H

/**
 * Run the tests of the wait. One of them lets a wait end without its number, and after that every
 * wait in the program lasts a second at most. So the tests that wait for a thread run before these.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_wait_unit_tests(void);

#endif // WAIT_UNIT_TESTS_H
