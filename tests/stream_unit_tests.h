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
 * @file stream_unit_tests.h
 * @brief The tests of the streams that the library opens, and of telling what one holds.
 */

#ifndef STREAM_UNIT_TESTS_H
#define STREAM_UNIT_TESTS_H

/**
 * Run the unit tests of the streams: a text, a pipe, a full disk, and the function
 * that compares what a stream holds.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_stream_unit_tests(void);

#endif // STREAM_UNIT_TESTS_H
