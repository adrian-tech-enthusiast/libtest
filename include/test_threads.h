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
 * @file test_threads.h
 * @brief Run a function on several threads at the same time, and wait for another thread.
 *
 * It needs the threads and the atomics of C11, which a compiler may leave out, and a clock of
 * POSIX.
 */

#ifndef TEST_THREADS_H
#define TEST_THREADS_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>

/**
 * The most threads that unit_test_run_threads() starts.
 */
#define UNIT_TEST_MOST_THREADS 64

/**
 * What one thread of unit_test_run_threads() runs.
 *
 * @param void *context
 *   Its own context.
 *
 * @return size_t
 *   The number of its failures.
 */
typedef size_t (*unit_test_thread_function)(void *context);

/**
 * Run a function on several threads at the same time, and wait for all of them.
 *
 * No thread begins before the last one has started. Otherwise the first one would often be through
 * before the second one starts, and the test would never see two at once. A thread that can't start
 * prints a line, and the others run.
 *
 * A thread may make checks of its own, and gives their failures back. Each line stays whole, and
 * each failure is counted for the group.
 *
 * @param unit_test_thread_function function
 *   The function.
 * @param void *const *contexts
 *   A context for each thread. One of them may be NULL.
 * @param size_t count
 *   How many threads there are, from 1 to UNIT_TEST_MOST_THREADS.
 *
 * @return size_t
 *   The failures of all threads together, and one for each that couldn't start. 1 when the count is
 *   wrong, or a pointer is NULL; no thread runs then, and a line says so.
 */
size_t unit_test_run_threads(unit_test_thread_function function, void *const *contexts, size_t count);

/**
 * Tell whether a number that other threads count up becomes large enough, and wait for it, for
 * about a minute at most.
 *
 * With a mistake in the tested code, the other threads may never come. A loop of the test's own
 * would hang then, and nobody would see which check it was. This wait ends, and the test reports
 * the false as a failed check. After that every other wait in the program lasts about a second at
 * most, so such a mistake costs little more than a minute in all.
 *
 * The thread sleeps for a millisecond each time before it looks again. So it takes no time from the
 * others.
 *
 * @param const atomic_size_t *number
 *   The number.
 * @param size_t expected
 *   What it has to reach.
 *
 * @return bool
 *   true when the number is that large or larger. false when it wasn't in time, or the pointer is
 *   NULL.
 */
bool unit_test_has_reached(const atomic_size_t *number, size_t expected);

/**
 * Tell whether another thread sets a flag, and wait for it, as unit_test_has_reached() does.
 *
 * @param const atomic_bool *flag
 *   The flag.
 *
 * @return bool
 *   true when it is set. false when it wasn't in time, or the pointer is NULL.
 */
bool unit_test_is_set(const atomic_bool *flag);

#endif // TEST_THREADS_H
