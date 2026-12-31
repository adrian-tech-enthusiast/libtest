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
 * @file open_files_unit_tests.c
 * @brief The tests of counting the open files, and of a group whose files or blocks can't be
 *   counted.
 */

/**
 * C11 can't open a file that a new program doesn't get, so this file asks for POSIX:
 * open() with O_CLOEXEC, and close().
 */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../include/test.h"
#include "../include/test_files.h"
#include "close_stream.h"
#include "kept_output.h"
#include "open_files_unit_tests.h"
#include "system_wrapper.h"

/**
 * What the lines of the two functions start with.
 */
#define COUNT "unit_test_count_open_files()"
#define INHERITED "unit_test_count_inherited_files()"
#define GROUPS "unit_test_run_groups()"

/**
 * What they print when the files can't be counted.
 */
#define COUNT_FAILURE "[Failed] unit_test_count_open_files(): the number of open files can't be found out.\n"
#define INHERITED_FAILURE "[Failed] unit_test_count_inherited_files(): the number of open files can't be found out.\n"

/**
 * O_PATH of Linux: it opens a file as a path only, without a way to read it. POSIX doesn't have it,
 * so the headers don't name it here.
 */
#define OPEN_PATH 0x200000

/**
 * The largest number of file numbers that unit_test_count_open_files() asks
 * about, however large the limit of the system is.
 */
#define MAX_DESCRIPTOR_LIMIT 65536

/**
 * A file number that no file of these tests has.
 */
#define FREE_DESCRIPTOR 200

/**
 * A limit above that number, for a test that counts the questions.
 */
#define SMALL_LIMIT 250

/**
 * The room for the lines of some groups.
 */
#define TEXT_SIZE 512

/**
 * Run a group whose checks pass, and that opens and closes nothing.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_good_group(void) {
  return EXIT_SUCCESS;
}

/**
 * Run a group whose checks pass, and after which the open files can't be counted.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_breaking_count_group(void) {
  system_wrapper_open_max(-1);
  return EXIT_SUCCESS;
}

/**
 * Run a group whose checks pass, and after which the open files can be counted again.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_repairing_count_group(void) {
  system_wrapper_restore_open_max();
  return EXIT_SUCCESS;
}

/**
 * Count the open files.
 *
 * @return size_t
 *   Their number; 0 when they can't be counted, which no count of a running program is.
 */
static size_t count_files(void) {
  size_t count = 0;
  size_t failure_count = unit_test_count_open_files(&count);
  return (failure_count == 0) ? count : 0;
}

/**
 * Count the files that another program would get.
 *
 * @return size_t
 *   Their number; 0 when they can't be counted.
 */
static size_t count_inherited(void) {
  size_t count = 0;
  size_t failure_count = unit_test_count_inherited_files(&count);
  return (failure_count == 0) ? count : 0;
}

