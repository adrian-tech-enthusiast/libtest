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
 * @file lines_unit_tests.c
 * @brief The tests of the lines of checks that fail on several threads at once: each line is whole,
 *   because it is printed with one call.
 */

/**
 * C11 can't start a second process, so this file asks for POSIX.
 */
#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../include/test.h"
#include "../include/test_arrays.h"
#include "../include/test_files.h"
#include "../include/test_threads.h"
#include "close_stream.h"
#include "../src/check.h"
#include "kept_output.h"
#include "lines_unit_tests.h"

/**
 * How many threads print at once.
 */
#define THREAD_COUNT 8

/**
 * How many times each thread makes each check. With 100 times, the threads of a busy machine run
 * one after the other, and no two lines can mix.
 */
#define ROUND_COUNT 1000

/**
 * The checks that a thread makes: those whose line has several parts.
 */
#define CHECK_COUNT 3

/**
 * How many lines all threads print.
 */
#define LINE_COUNT (THREAD_COUNT * ROUND_COUNT * CHECK_COUNT)

/**
 * The room for all lines: none of them has 128 characters.
 */
#define OUTPUT_SIZE ((size_t)LINE_COUNT * 128)

/**
 * The room for one line of a process.
 */
#define MESSAGE_SIZE 512

/**
 * The line of each check.
 */
static const char *const expected_lines[CHECK_COUNT] = {
  "[Failed] the text: at index 3, it is \"one\", and \"one<0a>\" is expected.\n",
  "[Failed] the bits: at index 1, 2 has the bits 4000000000000000, and 3 has 4008000000000000.\n",
  "[Failed] the streams: at index 1, the first stream has \"b\", and the second has \"<0a>\".\n",
};

/**
 * Make checks that fail, again and again.
 *
 * @param void *argument
 *   Not used: each thread prints the same lines.
 *
 * @return size_t
 *   0 when every check failed; otherwise 1.
 */
static size_t fail_checks(void *argument) {
  (void)argument; // The library gives one to every thread.
  const double first_numbers[2] = {1, 2};
  const double second_numbers[2] = {1, 3};
  FILE *first = unit_test_open_text("ab");
  FILE *second = unit_test_open_text("a\n");
  size_t failure_count = 0;
  for (int i = 0; i < ROUND_COUNT; i++) {
    failure_count += unit_test_text("the text", "one", "one\n");
    failure_count += unit_test_identical("the bits", first_numbers, second_numbers, 2);
    failure_count += unit_test_streams("the streams", first, second);
  }
  close_stream(first);
  close_stream(second);
  return (failure_count == ROUND_COUNT * CHECK_COUNT) ? 0 : 1;
}

/**
 * Tell whether a text begins with one of the expected lines.
 *
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool has_line_first(const char *text) {
  for (size_t i = 0; i < CHECK_COUNT; i++) {
    size_t length = strlen(expected_lines[i]);
    if (strncmp(text, expected_lines[i], length) == 0) {
      return true;
    }
  }
  return false;
}

/**
 * Count the lines of a text that are one of the expected ones.
 *
 * @param const char *text
 *   The text.
 *
 * @return size_t
 *   How many there are.
 */
static size_t count_whole_lines(const char *text) {
  size_t count = 0;
  const char *line = text;
  while (line != NULL && line[0] != '\0') {
    count += has_line_first(line) ? 1 : 0;
    line = strchr(line, '\n');
    if (line != NULL) {
      line++;
    }
  }
  return count;
}

