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

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <threads.h>
#include <time.h>
#include "../include/test_threads.h"

/**
 * How many nanoseconds a thread sleeps before it looks again: a millisecond. Without a sleep, its
 * loop would take a whole core from the threads that it waits for.
 */
#define PAUSE 1000000

/**
 * How many times it sleeps at most: for 60 seconds. So no clock has to be read.
 */
#define MOST_PAUSES 60000

/**
 * How many times it sleeps at most when another wait has ended without its number or flag.
 */
#define MOST_LATER_PAUSES 1000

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
 *   true when it does; false when it didn't in time.
 */
static bool has_come_in_time(const struct awaited *awaited) {
  const struct timespec pause = {.tv_nsec = PAUSE};
  int pause_count = 0;
  while (!has_come(awaited)) {
    int most_pauses = atomic_load(&has_given_up) ? MOST_LATER_PAUSES : MOST_PAUSES;
    if (pause_count >= most_pauses) {
      atomic_store(&has_given_up, true);
      return false;
    }
    (void)thrd_sleep(&pause, NULL); // A signal may end it early. It counts too, so each wait ends.
    pause_count++;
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
