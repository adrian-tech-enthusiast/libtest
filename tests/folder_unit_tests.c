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
 * @brief The tests of the folder that a group gets for its files.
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
#include "folder_unit_tests.h"
#include "kept_output.h"
#include "system_wrapper.h"

/**
 * What the lines of these checks start with.
 */
#define GROUPS "unit_test_run_groups()"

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
 * The folder in which the groups of these tests get theirs. Each run has its own.
 */
static char parent_path[] = "build/parent-XXXXXX";

/**
 * The folder in which the program was started, as a path from the root.
 */
static char start_path[PATH_SIZE];

/**
 * The folder in which the last group of these tests ran, as a path from the root.
 */
static char visited_path[PATH_SIZE];

/**
 * How many groups of these tests have run.
 */
static size_t visit_count = 0;

/**
 * Run a group that only looks where it is.
 *
 * @return size_t
 *   0 when the folder can be found out; otherwise 1.
 */
static size_t visit_folder(void) {
  visit_count++;
  const char *path = getcwd(visited_path, sizeof(visited_path));
  return (path == NULL) ? 1 : 0;
}

/**
 * Run a group that writes a file into its folder, and removes it.
 *
 * @return size_t
 *   How many of its steps failed.
 */
static size_t use_folder(void) {
  size_t failure_count = visit_folder();
  failure_count += unit_test_write_text("table.csv", "id\n");
  int status = remove("table.csv");
  return failure_count + ((status == 0) ? 0 : 1);
}

/**
 * Run a group that writes a file into its folder, and leaves it there.
 *
 * @return size_t
 *   How many of its steps failed.
 */
static size_t leave_file(void) {
  size_t failure_count = visit_folder();
  return failure_count + unit_test_write_text("table.csv", "id\n");
}

/**
 * Run a group after which the program can't go to another folder.
 *
 * @return size_t
 *   How many of its steps failed.
 */
static size_t lose_way_back(void) {
  size_t failure_count = visit_folder();
  system_wrapper_fail(SYSTEM_CALL_CHDIR);
  return failure_count;
}

/**
 * Run a group that gives a folder to a group of its own.
 *
 * @return size_t
 *   1 when the inner group failed; otherwise 0.
 */
static size_t nest_folder(void) {
  size_t failure_count = visit_folder();
  const struct unit_test_group inner_group = {"an inner group", visit_folder, "."};
  int exit_code = unit_test_run_groups(&inner_group, 1);
  return failure_count + ((exit_code == EXIT_SUCCESS) ? 0 : 1);
}

/**
 * Run one group, and keep what is printed. The system refuses nothing any more then.
 *
 * @param const struct unit_test_group *group
 *   The group.
 * @param char *text
 *   Receives what is printed: TEXT_SIZE bytes.
 *
 * @return int
 *   The exit code of the group.
 */
static int run_quietly(const struct unit_test_group *group, char *text) {
  struct kept_output output;
  kept_output_start(&output);
  int exit_code = unit_test_run_groups(group, 1);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  kept_output_end(&output, text, TEXT_SIZE);
  return exit_code;
}

/**
 * Tell whether the program is in the folder in which this test program was started.
 *
 * @return bool
 *   true when it is; otherwise false.
 */
static bool is_at_start(void) {
  char now[PATH_SIZE] = "";
  const char *path = getcwd(now, sizeof(now));
  return path != NULL && strcmp(now, start_path) == 0;
}

