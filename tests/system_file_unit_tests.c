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
 * @file system_file_unit_tests.c
 * @brief The tests of whether something has a path, and of the limit for the size of a file.
 */

/**
 * The tests make links, and ask for the limits themselves. C11 has neither.
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../include/test.h"
#include "../include/test_files.h"
#include "../include/test_surroundings.h"
#include "kept_output.h"
#include "system_file_unit_tests.h"
#include "system_wrapper.h"

/**
 * What the lines of the two functions start with.
 */
#define FIND "unit_test_find_file()"
#define LIMIT "unit_test_with_file_limit()"

/**
 * The room for the lines of two checks.
 */
#define LINES_SIZE 256

/**
 * The names of these tests.
 */
#define PATH "limited.bin"
#define FOLDER "locked"
#define LINK "link"

/**
 * One byte more than a name may have.
 */
#define LONG_NAME_SIZE 256

/**
 * What the system does with a file that grows too large.
 */
struct file_rule {

  /**
   * The size that a file may have.
   *
   * @var struct rlimit limit.
   */
  struct rlimit limit;

  /**
   * What happens at the signal for a larger one.
   *
   * @var struct sigaction action.
   */
  struct sigaction action;
};

/**
 * Ask the system for its rule.
 *
 * @return struct file_rule
 *   The rule.
 */
static struct file_rule find_rule(void) {
  struct file_rule rule = {.limit = {.rlim_cur = 0}};
  getrlimit(RLIMIT_FSIZE, &rule.limit);
  sigaction(SIGXFSZ, NULL, &rule.action);
  return rule;
}

/**
 * Tell whether two rules are the same.
 *
 * @param const struct file_rule *first
 *   One rule.
 * @param const struct file_rule *second
 *   The other one.
 *
 * @return bool
 *   true when they are; otherwise false.
 */
static bool are_same_rules(const struct file_rule *first, const struct file_rule *second) {
  bool is_limit_same = first->limit.rlim_cur == second->limit.rlim_cur && first->limit.rlim_max == second->limit.rlim_max;
  return is_limit_same && first->action.sa_handler == second->action.sa_handler;
}