/**
 * Check a count that isn't possible: it is a failure with a line, and the place for the count stays
 * as it was.
 *
 * @param size_t (*count_open)(size_t *count_out)
 *   The function that counts.
 * @param const char *line
 *   The line that it has to print.
 * @param const char *name
 *   What the case shows.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_failing_count(size_t (*count_open)(size_t *count_out), const char *line, const char *name) {
  struct kept_output output;
  kept_output_start(&output);
  size_t count = 77;
  size_t result = count_open(&count);
  char text[TEXT_SIZE];
  kept_output_end(&output, text, sizeof(text));
  size_t failure_count = unit_test_report("a count that fails", result == 1 && count == 77, name);
  return failure_count + unit_test_text(name, text, line);
}

/**
 * Check the count with a file that is opened and closed.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_one_file(void) {
  size_t before = count_files();
  size_t failure_count = unit_test_report(COUNT, before >= 3, "the three standard streams are counted");
  FILE *stream = fopen("/dev/null", "rb");
  size_t opened = count_files();
  failure_count += unit_test_report(COUNT, stream != NULL && opened == before + 1, "one more after fopen()");
  close_stream(stream);
  size_t closed = count_files();
  return failure_count + unit_test_report(COUNT, closed == before, "the same number as before after fclose()");
}

/**
 * Check the count with two files, of which the first one is closed first: the other one
 * is above it, and still counts.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_two_files(void) {
  size_t before = count_files();
  FILE *first = fopen("/dev/null", "rb");
  FILE *second = fopen("/dev/null", "rb");
  bool are_open = first != NULL && second != NULL;
  close_stream(first);
  size_t above = count_files();
  size_t failure_count = unit_test_report(COUNT, are_open && above == before + 1, "a file above one that was closed is counted");
  close_stream(second);
  size_t closed = count_files();
  return failure_count + unit_test_report(COUNT, closed == before, "the same number as before after both are closed");
}

/**
 * Check that a file counts that is closed when another program starts: fcntl() gives
 * 1 for it, and 0 for the others.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_close_on_exec(void) {
  size_t before = count_files();
  int descriptor = open("/dev/null", O_RDONLY | O_CLOEXEC);
  size_t opened = count_files();
  if (descriptor != -1) {
    close(descriptor);
  }
  return unit_test_report(COUNT, descriptor != -1 && opened == before + 1, "a file that is closed when another program starts is counted");
}

/**
 * Check that a file counts that is open only as a path, and can't be read.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_open_path(void) {
  size_t before = count_files();
  size_t inherited_before = count_inherited();
  int descriptor = open("/dev/null", OPEN_PATH);
  size_t opened = count_files();
  size_t inherited = count_inherited();
  if (descriptor != -1) {
    close(descriptor);
  }
  size_t failure_count = unit_test_report(COUNT, descriptor != -1 && opened == before + 1, "a file that is opened with O_PATH is counted");
  return failure_count + unit_test_report(INHERITED, descriptor != -1 && inherited == inherited_before + 1, "a file that is opened with O_PATH is counted");
}

/**
 * Check the count of the files that another program would get: without the one of
 * check_close_on_exec(), and with an ordinary one.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_inherited_files(void) {
  size_t before = count_inherited();
  int own_descriptor = open("/dev/null", O_RDONLY | O_CLOEXEC);
  size_t with_own = count_inherited();
  int descriptor = open("/dev/null", O_RDONLY);
  size_t with_both = count_inherited();
  close(descriptor);
  close(own_descriptor);
  size_t after = count_inherited();
  size_t failure_count = unit_test_report(INHERITED, before >= 3 && after == before, "the three standard streams are counted");
  failure_count += unit_test_report(INHERITED, own_descriptor != -1 && with_own == before, "a file that is closed when another program starts isn't counted");
  failure_count += unit_test_report(INHERITED, descriptor != -1 && with_both == before + 1, "one more after an ordinary open()");
  system_wrapper_open_max(-1);
  failure_count += check_failing_count(unit_test_count_inherited_files, INHERITED_FAILURE, "no limit for the files that another program gets");
  system_wrapper_open_max(3);
  size_t first_three = count_inherited();
  system_wrapper_restore_open_max();
  return failure_count + unit_test_report(INHERITED, first_three == 3, "only the file numbers below the limit are asked about");
}

/**
 * Count the open files with another limit of the system.
 *
 * @param long limit
 *   What sysconf() gives as the limit.
 *
 * @return size_t
 *   The count; 0 when they can't be counted.
 */
static size_t count_with_limit(long limit) {
  system_wrapper_open_max(limit);
  size_t count = count_files();
  system_wrapper_restore_open_max();
  return count;
}

/**
 * Count the open files below SMALL_LIMIT while there is one more, with a number that the test
 * wants.
 *
 * @param int number
 *   The number of this file. No other file has it.
 *
 * @return size_t
 *   The count; 0 when the file can't get the number.
 */
static size_t count_with_file_at(int number) {
  int descriptor = dup2(STDOUT_FILENO, number);
  if (descriptor == -1) {
    return 0;
  }
  size_t count = count_with_limit(SMALL_LIMIT);
  close(descriptor);
  return count;
}