/**
 * Check a group that gets no folder: it doesn't run, its line says why, and the program stays
 * where it is.
 *
 * @param const char *name
 *   The name of the group, which says what the case is.
 * @param const char *parent
 *   The folder in which its folder can't be made.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_group(const char *name, const char *parent) {
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "[Failed] %s: it didn't run, because the program can't get a folder in \"%s\".\n", name, parent);
  size_t visits_before = visit_count;
  char text[TEXT_SIZE];
  const struct unit_test_group group = {name, visit_folder, parent};
  int exit_code = run_quietly(&group, text);
  bool is_here = is_at_start();
  bool is_refused = exit_code == EXIT_FAILURE && visit_count == visits_before;
  size_t failure_count = unit_test_report(GROUPS, name, is_refused && is_here);
  return failure_count + unit_test_text(name, text, expected);
}

/**
 * Check a group that gets its folder and leaves it empty: it passes with the usual line.
 *
 * @param const char *name
 *   The name of the group, which says what the case is.
 * @param const char *parent
 *   The folder in which its folder is made.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_good_group(const char *name, const char *parent) {
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "[Passed] %s: every check passed.\n", name);
  size_t visits_before = visit_count;
  char text[TEXT_SIZE];
  const struct unit_test_group group = {name, use_folder, parent};
  int exit_code = run_quietly(&group, text);
  bool has_run = exit_code == EXIT_SUCCESS && visit_count == visits_before + 1;
  size_t failure_count = unit_test_report(GROUPS, name, has_run);
  return failure_count + unit_test_text(name, text, expected);
}

/**
 * Check the parents in which no folder can be made.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_parents(void) {
  size_t failure_count = check_refused_group("a parent that isn't there", "build/no-such-folder");

  // Joined with a name, it would be a path at the root, where most users can't write. So the
  // refusal alone doesn't show that the library asks.
  size_t names_before = system_wrapper_name_count();
  failure_count += check_refused_group("an empty text as the parent", "");
  size_t name_count = system_wrapper_name_count() - names_before;
  return failure_count + unit_test_size(GROUPS ": no folder is tried at the root", name_count, 0);
}

/**
 * Check the longest parent for which there is room, and one byte more.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_long_parents(void) {
  char parent[TEXT_SIZE];

  // "././././build/parent-a1b2c3" is the same folder, with a path as long as needed.
  size_t dots_length = LONGEST_PATH - NAME_LENGTH - strlen(parent_path);
  for (size_t i = 0; i < dots_length; i++) {
    parent[i] = (i % 2 == 0) ? '.' : '/';
  }

  // A path may have two slashes in a row, so each length can be reached.
  parent[dots_length - 1] = '/';
  memcpy(&parent[dots_length], parent_path, sizeof(parent_path));
  char text[TEXT_SIZE];
  const struct unit_test_group long_group = {"the longest path that has room", use_folder, parent};
  int exit_code = run_quietly(&long_group, text);
  size_t failure_count = unit_test_int(GROUPS ": the longest path that has room", exit_code, EXIT_SUCCESS);
  size_t parent_length = strlen(parent);
  memmove(&parent[1], parent, parent_length + 1);
  parent[0] = '.';
  parent[1] = '/';
  return failure_count + check_refused_group("a path with one byte more", parent);
}

/**
 * Check a system that refuses one of the steps to a folder: the group doesn't run, and nothing is
 * left behind.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_system_failures(void) {
  system_wrapper_fail(SYSTEM_CALL_GETCWD);
  size_t failure_count = check_refused_group("the folder before can't be found out", parent_path);
  system_wrapper_fail(SYSTEM_CALL_CHDIR);
  failure_count += check_refused_group("the program can't go to the new folder", parent_path);

  // Only an empty folder can be removed, so this shows that nothing is left in it.
  int remove_status = rmdir(parent_path);
  failure_count += unit_test_int(GROUPS ": a failure leaves no folder behind", remove_status, 0);
  int make_status = mkdir(parent_path, S_IRWXU);
  return failure_count + unit_test_int("mkdir(): the parent is there for the next test", make_status, 0);
}

/**
 * Tell whether the last group ran in a new folder of the parent.
 *
 * @return bool
 *   true when it did; otherwise false.
 */
static bool was_in_new_folder(void) {
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "%s/%s/tests-", start_path, parent_path);
  size_t expected_length = strlen(expected);
  size_t length = strlen(visited_path);

  // The name ends with six letters of its own.
  return length == expected_length + 6 && strncmp(visited_path, expected, expected_length) == 0;
}

