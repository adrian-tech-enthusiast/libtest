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
 * @file wait_unit_tests.c
 * @brief The tests of the wait for another thread.
 *
 * The clock is a planned one here: it goes on by a quarter of a second each time that somebody asks
 * for it. So a wait of a minute takes no time, and the test knows how long it was.
 */

#include <stdatomic.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "system_wrapper.h"
#include "wait_unit_tests.h"

/**
 * What the lines of these tests start with.
 */
#define WAIT "unit_test_wait_for()"

/**
 * A time at which no wait lasts any more, in milliseconds. The number comes then, so that a wait
 * without an end fails here and doesn't hang.
 */
#define MUCH_TOO_LATE 1000000

/**
 * Wait until a number is 2, and check the answer and the time. One thread seems to be there
 * already, and the second one comes at a planned time.
 *
 * @param int arrival
 *   When it comes, in milliseconds.
 * @param int expected_answer
 *   What the wait has to give.
 * @param int expected_time
 *   How long it has to last, in milliseconds.
 * @param const char *name
 *   What the case shows.
 *
 * @return int
 *   How many checks failed.
 */
static int check_wait(int arrival, int expected_answer, int expected_time, const char *name) {
  atomic_int number = 1;
  system_wrapper_plan_clock(&number, arrival);
  int answer = unit_test_wait_for(&number, 2);
  int time = system_wrapper_clock_time();
  system_wrapper_plan_clock(NULL, 0);
  int failure_count = unit_test_report(WAIT, answer == expected_answer, name);
  return failure_count + unit_test_value(name, time, expected_time, 0);
}

/**
 * Check a number that is there already.
 *
 * @param const char *name
 *   When this is.
 *
 * @return int
 *   How many checks failed.
 */
static int check_reached_number(const char *name) {
  atomic_int number = 3;
  system_wrapper_plan_clock(&number, MUCH_TOO_LATE);
  int is_equal_enough = unit_test_wait_for(&number, 3);
  int is_more_enough = unit_test_wait_for(&number, 2);
  system_wrapper_plan_clock(NULL, 0);
  return unit_test_report(WAIT, is_equal_enough != 0 && is_more_enough != 0, name);
}

/**
 * Wait for a second thread that never comes.
 *
 * @param void *argument
 *   The number, an atomic_int.
 *
 * @return int
 *   0 when the wait ended without it; otherwise 1.
 */
static int wait_in_vain(void *argument) {
  const atomic_int *number = argument;
  return unit_test_wait_for(number, 2);
}

/**
 * Check that a wait on another thread is a short one too, after one has ended without its number.
 *
 * @return int
 *   How many checks failed.
 */
static int check_other_thread(void) {
  atomic_int number = 1;
  void *arguments[1] = {&number};
  system_wrapper_plan_clock(&number, MUCH_TOO_LATE);
  size_t failed_count = unit_test_run_threads(wait_in_vain, arguments, 1);
  int time = system_wrapper_clock_time();
  system_wrapper_plan_clock(NULL, 0);
  return unit_test_report(WAIT, failed_count == 0 && time == 1000, "the next wait on another thread lasts a second");
}

/**
 * Check a wait whose clock fails.
 *
 * @return int
 *   How many checks failed.
 */
static int check_failing_clock(void) {
  system_wrapper_fail(SYSTEM_CALL_CLOCK_GETTIME);
  int failure_count = check_wait(MUCH_TOO_LATE, 0, 250, "a clock that fails ends the wait");
  system_wrapper_fail(SYSTEM_CALL_NONE);
  return failure_count;
}

/** {@inheritdoc} */
int run_wait_unit_tests(void) {
  int failure_count = check_reached_number("a number that is there already");
  int missing_answer = unit_test_wait_for(NULL, 0);
  failure_count += unit_test_report(WAIT, missing_answer == 0, "no number");
  failure_count += check_wait(250, 1, 250, "the number comes at once");
  failure_count += check_failing_clock();
  failure_count += check_wait(59750, 1, 59750, "the number comes in the last second");

  // From here on a wait lasts a second at most.
  failure_count += check_wait(MUCH_TOO_LATE, 0, 60000, "the number never comes");
  failure_count += check_wait(MUCH_TOO_LATE, 0, 1000, "the next wait lasts a second");
  failure_count += check_wait(750, 1, 750, "the number comes within that second");
  failure_count += check_other_thread();
  failure_count += check_reached_number("a number that is there already, after a wait that failed");
  if (failure_count > 0) {
    printf("%d checks of the wait failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
