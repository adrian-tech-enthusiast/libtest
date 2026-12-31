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
 * @file system_file_unit_tests.c
 * @brief The tests of whether something has a path, and of the limit for the size of a file.
 */

/**
 * The tests make links, and ask for the limits themselves. C11 has neither.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/test.h"
#include "../include/test_files.h"
#include "../include/test_surroundings.h"
#include "system_file_unit_tests.h"
#include "system_wrapper.h"

/**
 * What the lines of the three functions start with.
 */
#define EXISTS "unit_test_file_exists()"
#define LIMIT "unit_test_limit_file_size()"
#define LIFT "unit_test_lift_file_limit()"

/**
 * The names of these tests.
 */
#define PATH "limited.bin"
#define FOLDER "locked"
#define LINK "link"

/**
 * One byte more than a name may have.
 */
#define LONG_NAME_SIZE 256

/**
 * What the system does with a file that grows too large.
 */
struct file_rule {

  /**
   * The size that a file may have.
   *
   * @var struct rlimit limit.
   */
  struct rlimit limit;

  /**
   * What happens at the signal for a larger one.
   *
   * @var struct sigaction action.
   */
  struct sigaction action;
};

/**
 * Ask the system for its rule.
 *
 * @return struct file_rule
 *   The rule.
 */
static struct file_rule find_rule(void) {
  struct file_rule rule = {.limit = {.rlim_cur = 0}};
  getrlimit(RLIMIT_FSIZE, &rule.limit);
  sigaction(SIGXFSZ, NULL, &rule.action);
  return rule;
}

/**
 * Tell whether two rules are the same.
 *
 * @param const struct file_rule *first
 *   One rule.
 * @param const struct file_rule *second
 *   The other one.
 *
 * @return bool
 *   true when they are; otherwise false.
 */
static bool are_same_rules(const struct file_rule *first, const struct file_rule *second) {
  bool is_limit_same = first->limit.rlim_cur == second->limit.rlim_cur && first->limit.rlim_max == second->limit.rlim_max;
  return is_limit_same && first->action.sa_handler == second->action.sa_handler;
}

/**
 * Check paths of a file, a folder and links, and one that nothing has.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_existing_paths(void) {
  int before = unit_test_file_exists(PATH);
  size_t failure_count = unit_test_write_text(PATH, "");
  int after = unit_test_file_exists(PATH);
  failure_count += unit_test_report(EXISTS, before == 0 && after == 1, "a file, before and after it is made");
  int below_file = unit_test_file_exists(PATH "/below");
  failure_count += unit_test_report(EXISTS, below_file == 0, "a path that goes through a file");
  remove(PATH);
  int removed = unit_test_file_exists(PATH);
  failure_count += unit_test_report(EXISTS, removed == 0, "a file that is removed");
  int folder = unit_test_file_exists("/");
  failure_count += unit_test_report(EXISTS, folder == 1, "a folder");
  int below_nothing = unit_test_file_exists("no-such-folder/file");
  failure_count += unit_test_report(EXISTS, below_nothing == 0, "a folder that isn't there");
  int empty = unit_test_file_exists("");
  failure_count += unit_test_report(EXISTS, empty == 0, "an empty path");
  int link_status = symlink("no-such-target", LINK);
  int dangling = unit_test_file_exists(LINK);
  remove(LINK);
  return failure_count + unit_test_report(EXISTS, link_status == 0 && dangling == 1, "a link that leads nowhere");
}

/**
 * Check paths at which the system can't look.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_hidden_paths(void) {
  int missing = unit_test_file_exists(NULL);
  size_t failure_count = unit_test_report(EXISTS, missing == -1, "no path");
  char long_name[LONG_NAME_SIZE + 1];
  memset(long_name, 'a', LONG_NAME_SIZE);
  long_name[LONG_NAME_SIZE] = '\0';
  int too_long = unit_test_file_exists(long_name);
  failure_count += unit_test_report(EXISTS, too_long == -1, "a name that is too long for the system");
  int link_status = symlink(LINK, LINK);
  int in_circle = unit_test_file_exists(LINK "/file");
  remove(LINK);
  failure_count += unit_test_report(EXISTS, link_status == 0 && in_circle == -1, "a path through a link that leads to itself");
  int folder_status = mkdir(FOLDER, 0);
  int locked = unit_test_file_exists(FOLDER "/file");

  // The administrator may enter each folder, and sees that the file isn't there.
  FILE *entered_folder = fopen(FOLDER "/.", "rb");
  int expected = (entered_folder != NULL) ? 0 : -1;
  if (entered_folder != NULL) {
    fclose(entered_folder);
  }
  rmdir(FOLDER);
  return failure_count + unit_test_report(EXISTS, folder_status == 0 && locked == expected, "a folder that the program may not enter");
}

/**
 * Write ten bytes into the file of these tests.
 *
 * @return int
 *   0 when all of them are there; otherwise the reason, as errno has it.
 */
