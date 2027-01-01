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
 * @file group_unit_tests.c
 * @brief The tests of the failures that a group has to give back. The lines of such groups are in
 *   failures_main.c.
 */

#include <stdlib.h>
#include "../include/test.h"
#include "../src/check.h"
#include "group_unit_tests.h"
#include "kept_output.h"

/**
 * What the lines of these checks start with.
 */
#define GROUPS "unit_test_run_groups()"

/**
 * The room for the lines of some groups.
 */
#define TEXT_SIZE 1024

/**
 * Run a group whose checks pass.
 *
 * @return size_t
 *   0.
 */
static size_t run_good_group(void) {
  return 0;
}

/**
 * Run a group that gives a failure for which no check has printed a line.
 *
 * @return size_t
 *   1.
 */
static size_t run_silent_group(void) {
  return 1;
}

/**
 * Run a group with a check that fails, and that keeps the failure to itself.
 *
 * @return size_t
 *   0.
 */
static size_t run_forgetful_group(void) {
  (void)unit_test_int("a check that fails", 1, 2); // The mistake that the library has to find.
  return 0;
}

/**
 * Check that a failure is counted when its line is printed, that a check which passes isn't, and
 * that a test can take back what it made fail on purpose.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_counted_checks(void) {
  size_t count_before = unit_test_internal_count_failures();
  struct kept_output output;
  kept_output_start(&output);
  size_t result = unit_test_text("a text", "a", "b");
  size_t failed_count = unit_test_internal_count_failures() - count_before;
  result += unit_test_text("a text", "a", "a");
  size_t passed_count = unit_test_internal_count_failures() - count_before;
  char text[TEXT_SIZE];
  kept_output_end(&output, text, sizeof(text));
  size_t taken_count = unit_test_internal_count_failures() - count_before;
  size_t failure_count = unit_test_report("a check", "it fails once", result == 1);
  failure_count += unit_test_size("the failures: a check that fails is counted", failed_count, 1);
  failure_count += unit_test_size("the failures: a check that passes isn't counted", passed_count, 1);
  return failure_count + unit_test_size("the failures: what a test made fail on purpose is taken back", taken_count, 0);
}

/**
 * Run groups, and tell how many failures were printed for the group around them.
 *
 * @param const struct unit_test_group *groups
 *   The groups; NULL for none.
 * @param size_t count
 *   Their number.
 * @param char *text
 *   Receives their lines: TEXT_SIZE bytes.
 *
 * @return size_t
 *   The number of printed failures.
 */
static size_t count_printed_failures(const struct unit_test_group *groups, size_t count, char *text) {
  size_t count_before = unit_test_internal_count_failures();
  struct kept_output output;
  kept_output_start(&output);

  // The lines say whether the groups failed.
  (void)unit_test_run_groups(groups, count);
  size_t printed_count = unit_test_internal_count_failures() - count_before;
  kept_output_end(&output, text, TEXT_SIZE);
  return printed_count;
}

/**
 * Check what a run of groups counts for the group around it: nothing when every group passes, and
 * one failure when one fails, however many lines the run printed. The group around it learns only
 * the exit code, and a test that forgets the exit code is found too.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_counted_groups(void) {
  const struct unit_test_group good_group = {"a good group", run_good_group, NULL};
  const struct unit_test_group silent_group = {"a silent group", run_silent_group, NULL};
  const struct unit_test_group forgetful_group = {"a forgetful group", run_forgetful_group, NULL};
  const struct unit_test_group missing_group = {.name = NULL};
  const struct unit_test_group lost_group = {"a group without its folder", run_good_group, "no-such-folder"};
  char text[TEXT_SIZE];
  size_t printed_count = count_printed_failures(&good_group, 1, text);
  size_t failure_count = unit_test_size(GROUPS ": a group that passes counts nothing", printed_count, 0);
  printed_count = count_printed_failures(&silent_group, 1, text);
  failure_count += unit_test_size(GROUPS ": the line of a group that fails is counted", printed_count, 1);
  failure_count += unit_test_text("the line of a silent group", text, "[Failed] a silent group: failed checks: 1.\n");
  printed_count = count_printed_failures(&forgetful_group, 1, text);
  failure_count += unit_test_size(GROUPS ": the line of a check and the one of its group are one failure", printed_count, 1);
  failure_count += unit_test_text("the lines of a forgetful group", text, "[Failed] a check that fails: it is 1, and 2 is expected.\n[Failed] a forgetful group: failed checks: 1; failures that it didn't give back: 1.\n");
  const struct unit_test_group three_groups[] = {silent_group, good_group, forgetful_group};
  printed_count = count_printed_failures(three_groups, 3, text);
  failure_count += unit_test_size(GROUPS ": a run with two groups that fail is one failure", printed_count, 1);
  printed_count = count_printed_failures(NULL, 1, text);
  failure_count += unit_test_size(GROUPS ": the line without a group is counted", printed_count, 1);
  printed_count = count_printed_failures(&lost_group, 1, text);
  failure_count += unit_test_size(GROUPS ": the line of a group that didn't run is counted", printed_count, 1);
  printed_count = count_printed_failures(&missing_group, 1, text);
  failure_count += unit_test_size(GROUPS ": the line of a group with only zeros is counted", printed_count, 1);
  return failure_count + unit_test_text("the line of a group with only zeros", text, "[Failed] unit_test_run_groups(): a group has no name or no function.\n");
}

/**
 * Run a group that fails, and give the failure of the run back from its exit code.
 *
 * @return size_t
 *   1.
 */
