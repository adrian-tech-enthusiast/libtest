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
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "../include/test_threads.h"
#include "kept_output.h"
#include "system_wrapper.h"
#include "threads_unit_tests.h"

/**
 * What the lines of these tests start with.
 */
#define THREADS "unit_test_run_threads()"

/**
 * The room for the lines of a run.
 */
#define LINES_SIZE 1024

/**
 * What the threads of one run share.
 */
struct shared_state {

  /**
   * How many threads the run has.
   *
   * @var size_t thread_count.
   */
  size_t thread_count;

  /**
   * How many threads have begun.
   *
   * @var atomic_size_t begun_count.
   */
  atomic_size_t begun_count;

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
   * @var size_t failure_count.
   */
  size_t failure_count;
};

/**
 * Wait inside until all threads are, so that they have to run at the same time.
 *
 * @param void *argument
 *   The struct shared_state.
 *
 * @return size_t
 *   0 when all were inside at once; 1 when the others didn't come in time.
 */
static size_t meet_the_others(void *argument) {
  struct shared_state *state = argument;
  size_t started_count = system_wrapper_thread_count();
  atomic_fetch_add(&state->early_count, (started_count < state->thread_count) ? 1 : 0);
  atomic_fetch_add(&state->begun_count, 1);
  bool have_all_begun = unit_test_has_reached(&state->begun_count, state->thread_count);
  return have_all_begun ? 0 : 1;
}

/**
 * Count that the thread has run, and give what the test wants.
 *
 * @param void *argument
 *   The struct thread_part.
 *
 * @return size_t
 *   The result of this part.
 */
static size_t give_result(void *argument) {
  const struct thread_part *part = argument;
  atomic_fetch_add(&part->state->begun_count, 1);
  return part->failure_count;
}

/**
 * Accept only a missing argument.
 *
 * @param void *argument
 *   NULL.
 *
 * @return size_t
 *   0 when it is; otherwise 1.
 */
static size_t need_nothing(void *argument) {
  return (argument != NULL) ? 1 : 0;
}

/**
 * Check that so many threads are inside the function at once, and that none begins before the
 * last one has started.
 *
 * @param size_t count
 *   How many threads there are.
 * @param const char *name
 *   What the case shows.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_meeting(size_t count, const char *name) {
  struct shared_state state = {.thread_count = count};
  void *arguments[UNIT_TEST_MOST_THREADS];
  for (size_t i = 0; i < count; i++) {
    arguments[i] = &state;
  }

  // Without a gate, the pause behind each start is long enough for a thread to begin.
  system_wrapper_slow_threads(true);
  size_t failed_count = unit_test_run_threads(meet_the_others, arguments, count);
  system_wrapper_slow_threads(false);
  size_t early_count = atomic_load(&state.early_count);
  return unit_test_report(THREADS, failed_count == 0 && early_count == 0, name);
}

/**
 * What one run of five threads has to give.
 */
struct five_threads {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * How many failures each thread gives.
   *
   * @var size_t failure_counts[5].
   */
  size_t failure_counts[5];

  /**
   * The thread that can't start, counted from 1; 0 for none.
   *
   * @var size_t unstarted.
   */
  size_t unstarted;

  /**
   * THRD_JOIN when no thread can be waited for.
   *
   * @var enum system_call call.
   */
  enum system_call call;

  /**
   * How many failures the run has to give.
   *
   * @var size_t expected.
   */
  size_t expected;

  /**
   * What it has to print.
   *
   * @var const char *lines.
   */
  const char *lines;
};

/**
 * The line of a thread that can't be waited for, from its index on.
 */
#define NO_WAIT " can't be waited for.\n"

/**
 * What a line of a thread begins with.
 */
#define THREAD_LINE "[Failed] unit_test_run_threads(): the thread with the index "

/**
 * The runs of five threads.
 */
static const struct five_threads five_threads[] = {
  {"no thread fails", {0, 0, 0, 0, 0}, 0, SYSTEM_CALL_NONE, 0, ""},
  {"one thread fails, and all run", {0, 0, 1, 0, 0}, 0, SYSTEM_CALL_NONE, 1, ""},
  {"the failures of all threads are added up", {1, 3, 2, 256, 1}, 0, SYSTEM_CALL_NONE, 263, ""},
  {"one thread can't start, and the others run", {0, 0, 0, 0, 0}, 3, SYSTEM_CALL_NONE, 1, THREAD_LINE "2 can't start.\n"},
  {"one thread can't start, and the others fail", {1, 1, 1, 1, 1}, 3, SYSTEM_CALL_NONE, 5, THREAD_LINE "2 can't start.\n"},
  {"nobody knows what the threads gave", {0, 0, 0, 0, 0}, 0, SYSTEM_CALL_THRD_JOIN, 5, THREAD_LINE "0" NO_WAIT THREAD_LINE "1" NO_WAIT THREAD_LINE "2" NO_WAIT THREAD_LINE "3" NO_WAIT THREAD_LINE "4" NO_WAIT},
};

