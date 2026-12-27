/**
 * @file open_files_unit_tests.c
 * @brief The tests of counting the open files, and of a group whose files or blocks can't be counted.
 */

/**
 * C11 can't open a file that a new program doesn't get, so this file asks for POSIX:
 * open() with O_CLOEXEC, and close().
 */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../include/test.h"
#include "kept_output.h"
#include "open_files_unit_tests.h"
#include "system_wrapper.h"

/**
 * What the lines of the two functions start with.
 */
#define COUNT "unit_test_count_open_files()"
#define GROUPS "unit_test_run_groups()"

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
#define SMALL_LIMIT 256

/**
 * The room for the line of a group.
 */
#define TEXT_SIZE 256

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
 * Close a file, or do nothing for one that couldn't be opened: its check has failed then.
 *
 * @param FILE *stream
 *   The file, or NULL.
 */
static void close_stream(FILE *stream) {
  if (stream != NULL) {
    fclose(stream);
  }
}

/**
 * Check the count with a file that is opened and closed.
 *
 * @return int
 *   How many checks failed.
 */
static int check_one_file(void) {
  int before = unit_test_count_open_files();
  int failure_count = unit_test_report(COUNT, before >= 3, "the three standard streams are counted");
  FILE *stream = fopen("/dev/null", "rb");
  int opened = unit_test_count_open_files();
  failure_count += unit_test_report(COUNT, stream != NULL && opened == before + 1, "one more after fopen()");
  close_stream(stream);
  int closed = unit_test_count_open_files();
  return failure_count + unit_test_report(COUNT, closed == before, "the same number as before after fclose()");
}

/**
 * Check the count with two files, of which the first one is closed first: the other one
 * is above it, and still counts.
 *
 * @return int
 *   How many checks failed.
 */
static int check_two_files(void) {
  int before = unit_test_count_open_files();
  FILE *first = fopen("/dev/null", "rb");
  FILE *second = fopen("/dev/null", "rb");
  int are_open = first != NULL && second != NULL;
  close_stream(first);
  int above = unit_test_count_open_files();
  int failure_count = unit_test_report(COUNT, are_open != 0 && above == before + 1, "a file above one that was closed is counted");
  close_stream(second);
  int closed = unit_test_count_open_files();
  return failure_count + unit_test_report(COUNT, closed == before, "the same number as before after both are closed");
}

/**
 * Check that a file counts that is closed when another program starts: fcntl() gives
 * 1 for it, and 0 for the others.
 *
 * @return int
 *   How many checks failed.
 */
static int check_close_on_exec(void) {
  int before = unit_test_count_open_files();
  int descriptor = open("/dev/null", O_RDONLY | O_CLOEXEC);
  int opened = unit_test_count_open_files();
  if (descriptor != -1) {
    close(descriptor);
  }
  return unit_test_report(COUNT, descriptor != -1 && opened == before + 1, "a file that is closed when another program starts is counted");
}

/**
 * Count the open files with another limit of the system.
 *
 * @param long limit
 *   What sysconf() gives as the limit.
 *
 * @return int
 *   The count.
 */
static int count_with_limit(long limit) {
  system_wrapper_open_max(limit);
  int count = unit_test_count_open_files();
  system_wrapper_restore_open_max();
  return count;
}

/**
 * Check the count with a small limit, the largest one, one above it, 0, and one that
 * can't be found out.
 *
 * @return int
 *   How many checks failed.
 */
static int check_limits(void) {
  int before = unit_test_count_open_files();
  int count = count_with_limit(3);
  int failure_count = unit_test_report(COUNT, count == 3, "only the three standard streams are asked about");
  count = count_with_limit(MAX_DESCRIPTOR_LIMIT);
  failure_count += unit_test_report(COUNT, count == before, "a limit of 65536 asks about every file");
  size_t calls_before = system_wrapper_fcntl_calls();
  count = count_with_limit(MAX_DESCRIPTOR_LIMIT + 1);
  size_t call_count = system_wrapper_fcntl_calls() - calls_before;
  failure_count += unit_test_report(COUNT, count == before && call_count == (size_t)2 * MAX_DESCRIPTOR_LIMIT, "a limit above 65536 is cut to 65536, and the files are counted twice");
  count = count_with_limit(0);
  failure_count += unit_test_report(COUNT, count == -1, "a limit of 0 gives -1");
  count = count_with_limit(-1);
  return failure_count + unit_test_report(COUNT, count == -1, "a limit that can't be found out gives -1");
}