static size_t run_group_around_run(void) {
  const struct unit_test_group silent_group = {"a silent group", run_silent_group, NULL};
  int status = unit_test_run_groups(&silent_group, 1);
  return (status == EXIT_SUCCESS) ? 0 : 1;
}

/**
 * Run a group that fails, and make a check of the exit code: the run has counted its failure,
 * and the check prints a second one.
 *
 * @return size_t
 *   1.
 */
static size_t run_group_with_checked_run(void) {
  const struct unit_test_group silent_group = {"a silent group", run_silent_group, NULL};
  int status = unit_test_run_groups(&silent_group, 1);
  return unit_test_int("the exit code of the run", status, EXIT_SUCCESS);
}

/**
 * Check the two ways in which a group gives the failure of its run back: from the exit code,
 * which is right, and with a check of the exit code, which counts the run twice.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_groups_around_runs(void) {
  const struct unit_test_group outer_group = {"a group around a run", run_group_around_run, NULL};
  const struct unit_test_group checking_group = {"a group that checks the exit code", run_group_with_checked_run, NULL};
  char text[TEXT_SIZE];
  size_t printed_count = count_printed_failures(&outer_group, 1, text);
  size_t failure_count = unit_test_size(GROUPS ": a group around a run that fails is one failure", printed_count, 1);
  failure_count += unit_test_text("the lines of a group around a run", text, "[Failed] a silent group: failed checks: 1.\n[Failed] a group around a run: failed checks: 1.\n");
  printed_count = count_printed_failures(&checking_group, 1, text);
  failure_count += unit_test_size(GROUPS ": a group that checks the exit code is one failure too", printed_count, 1);
  return failure_count + unit_test_text("the lines of a group that checks the exit code", text, "[Failed] a silent group: failed checks: 1.\n[Failed] the exit code of the run: it is 1, and 0 is expected.\n[Failed] a group that checks the exit code: failed checks: 2; failures that it didn't give back: 1.\n");
}

/**
 * Check a run that begins within a case: it fails with a line that has the name of the case, the
 * case ends, and the group in it isn't blamed.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_run_within_case(void) {
  const struct unit_test_group good_group = {"a good group", run_good_group, NULL};
  size_t count_before = unit_test_internal_count_failures();
  struct kept_output output;
  kept_output_start(&output);
  unit_test_begin_numbered_case("a row", 3);
  int status = unit_test_run_groups(&good_group, 1);
  size_t printed_count = unit_test_internal_count_failures() - count_before;
  size_t result = unit_test_int("a check behind the run", 1, 1);
  char text[TEXT_SIZE];
  kept_output_end(&output, text, sizeof(text));
  unit_test_begin_case("a run within a case");
  size_t failure_count = unit_test_int("it fails", status, EXIT_FAILURE);
  failure_count += unit_test_size("it is one failure", printed_count, 1);
  failure_count += unit_test_size("the check behind it passes", result, 0);
  failure_count += unit_test_text("its lines", text, "[Failed] a row 3: unit_test_run_groups(): it began within a case.\n[Passed] a good group: every check passed.\n[Passed] a check behind the run.\n");
  unit_test_end_case();
  return failure_count;
}

/**
 * Check that a run of groups leaves the failures that were counted before it.
 *
 * @return size_t
 *   How many checks failed.
 */
static size_t check_earlier_failures(void) {
  const struct unit_test_group silent_group = {"a silent group", run_silent_group, NULL};
  size_t count_before = unit_test_internal_count_failures();
  struct kept_output output;
  kept_output_start(&output);
  (void)unit_test_int("a check before the run", 1, 2); // The failure that has to stay.

  // The count says whether the run failed.
  (void)unit_test_run_groups(&silent_group, 1);
  size_t counted = unit_test_internal_count_failures() - count_before;
  char text[TEXT_SIZE];
  kept_output_end(&output, text, sizeof(text));
  return unit_test_size(GROUPS ": a failure from before a run stays counted", counted, 2);
}

/** {@inheritdoc} */
size_t run_group_unit_tests(void) {
  size_t failure_count = check_counted_checks();
  failure_count += check_counted_groups();
  failure_count += check_groups_around_runs();
  failure_count += check_run_within_case();
  return failure_count + check_earlier_failures();
}
