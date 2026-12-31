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
 * @file open_files.h
 * @brief The number of open files for the library itself, which says in a line of its own when it
 *   can't be found out.
 */

#ifndef OPEN_FILES_H
#define OPEN_FILES_H

#include <stdbool.h>
#include <stddef.h>

/**
 * Count how many files the process has open, as unit_test_count_open_files() does, and print
 * nothing.
 *
 * @param size_t *count_out
 *   Receives how many files are open. It is as it was when they can't be counted.
 *
 * @return bool
 *   true when they are counted.
 */
bool unit_test_internal_can_count_files(size_t *count_out);

#endif // OPEN_FILES_H