/**
 * Check that a file that another thread has open for a moment doesn't count.
 *
 * @return int
 *   How many checks failed.
 */
static int check_passing_file(void) {
  int before = unit_test_count_open_files();
  system_wrapper_flicker(FREE_DESCRIPTOR, 1);
  int once = unit_test_count_open_files();
  int failure_count = unit_test_report(COUNT, once == before, "a file that is open during the first count only");
  // The eighth count and the ninth are without the file.
  system_wrapper_flicker(FREE_DESCRIPTOR, 8);
  int late = unit_test_count_open_files();
  failure_count += unit_test_report(COUNT, late == before, "a file that comes and goes during eight counts");

  system_wrapper_flicker(FREE_DESCRIPTOR, 100);
  size_t calls_before = system_wrapper_fcntl_calls();
  int never = count_with_limit(SMALL_LIMIT);
  size_t call_count = system_wrapper_fcntl_calls() - calls_before;
  system_wrapper_flicker(FREE_DESCRIPTOR, 0);
  failure_count += unit_test_report(COUNT, never == -1 && call_count == (size_t)10 * SMALL_LIMIT, "ten counts that never give the same number twice in a row give -1");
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
 * @return int
 *   How many checks failed.
 */
static int check_uncounted_files(const struct unit_test_group *group, const char *name) {
  char expected[TEXT_SIZE];
  snprintf(expected, sizeof(expected), "[Failed] %s: every check passed; the number of open files can't be found out.\n", group->name);
  struct kept_output output;
  kept_output_start(&output);
  int result = unit_test_run_groups(group, 1, NULL, NULL);
  system_wrapper_restore_open_max();
  char text[TEXT_SIZE];
  kept_output_end(&output, text, sizeof(text));
  int failure_count = unit_test_report(GROUPS, result == EXIT_FAILURE, name);
  return failure_count + unit_test_text(group->name, text, expected);
}

/**
 * Check that a group fails when the number of open files can't be found out, even though
 * its checks pass: before it, after it, and both times.
 *
 * @return int
 *   How many checks failed.
 */
static int check_group_without_count(void) {
  const struct unit_test_group good_group = {"a good group without a count", run_good_group};
  const struct unit_test_group breaking_group = {"a group that breaks the count", run_breaking_count_group};
  const struct unit_test_group repairing_group = {"a group that repairs the count", run_repairing_count_group};
  int failure_count = check_uncounted_files(&breaking_group, "a group fails when the number of open files can't be found out after it");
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
   * @var int call_count.
   */
  int call_count;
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
 * @return int
 *   How many checks failed.
 */
static int check_group_without_blocks(void) {
  const struct unit_test_group group = {"a good group", run_good_group};
  struct planned_counts counts[] = {
    {.before = 3, .after = 3},
    {.before = SIZE_MAX, .after = 3},
    {.before = 3, .after = SIZE_MAX},
    {.before = SIZE_MAX, .after = SIZE_MAX}
  };
  int results[4];
  for (size_t i = 0; i < 4; i++) {
    struct planned_counts *planned = &counts[i];
    results[i] = unit_test_run_groups(&group, 1, count_planned_blocks, &planned);
  }
  int failure_count = unit_test_report(GROUPS, results[0] == EXIT_SUCCESS, "a group passes with the same number of blocks");
  failure_count += unit_test_report(GROUPS, results[1] == EXIT_FAILURE, "a group fails when the number of blocks can't be found out before it");
  failure_count += unit_test_report(GROUPS, results[2] == EXIT_FAILURE, "a group fails when the number of blocks can't be found out after it");
  failure_count += unit_test_report(GROUPS, results[3] == EXIT_FAILURE, "a group fails when the number of blocks can't be found out at all");
  return failure_count;
}

/** {@inheritdoc} */
int run_open_files_unit_tests(void) {
  int failure_count = check_one_file();
  failure_count += check_two_files();
  failure_count += check_close_on_exec();
  failure_count += check_limits();
  failure_count += check_passing_file();
  failure_count += check_group_without_count();
  failure_count += check_group_without_blocks();
  if (failure_count > 0) {
    printf("%d checks of the open files failed.\n", failure_count);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
