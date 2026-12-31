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
#include <stdbool.h>
#include <stddef.h>
#include <threads.h>
#include <time.h>
#include "../include/test_threads.h"

/**
 * How many milliseconds a wait lasts at most.
 */
#define LONGEST_WAIT 60000

/**
 * How many milliseconds it lasts at most when another one has ended without its number or flag.
 */
#define LONGEST_LATER_WAIT 1000

/**
 * What a wait looks at: a flag, or a number.
 */
struct awaited {

  /**
   * The flag; NULL when it is a number.
   *
   * @var const atomic_bool *flag.
   */
  const atomic_bool *flag;

  /**
   * The number. It isn't read when there is a flag.
   *
   * @var const atomic_size_t *number.
   */
  const atomic_size_t *number;

  /**
   * What the number has to reach.
   *
   * @var size_t expected.
   */
  size_t expected;
};

/**
 * true as soon as a wait has ended without its number or flag.
 */
static atomic_bool has_given_up = false;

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

/**
 * Tell whether another thread has done now what is waited for.
 *
 * @param const struct awaited *awaited
 *   The flag or the number.
 *
 * @return bool
 *   true when it has.
 */
static bool has_come(const struct awaited *awaited) {
  if (awaited->flag != NULL) {
    return atomic_load(awaited->flag);
  }
  return atomic_load(awaited->number) >= awaited->expected;
}

/**
 * Tell whether another thread does in time what is waited for.
 *
 * @param const struct awaited *awaited
 *   The flag or the number.
 *
 * @return bool
 *   true when it does. false when it didn't in time, or the clock can't be read.
 */
static bool has_come_in_time(const struct awaited *awaited) {
  long long start = read_clock();
  while (!has_come(awaited)) {
    long long now = read_clock();
    if (now == -1) {
      return false;
    }

    // A start that couldn't be read is -1. The wait seems to be a long one then, and ends too.
    long long longest_wait = atomic_load(&has_given_up) ? LONGEST_LATER_WAIT : LONGEST_WAIT;
    if (now - start >= longest_wait) {
      atomic_store(&has_given_up, true);
      return false;
    }
    thrd_yield();
  }
  return true;
}

/** {@inheritdoc} */
bool unit_test_has_reached(const atomic_size_t *number, size_t expected) {
  if (number == NULL) {
    return false;
  }
  const struct awaited awaited = {.number = number, .expected = expected};
  return has_come_in_time(&awaited);
}

/** {@inheritdoc} */
bool unit_test_is_set(const atomic_bool *flag) {
  if (flag == NULL) {
    return false;
  }
  const struct awaited awaited = {.flag = flag};
  return has_come_in_time(&awaited);
}