static int write_ten_bytes(void) {
  // unit_test_write_text() prints a line when it fails, and the limit holds for the output too.
  FILE *file = fopen(PATH, "wb");
  if (file == NULL) {
    return errno;
  }
  errno = 0;
  size_t written_length = fwrite("0123456789", 1, 10, file);
  int close_status = fclose(file);
  return (written_length == 10 && close_status == 0) ? 0 : errno;
}

/**
 * Check a file that grows up to the limit, and that everything is as before afterwards.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_limit(void) {
  struct file_rule before = find_rule();
  int limit_status = unit_test_limit_file_size(5);
  int reason = write_ten_bytes();
  errno = EFBIG;
  int lift_status = unit_test_lift_file_limit();
  int kept_error = errno;
  struct file_rule after = find_rule();
  bool is_cut = unit_test_has_file_bytes(PATH, "01234", 5);
  size_t failure_count = unit_test_report(LIMIT, limit_status == 0 && reason == EFBIG && is_cut, "a file of 10 bytes gets 5, and the reason is EFBIG");
  failure_count += unit_test_report(LIFT, lift_status == 0 && kept_error == EFBIG, "the limit is lifted, and errno stays as it is");
  bool are_same = are_same_rules(&before, &after);
  failure_count += unit_test_report(LIFT, are_same, "the limit and the signal are as before");
  reason = write_ten_bytes();
  failure_count += unit_test_report(LIFT, reason == 0, "a file gets its 10 bytes again");

  limit_status = unit_test_limit_file_size(5);
  bool is_whole = unit_test_has_file_bytes(PATH, "0123456789", 10);
  lift_status = unit_test_lift_file_limit();
  remove(PATH);
  bool is_right = limit_status == 0 && lift_status == 0 && is_whole;
  return failure_count + unit_test_report(LIMIT, is_right, "a file that is larger already stays as it is");
}

/**
 * Check a second limit while the first one holds, and a lift without a limit.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_order_of_calls(void) {
  struct file_rule before = find_rule();
  int early_status = unit_test_lift_file_limit();
  int first_status = unit_test_limit_file_size(5);
  int second_status = unit_test_limit_file_size(1000);
  int reason = write_ten_bytes();
  int lift_status = unit_test_lift_file_limit();
  int late_status = unit_test_lift_file_limit();
  struct file_rule after = find_rule();
  remove(PATH);
  size_t failure_count = unit_test_report(LIMIT, first_status == 0 && second_status == 1, "a second call without a lift in between is refused");
  failure_count += unit_test_report(LIMIT, reason == EFBIG, "the first limit still holds then");
  bool are_same = are_same_rules(&before, &after);
  failure_count += unit_test_report(LIFT, lift_status == 0 && are_same, "the limit from before the first call comes back");
  return failure_count + unit_test_report(LIFT, early_status == 1 && late_status == 1, "no limit is set");
}

/**
 * Check a system that refuses to give or to change the limit.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refusing_system(void) {
  struct file_rule before = find_rule();
  system_wrapper_fail(SYSTEM_CALL_GETRLIMIT);
  int unknown_status = unit_test_limit_file_size(5);
  system_wrapper_fail(SYSTEM_CALL_SETRLIMIT);
  int refused_status = unit_test_limit_file_size(5);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  struct file_rule after = find_rule();
  bool are_same = are_same_rules(&before, &after);
  int limit_status = unit_test_limit_file_size(5);
  system_wrapper_fail(SYSTEM_CALL_SETRLIMIT);
  errno = EFBIG;
  int held_status = unit_test_lift_file_limit();
  int kept_error = errno;
  system_wrapper_fail(SYSTEM_CALL_NONE);
  int lift_status = unit_test_lift_file_limit();
  size_t failure_count = unit_test_report(LIMIT, unknown_status == 1, "the limit from before can't be found out");
  failure_count += unit_test_report(LIMIT, refused_status == 1 && are_same, "the system refuses the limit, and nothing has changed");
  failure_count += unit_test_report(LIFT, held_status == 1 && kept_error == EFBIG, "the system refuses the lift, and errno stays as it is");
  return failure_count + unit_test_report(LIFT, limit_status == 0 && lift_status == 0, "a later lift works");
}

/** {@inheritdoc} */
int run_system_file_unit_tests(void) {
  size_t failure_count = check_existing_paths();
  failure_count += check_hidden_paths();
  failure_count += check_limit();
  failure_count += check_order_of_calls();
  failure_count += check_refusing_system();
  if (failure_count > 0) {
    printf("%zu checks of the paths and the limit failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
