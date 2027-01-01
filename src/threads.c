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
 * @file threads.c
 * @brief Run a function on several threads that begin together.
 *
 * Each thread waits at a gate, which opens when the last one has started.
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <threads.h>
#include "../include/test_threads.h"
#include "check.h"

/**
 * One thread: what it gets, and what it gives.
 */
struct thread_task {

  /**
   * The thread.
   *
   * @var thrd_t thread.
   */
  thrd_t thread;

  /**
   * true when it could start.
   *
   * @var bool has_started.
   */
  bool has_started;

  /**
   * What it runs.
   *
   * @var unit_test_thread_function function.
   */
  unit_test_thread_function function;

  /**
   * The context for the function.
   *
   * @var void *context.
   */
  void *context;

  /**
   * The gate, which all threads share: false while they have to wait.
   *
   * @var const atomic_bool *is_gate_open.
   */
  const atomic_bool *is_gate_open;

  /**
   * What the function gave. The result of a thread is an int, and a count is larger.
   *
   * @var size_t failure_count.
   */
  size_t failure_count;
};

/**
 * Wait at the gate, and run the function behind it.
 *
 * @param void *context
 *   The struct thread_task of this thread.
 *
 * @return int
 *   Always 0. What the function gives stands in the task.
 */
static int run_task(void *context) {
  struct thread_task *task = context;
  while (!atomic_load(task->is_gate_open)) {
    thrd_yield();
  }
  task->failure_count = task->function(task->context);
  return 0;
}

/**
 * Print the failure of a thread.
 *
 * @param size_t index
 *   The index of its context.
 * @param const char *mistake
 *   What went wrong.
 *
 * @return size_t
 *   Always 1, the result of such a check.
 */
static size_t fail_thread(size_t index, const char *mistake) {
  const struct unit_test_line_start *start = unit_test_internal_start_line();
  printf("[Failed] %s%sunit_test_run_threads(): the thread with the index %zu %s.\n", start->case_name, start->case_end, index, mistake);
  return unit_test_internal_fail();
}

/**
 * Start each thread, and let all of them go on when the last one has started.
 *
 * @param struct thread_task *tasks
 *   What each one gets.
 * @param size_t count
 *   How many there are.
 * @param atomic_bool *is_gate_open
 *   The gate, which is closed.
 *
 * @return size_t
 *   How many threads can't start.
 */
static size_t start_threads(struct thread_task *tasks, size_t count, atomic_bool *is_gate_open) {
  size_t failure_count = 0;
  for (size_t i = 0; i < count; i++) {
    tasks[i].has_started = (thrd_create(&tasks[i].thread, run_task, &tasks[i]) == thrd_success);
    failure_count += tasks[i].has_started ? 0 : fail_thread(i, "can't start");
  }

  // It also opens when a thread couldn't start: the others would wait for ever.
  atomic_store(is_gate_open, true);
  return failure_count;
}

/** {@inheritdoc} */
size_t unit_test_run_threads(unit_test_thread_function function, void *const *contexts, size_t count) {
  if (function == NULL || contexts == NULL) {
    return unit_test_internal_fail_with("unit_test_run_threads(): the function or the list of contexts is NULL");
  }
  if (count == 0 || count > UNIT_TEST_MOST_THREADS) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%sunit_test_run_threads(): it runs 1 to %d threads, not %zu.\n", start->case_name, start->case_end, UNIT_TEST_MOST_THREADS, count);
    return unit_test_internal_fail();
  }
  struct thread_task tasks[UNIT_TEST_MOST_THREADS];
  atomic_bool is_gate_open = false;
  for (size_t i = 0; i < count; i++) {
    tasks[i] = (struct thread_task){.function = function, .context = contexts[i], .is_gate_open = &is_gate_open};
  }
  size_t failure_count = start_threads(tasks, count, &is_gate_open);
  for (size_t i = 0; i < count; i++) {
    if (!tasks[i].has_started) {
      continue;
    }

    // Without its end, nobody knows whether the thread has written its count.
    bool has_ended = (thrd_join(tasks[i].thread, NULL) == thrd_success);
    failure_count += has_ended ? tasks[i].failure_count : fail_thread(i, "can't be waited for");
  }
  return failure_count;
}
