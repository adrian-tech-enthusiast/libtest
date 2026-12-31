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
 * @file folder.h
 * @brief A folder for the files of one group of tests, so that two runs don't disturb each other.
 */

#ifndef FOLDER_H
#define FOLDER_H

#include <stddef.h>
#include "path.h"

/**
 * The room for what the line of a group says of its folder: a sentence of less than 64 characters
 * and a path.
 */
#define UNIT_TEST_FOLDER_TEXT_SIZE (UNIT_TEST_PATH_SIZE + 64)

/**
 * Make a folder with a name of its own in a parent, such as build/tests-a1b2c3, and go there.
 *
 * @param const char *parent
 *   The folder in which it is made.
 * @param char *reason
 *   Receives why there is no folder, when there is none: the end of a sentence, in
 *   UNIT_TEST_FOLDER_TEXT_SIZE bytes.
 *
 * @return size_t
 *   0 on success. 1 when the program is in such a folder already, or no folder can be made in
 *   the parent. The program stays where it is then.
 */
size_t unit_test_internal_enter_folder(const char *parent, char *reason);

/**
 * Go back to the folder before unit_test_internal_enter_folder(), and remove the one of the group.
 * It has to be empty: a folder with something in it stays.
 *
 * @param char *part
 *   Receives what went wrong, when something did: a part of the group's line that begins with
 *   "; ", in UNIT_TEST_FOLDER_TEXT_SIZE bytes.
 *
 * @return size_t
 *   0 when the folder is gone. 1 when something is left in it, it can't be removed, or there is no
 *   way back.
 */
size_t unit_test_internal_leave_folder(char *part);

#endif // FOLDER_H
