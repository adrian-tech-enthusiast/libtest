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
 * @file path.h
 * @brief The path of a new file or folder in a folder that the caller names.
 */

#ifndef PATH_H
#define PATH_H

/**
 * The room for a path, with its zero byte. It is the longest one that Linux takes.
 */
#define UNIT_TEST_PATH_SIZE 4096

/**
 * Join a folder and the name of something in it.
 *
 * @param char *path
 *   Receives the path: UNIT_TEST_PATH_SIZE bytes. Its content isn't used after a 1.
 * @param const char *folder
 *   The folder.
 * @param const char *name
 *   The name.
 *
 * @return int
 *   0 on success; 1 when the folder is an empty text, or there is no room for the path.
 */
int unit_test_internal_build_path(char *path, const char *folder, const char *name);

#endif // PATH_H
