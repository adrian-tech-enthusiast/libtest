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
 * @file case_unit_tests.c
 * @brief The tests of the name of a case in the lines that only a unit test can make: a file that
 *   is missing, a thread that doesn't start, a language and a standard error with no way back.
 *   The program of the failing checks shows every other line within a case.
 */

#include <locale.h>
#include <stdio.h>
#include <string.h>
#include "../include/test.h"
#include "../include/test_files.h"
#include "../include/test_surroundings.h"
#include "../include/test_threads.h"
#include "case_unit_tests.h"
#include "kept_output.h"
#include "system_wrapper.h"

/**
 * Room for the line of a check.
 */
#define LINE_SIZE 512

/**
 * What each line starts with: the case has this name and the number 7.
 */
#define LINE_START "[Failed] random step 7: "

/**
 * A call that prints the line of a failure.
 *
 * @return size_t
 *   What the call gave back.
 */
typedef size_t (*failing_call_function)(void);

/**
 * A line within a case.
 */
struct case_line {

  /**
   * What the line is about.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The call that prints it.
   *
   * @var failing_call_function call.
   */
  failing_call_function call;

  /**
   * What the line starts with. Only a line that names a file of the system has more behind it.
   *
   * @var const char *start.
   */
  const char *start;
};

/**
 * Write a file into a folder that isn't there.
 *
 * @return size_t
 *   What the call gave back.
 */
static size_t write_into_missing_folder(void) {
  return unit_test_write_text("no-such-folder/text.txt", "a");
}

/**
 * Compare a file that isn't there.
 *
 * @return size_t
 *   What the call gave back.
 */
static size_t read_missing_file(void) {
  return unit_test_file_text("a file", "no-such-file.txt", "");
}

/**
 * Do what a thread does here: nothing.
 *
 * @param void *context
 *   Isn't used.
 *
 * @return size_t
 *   Always 0.
 */
static size_t give_nothing(void *context) {
  (void)context;
  return 0;
}

/**
 * Run no thread at all.
 *
 * @return size_t
 *   What the call gave back.
 */
static size_t run_no_thread(void) {
  void *contexts[1] = {NULL};
  return unit_test_run_threads(give_nothing, contexts, 0);
}

/**
 * Run one thread that the system doesn't start.
 *
 * @return size_t
 *   What the call gave back.
 */
static size_t run_unstarted_thread(void) {
  void *contexts[1] = {NULL};
  system_wrapper_fail_nth_thread(1);
  size_t result = unit_test_run_threads(give_nothing, contexts, 1);
  system_wrapper_fail_nth_thread(0);
  return result;
}

/**
 * Let the next call of setlocale() fail.
 *
 * @param void *context
 *   Isn't used.
 *
 * @return size_t
 *   Always 0.
 */
static size_t lose_way_back(void *context) {
  (void)context;
  system_wrapper_fail(SYSTEM_CALL_SETLOCALE);
  return 0;
}

/**
 * Run checks in a language from which there is no way back.
 *
 * @return size_t
 *   What the call gave back.
 */
static size_t stay_in_language(void) {
  size_t result = unit_test_in_language("es_ES.utf8", "0,5", lose_way_back, NULL);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  (void)setlocale(LC_ALL, "C"); // Every machine has this one.
  return result;
}

/**
 * Let dup2() fail from here on.
 *
 * @param void *context
 *   Isn't used.
 */
static void lose_standard_error(void *context) {
  (void)context;
  system_wrapper_fail(SYSTEM_CALL_DUP2);
}

/**
 * Keep the errors of a call behind which the standard error can't come back.
 *
 * @return size_t
 *   What the call gave back.
 */
static size_t keep_lost_errors(void) {
  size_t result = unit_test_error_text("the errors", "", lose_standard_error, NULL);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  return result;
}

/**
 * The lines, each with the call that prints it.
 */
static const struct case_line case_lines[] = {
  {"a file that can't be written", write_into_missing_folder, LINE_START "a file for the test: \"no-such-folder/text.txt\" can't be written.\n"},
  {"a file that can't be opened", read_missing_file, LINE_START "a file: \"no-such-file.txt\" can't be opened.\n"},
  {"a run of no thread", run_no_thread, LINE_START "unit_test_run_threads(): it runs 1 to 64 threads, not 0.\n"},
  {"a thread that can't start", run_unstarted_thread, LINE_START "unit_test_run_threads(): the thread with the index 0 can't start.\n"},
  {"a language with no way back", stay_in_language, LINE_START "es_ES.utf8: there is no way back to the language \"C\".\n"},
  {"a standard error that can't come back", keep_lost_errors, LINE_START "the errors: the standard error can't come back, and \""},
};

/**
 * Remove the file that a line names between its first two quotes, when it names one. The errors
 * that can't come back leave theirs.
 *
 * @param const char *line
 *   The line.
 */
static void remove_named_file(const char *line) {
  const char *start = strchr(line, '"');
  if (start == NULL) {
    return;
  }
  char path[LINE_SIZE];
  (void)snprintf(path, sizeof(path), "%s", &start[1]); // A part of the line fits.
  char *end = strchr(path, '"');
  if (end != NULL) {
    *end = '\0';

    // Most lines name a file that isn't there.
    (void)remove(path);
  }
}

/**
 * Check that a line starts with the name and the number of the open case.
 *
 * @param const struct case_line *line
 *   The line.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_case_line(const struct case_line *line) {
  struct kept_output output;
  kept_output_start(&output);
  unit_test_begin_numbered_case("random step", 7);
  size_t result = line->call();
  char printed[LINE_SIZE];
  kept_output_end(&output, printed, sizeof(printed));
  remove_named_file(printed);
  unit_test_begin_case(line->name);
  size_t failure_count = unit_test_size("what the call gives back", result, 1);

  // What stands behind the start is the name of a file that the system chose.
  size_t start_length = strlen(line->start);
  if (strlen(printed) > start_length) {
    printed[start_length] = '\0';
  }
  failure_count += unit_test_text("the start of the line", printed, line->start);
  unit_test_end_case();
  return failure_count;
}

/** {@inheritdoc} */
size_t run_case_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(case_lines) / sizeof(case_lines[0]); i++) {
    failure_count += check_case_line(&case_lines[i]);
  }
  return failure_count;
}
