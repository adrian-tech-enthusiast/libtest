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
 * @file output_unit_tests.c
 * @brief The tests of a program that crashes: the lines before the crash are there.
 */

/**
 * C11 can't start a second process, so this file asks for POSIX.
 */
#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../include/test.h"
#include "../include/test_arrays.h"
#include "../include/test_damaged_texts.h"
#include "output_unit_tests.h"

/**
 * The room for the lines of a call.
 */
#define TEXT_SIZE 1024

/**
 * A function that calls the library, which prints its lines.
 *
 * @return size_t
 *   What the library gives; not used.
 */
typedef size_t (*printing_function)(void);

/**
 * A call that prints, and its last lines.
 */
struct output_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function that makes the call.
   *
   * @var printing_function call.
   */
  printing_function call;

  /**
   * The last lines, which have to be there after a crash.
   *
   * @var const char *last_lines.
   */
  const char *last_lines;
};

/**
 * End the process at once, as a crash does: no buffer is written.
 */
static void crash(void) {
  pid_t itself = getpid();
  kill(itself, SIGKILL);
}

/**
 * Report a check that passed.
 *
 * @return size_t
 *   What the call gave, as for each function of the table.
 */
static size_t report_success(void) {
  return unit_test_report("mean()", "three prices", true);
}

/**
 * Report a check that failed.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t report_failure(void) {
  return unit_test_report("mean()", "three prices", false);
}

/**
 * Compare a number with itself.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t pass_value(void) {
  return unit_test_value("a number", 1, 1);
}

/**
 * Compare a number with another one.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t fail_value(void) {
  return unit_test_value("a number", 1, 2);
}

/**
 * Compare two texts that differ.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t fail_text(void) {
  return unit_test_text("a text", "a", "b");
}

/**
 * Run a group that passes.
 *
 * @return size_t
 *   0.
 */
static size_t run_good_group(void) {
  return 0;
}

/**
 * Run a group that crashes.
 *
 * @return size_t
 *   0, but it doesn't come to that.
 */
static size_t run_crashing_group(void) {
  crash();
  return 0;
}

/**
 * Run a group that passes, and then one that crashes.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t run_groups(void) {
  const struct unit_test_group groups[] = {
    {"the first group", run_good_group, NULL},
    {"the second group", run_crashing_group, NULL},
  };
  int status = unit_test_run_groups(groups, 2);
  return (status == EXIT_SUCCESS) ? 0 : 1;
}

/**
 * Begin a run within a case, with a group that crashes.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t run_group_within_case(void) {
  const struct unit_test_group group = {"the only group", run_crashing_group, NULL};
  unit_test_begin_case("a row");
  int status = unit_test_run_groups(&group, 1);
  return (status == EXIT_SUCCESS) ? 0 : 1;
}

/**
 * Run no group at all.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t run_no_group(void) {
  int status = unit_test_run_groups(NULL, 0);
  return (status == EXIT_SUCCESS) ? 0 : 1;
}

/**
 * Read a copy: do wrong with the first two, and crash at the third.
 *
 * @param const char *text
 *   The copy; not used.
 * @param size_t length
 *   How long it is: the first copies are 0, 1 and 2 bytes long.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always false.
 */
static bool crash_at_third_copy(const char *text, size_t length, void *context) {
  (void)text;
  (void)context;
  if (length == 2) {
    crash();
  }
  return false;
}

/**
 * Give the damaged copies of a text to a reader that crashes.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t read_damaged_texts(void) {
  return unit_test_damaged_texts("a table", "abc", 3, crash_at_third_copy, NULL);
}

/**
 * Read a copy, and do wrong with it.
 *
 * @param const char *text
 *   The copy; not used.
 * @param size_t length
 *   Its length; not used.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always false.
 */
static bool refuse_every_copy(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  (void)context;
  return false;
}

/**
 * Give the damaged copies of a text to a reader that does wrong with more of them than
 * there are lines for.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t count_damaged_texts(void) {
  return unit_test_damaged_texts("a table", "a", 1, refuse_every_copy, NULL);
}

/**
 * Take each call until the two arrays that are only read are done, and crash then.
 *
 * @param void *const *arrays
 *   The places of the arrays; not used.
 * @param void *context
 *   How often it was called, a size_t.
 *
 * @return bool
 *   Always true.
 */
static bool crash_at_second_pair(void *const *arrays, void *context) {
  (void)arrays;
  size_t *call_count = context;

  // One call with all arrays apart, and seven for the first two arrays.
  if (*call_count == 8) {
    crash();
  }
  (*call_count)++;
  return true;
}

