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
 * @file folder_unit_tests.c
 * @brief The tests of the folder for the files of one run.
 */

/**
 * C11 has no folders, so this file asks for POSIX.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/test.h"
#include "../include/test_files.h"
#include "../include/test_surroundings.h"
#include "folder_unit_tests.h"
#include "kept_output.h"
#include "system_wrapper.h"

/**
 * What the lines of the two functions start with.
 */
#define ENTER "unit_test_enter_folder()"
#define LEAVE "unit_test_leave_folder()"

/**
 * The room for the path of a folder, with its zero byte.
 */
#define PATH_SIZE 4096

/**
 * The room for a line, which may have a path in it.
 */
#define TEXT_SIZE 8192

/**
 * The longest path that the library builds, without its zero byte.
 */
#define LONGEST_PATH 4095

/**
 * The bytes that "/tests-XXXXXX" adds to the parent.
 */
#define NAME_LENGTH 13

/**
 * The folder in which the tests make theirs. Each run has its own.
 */
static char parent_path[] = "build/parent-XXXXXX";

/**
 * Enter a folder, and keep what is printed.
 *
 * @param const char *parent
 *   The folder in which it is made.
 * @param char *text
 *   Receives what is printed: TEXT_SIZE bytes.
 *
 * @return size_t
 *   What unit_test_enter_folder() gave.
 */
static size_t enter_quietly(const char *parent, char *text) {
  struct kept_output output;
  kept_output_start(&output);
  size_t status = unit_test_enter_folder(parent);
  kept_output_end(&output, text, TEXT_SIZE);
  return status;
}

/**
 * Leave the folder, and keep what is printed.
 *
 * @param char *text
 *   Receives what is printed: TEXT_SIZE bytes.
 *
 * @return size_t
 *   What unit_test_leave_folder() gave.
 */
static size_t leave_quietly(char *text) {
  struct kept_output output;
  kept_output_start(&output);
  size_t status = unit_test_leave_folder();
  kept_output_end(&output, text, TEXT_SIZE);
  return status;
}

/**
 * Tell whether the program is in the folder in which this test program was started.
 *
 * @param const char *start
 *   That folder.
 *
 * @return bool
 *   true when it is; otherwise false.
 */
static bool is_at_start(const char *start) {
  char now[PATH_SIZE] = "";
  const char *path = getcwd(now, sizeof(now));
  return path != NULL && strcmp(now, start) == 0;
}