/**
 * Check an answer of the search. A failure shows both answers as their sentences.
 *
 * @param const char *name
 *   What the path is.
 * @param enum unit_test_find_status status
 *   The answer.
 * @param enum unit_test_find_status expected
 *   The answer that is expected.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_answer(const char *name, enum unit_test_find_status status, enum unit_test_find_status expected) {
  const char *sentence = unit_test_find_status_text(status);
  const char *expected_sentence = unit_test_find_status_text(expected);
  return unit_test_text(name, sentence, expected_sentence);
}

/**
 * Check paths of a file, a folder and links, and one that nothing has.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_existing_paths(void) {
  unit_test_begin_case(FIND);
  enum unit_test_find_status before = unit_test_find_file(PATH);
  size_t failure_count = unit_test_write_text(PATH, "");
  enum unit_test_find_status after = unit_test_find_file(PATH);
  failure_count += check_answer("a file before it is made", before, UNIT_TEST_NOT_FOUND);
  failure_count += check_answer("a file after it is made", after, UNIT_TEST_FOUND);
  enum unit_test_find_status below_file = unit_test_find_file(PATH "/below");
  failure_count += check_answer("a path that goes through a file", below_file, UNIT_TEST_NOT_FOUND);
  remove(PATH);
  enum unit_test_find_status removed = unit_test_find_file(PATH);
  failure_count += check_answer("a file that is removed", removed, UNIT_TEST_NOT_FOUND);
  enum unit_test_find_status folder = unit_test_find_file("/");
  failure_count += check_answer("a folder", folder, UNIT_TEST_FOUND);
  enum unit_test_find_status below_nothing = unit_test_find_file("no-such-folder/file");
  failure_count += check_answer("a folder that isn't there", below_nothing, UNIT_TEST_NOT_FOUND);
  enum unit_test_find_status empty = unit_test_find_file("");
  failure_count += check_answer("an empty path", empty, UNIT_TEST_NOT_FOUND);
  int link_status = symlink("no-such-target", LINK);
  enum unit_test_find_status dangling = unit_test_find_file(LINK);
  remove(LINK);
  failure_count += unit_test_int("there is a link that leads nowhere", link_status, 0);
  failure_count += check_answer("a link that leads nowhere", dangling, UNIT_TEST_FOUND);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check paths at which the system can't look.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_hidden_paths(void) {
  unit_test_begin_case(FIND);
  enum unit_test_find_status missing = unit_test_find_file(NULL);
  size_t failure_count = check_answer("no path", missing, UNIT_TEST_SEARCH_FAILED);
  char long_name[LONG_NAME_SIZE + 1];
  memset(long_name, 'a', LONG_NAME_SIZE);
  long_name[LONG_NAME_SIZE] = '\0';
  enum unit_test_find_status too_long = unit_test_find_file(long_name);
  failure_count += check_answer("a name that is too long for the system", too_long, UNIT_TEST_SEARCH_FAILED);
  int link_status = symlink(LINK, LINK);
  enum unit_test_find_status in_circle = unit_test_find_file(LINK "/file");
  remove(LINK);
  failure_count += unit_test_int("there is a link that leads to itself", link_status, 0);
  failure_count += check_answer("a path through a link that leads to itself", in_circle, UNIT_TEST_SEARCH_FAILED);
  int folder_status = mkdir(FOLDER, 0);
  enum unit_test_find_status locked = unit_test_find_file(FOLDER "/file");

  // The administrator may enter each folder, and sees that the file isn't there.
  FILE *entered_folder = fopen(FOLDER "/.", "rb");
  enum unit_test_find_status expected = (entered_folder != NULL) ? UNIT_TEST_NOT_FOUND : UNIT_TEST_SEARCH_FAILED;
  if (entered_folder != NULL) {
    fclose(entered_folder);
  }
  rmdir(FOLDER);
  failure_count += unit_test_int("there is a folder that the program may not enter", folder_status, 0);
  failure_count += check_answer("a folder that the program may not enter", locked, expected);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check the number of each answer. A program that was built earlier holds the numbers, and not
 * the names.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_numbers(void) {
  size_t failure_count = unit_test_int("the number of UNIT_TEST_NOT_FOUND", (int)UNIT_TEST_NOT_FOUND, 0);
  failure_count += unit_test_int("the number of UNIT_TEST_FOUND", (int)UNIT_TEST_FOUND, 1);
  return failure_count + unit_test_int("the number of UNIT_TEST_SEARCH_FAILED", (int)UNIT_TEST_SEARCH_FAILED, 2);
}

/**
 * Check the sentence of each answer, and of a number that is none.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_sentences(void) {
  const char *sentence = unit_test_find_status_text(UNIT_TEST_NOT_FOUND);
  size_t failure_count = unit_test_text("the sentence of a path that nothing has", sentence, "Nothing has the path.");
  sentence = unit_test_find_status_text(UNIT_TEST_FOUND);
  failure_count += unit_test_text("the sentence of a path that something has", sentence, "Something has the path.");
  sentence = unit_test_find_status_text(UNIT_TEST_SEARCH_FAILED);
  failure_count += unit_test_text("the sentence of a search that failed", sentence, "Nobody knows, because the system can't look.");
  sentence = unit_test_find_status_text((enum unit_test_find_status)3);
  failure_count += unit_test_text("the sentence of the number behind the last answer", sentence, "This number is no answer of a search.");
  sentence = unit_test_find_status_text((enum unit_test_find_status)-1);
  return failure_count + unit_test_text("the sentence of a number below the first answer", sentence, "This number is no answer of a search.");
}

/**
 * Write ten bytes into the file of these tests.
 *
 * @param void *context
 *   The int that receives 0 when all of them are there; otherwise the reason, as errno has it.
 */
static void write_ten_bytes(void *context) {
  int *reason = context;

  // unit_test_write_text() prints a line when it fails, and the limit holds for the output too.
  FILE *file = fopen(PATH, "wb");
  if (file == NULL) {
    *reason = errno;
    return;
  }
  errno = 0;
  size_t written_length = fwrite("0123456789", 1, 10, file);
  int close_status = fclose(file);
  *reason = (written_length == 10 && close_status == 0) ? 0 : errno;
}

/**
 * Leave a reason in errno, and write nothing.
 *
 * @param void *context
 *   Isn't used.
 */
static void leave_reason(void *context) {
  (void)context;
  errno = EDOM;
}

/**
 * Check a file that grows up to the limit, and that everything is as before afterwards.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_limit(void) {
  struct file_rule before = find_rule();
  int reason = 0;
  size_t failure_count = unit_test_with_file_limit(5, write_ten_bytes, &reason);
  struct file_rule after = find_rule();
  failure_count += unit_test_int(LIMIT ": a file of 10 bytes doesn't fit", reason, EFBIG);
  failure_count += unit_test_file_text(LIMIT ": it gets 5 of them", PATH, "01234");
  bool are_same = are_same_rules(&before, &after);
  failure_count += unit_test_report(LIMIT, "the limit and the signal are as before", are_same);
  write_ten_bytes(&reason);
  failure_count += unit_test_int(LIMIT ": a file gets its 10 bytes again", reason, 0);
  errno = 0;
  failure_count += unit_test_with_file_limit(5, leave_reason, NULL);
  int kept_error = errno;
  failure_count += unit_test_int(LIMIT ": errno is as the call left it", kept_error, EDOM);
  failure_count += unit_test_file_text(LIMIT ": a file that is larger already stays as it is", PATH, "0123456789");
  remove(PATH);
  return failure_count;
}

/**
 * Set a lower limit, and write ten bytes behind it.
 *
 * @param void *context
 *   The int that receives the reason; -1 when the limit isn't refused.
 */