/**
 * Check a group that writes a file into its folder and removes it: it runs in a folder of its own,
 * and the program is back afterwards.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_clean_folder(void) {
  size_t failure_count = check_good_group("a group that uses its folder", parent_path);
  bool was_inside = was_in_new_folder();
  failure_count += unit_test_report(GROUPS, "the group runs in a folder with a name of its own", was_inside);
  bool is_here = is_at_start();
  return failure_count + unit_test_report(GROUPS, "the program is back after the group", is_here);
}

/**
 * Check a group with a folder that gives one to a group of its own: the inner group doesn't run,
 * and the outer one still leaves its folder.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_second_folder(void) {
  size_t visits_before = visit_count;
  char text[TEXT_SIZE];
  const struct unit_test_group group = {"a group with a group in it", nest_folder, parent_path};
  int exit_code = run_quietly(&group, text);
  bool is_refused = exit_code == EXIT_FAILURE && visit_count == visits_before + 1;
  size_t failure_count = unit_test_report(GROUPS, "a group in a folder gives no folder to another group", is_refused);
  failure_count += unit_test_text("the lines of a group in a group", text, "[Failed] an inner group: it didn't run, because the program is in the folder of a group already.\n[Failed] a group with a group in it: failed checks: 1.\n");
  return failure_count + check_good_group("a group after one with a group in it", parent_path);
}

/**
 * Check that a file which a group has left is still in its folder, and nothing else. Both
 * are removed then.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_kept_file(void) {
  char file[TEXT_SIZE];
  snprintf(file, sizeof(file), "%s/table.csv", visited_path);
  bool is_held = unit_test_has_file_bytes(file, "id\n", 3);
  size_t failure_count = unit_test_report(GROUPS, "the file that a group left is still there", is_held);
  remove(file);
  int status = rmdir(visited_path);
  return failure_count + unit_test_int(GROUPS ": only this file was there", status, 0);
}

/**
 * Check a group that leaves a file in its folder: it fails, the folder stays, and the line names
 * it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_file_left(void) {
  char text[TEXT_SIZE];
  const struct unit_test_group group = {"a group that leaves a file", leave_file, parent_path};
  int exit_code = run_quietly(&group, text);
  size_t failure_count = unit_test_int(GROUPS ": a group that leaves a file", exit_code, EXIT_FAILURE);

  // The path is the one from the folder before.
  size_t start_length = strlen(start_path);
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "[Failed] a group that leaves a file: every check passed; \"%s\" isn't empty, or it can't be removed.\n", &visited_path[start_length + 1]);
  failure_count += unit_test_text("the line of a group that leaves a file", text, expected);
  bool is_here = is_at_start();
  failure_count += unit_test_report(GROUPS, "the program is back all the same", is_here);
  return failure_count + check_kept_file();
}

/**
 * Leave a file in the folder of the group, and end within a case.
 *
 * @return size_t
 *   What leave_file() gives.
 */
static size_t leave_file_within_case(void) {
  unit_test_begin_case("a row that never ends");
  return leave_file();
}

/**
 * Check a group that leaves a file in its folder and ends within a case: its line says both, and
 * the folder first.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_file_left_within_case(void) {
  char text[TEXT_SIZE];
  const struct unit_test_group group = {"a group that does two things wrong", leave_file_within_case, parent_path};
  int exit_code = run_quietly(&group, text);
  size_t failure_count = (exit_code == EXIT_FAILURE) ? 0 : 1;
  size_t start_length = strlen(start_path);
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "[Failed] a group that does two things wrong: every check passed; \"%s\" isn't empty, or it can't be removed; it ended within a case.\n", &visited_path[start_length + 1]);
  unit_test_begin_case("a group that does two things wrong");
  failure_count += unit_test_text("its line", text, expected);
  failure_count += check_kept_file();
  unit_test_end_case();
  return failure_count;
}

/**
 * Check a group after which there is no way back: it fails with a line, and the next group gets
 * its folder from where the program is then.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_way_back(void) {
  char text[TEXT_SIZE];
  const struct unit_test_group group = {"a group without a way back", lose_way_back, parent_path};
  int exit_code = run_quietly(&group, text);
  size_t failure_count = unit_test_int(GROUPS ": a group without a way back", exit_code, EXIT_FAILURE);
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "[Failed] a group without a way back: every check passed; there is no way back to \"%s\".\n", start_path);
  failure_count += unit_test_text("the line of a group without a way back", text, expected);

  // The program is still in the folder of the group, which the test removes itself.
  int back_status = chdir(start_path);
  int remove_status = rmdir(visited_path);
  failure_count += unit_test_report(GROUPS, "the folder stays, and it is empty", back_status == 0 && remove_status == 0);
  return failure_count + check_good_group("a group after one without a way back", parent_path);
}

/** {@inheritdoc} */
size_t run_folder_unit_tests(void) {
  const char *start = getcwd(start_path, sizeof(start_path));
  const char *parent = mkdtemp(parent_path);
  if (start == NULL || parent == NULL) {
    return unit_test_report(GROUPS, "there is a folder for these tests", false);
  }
  size_t failure_count = check_refused_parents();
  failure_count += check_long_parents();
  failure_count += check_system_failures();
  failure_count += check_clean_folder();
  failure_count += check_second_folder();
  failure_count += check_file_left();
  failure_count += check_file_left_within_case();
  failure_count += check_way_back();
  int status = rmdir(parent_path);
  return failure_count + unit_test_int(GROUPS ": no folder is left behind", status, 0);
}
