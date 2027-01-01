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
 * @file folder.c
 * @brief A folder for the files of one group of tests, so that two runs don't disturb each other.
 */

/**
 * C11 has no folders, so this file asks for POSIX. A system without it can leave this
 * file out: nothing else in the library needs it.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "folder.h"
#include "path.h"

/**
 * The name of the folder. mkdtemp() replaces each X, and never takes a name that is
 * there already.
 */
#define FOLDER_NAME "tests-XXXXXX"

/**
 * The folder that the program was in before, as a path from the root; an empty text
 * while no group has a folder. A program is in one folder, so there is one way back.
 */
static char outer_path[UNIT_TEST_PATH_SIZE];

/**
 * The folder of the group, as seen from the one before.
 */
static char folder_path[UNIT_TEST_PATH_SIZE];

/**
 * Make a folder with a name of its own, and go there.
 *
 * @param const char *parent
 *   The folder in which it is made.
 *
 * @return int
 *   0 on success, and outer_path has the way back. 1 when the system refuses it: the
 *   program is where it was, and there is no new folder.
 */
static int enter_new_folder(const char *parent) {
  const char *way_back = getcwd(outer_path, sizeof(outer_path));
  if (way_back == NULL || unit_test_internal_build_path(folder_path, parent, FOLDER_NAME) != 0) {
    return 1;
  }
  const char *new_folder = mkdtemp(folder_path);
  if (new_folder == NULL) {
    return 1;
  }
  if (chdir(folder_path) != 0) {
    // It is empty, and a folder that stays anyway does no harm: the next one has another name.
    (void)rmdir(folder_path);
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_internal_enter_folder(const char *parent, char *reason) {
  if (outer_path[0] != '\0') {
    (void)snprintf(reason, UNIT_TEST_FOLDER_TEXT_SIZE, "the program is in the folder of a group already"); // It fits.
    return 1;
  }
  if (enter_new_folder(parent) != 0) {
    outer_path[0] = '\0';
    (void)snprintf(reason, UNIT_TEST_FOLDER_TEXT_SIZE, "the program can't get a folder in \"%s\"", parent); // A longer parent is cut.
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_internal_leave_folder(char *part) {
  if (chdir(outer_path) != 0) {
    (void)snprintf(part, UNIT_TEST_FOLDER_TEXT_SIZE, "; there is no way back to \"%s\"", outer_path); // It fits.

    // The next group gets its folder from where the program is now.
    outer_path[0] = '\0';
    return 1;
  }
  outer_path[0] = '\0';

  // rmdir() only takes an empty folder.
  if (rmdir(folder_path) != 0) {
    (void)snprintf(part, UNIT_TEST_FOLDER_TEXT_SIZE, "; \"%s\" isn't empty, or it can't be removed", folder_path); // It fits.
    return 1;
  }
  return 0;
}
