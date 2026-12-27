/**
 * @file output_unit_tests.c
 * @brief The tests of a program that crashes: the lines before the crash are there.
 */

/**
 * C11 can't start a second process, so this file asks for POSIX.
 */
#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../include/test.h"
#include "output_unit_tests.h"

/**
 * The room for the lines of a call.
 */
#define TEXT_SIZE 1024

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
   * @var void (*call)(void).
   */
  void (*call)(void);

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
 */
static void report_success(void) {
  unit_test_report("mean()", 1, "three prices");
}

/**
 * Report a check that failed.
 */
static void report_failure(void) {
  unit_test_report("mean()", 0, "three prices");
}

/**
 * Compare a number with itself.
 */
static void pass_value(void) {
  unit_test_value("a number", 1, 1, 0);
}

/**
 * Compare a number with another one.
 */
static void fail_value(void) {
  unit_test_value("a number", 1, 2, 0);
}

/**
 * Compare two texts that differ.
 */
static void fail_text(void) {
  unit_test_text("a text", "a", "b");
}

/**
 * Run a group that passes.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_good_group(void) {
  return EXIT_SUCCESS;
}

/**
 * Run a group that crashes.
 *
 * @return int
 *   EXIT_SUCCESS, but it doesn't come to that.
 */
static int run_crashing_group(void) {
  crash();
  return EXIT_SUCCESS;
}

/**
 * Run a group that passes, and then one that crashes.
 */
static void run_groups(void) {
  const struct unit_test_group groups[] = {
    {"the first group", run_good_group},
    {"the second group", run_crashing_group}
  };
  unit_test_run_groups(groups, 2, NULL, NULL);
}

/**
 * Run no group at all.
 */
static void run_no_group(void) {
  unit_test_run_groups(NULL, 0, NULL, NULL);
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
 * @return int
 *   Always 1.
 */
static int crash_at_third_copy(const char *text, size_t length, void *context) {
  (void)text;
  (void)context;
  if (length == 2) {
    crash();
  }
  return 1;
}

/**
 * Give the damaged copies of a text to a reader that crashes.
 */
static void read_damaged_texts(void) {
  unit_test_damaged_texts("a table", "abc", 3, crash_at_third_copy, NULL);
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
 * @return int
 *   Always 1.
 */
static int refuse_every_copy(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  (void)context;
  return 1;
}

/**
 * Give the damaged copies of a text to a reader that does wrong with more of them than
 * there are lines for.
 */
static void count_damaged_texts(void) {
  unit_test_damaged_texts("a table", "a", 1, refuse_every_copy, NULL);
}

/**
 * The calls: one for each way in which a line can end.
 */
static const struct output_case output_cases[] = {
  {"a check of the test's own that passed", report_success, "[Passed] mean(): three prices.\n"},
  {"a check of the test's own that failed", report_failure, "[Failed] mean(): three prices.\n"},
  {"a comparison that passed", pass_value, "[Passed] a number.\n"},
  {"a comparison that failed", fail_value, "[Failed] a number: it is 1, and 2 is expected, within 0.\n"},
  {"two texts that differ", fail_text, "[Failed] a text: at index 0, it is \"a\", and \"b\" is expected.\n"},
  {"a group before the one that crashes", run_groups, "[Passed] the first group: every check passed.\n"},
  {"no group", run_no_group, "[Failed] unit_test_run_groups(): there is no group to run.\n"},
  {"two copies before the one that crashes", read_damaged_texts, "[Failed] a table: cut to a length of 0.\n[Failed] a table: cut to a length of 1.\n"},
  {"the number of the failures in all", count_damaged_texts, "[Failed] a table: byte 0 left out.\n[Failed] a table: 12 failures in all.\n"},
};

/**
 * Make a call in a process of its own, whose output goes through a pipe, and which
 * crashes behind the call.
 *
 * @param void (*call)(void)
 *   The function that makes the call.
 * @param int writing_end
 *   The end of the pipe for the output.
 *
 * @return pid_t
 *   The process; -1 when it can't be started.
 */
static pid_t start_crashing_process(void (*call)(void), int writing_end) {
  pid_t process = fork();
  if (process == 0) {
    dup2(writing_end, STDOUT_FILENO);
    // On a terminal, each line would be written at its end without any help.
    setvbuf(stdout, NULL, _IOFBF, BUFSIZ);
    call();
    crash();
  }
  return process;
}

/**
 * Check that every line of a call comes through a pipe before the program crashes.
 *
 * @param const struct output_case *line
 *   The call, and its last lines.
 *
 * @return int
 *   How many checks failed.
 */
static int check_output(const struct output_case *line) {
  int ends[2];
  if (pipe(ends) != 0) {
    return unit_test_report("a crash", 0, "there is a pipe for the output");
  }
  pid_t process = start_crashing_process(line->call, ends[1]);
  close(ends[1]);
  char text[TEXT_SIZE] = "";
  FILE *stream = fdopen(ends[0], "rb");
  if (stream != NULL) {
    size_t read_length = fread(text, 1, sizeof(text) - 1, stream);
    text[read_length] = '\0';
    fclose(stream);
  }
  int status = 0;
  pid_t ended_process = waitpid(process, &status, 0);
  int has_crashed = ended_process == process && WIFSIGNALED(status);
  int failure_count = unit_test_report("a crash", has_crashed, line->name);
  size_t length = strlen(text);
  size_t last_length = strlen(line->last_lines);
  size_t start = (length > last_length) ? length - last_length : 0;
  return failure_count + unit_test_text(line->name, &text[start], line->last_lines);
}

/** {@inheritdoc} */
int run_output_unit_tests(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(output_cases) / sizeof(output_cases[0]); i++) {
    failure_count += check_output(&output_cases[i]);
  }
  if (failure_count > 0) {
    printf("%d checks of the output failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