/**
 * Let the arrays of a function that crashes share memory.
 *
 * @return size_t
 *   What the call gave.
 */
static size_t share_memory(void) {
  static const struct unit_test_shared_array arrays[] = {
    {.name = "the input", .count = 2},
    {.name = "the gain", .count = 2},
    {.name = "the output", .count = 2, .is_written = true},
  };
  size_t call_count = 0;
  const struct unit_test_shared_call call = {.name = "scale()", .run = crash_at_second_pair, .context = &call_count, .arrays = arrays, .array_count = 3};
  return unit_test_shared_memory(&call);
}

/**
 * The calls: one for each way in which a line can end.
 */
static const struct output_case output_cases[] = {
  {"a check of the test's own that passed", report_success, "[Passed] mean(): three prices.\n"},
  {"a check of the test's own that failed", report_failure, "[Failed] mean(): three prices.\n"},
  {"a comparison that passed", pass_value, "[Passed] a number.\n"},
  {"a comparison that failed", fail_value, "[Failed] a number: it is 1, and 2 is expected.\n"},
  {"two texts that differ", fail_text, "[Failed] a text: at index 0, it is \"a\", and \"b\" is expected.\n"},
  {"a group before the one that crashes", run_groups, "[Passed] the first group: every check passed.\n"},
  {"a run within a case, before the group that crashes", run_group_within_case, "[Failed] a row: unit_test_run_groups(): it began within a case.\n"},
  {"no group", run_no_group, "[Failed] unit_test_run_groups(): there is no group to run.\n"},
  {"two copies before the one that crashes", read_damaged_texts, "[Failed] a table: cut to a length of 0.\n[Failed] a table: cut to a length of 1.\n"},
  {"the number of the failures in all", count_damaged_texts, "[Failed] a table: byte 0 left out.\n[Failed] a table: 12 failures in all.\n"},
  {"two arrays before those with which the function crashes", share_memory, "[Passed] scale(): the input and the gain.\n"},
};

/**
 * Make a call in a process of its own, whose output goes through a pipe, and which
 * crashes behind the call.
 *
 * @param printing_function call
 *   The function that makes the call.
 * @param int writing_end
 *   The end of the pipe for the output.
 *
 * @return pid_t
 *   The process; -1 when it can't be started.
 */
static pid_t start_crashing_process(printing_function call, int writing_end) {
  pid_t process = fork();
  if (process == 0) {
    dup2(writing_end, STDOUT_FILENO);

    // On a terminal, each line would be written at its end without any help.
    setvbuf(stdout, NULL, _IOFBF, BUFSIZ);

    // The test compares only the lines that the call prints.
    (void)call();
    crash();
  }
  return process;
}

/**
 * Read a pipe to its end, and close it.
 *
 * @param int reading_end
 *   The end of the pipe to read from.
 * @param char *text
 *   Receives what comes through it: TEXT_SIZE bytes, with a zero byte behind it.
 */
static void read_pipe(int reading_end, char *text) {
  text[0] = '\0';
  FILE *stream = fdopen(reading_end, "rb");
  if (stream == NULL) {
    close(reading_end);
    return;
  }
  size_t length = fread(text, 1, TEXT_SIZE - 1, stream);
  text[length] = '\0';
  fclose(stream);
}

/**
 * Check that every line of a call comes through a pipe before the program crashes.
 *
 * @param const struct output_case *line
 *   The call, and its last lines.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_output(const struct output_case *line) {
  int ends[2];
  if (pipe(ends) != 0) {
    return unit_test_report("a crash", "there is a pipe for the output", false);
  }
  pid_t process = start_crashing_process(line->call, ends[1]);
  close(ends[1]);
  char text[TEXT_SIZE];
  read_pipe(ends[0], text);
  int status = 0;
  pid_t ended_process = waitpid(process, &status, 0);
  bool has_crashed = ended_process == process && WIFSIGNALED(status);
  size_t failure_count = unit_test_report("a crash", line->name, has_crashed);
  size_t length = strlen(text);
  size_t last_length = strlen(line->last_lines);
  size_t start = (length > last_length) ? length - last_length : 0;
  return failure_count + unit_test_text(line->name, &text[start], line->last_lines);
}

/** {@inheritdoc} */
size_t run_output_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(output_cases) / sizeof(output_cases[0]); i++) {
    failure_count += check_output(&output_cases[i]);
  }
  return failure_count;
}
