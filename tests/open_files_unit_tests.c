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
#include "open_files_unit_tests.h"
#include "system_wrapper.h"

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
 * A group whose checks pass and that opens and closes nothing.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_good_group(void) {
  return EXIT_SUCCESS;
}

/**
 * A group whose checks pass, but that makes the count of open files fail
 * after it has started.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_breaking_count_group(void) {
  system_wrapper_open_max(-1);
  return EXIT_SUCCESS;
}

/**
 * Check the count with a file opened and closed, and with a file above one
 * that was closed.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_open_and_close(void) {
  int before = unit_test_count_open_files();
  int failures = unit_test_report("unit_test_count_open_files()", (before >= 3), "the three standard streams are counted");
  FILE *stream = fopen("/dev/null", "rb");
  int opened = unit_test_count_open_files();
  failures += unit_test_report("unit_test_count_open_files()", (stream != NULL) && (opened == before + 1), "one more after fopen()");
  if (stream != NULL) {
    fclose(stream);
  }
  int closed = unit_test_count_open_files();
  failures += unit_test_report("unit_test_count_open_files()", (closed == before), "the same number as before after fclose()");

  FILE *first = fopen("/dev/null", "rb");
  FILE *second = fopen("/dev/null", "rb");
  if ((first == NULL) || (second == NULL)) {
    if (first != NULL) {
      fclose(first);
    }
    if (second != NULL) {
      fclose(second);
    }
    failures += unit_test_report("unit_test_count_open_files()", 0, "two files could be opened");
    return failures;
  }
  // The first file is closed, but the second one is above it and stays open.
  fclose(first);
  int above = unit_test_count_open_files();
  failures += unit_test_report("unit_test_count_open_files()", (above == before + 1), "a file above one that was closed is counted");
  fclose(second);
  int back = unit_test_count_open_files();
  failures += unit_test_report("unit_test_count_open_files()", (back == before), "the same number as before after both are closed");
  return failures;
}

/**
 * Check that a file counts that is closed when another program starts: fcntl() gives
 * 1 for it, and 0 for the others.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_close_on_exec(void) {
  int before = unit_test_count_open_files();
  int descriptor = open("/dev/null", O_RDONLY | O_CLOEXEC);
  int opened = unit_test_count_open_files();
  if (descriptor != -1) {
    close(descriptor);
  }
  return unit_test_report("unit_test_count_open_files()", (descriptor != -1) && (opened == before + 1), "a file that is closed when another program starts is counted");
}

/**
 * Check the count when sysconf() gives a small limit, the largest one, one
 * above it, 0, and one that can't be found out.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_limit(void) {
  int before = unit_test_count_open_files();
  int failures = 0;
  system_wrapper_open_max(3);
  int small = unit_test_count_open_files();
  system_wrapper_restore_open_max();
  failures += unit_test_report("unit_test_count_open_files()", (small == 3), "only the three standard streams are asked about");
  system_wrapper_open_max(MAX_DESCRIPTOR_LIMIT);
  int exact = unit_test_count_open_files();
  system_wrapper_restore_open_max();
  failures += unit_test_report("unit_test_count_open_files()", (exact == before), "a limit of 65536 asks about every file");
  system_wrapper_open_max(MAX_DESCRIPTOR_LIMIT + 1);
  size_t calls_before = system_wrapper_fcntl_calls();
  int above = unit_test_count_open_files();
  size_t call_count = system_wrapper_fcntl_calls() - calls_before;
  system_wrapper_restore_open_max();
  failures += unit_test_report("unit_test_count_open_files()", (above == before) && (call_count == (size_t)2 * MAX_DESCRIPTOR_LIMIT), "a limit above 65536 is cut to 65536, and the files are counted twice");
  system_wrapper_open_max(0);
  int none = unit_test_count_open_files();
  system_wrapper_restore_open_max();
  failures += unit_test_report("unit_test_count_open_files()", (none == -1), "a limit of 0 gives -1");
  system_wrapper_open_max(-1);
  int unknown = unit_test_count_open_files();
  system_wrapper_restore_open_max();
  failures += unit_test_report("unit_test_count_open_files()", (unknown == -1), "a limit that can't be found out gives -1");
  return failures;
}

/**
 * Check that a file that another thread has open for a moment doesn't count.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_passing_file(void) {
  int before = unit_test_count_open_files();
  system_wrapper_flicker(FREE_DESCRIPTOR, 1);
  int once = unit_test_count_open_files();
  int failures = unit_test_report("unit_test_count_open_files()", (once == before), "a file that is open during the first count only");
  // The eighth count and the ninth are without the file.
  system_wrapper_flicker(FREE_DESCRIPTOR, 8);
  int late = unit_test_count_open_files();
  failures += unit_test_report("unit_test_count_open_files()", (late == before), "a file that comes and goes during eight counts");

  system_wrapper_open_max(SMALL_LIMIT);
  system_wrapper_flicker(FREE_DESCRIPTOR, 100);
  size_t calls_before = system_wrapper_fcntl_calls();
  int never = unit_test_count_open_files();
  size_t call_count = system_wrapper_fcntl_calls() - calls_before;
  system_wrapper_flicker(FREE_DESCRIPTOR, 0);
  system_wrapper_restore_open_max();
  failures += unit_test_report("unit_test_count_open_files()", (never == -1) && (call_count == (size_t)10 * SMALL_LIMIT), "ten counts that never give the same number twice in a row give -1");
  return failures;
}

/**
 * Check that a group fails when the count of open files can't be found out,
 * even though its checks pass: before it, and after it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_group_without_count(void) {
  const struct unit_test_group groups[] = {
    {"a good group", run_good_group}
  };
  system_wrapper_open_max(-1);
  int result = unit_test_run_groups(groups, 1, NULL, NULL);
  system_wrapper_restore_open_max();
  int failures = unit_test_report("unit_test_run_groups()", (result == EXIT_FAILURE), "a group fails when the number of open files can't be found out before it");
  const struct unit_test_group breaking_groups[] = {
    {"a group that breaks the count", run_breaking_count_group}
  };
  result = unit_test_run_groups(breaking_groups, 1, NULL, NULL);
  system_wrapper_restore_open_max();
  failures += unit_test_report("unit_test_run_groups()", (result == EXIT_FAILURE), "a group fails when the number of open files can't be found out after it");
  return failures;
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
 *   The number of checks that failed.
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
  int failures = unit_test_report("unit_test_run_groups()", results[0] == EXIT_SUCCESS, "a group passes with the same number of blocks");
  failures += unit_test_report("unit_test_run_groups()", results[1] == EXIT_FAILURE, "a group fails when the number of blocks can't be found out before it");
  failures += unit_test_report("unit_test_run_groups()", results[2] == EXIT_FAILURE, "a group fails when the number of blocks can't be found out after it");
  failures += unit_test_report("unit_test_run_groups()", results[3] == EXIT_FAILURE, "a group fails when the number of blocks can't be found out at all");
  return failures;
}

/** {@inheritdoc} */
int run_open_files_unit_tests(void) {
  int failures = check_open_and_close();
  failures += check_close_on_exec();
  failures += check_limit();
  failures += check_passing_file();
  failures += check_group_without_count();
  failures += check_group_without_blocks();
  if (failures > 0) {
    printf("%d checks of the open files failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
