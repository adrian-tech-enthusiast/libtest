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
 * @file open_files.c
 * @brief Count the open files of the process, all of them or those that another program would
 *   get. group.c asks before and after each group.
 */

/**
 * C11 has no number for an open file and no way to ask the limit of them, so this
 * file asks for POSIX: fcntl() and sysconf().
 */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stddef.h>
#include <unistd.h>
#include "../include/test.h"

/**
 * The largest number of file numbers to ask about, however large the limit of
 * the system is.
 */
#define MAX_DESCRIPTOR_LIMIT 65536

/**
 * How often the files are counted at most, until a count gives the same number as the
 * one before it.
 */
#define MAX_COUNTS 10

/**
 * Find how many file numbers are asked about.
 *
 * @return size_t
 *   The limit of the system, at most MAX_DESCRIPTOR_LIMIT; 0 when it can't be found out.
 */
static size_t find_descriptor_limit(void) {
  long limit = sysconf(_SC_OPEN_MAX);
  if (limit < 0) {
    return 0;
  }
  return (limit > MAX_DESCRIPTOR_LIMIT) ? MAX_DESCRIPTOR_LIMIT : (size_t)limit;
}

/**
 * Ask about each file number once.
 *
 * @param size_t limit
 *   The first number that isn't asked about.
 * @param int unwanted_flag
 *   FD_CLOEXEC to leave out the files that have it, which no other program gets; 0 to count all.
 *
 * @return int
 *   How many files there are.
 */
static int count_once(size_t limit, int unwanted_flag) {
  int count = 0;
  for (size_t i = 0; i < limit; i++) {
    // -1 stands for a number without an open file.
    int flags = fcntl((int)i, F_GETFD);
    if (flags != -1 && (flags & unwanted_flag) == 0) {
      count++;
    }
  }
  return count;
}

/**
 * Count the files until two counts in a row give the same number.
 *
 * @param int unwanted_flag
 *   FD_CLOEXEC to leave out the files that have it; 0 to count all.
 *
 * @return int
 *   How many there are; -1 when the limit can't be found out, or MAX_COUNTS counts never gave
 *   the same number twice in a row.
 */
static int find_steady_count(int unwanted_flag) {
  size_t limit = find_descriptor_limit();
  if (limit == 0) {
    return -1;
  }

  // Another thread can have a file open for a moment. AddressSanitizer has such a thread
  // when it watches a memory limit. So a number holds only when the next count gives it too.
  int count = count_once(limit, unwanted_flag);
  for (int i = 1; i < MAX_COUNTS; i++) {
    int next_count = count_once(limit, unwanted_flag);
    if (next_count == count) {
      return count;
    }
    count = next_count;
  }
  return -1;
}

/** {@inheritdoc} */
int unit_test_count_open_files(void) {
  return find_steady_count(0);
}

/** {@inheritdoc} */
int unit_test_count_inherited_files(void) {
  return find_steady_count(FD_CLOEXEC);
}
