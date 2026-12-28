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
 * How many seconds a wait lasts at most.
 */
#define LONGEST_WAIT 60

/**
 * 1 as soon as a wait has ended without its number.
 */
static atomic_int has_given_up = 0;

/**
 * Give the seconds of a clock that nobody can set.
 *
 * @return time_t
 *   The seconds since some moment in the past.
 */
static time_t read_seconds(void) {
  struct timespec now = {.tv_sec = 0};
  (void)clock_gettime(CLOCK_MONOTONIC, &now); // Each Linux has this clock.
  return now.tv_sec;
}

/** {@inheritdoc} */
int unit_test_wait_for(const atomic_int *number, int expected) {
  if (number == NULL) {
    return 0;
  }
  time_t start = read_seconds();
  while (atomic_load(number) < expected) {
    time_t now = read_seconds();
    if (now - start >= LONGEST_WAIT) {
      atomic_store(&has_given_up, 1);
    }
    if (atomic_load(&has_given_up) != 0) {
      return 0;
    }
    thrd_yield();
  }
  return 1;
}