/**
 * Check the lines that eight threads print at once.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_threads(void) {
  char *text = malloc(OUTPUT_SIZE);
  if (text == NULL) {
    return unit_test_report("the lines", "there is memory for them", false);
  }
  void *arguments[THREAD_COUNT] = {NULL};
  struct kept_output output;
  kept_output_start(&output);
  size_t printed_before = unit_test_internal_count_failures();
  size_t failed_count = unit_test_run_threads(fail_checks, arguments, THREAD_COUNT);
  size_t printed_count = unit_test_internal_count_failures() - printed_before;
  kept_output_end(&output, text, OUTPUT_SIZE);
  size_t whole_count = count_whole_lines(text);
  free(text);
  size_t failure_count = unit_test_size("the lines: every check on every thread fails", failed_count, 0);
  failure_count += unit_test_size("the lines: each failure of each thread is counted for the group", printed_count, LINE_COUNT);
  return failure_count + unit_test_value("the lines of several threads that are whole", (double)whole_count, LINE_COUNT);
}

/**
 * Compare two texts.
 *
 * @return size_t
 *   The result of the check.
 */
static size_t fail_text(void) {
  return unit_test_text("a text", "one", "one\n");
}

/**
 * Compare a text that is missing.
 *
 * @return size_t
 *   The result of the check.
 */
static size_t fail_missing_text(void) {
  return unit_test_text("a text", NULL, "one");
}

/**
 * Compare two arrays bit by bit.
 *
 * @return size_t
 *   The result of the check.
 */
static size_t fail_bits(void) {
  const double first[1] = {0.0};
  const double second[1] = {-0.0};
  return unit_test_identical("two arrays", first, second, 1);
}

/**
 * Compare two streams.
 *
 * @return size_t
 *   The result of the check.
 */
static size_t fail_streams(void) {
  FILE *first = unit_test_open_text("ab");
  FILE *second = unit_test_open_text("a");
  size_t result = unit_test_streams("two streams", first, second);
  close_stream(first);
  close_stream(second);
  return result;
}

/**
 * Compare a stream with a text.
 *
 * @return size_t
 *   The result of the check.
 */
static size_t fail_stream_text(void) {
  FILE *stream = unit_test_open_text("ab");
  size_t result = unit_test_stream_text("a stream", stream, "a");
  close_stream(stream);
  return result;
}

/**
 * Close the standard input, which the group didn't open. The process has no use for it.
 *
 * @return size_t
 *   0; 1 when it was closed already.
 */
static size_t close_input(void) {
  int status = close(STDIN_FILENO);
  return (status == 0) ? 0 : 1;
}

/**
 * Count blocks, and not find out how many there are.
 *
 * @param const void *context
 *   Not used.
 *
 * @return size_t
 *   SIZE_MAX.
 */
static size_t count_nothing(const void *context) {
  (void)context;
  return SIZE_MAX;
}

/**
 * Run a group whose line says something of its blocks and of its files.
 *
 * @return size_t
 *   The result of the group.
 */
static size_t fail_group(void) {
  const struct unit_test_group group = {"a group", close_input, NULL};
  int status = unit_test_run_counted_groups(&group, 1, count_nothing, NULL);
  return (status == EXIT_SUCCESS) ? 0 : 1;
}

/**
 * Let an input and an output share memory.
 *
 * @param unit_test_shared_runner_function run
 *   The function that gets them.
 *
 * @return size_t
 *   The result of the check.
 */
static size_t share_memory(unit_test_shared_runner_function run) {
  static const struct unit_test_shared_array arrays[] = {
    {.name = "the input", .count = 2},
    {.name = "the output", .count = 2, .is_written = true},
  };
  const struct unit_test_shared_call call = {.name = "copy()", .run = run, .arrays = arrays, .array_count = 2};
  return unit_test_shared_memory(&call);
}

/**
 * Take every call, and write nothing.
 *
 * @param void *const *arrays
 *   The two arrays; not used.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always true.
 */
static bool take_every_call(void *const *arrays, void *context) {
  (void)arrays;
  (void)context;
  return true;
}

/**
 * Write over the input.
 *
 * @param void *const *arrays
 *   The two arrays.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   Always true.
 */
static bool write_input(void *const *arrays, void *context) {
  (void)context;
  double *input = arrays[0];
  input[0] = 5;
  return true;
}

