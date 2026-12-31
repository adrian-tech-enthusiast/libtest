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
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "../include/test_threads.h"
#include "system_wrapper.h"
#include "wait_unit_tests.h"

/**
 * What the lines of these tests start with.
 */
#define WAIT "unit_test_has_reached()"
#define FLAG "unit_test_is_set()"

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
 * @param bool expected_answer
 *   What the wait has to give.
 * @param int expected_time
 *   How long it has to last, in milliseconds.
 * @param const char *name
 *   What the case shows.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_wait(int arrival, bool expected_answer, int expected_time, const char *name) {
  atomic_size_t number = 1;
  system_wrapper_plan_clock(&number, arrival);
  bool answer = unit_test_has_reached(&number, 2);
  int time = system_wrapper_clock_time();
  system_wrapper_plan_clock(NULL, 0);
  size_t failure_count = unit_test_report(WAIT, answer == expected_answer, name);
  return failure_count + unit_test_value(name, time, expected_time, 0);
}

/**
 * Check a number that is there already.
 *
 * @param const char *name
 *   When this is.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_reached_number(const char *name) {
  atomic_size_t number = 3;
  system_wrapper_plan_clock(&number, MUCH_TOO_LATE);
  bool is_equal_enough = unit_test_has_reached(&number, 3);
  bool is_more_enough = unit_test_has_reached(&number, 2);
  system_wrapper_plan_clock(NULL, 0);
  return unit_test_report(WAIT, is_equal_enough && is_more_enough, name);
}

/**
 * Wait for a second thread that never comes.
 *
 * @param void *argument
 *   The number, an atomic_size_t.
 *
 * @return size_t
 *   0 when the wait ended without it; otherwise 1.
 */
static size_t wait_in_vain(void *argument) {
  const atomic_size_t *number = argument;
  return unit_test_has_reached(number, 2) ? 1 : 0;
}

/**
 * Check that a wait on another thread is a short one too, after one has ended without its number.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_other_thread(void) {
  atomic_size_t number = 1;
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
 * @return size_t
 *   How many checks failed.
 */
static size_t check_failing_clock(void) {
  system_wrapper_fail(SYSTEM_CALL_CLOCK_GETTIME);
  size_t failure_count = check_wait(MUCH_TOO_LATE, false, 250, "a clock that fails ends the wait");
  system_wrapper_fail(SYSTEM_CALL_NONE);
  return failure_count;
}

/**
 * Wait for a flag that another thread seems to set at a planned time, and check the answer and the
 * time.
 *
 * @param int arrival
 *   When it is set, in milliseconds.
 * @param bool expected_answer
 *   What the wait has to give.
 * @param int expected_time
 *   How long it has to last, in milliseconds.
 * @param const char *name
 *   What the case shows.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_flag(int arrival, bool expected_answer, int expected_time, const char *name) {
  atomic_bool flag = false;
  system_wrapper_plan_flag(&flag, arrival);
  bool answer = unit_test_is_set(&flag);
  int time = system_wrapper_clock_time();
  system_wrapper_plan_flag(NULL, 0);
  size_t failure_count = unit_test_report(FLAG, answer == expected_answer, name);
  return failure_count + unit_test_value(name, time, expected_time, 0);
}

/**
 * Check a flag that is set already, one that another thread sets, and a missing one.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_flags(void) {
  const atomic_bool flag = true;
  bool is_there = unit_test_is_set(&flag);
  size_t failure_count = unit_test_report(FLAG, is_there, "a flag that is set already");
  bool missing_answer = unit_test_is_set(NULL);
  failure_count += unit_test_report(FLAG, !missing_answer, "no flag");
  failure_count += check_flag(59750, true, 59750, "a flag that another thread sets in the last second");
  system_wrapper_fail(SYSTEM_CALL_CLOCK_GETTIME);
  failure_count += check_flag(MUCH_TOO_LATE, false, 250, "a flag, and a clock that fails");
  system_wrapper_fail(SYSTEM_CALL_NONE);
  return failure_count;
}

/** {@inheritdoc} */
int run_wait_unit_tests(void) {
  size_t failure_count = check_reached_number("a number that is there already");
  bool missing_answer = unit_test_has_reached(NULL, 0);
  failure_count += unit_test_report(WAIT, !missing_answer, "no number");
  failure_count += check_flags();
  failure_count += check_wait(250, true, 250, "the number comes at once");
  failure_count += check_failing_clock();
  failure_count += check_wait(59750, true, 59750, "the number comes in the last second");

  // From here on a wait lasts a second at most.
  failure_count += check_wait(MUCH_TOO_LATE, false, 60000, "the number never comes");
  failure_count += check_wait(MUCH_TOO_LATE, false, 1000, "the next wait lasts a second");
  failure_count += check_flag(MUCH_TOO_LATE, false, 1000, "a flag that is never set");
  failure_count += check_wait(750, true, 750, "the number comes within that second");
  failure_count += check_other_thread();
  failure_count += check_reached_number("a number that is there already, after a wait that failed");
  if (failure_count > 0) {
    printf("%zu checks of the wait failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