/**
 * Check the refusals of the parent: a line, and the program stays where it is.
 *
 * @param const char *start
 *   The folder in which the program was started.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_parents(const char *start) {
  char text[TEXT_SIZE];
  size_t status = enter_quietly(NULL, text);
  size_t failure_count = unit_test_report(ENTER, status == 1, "no parent");
  failure_count += unit_test_text(ENTER ": the line without a parent", text, "[Failed] " ENTER ": the parent folder is missing.\n");
  status = enter_quietly("build/no-such-folder", text);
  failure_count += unit_test_report(ENTER, status == 1, "a parent that isn't there");
  failure_count += unit_test_text(ENTER ": the line for a parent that isn't there", text, "[Failed] " ENTER ": the program can't get a folder in \"build/no-such-folder\".\n");

  // Joined with a name, it would be a path at the root, where most users can't write. So the
  // refusal alone doesn't show that the library asks.
  size_t names_before = system_wrapper_name_count();
  status = enter_quietly("", text);
  size_t name_count = system_wrapper_name_count() - names_before;
  failure_count += unit_test_report(ENTER, status == 1 && name_count == 0, "an empty text as the parent, and no folder is tried at the root");
  failure_count += unit_test_text(ENTER ": the line for an empty text", text, "[Failed] " ENTER ": the program can't get a folder in \"\".\n");
  bool is_here = is_at_start(start);
  failure_count += unit_test_report(ENTER, is_here, "the program stays where it is after a refusal");
  status = leave_quietly(text);
  failure_count += unit_test_report(LEAVE, status == 1, "a refused folder can't be left");
  return failure_count;
}

/**
 * Check the longest parent for which there is room, and one byte more.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_long_parents(void) {
  char parent[TEXT_SIZE];
  char text[TEXT_SIZE];

  // "././././build/parent-a1b2c3" is the same folder, with a path as long as needed.
  size_t dots_length = LONGEST_PATH - NAME_LENGTH - strlen(parent_path);
  for (size_t i = 0; i < dots_length; i++) {
    parent[i] = (i % 2 == 0) ? '.' : '/';
  }

  // A path may have two slashes in a row, so each length can be reached.
  parent[dots_length - 1] = '/';
  memcpy(&parent[dots_length], parent_path, sizeof(parent_path));
  size_t status = enter_quietly(parent, text);
  size_t failure_count = unit_test_report(ENTER, status == 0, "the longest path that has room");
  status = leave_quietly(text);
  failure_count += unit_test_report(LEAVE, status == 0, "the longest path is left again");
  size_t parent_length = strlen(parent);
  memmove(&parent[1], parent, parent_length + 1);
  parent[0] = '.';
  parent[1] = '/';
  status = enter_quietly(parent, text);
  return failure_count + unit_test_report(ENTER, status == 1, "a path with one byte more");
}

/**
 * Check a system that refuses one of the steps: nothing is left behind.
 *
 * @param const char *start
 *   The folder in which the program was started.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_system_failures(const char *start) {
  char text[TEXT_SIZE];
  system_wrapper_fail(SYSTEM_CALL_GETCWD);
  size_t status = enter_quietly(parent_path, text);
  size_t failure_count = unit_test_report(ENTER, status == 1, "the folder before can't be found out");
  system_wrapper_fail(SYSTEM_CALL_CHDIR);
  status = enter_quietly(parent_path, text);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  failure_count += unit_test_report(ENTER, status == 1, "the program can't go to the new folder");
  bool is_here = is_at_start(start);
  failure_count += unit_test_report(ENTER, is_here, "the program stays where it is after a failure");
  status = leave_quietly(text);
  failure_count += unit_test_report(LEAVE, status == 1, "no folder is entered after a failure");

  // Only an empty folder can be removed, so this shows that nothing is left in it.
  int remove_status = rmdir(parent_path);
  failure_count += unit_test_report(ENTER, remove_status == 0, "a failure leaves no folder behind");
  int make_status = mkdir(parent_path, S_IRWXU);
  return failure_count + unit_test_report("mkdir()", make_status == 0, "the parent is there for the next test");
}

/**
 * Tell whether the program is in a new folder of the parent.
 *
 * @param const char *start
 *   The folder in which the program was started.
 *
 * @return bool
 *   true when it is; otherwise false.
 */
static bool is_in_new_folder(const char *start) {
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "%s/%s/tests-", start, parent_path);
  size_t expected_length = strlen(expected);
  char now[PATH_SIZE] = "";
  const char *path = getcwd(now, sizeof(now));
  size_t length = strlen(now);

  // The name ends with six letters of its own.
  return path != NULL && length == expected_length + 6 && strncmp(now, expected, expected_length) == 0;
}

