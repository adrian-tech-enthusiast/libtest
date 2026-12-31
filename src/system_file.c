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
 * @file system_file.c
 * @brief What only the system knows about files: whether something has a path, and how large a
 *   file may grow.
 */

/**
 * C11 can only open a file, so this file asks for POSIX: lstat(), setrlimit() and sigaction().
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include "../include/test_files.h"
#include "../include/test_surroundings.h"
#include "check.h"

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
 * true while a call has a limit; otherwise false.
 */
static bool is_limit_set = false;

/**
 * true when the call has tried to set a limit itself.
 */
static bool is_second_limit = false;

/** {@inheritdoc} */
int unit_test_file_exists(const char *path) {
  if (path == NULL) {
    return -1;
  }
  struct stat information;
  if (lstat(path, &information) == 0) {
    return 1;
  }

  // Nothing has the name, or what stands before a slash is no folder.
  return (errno == ENOENT || errno == ENOTDIR) ? 0 : -1;
}

/**
 * Let no file grow above a size.
 *
 * @param size_t size
 *   How many bytes a file may have.
 * @param struct file_rule *earlier_rule
 *   Receives the rule of before.
 *
 * @return size_t
 *   0 on success; 1 when the system refuses it, and nothing has changed.
 */
static size_t set_limit(size_t size, struct file_rule *earlier_rule) {
  if (getrlimit(RLIMIT_FSIZE, &earlier_rule->limit) != 0) {
    return 1;
  }
  const struct rlimit limit = {.rlim_cur = (rlim_t)size, .rlim_max = earlier_rule->limit.rlim_max};
  if (setrlimit(RLIMIT_FSIZE, &limit) != 0) {
    return 1;
  }

  // Otherwise the first byte too many ends the program.
  const struct sigaction ignored = {.sa_handler = SIG_IGN};

  // It fails only for a signal that no program may ignore.
  (void)sigaction(SIGXFSZ, &ignored, &earlier_rule->action);
  return 0;
}

/**
 * Bring the rule of before back.
 *
 * @param const struct file_rule *earlier_rule
 *   The rule.
 *
 * @return size_t
 *   0 on success. 1 when the system refuses it, or the call has tried to set a limit itself.
 */
static size_t lift_limit(const struct file_rule *earlier_rule) {
  if (setrlimit(RLIMIT_FSIZE, &earlier_rule->limit) != 0) {
    printf("[Failed] unit_test_with_file_limit(): the limit can't be taken back.\n");
    return unit_test_internal_fail();
  }
  (void)sigaction(SIGXFSZ, &earlier_rule->action, NULL); // As above.
  if (is_second_limit) {
    printf("[Failed] unit_test_with_file_limit(): the call sets a limit itself.\n");
    return unit_test_internal_fail();
  }
  return 0;
}

/** {@inheritdoc} */
size_t unit_test_with_file_limit(size_t size, unit_test_call_function call, void *context) {
  if (call == NULL) {
    printf("[Failed] unit_test_with_file_limit(): the call is missing.\n");
    return unit_test_internal_fail();
  }
  if (is_limit_set) {
    is_second_limit = true;
    printf("[Failed] unit_test_with_file_limit(): another call has a limit already.\n");
    return unit_test_internal_fail();
  }
  struct file_rule earlier_rule;
  if (set_limit(size, &earlier_rule) != 0) {
    printf("[Failed] unit_test_with_file_limit(): the limit can't be set.\n");
    return unit_test_internal_fail();
  }
  is_limit_set = true;
  is_second_limit = false;
  call(context);
  int error = errno;
  is_limit_set = false;
  size_t failure_count = lift_limit(&earlier_rule);
  errno = error;
  return failure_count;
}