/**
 * Check a file with the last number below the limit, and one with the limit as its number.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_edge_numbers(void) {
  size_t before = count_with_limit(SMALL_LIMIT);
  size_t last = count_with_file_at(SMALL_LIMIT - 1);
  size_t first_above = count_with_file_at(SMALL_LIMIT);
  size_t failure_count = unit_test_report(COUNT, last == before + 1, "a file with the last number below the limit");
  return failure_count + unit_test_report(COUNT, first_above == before, "a file whose number is the limit");
}

/**
 * Check the count with a small limit, the largest one, one above it, 0, and one that
 * can't be found out.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_limits(void) {
  size_t before = count_files();
  size_t count = count_with_limit(3);
  size_t failure_count = unit_test_report(COUNT, count == 3, "only the three standard streams are asked about");

  // Valgrind has files of its own above the limit of the system, and they are open too.
  size_t most = count_with_limit(MAX_DESCRIPTOR_LIMIT);
  failure_count += unit_test_report(COUNT, most >= before, "a limit of 65536 asks about every file");
  size_t questions_before = system_wrapper_question_count();
  count = count_with_limit(MAX_DESCRIPTOR_LIMIT + 1);
  size_t question_count = system_wrapper_question_count() - questions_before;
  failure_count += unit_test_report(COUNT, count == most && question_count == (size_t)2 * MAX_DESCRIPTOR_LIMIT, "a limit above 65536 is cut to 65536, and the files are counted twice");
  system_wrapper_open_max(0);
  failure_count += check_failing_count(unit_test_count_open_files, COUNT_FAILURE, "a limit of 0");
  system_wrapper_open_max(-1);
  failure_count += check_failing_count(unit_test_count_open_files, COUNT_FAILURE, "a limit that can't be found out");
  system_wrapper_restore_open_max();
  return failure_count;
}

/**
 * Check that a file that another thread has open for a moment doesn't count.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_passing_file(void) {
  size_t before = count_files();
  system_wrapper_flicker(FREE_DESCRIPTOR, 1);
  size_t once = count_files();
  size_t failure_count = unit_test_report(COUNT, once == before, "a file that is open during the first count only");

  // The eighth count and the ninth are without the file.
  system_wrapper_flicker(FREE_DESCRIPTOR, 8);
  size_t late = count_files();
  failure_count += unit_test_report(COUNT, late == before, "a file that comes and goes during eight counts");

  system_wrapper_flicker(FREE_DESCRIPTOR, 100);
  size_t questions_before = system_wrapper_question_count();
  system_wrapper_open_max(SMALL_LIMIT);
  failure_count += check_failing_count(unit_test_count_open_files, COUNT_FAILURE, "ten counts that never give the same number twice in a row");
  system_wrapper_restore_open_max();
  size_t question_count = system_wrapper_question_count() - questions_before;
  system_wrapper_flicker(FREE_DESCRIPTOR, 0);
  failure_count += unit_test_report(COUNT, question_count == (size_t)10 * SMALL_LIMIT, "nobody counts an eleventh time");
  return failure_count;
}

/**
 * Run a group whose open files can't be counted, and check its status and its line. The
 * files can be counted again then.
 *
 * @param const struct unit_test_group *group
 *   The group.
 * @param const char *name
 *   What the case shows.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_uncounted_files(const struct unit_test_group *group, const char *name) {
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "[Failed] %s: every check passed; the number of open files can't be found out.\n", group->name);
  struct kept_output output;
  kept_output_start(&output);
  int result = unit_test_run_groups(group, 1, NULL, NULL);
  system_wrapper_restore_open_max();
  char text[TEXT_SIZE];
  kept_output_end(&output, text, sizeof(text));
  size_t failure_count = unit_test_report(GROUPS, result == EXIT_FAILURE, name);
  return failure_count + unit_test_text(group->name, text, expected);
}

/**
 * Check that a group fails when the number of open files can't be found out, even though
 * its checks pass: before it, after it, and both times.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_group_without_count(void) {
  const struct unit_test_group good_group = {"a good group without a count", run_good_group};
  const struct unit_test_group breaking_group = {"a group that breaks the count", run_breaking_count_group};
  const struct unit_test_group repairing_group = {"a group that repairs the count", run_repairing_count_group};
  size_t failure_count = check_uncounted_files(&breaking_group, "a group fails when the number of open files can't be found out after it");
  system_wrapper_open_max(-1);
  failure_count += check_uncounted_files(&good_group, "a group fails when the number of open files can't be found out at all");
  system_wrapper_open_max(-1);
  return failure_count + check_uncounted_files(&repairing_group, "a group fails when the number of open files can't be found out before it");
}

/**
 * How many blocks the next counts give, as a counter that stops working.
 */