/**
 * Check a folder that is entered and left, with a file that comes and goes in it.
 *
 * @param const char *start
 *   The folder in which the program was started.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_clean_folder(const char *start) {
  char text[TEXT_SIZE];
  size_t status = enter_quietly(parent_path, text);
  size_t failure_count = unit_test_report(ENTER, status == 0, "a new folder");
  failure_count += unit_test_text(ENTER ": a success prints nothing", text, "");
  bool is_inside = is_in_new_folder(start);
  failure_count += unit_test_report(ENTER, is_inside, "the program is in it, and it has a name of its own");
  status = unit_test_write_text("table.csv", "id\n");
  int remove_status = remove("table.csv");
  failure_count += unit_test_report(ENTER, status == 0 && remove_status == 0, "a file in the folder");
  status = leave_quietly(text);
  failure_count += unit_test_report(LEAVE, status == 0, "a folder in which nothing is left");
  failure_count += unit_test_text(LEAVE ": its line", text, "[Passed] the folder of the tests: no test has left anything there.\n");
  bool is_here = is_at_start(start);
  return failure_count + unit_test_report(LEAVE, is_here, "the program is back");
}

/**
 * Check a second folder before the first one is left: it is refused, and the first one can
 * still be left.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_second_folder(void) {
  char text[TEXT_SIZE];
  size_t status = enter_quietly(parent_path, text);
  size_t second_status = enter_quietly(".", text);
  size_t failure_count = unit_test_report(ENTER, status == 0 && second_status == 1, "a second folder before the first one is left");
  failure_count += unit_test_text(ENTER ": the line for a second folder", text, "[Failed] " ENTER ": the program is in a folder of its own already.\n");
  status = leave_quietly(text);
  return failure_count + unit_test_report(LEAVE, status == 0, "the first folder is left after a second one was refused");
}

/**
 * Check that a file which a test has left is still in its folder, and nothing else. Both
 * are removed then.
 *
 * @param const char *folder
 *   The path of the folder, which the program has left.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_kept_file(const char *folder) {
  char file[TEXT_SIZE];
  snprintf(file, sizeof(file), "%s/table.csv", folder);
  bool is_held = unit_test_has_file_bytes(file, "id\n", 3);
  size_t failure_count = unit_test_report(LEAVE, is_held, "the file is still there");
  remove(file);
  int status = rmdir(folder);
  return failure_count + unit_test_report(LEAVE, status == 0, "only this file was there");
}

/**
 * Check a folder in which a test has left a file: it stays, and the line names it.
 *
 * @param const char *start
 *   The folder in which the program was started.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_file_left(const char *start) {
  char text[TEXT_SIZE];
  size_t status = enter_quietly(parent_path, text);
  char folder[PATH_SIZE] = "";
  const char *path = getcwd(folder, sizeof(folder));
  size_t write_status = unit_test_write_text("table.csv", "id\n");
  size_t failure_count = unit_test_report(ENTER, status == 0 && path != NULL && write_status == 0, "a folder with a file");
  status = leave_quietly(text);
  failure_count += unit_test_report(LEAVE, status == 1, "a file that a test has left");

  // The path is the one from the folder before.
  size_t start_length = strlen(start);
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "[Failed] the folder of the tests: \"%s\" isn't empty, or it can't be removed.\n", &folder[start_length + 1]);
  failure_count += unit_test_text(LEAVE ": the line has the path", text, expected);
  bool is_here = is_at_start(start);
  failure_count += unit_test_report(LEAVE, is_here, "the program is back all the same");
  return failure_count + check_kept_file(folder);
}

/**
 * Check a folder that was left before.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_left_folder(void) {
  char text[TEXT_SIZE];
  size_t status = leave_quietly(text);
  size_t failure_count = unit_test_report(LEAVE, status == 1, "a folder is left only once");
  return failure_count + unit_test_text(LEAVE ": the line without a folder", text, "[Failed] " LEAVE ": the program is in no folder of its own.\n");
}

/**
 * Check a way back that is closed for a moment: the folder can be left later.
 *
 * @param const char *start
 *   The folder in which the program was started.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_way_back(const char *start) {
  char text[TEXT_SIZE];
  size_t status = enter_quietly(parent_path, text);
  size_t failure_count = unit_test_report(ENTER, status == 0, "a folder after one that was left");
  system_wrapper_fail(SYSTEM_CALL_CHDIR);
  status = leave_quietly(text);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  failure_count += unit_test_report(LEAVE, status == 1, "there is no way back");
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "[Failed] " LEAVE ": there is no way back to \"%s\".\n", start);
  failure_count += unit_test_text(LEAVE ": the line without a way back", text, expected);
  status = leave_quietly(text);
  return failure_count + unit_test_report(LEAVE, status == 0, "the folder can still be left");
}

/** {@inheritdoc} */
int run_folder_unit_tests(void) {
  char start[PATH_SIZE];
  const char *start_path = getcwd(start, sizeof(start));
  const char *parent = mkdtemp(parent_path);
  if (start_path == NULL || parent == NULL) {
    printf("[Failed] the folder for these tests can't be made.\n");
    return EXIT_FAILURE;
  }
  size_t failure_count = check_refused_parents(start);
  failure_count += check_long_parents();
  failure_count += check_system_failures(start);
  failure_count += check_clean_folder(start);
  failure_count += check_second_folder();
  failure_count += check_file_left(start);
  failure_count += check_left_folder();
  failure_count += check_way_back(start);
  int status = rmdir(parent_path);
  failure_count += unit_test_report(LEAVE, status == 0, "no folder is left behind");
  if (failure_count > 0) {
    printf("%zu checks of the folder failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
