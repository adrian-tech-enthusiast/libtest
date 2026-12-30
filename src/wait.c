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
 * @file wait.c
 * @brief Let a test wait for another thread, and end also when that never comes.
 */

/**
 * C11 has only the clock that somebody can set, so this file asks for POSIX: clock_gettime().
 */
#define _POSIX_C_SOURCE 200809L

#include <stdatomic.h>
#include <stddef.h>
#include <threads.h>
#include <time.h>
#include "../include/test.h"

/**
 * How many milliseconds a wait lasts at most.
 */
#define LONGEST_WAIT 60000

/**
 * How many milliseconds it lasts at most when another one has ended without its number.
 */
#define LONGEST_LATER_WAIT 1000

/**
 * 1 as soon as a wait has ended without its number.
 */
static atomic_int has_given_up = 0;

/**
 * Read a clock that nobody can set.
 *
 * @return long long
 *   The milliseconds since some moment in the past; -1 when it can't be read.
 */
static long long read_clock(void) {
  struct timespec now = {.tv_sec = 0};
  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
    return -1;
  }
  return ((long long)now.tv_sec * 1000) + (now.tv_nsec / 1000000);
}

/** {@inheritdoc} */
int unit_test_wait_for(const atomic_int *number, int expected) {
  if (number == NULL) {
    return 0;
  }
  long long start = read_clock();
  while (atomic_load(number) < expected) {
    long long now = read_clock();
    if (now == -1) {
      return 0;
    }

    // A start that couldn't be read is -1. The wait seems to be a long one then, and ends too.
    long long longest_wait = (atomic_load(&has_given_up) != 0) ? LONGEST_LATER_WAIT : LONGEST_WAIT;
    if (now - start >= longest_wait) {
      atomic_store(&has_given_up, 1);
      return 0;
    }
    thrd_yield();
  }
  return 1;
}
