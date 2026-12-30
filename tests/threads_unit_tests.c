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
 * @file threads_unit_tests.c
 * @brief The tests of the threads that begin together.
 */

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "system_wrapper.h"
#include "threads_unit_tests.h"

/**
 * What the lines of these tests start with.
 */
#define THREADS "unit_test_run_threads()"

/**
 * What the threads of one run share.
 */
struct shared_state {

  /**
   * How many threads the run has.
   *
   * @var int thread_count.
   */
  int thread_count;

  /**
   * How many threads have begun.
   *
   * @var atomic_int begun_count.
   */
  atomic_int begun_count;

  /**
   * How many of them began before all had started.
   *
   * @var atomic_size_t early_count.
   */
  atomic_size_t early_count;
};

/**
 * What one thread gets.
 */
struct thread_part {

  /**
   * What all of them share.
   *
   * @var struct shared_state *state.
   */
  struct shared_state *state;

  /**
   * What the thread gives.
   *
   * @var int result.
   */
  int result;
};

/**
 * Wait inside until all threads are, so that they have to run at the same time.
 *
 * @param void *argument
 *   The struct shared_state.
 *
 * @return int
 *   0 when all were inside at once; 1 when the others didn't come in time.
 */
static int meet_the_others(void *argument) {
  struct shared_state *state = argument;
  size_t started_count = system_wrapper_thread_count();
  atomic_fetch_add(&state->early_count, started_count < (size_t)state->thread_count);
  atomic_fetch_add(&state->begun_count, 1);
  int have_all_begun = unit_test_wait_for(&state->begun_count, state->thread_count);
  return have_all_begun == 0;
}

/**
 * Count that the thread has run, and give what the test wants.
 *
 * @param void *argument
 *   The struct thread_part.
 *
 * @return int
 *   The result of this part.
 */
static int give_result(void *argument) {
  const struct thread_part *part = argument;
  atomic_fetch_add(&part->state->begun_count, 1);
  return part->result;
}

/**
 * Accept only a missing argument.
 *
 * @param void *argument
 *   NULL.
 *
 * @return int
 *   0 when it is; otherwise 1.
 */
static int need_nothing(void *argument) {
  return argument != NULL;
}

/**
 * Check that so many threads are inside the function at once, and that none begins before the
 * last one has started.
 *
 * @param int count
 *   How many threads there are.
 * @param const char *name
 *   What the case shows.
 *
 * @return int
 *   How many checks failed.
 */
static int check_meeting(int count, const char *name) {
  struct shared_state state = {.thread_count = count};
  void *arguments[UNIT_TEST_MOST_THREADS];
  for (int i = 0; i < count; i++) {
    arguments[i] = &state;
  }

  // Without a gate, the pause behind each start is long enough for a thread to begin.
  system_wrapper_slow_threads(1);
  size_t failed_count = unit_test_run_threads(meet_the_others, arguments, (size_t)count);
  system_wrapper_slow_threads(0);
  size_t early_count = atomic_load(&state.early_count);
  return unit_test_report(THREADS, failed_count == 0 && early_count == 0, name);
}

/**
 * Run five threads, some of which fail.
 *
 * @param const int results[5]
 *   What each thread gives.
 * @param int *begun_count
 *   Receives how many have run.
 *
 * @return size_t
 *   How many failed.
 */
static size_t run_five(const int results[5], int *begun_count) {
  struct shared_state state = {.thread_count = 5};
  struct thread_part parts[5];
  void *arguments[5];
  for (size_t i = 0; i < 5; i++) {
    parts[i] = (struct thread_part){.state = &state, .result = results[i]};
    arguments[i] = &parts[i];
  }
  size_t failed_count = unit_test_run_threads(give_result, arguments, 5);
  *begun_count = atomic_load(&state.begun_count);
  return failed_count;
}

/**
 * Check threads that fail, and threads that the system doesn't start or can't wait for.
 *
 * @return int
 *   How many checks failed.
 */
static int check_failing_threads(void) {
  const int good_results[5] = {0, 0, 0, 0, 0};
  const int mixed_results[5] = {0, 0, 1, 0, 0};
  const int bad_results[5] = {1, -1, 2, 256, 1};
  int begun_count = 0;
  size_t failed_count = run_five(good_results, &begun_count);
  int failure_count = unit_test_report(THREADS, failed_count == 0 && begun_count == 5, "no thread fails");
  failed_count = run_five(mixed_results, &begun_count);
  failure_count += unit_test_report(THREADS, failed_count == 1 && begun_count == 5, "one thread fails, and all run");
  failed_count = run_five(bad_results, &begun_count);
  failure_count += unit_test_report(THREADS, failed_count == 5 && begun_count == 5, "all threads fail, whatever they give");
  system_wrapper_fail_nth_thread(3);
  failed_count = run_five(good_results, &begun_count);
  failure_count += unit_test_report(THREADS, failed_count == 1 && begun_count == 4, "one thread can't start, and the others run");
  system_wrapper_fail_nth_thread(3);
  failed_count = run_five(bad_results, &begun_count);
  failure_count += unit_test_report(THREADS, failed_count == 5 && begun_count == 4, "one thread can't start, and the others fail");
  system_wrapper_fail_nth_thread(0);
  system_wrapper_fail(SYSTEM_CALL_THRD_JOIN);
  failed_count = run_five(good_results, &begun_count);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  return failure_count + unit_test_report(THREADS, failed_count == 5, "nobody knows what the threads gave");
}

/**
 * Check wrong calls, and an argument that is NULL.
 *
 * @return int
 *   How many checks failed.
 */
static int check_arguments(void) {
  void *arguments[UNIT_TEST_MOST_THREADS + 1] = {NULL};
  size_t failed_count = unit_test_run_threads(need_nothing, arguments, 2);
  int failure_count = unit_test_report(THREADS, failed_count == 0, "an argument may be NULL");
  size_t started_count = system_wrapper_thread_count();
  failed_count = unit_test_run_threads(NULL, arguments, 2);
  failure_count += unit_test_report(THREADS, failed_count == 1, "no function");
  failed_count = unit_test_run_threads(need_nothing, NULL, 2);
  failure_count += unit_test_report(THREADS, failed_count == 1, "no arguments");
  failed_count = unit_test_run_threads(need_nothing, arguments, 0);
  failure_count += unit_test_report(THREADS, failed_count == 1, "a count of 0");
  failed_count = unit_test_run_threads(need_nothing, arguments, UNIT_TEST_MOST_THREADS + 1);
  failure_count += unit_test_report(THREADS, failed_count == 1, "65 threads");
  size_t next_count = system_wrapper_thread_count();
  return failure_count + unit_test_report(THREADS, next_count == started_count, "a refused call starts no thread");
}

/** {@inheritdoc} */
int run_threads_unit_tests(void) {
  int failure_count = check_meeting(1, "one thread");
  failure_count += check_meeting(8, "8 threads are inside at once, and none begins early");
  failure_count += check_meeting(UNIT_TEST_MOST_THREADS, "64 threads are inside at once, and none begins early");
  failure_count += check_failing_threads();
  failure_count += check_arguments();
  if (failure_count > 0) {
    printf("%d checks of the threads failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
