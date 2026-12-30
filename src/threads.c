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
#include <stddef.h>
#include <threads.h>
#include "../include/test.h"

/**
 * What one thread gets.
 */
struct thread_task {

  /**
   * What it runs.
   *
   * @var unit_test_thread_function function.
   */
  unit_test_thread_function function;

  /**
   * The argument for the function.
   *
   * @var void *argument.
   */
  void *argument;

  /**
   * The gate, which all threads share: 0 while they have to wait.
   *
   * @var const atomic_int *is_gate_open.
   */
  const atomic_int *is_gate_open;
};

/**
 * Wait at the gate, and run the function behind it.
 *
 * @param void *context
 *   The struct thread_task of this thread.
 *
 * @return int
 *   What the function gives.
 */
static int run_task(void *context) {
  const struct thread_task *task = context;
  while (atomic_load(task->is_gate_open) == 0) {
    thrd_yield();
  }
  return task->function(task->argument);
}

/**
 * Wait for some threads.
 *
 * @param const thrd_t *threads
 *   The threads.
 * @param size_t count
 *   How many there are.
 *
 * @return size_t
 *   How many of them gave something else than 0, or can't be waited for.
 */
static size_t count_failures(const thrd_t *threads, size_t count) {
  size_t failed_count = 0;
  for (size_t i = 0; i < count; i++) {
    int result = 0;
    int status = thrd_join(threads[i], &result);
    failed_count += (status != thrd_success || result != 0) ? 1 : 0;
  }
  return failed_count;
}

/** {@inheritdoc} */
size_t unit_test_run_threads(unit_test_thread_function function, void *const *arguments, size_t count) {
  if (function == NULL || arguments == NULL) {
    return 1;
  }
  if (count == 0 || count > UNIT_TEST_MOST_THREADS) {
    return 1;
  }
  thrd_t threads[UNIT_TEST_MOST_THREADS];
  struct thread_task tasks[UNIT_TEST_MOST_THREADS];
  atomic_int is_gate_open = 0;
  size_t started_count = 0;
  for (size_t i = 0; i < count; i++) {
    tasks[i] = (struct thread_task){.function = function, .argument = arguments[i], .is_gate_open = &is_gate_open};
    int status = thrd_create(&threads[started_count], run_task, &tasks[i]);
    started_count += (status == thrd_success) ? 1 : 0;
  }

  // It also opens when a thread couldn't start: the others would wait for ever.
  atomic_store(&is_gate_open, 1);
  return (count - started_count) + count_failures(threads, started_count);
}