/**
 * Refuse two arrays in one place, and write into them all the same.
 *
 * @param void *const *arrays
 *   The two arrays.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   false when both are in one place; otherwise true.
 */
static bool write_and_refuse(void *const *arrays, void *context) {
  (void)context;
  double *output = arrays[1];
  if (arrays[0] != arrays[1]) {
    return true;
  }
  output[0] = 5;
  return false;
}

/**
 * Share memory with a function that has to refuse the call.
 *
 * @return size_t
 *   The result of the check.
 */
static size_t fail_answer(void) {
  return share_memory(take_every_call);
}

/**
 * Share memory with a function that does wrong with all arrays apart.
 *
 * @return size_t
 *   The result of the check.
 */
static size_t fail_apart(void) {
  return share_memory(write_input);
}

/**
 * Share memory with a function that refuses a call, and changes a number.
 *
 * @return size_t
 *   The result of the check.
 */
static size_t fail_number(void) {
  return share_memory(write_and_refuse);
}

/**
 * A function that prints one line.
 *
 * @return size_t
 *   The result of its check; not used.
 */
typedef size_t (*printing_function)(void);

/**
 * A line that has several parts.
 */
struct line_case {

  /**
   * Which line it is.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function that prints it.
   *
   * @var printing_function print.
   */
  printing_function print;
};

/**
 * Every line that has several parts.
 */
static const struct line_case line_cases[] = {
  {"two texts that differ", fail_text},
  {"a text that is missing", fail_missing_text},
  {"two numbers with other bits", fail_bits},
  {"two streams that differ", fail_streams},
  {"a stream with another text", fail_stream_text},
  {"a group with its blocks and files", fail_group},
  {"a call that has to be refused", fail_answer},
  {"a wrong number with all arrays apart", fail_apart},
  {"a wrong number after a refused call", fail_number},
};

/**
 * Print a line in a process of its own, whose output goes through a socket. Without a buffer, each
 * call of printf() writes once.
 *
 * @param printing_function print
 *   The function that prints it.
 * @param int writing_end
 *   The end of the socket for the output.
 *
 * @return pid_t
 *   The process; -1 when it can't be started.
 */
static pid_t start_printing_process(printing_function print, int writing_end) {
  pid_t process = fork();
  if (process == 0) {
    dup2(writing_end, STDOUT_FILENO);
    setvbuf(stdout, NULL, _IONBF, 0);

    // The test looks at the line only. Nothing waits in a buffer, so the process can end at once.
    (void)print();
    pid_t itself = getpid();
    kill(itself, SIGKILL);
  }
  return process;
}

/**
 * Check that a line is printed with one call. The socket gives each write as a message of its own,
 * so no two of them come together.
 *
 * @param const struct line_case *line
 *   The line.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_single_call(const struct line_case *line) {
  int ends[2];
  if (socketpair(AF_UNIX, SOCK_SEQPACKET, 0, ends) != 0) {
    return unit_test_report("a line in one call", "there is a socket for the output", false);
  }
  pid_t process = start_printing_process(line->print, ends[1]);
  close(ends[1]);
  char message[MESSAGE_SIZE];
  ssize_t length = read(ends[0], message, sizeof(message));
  bool is_whole = length > 0 && message[0] == '[' && message[length - 1] == '\n';
  ssize_t next_length = read(ends[0], message, sizeof(message));
  close(ends[0]);
  int status = 0;
  pid_t ended_process = waitpid(process, &status, 0);
  bool has_ended = ended_process == process && WIFSIGNALED(status);
  return unit_test_report("a line in one call", line->name, is_whole && next_length == 0 && has_ended);
}

/** {@inheritdoc} */
size_t run_lines_unit_tests(void) {
  size_t failure_count = check_threads();
  for (size_t i = 0; i < sizeof(line_cases) / sizeof(line_cases[0]); i++) {
    failure_count += check_single_call(&line_cases[i]);
  }
  return failure_count;
}
