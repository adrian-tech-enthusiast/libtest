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
#include <sys/resource.h>
#include <sys/stat.h>
#include "../include/test_files.h"
#include "../include/test_surroundings.h"

/**
 * The limit before unit_test_limit_file_size().
 */
static struct rlimit earlier_limit;

/**
 * What the program did before it at the signal for a file that grows too large.
 */
static struct sigaction earlier_action;

/**
 * true while a limit is set; otherwise false.
 */
static bool is_limit_set = false;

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

/** {@inheritdoc} */
int unit_test_limit_file_size(size_t size) {
  if (is_limit_set || getrlimit(RLIMIT_FSIZE, &earlier_limit) != 0) {
    return 1;
  }
  const struct rlimit limit = {.rlim_cur = (rlim_t)size, .rlim_max = earlier_limit.rlim_max};
  if (setrlimit(RLIMIT_FSIZE, &limit) != 0) {
    return 1;
  }

  // Otherwise the first byte too many ends the program.
  const struct sigaction ignored = {.sa_handler = SIG_IGN};

  // It fails only for a signal that no program may ignore.
  (void)sigaction(SIGXFSZ, &ignored, &earlier_action);
  is_limit_set = true;
  return 0;
}

/** {@inheritdoc} */
int unit_test_lift_file_limit(void) {
  int error = errno;
  int status = 1;
  if (is_limit_set && setrlimit(RLIMIT_FSIZE, &earlier_limit) == 0) {
    (void)sigaction(SIGXFSZ, &earlier_action, NULL); // As above.
    is_limit_set = false;
    status = 0;
  }
  errno = error;
  return status;
}