static void set_second_limit(void *context) {
  int *reason = context;
  size_t result = unit_test_with_file_limit(5, leave_reason, NULL);
  write_ten_bytes(reason);
  if (result != 1) {
    *reason = -1;
  }
}

/**
 * Check a call, and the lines that it prints.
 *
 * @param const char *name
 *   What the case shows.
 * @param unit_test_call_function call
 *   The call.
 * @param enum system_call failing_call
 *   The function of the system that fails.
 * @param void *context
 *   What the call gets.
 * @param const char *lines
 *   The lines that have to be printed.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refusal(const char *name, unit_test_call_function call, enum system_call failing_call, void *context, const char *lines) {
  struct kept_output output;
  kept_output_start(&output);
  system_wrapper_fail(failing_call);

  // The lines have to fit into their file.
  size_t result = unit_test_with_file_limit(LINES_SIZE, call, context);
  system_wrapper_fail(SYSTEM_CALL_NONE);
  char printed[LINES_SIZE];
  kept_output_end(&output, printed, sizeof(printed));
  size_t failure_count = unit_test_report(LIMIT, name, result == 1);
  return failure_count + unit_test_text(name, printed, lines);
}

/**
 * Check a call that sets a limit itself: the first one holds, and both calls fail.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_second_limit(void) {
  struct file_rule before = find_rule();
  int reason = -1;
  size_t failure_count = check_refusal("a call that sets a limit itself", set_second_limit, SYSTEM_CALL_NONE, &reason, "[Failed] unit_test_with_file_limit(): another call has a limit already.\n[Failed] unit_test_with_file_limit(): the call sets a limit itself.\n");
  struct file_rule after = find_rule();
  failure_count += unit_test_int(LIMIT ": the first limit still holds then", reason, 0);
  bool are_same = are_same_rules(&before, &after);
  failure_count += unit_test_report(LIMIT, "the limit from before the first call comes back", are_same);
  failure_count += unit_test_with_file_limit(5, write_ten_bytes, &reason);
  remove(PATH);
  return failure_count + unit_test_int(LIMIT ": the next call has its limit", reason, EFBIG);
}

/**
 * Let the limit stay, and leave a reason in errno.
 *
 * @param void *context
 *   Isn't used.
 */
static void hold_limit(void *context) {
  system_wrapper_fail(SYSTEM_CALL_SETRLIMIT);
  leave_reason(context);
}

/**
 * Check a system that doesn't take the limit back: errno is as the call left it all the same.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_held_limit(void) {
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_with_file_limit(LINES_SIZE, hold_limit, NULL);
  int kept_error = errno;
  system_wrapper_fail(SYSTEM_CALL_NONE);
  char line[LINES_SIZE];
  kept_output_end(&output, line, sizeof(line));
  size_t failure_count = unit_test_size(LIMIT ": the limit can't be taken back", result, 1);
  failure_count += unit_test_int(LIMIT ": errno is as the call left it, behind a limit that stays", kept_error, EDOM);
  return failure_count + unit_test_text("the line of a limit that stays", line, "[Failed] unit_test_with_file_limit(): the limit can't be taken back.\n");
}

/**
 * Check a system that refuses to give or to change the limit, and a call that is missing.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_refusing_system(void) {
  struct file_rule before = find_rule();
  int reason = -1;
  size_t failure_count = check_refusal("no call", NULL, SYSTEM_CALL_NONE, NULL, "[Failed] unit_test_with_file_limit(): the call is missing.\n");
  failure_count += check_refusal("the limit from before can't be found out", write_ten_bytes, SYSTEM_CALL_GETRLIMIT, &reason, "[Failed] unit_test_with_file_limit(): the limit can't be set.\n");
  failure_count += check_refusal("the system refuses the limit", write_ten_bytes, SYSTEM_CALL_SETRLIMIT, &reason, "[Failed] unit_test_with_file_limit(): the limit can't be set.\n");
  struct file_rule after = find_rule();
  bool are_same = are_same_rules(&before, &after);
  failure_count += unit_test_report(LIMIT, "without a limit, the call isn't made, and nothing has changed", reason == -1 && are_same);
  failure_count += check_held_limit();
  setrlimit(RLIMIT_FSIZE, &before.limit);
  sigaction(SIGXFSZ, &before.action, NULL);
  failure_count += unit_test_with_file_limit(5, write_ten_bytes, &reason);
  remove(PATH);
  return failure_count + unit_test_int(LIMIT ": a later call has its limit again", reason, EFBIG);
}

/** {@inheritdoc} */
size_t run_system_file_unit_tests(void) {
  size_t failure_count = check_existing_paths();
  failure_count += check_hidden_paths();
  failure_count += check_numbers();
  failure_count += check_sentences();
  failure_count += check_limit();
  failure_count += check_second_limit();
  failure_count += check_refusing_system();
  return failure_count;
}