/**
 * Run five threads, some of which fail, or that the system doesn't start or can't wait for.
 *
 * @param const struct five_threads *run
 *   The run.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_five_threads(const struct five_threads *run) {
  struct shared_state state = {.thread_count = 5};
  struct thread_part parts[5];
  void *arguments[5];
  for (size_t i = 0; i < 5; i++) {
    parts[i] = (struct thread_part){.state = &state, .failure_count = run->failure_counts[i]};
    arguments[i] = &parts[i];
  }
  struct kept_output output;
  kept_output_start(&output);
  system_wrapper_fail_nth_thread(run->unstarted);
  system_wrapper_fail(run->call);
  size_t failed_count = unit_test_run_threads(give_result, arguments, 5);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  system_wrapper_fail_nth_thread(0);
  char lines[LINES_SIZE];
  kept_output_end(&output, lines, sizeof(lines));
  size_t begun_count = atomic_load(&state.begun_count);
  size_t expected_begun = (run->unstarted == 0) ? 5 : 4;
  size_t failure_count = unit_test_report(THREADS, failed_count == run->expected && begun_count == expected_begun, run->name);
  return failure_count + unit_test_text(run->name, lines, run->lines);
}

/**
 * A call that runs no thread.
 */
struct refused_threads {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function, or NULL.
   *
   * @var unit_test_thread_function function.
   */
  unit_test_thread_function function;

  /**
   * true when there is a list of contexts.
   *
   * @var bool has_contexts.
   */
  bool has_contexts;

  /**
   * How many threads there are.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The line that has to be printed.
   *
   * @var const char *line.
   */
  const char *line;
};

/**
 * The calls that run no thread.
 */
static const struct refused_threads refused_threads[] = {
  {"no function", NULL, true, 2, "[Failed] unit_test_run_threads(): the function or the list of contexts is NULL.\n"},
  {"no contexts", need_nothing, false, 2, "[Failed] unit_test_run_threads(): the function or the list of contexts is NULL.\n"},
  {"a count of 0", need_nothing, true, 0, "[Failed] unit_test_run_threads(): it runs 1 to 64 threads, not 0.\n"},
  {"65 threads", need_nothing, true, UNIT_TEST_MOST_THREADS + 1, "[Failed] unit_test_run_threads(): it runs 1 to 64 threads, not 65.\n"},
};

/**
 * Check a call that runs no thread.
 *
 * @param const struct refused_threads *refused
 *   The call.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refused_threads(const struct refused_threads *refused) {
  void *contexts[UNIT_TEST_MOST_THREADS + 1] = {NULL};
  size_t started_count = system_wrapper_thread_count();
  struct kept_output output;
  kept_output_start(&output);
  size_t failed_count = unit_test_run_threads(refused->function, refused->has_contexts ? contexts : NULL, refused->count);
  char line[LINES_SIZE];
  kept_output_end(&output, line, sizeof(line));
  size_t next_count = system_wrapper_thread_count();
  size_t failure_count = unit_test_report(THREADS, failed_count == 1 && next_count == started_count, refused->name);
  return failure_count + unit_test_text(refused->name, line, refused->line);
}

/** {@inheritdoc} */
int run_threads_unit_tests(void) {
  size_t failure_count = check_meeting(1, "one thread");
  failure_count += check_meeting(8, "8 threads are inside at once, and none begins early");
  failure_count += check_meeting(UNIT_TEST_MOST_THREADS, "64 threads are inside at once, and none begins early");
  for (size_t i = 0; i < sizeof(five_threads) / sizeof(five_threads[0]); i++) {
    failure_count += check_five_threads(&five_threads[i]);
  }
  for (size_t i = 0; i < sizeof(refused_threads) / sizeof(refused_threads[0]); i++) {
    failure_count += check_refused_threads(&refused_threads[i]);
  }
  void *no_contexts[2] = {NULL, NULL};
  size_t failed_count = unit_test_run_threads(need_nothing, no_contexts, 2);
  failure_count += unit_test_report(THREADS, failed_count == 0, "a context may be NULL");
  if (failure_count > 0) {
    printf("%zu checks of the threads failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
