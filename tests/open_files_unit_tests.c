#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "open_files_unit_tests.h"
#include "system_wrapper.h"

/**
 * The largest number of file numbers that unit_test_count_open_files() asks
 * about, however large the limit of the system is.
 */
#define MAX_DESCRIPTOR_LIMIT 65536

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
 * Check the count when sysconf() gives a small limit, the largest one, one
 * above it, and one that can't be found out.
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
  int above = unit_test_count_open_files();
  system_wrapper_restore_open_max();
  failures += unit_test_report("unit_test_count_open_files()", (above == before), "a limit above 65536 is cut to 65536");
  system_wrapper_open_max(-1);
  int unknown = unit_test_count_open_files();
  system_wrapper_restore_open_max();
  failures += unit_test_report("unit_test_count_open_files()", (unknown == -1), "a limit that can't be found out gives -1");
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

/** {@inheritdoc} */
int run_open_files_unit_tests(void) {
  int failures = check_open_and_close();
  failures += check_limit();
  failures += check_group_without_count();
  if (failures > 0) {
    printf("%d checks of the open files failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