struct planned_counts {

  /**
   * The count before the group.
   *
   * @var size_t before.
   */
  size_t before;

  /**
   * The count after it.
   *
   * @var size_t after.
   */
  size_t after;

  /**
   * How often it was asked for.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * Give the planned count of blocks.
 *
 * @param const void *context
 *   The place that has the address of the counts: the counter itself may not change.
 *
 * @return size_t
 *   The count before the group, and then the one after it.
 */
static size_t count_planned_blocks(const void *context) {
  struct planned_counts *const *place = context;
  struct planned_counts *counts = *place;
  counts->call_count++;
  return (counts->call_count == 1) ? counts->before : counts->after;
}

/**
 * Check that a group fails when the number of blocks can't be found out: before it, after
 * it, and both times, where the two numbers are the same.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_group_without_blocks(void) {
  const struct unit_test_group group = {"a good group", run_good_group};
  struct planned_counts counts[] = {
    {.before = 3, .after = 3},
    {.before = SIZE_MAX, .after = 3},
    {.before = 3, .after = SIZE_MAX},
    {.before = SIZE_MAX, .after = SIZE_MAX},
  };
  int results[4];
  struct kept_output output;
  kept_output_start(&output);
  for (size_t i = 0; i < 4; i++) {
    struct planned_counts *planned = &counts[i];
    results[i] = unit_test_run_groups(&group, 1, count_planned_blocks, &planned);
  }
  char lines[TEXT_SIZE];
  kept_output_end(&output, lines, sizeof(lines));
  const char expected_lines[] = "[Passed] a good group: every check passed; blocks left: 0.\n[Failed] a good group: every check passed; the number of blocks can't be found out.\n[Failed] a good group: every check passed; the number of blocks can't be found out.\n[Failed] a good group: every check passed; the number of blocks can't be found out.\n";
  size_t failure_count = unit_test_text("the lines of the groups with a count of blocks", lines, expected_lines);
  failure_count += unit_test_report(GROUPS, results[0] == EXIT_SUCCESS, "a group passes with the same number of blocks");
  failure_count += unit_test_report(GROUPS, results[1] == EXIT_FAILURE, "a group fails when the number of blocks can't be found out before it");
  failure_count += unit_test_report(GROUPS, results[2] == EXIT_FAILURE, "a group fails when the number of blocks can't be found out after it");
  failure_count += unit_test_report(GROUPS, results[3] == EXIT_FAILURE, "a group fails when the number of blocks can't be found out at all");
  return failure_count;
}

/**
 * Check a count without a place for it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_missing_place(void) {
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_count_open_files(NULL);
  result += unit_test_count_inherited_files(NULL);
  char text[TEXT_SIZE];
  kept_output_end(&output, text, sizeof(text));
  size_t failure_count = unit_test_report("a count without a place", result == 2, "both functions refuse it");
  return failure_count + unit_test_text("the lines without a place", text, "[Failed] unit_test_count_open_files(): the pointer for the count is NULL.\n[Failed] unit_test_count_inherited_files(): the pointer for the count is NULL.\n");
}

/** {@inheritdoc} */
int run_open_files_unit_tests(void) {
  size_t failure_count = check_one_file();
  failure_count += check_two_files();
  failure_count += check_close_on_exec();
  failure_count += check_open_path();
  failure_count += check_inherited_files();
  failure_count += check_limits();
  failure_count += check_edge_numbers();
  failure_count += check_passing_file();
  failure_count += check_missing_place();
  failure_count += check_group_without_count();
  failure_count += check_group_without_blocks();
  if (failure_count > 0) {
    printf("%zu checks of the open files failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
