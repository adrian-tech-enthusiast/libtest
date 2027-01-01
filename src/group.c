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
 * @file group.c
 * @brief Run the groups of a test program, and find what each one leaves behind. open_files.c
 *   counts the open files for it, and folder.c makes the folder of a group.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "check.h"
#include "folder.h"
#include "open_files.h"

/**
 * The room for what a group's line says of its blocks or its files: a sentence without a number,
 * or one of less than 40 characters and a number.
 */
#define USE_SIZE 80

/**
 * The room for what a group's line says of its checks: two sentences of less than 40 characters,
 * each with a number.
 */
#define CHECKS_SIZE 128

/**
 * What all groups of one call share.
 */
struct group_run {

  /**
   * The public function that runs them, for a line that belongs to no group.
   *
   * @var const char *function_name.
   */
  const char *function_name;

  /**
   * Whether the blocks of memory are counted.
   *
   * @var bool is_counting.
   */
  bool is_counting;

  /**
   * The function that counts the blocks; NULL when the caller gave none.
   *
   * @var unit_test_block_counter_function count_blocks.
   */
  unit_test_block_counter_function count_blocks;

  /**
   * What that function gets.
   *
   * @var const void *context.
   */
  const void *context;
};

/**
 * What the program has in use at one moment.
 */
struct resource_use {

  /**
   * The blocks of memory; 0 when nobody counts them, and SIZE_MAX when their number
   * can't be found out.
   *
   * @var size_t block_count.
   */
  size_t block_count;

  /**
   * The open files; SIZE_MAX when their number can't be found out.
   *
   * @var size_t file_count.
   */
  size_t file_count;
};

/**
 * Count what the program has in use now.
 *
 * @param const struct group_run *run
 *   Who counts the blocks.
 *
 * @return struct resource_use
 *   The two numbers.
 */
static struct resource_use measure_use(const struct group_run *run) {
  struct resource_use use = {.block_count = 0};
  if (run->is_counting) {
    // Without a function, nothing is proven, as with a number that can't be found out.
    use.block_count = (run->count_blocks == NULL) ? SIZE_MAX : run->count_blocks(run->context);
  }
  if (!unit_test_internal_can_count_files(&use.file_count)) {
    use.file_count = SIZE_MAX;
  }
  return use;
}

/**
 * Tell whether a group left everything as it was.
 *
 * @param const struct resource_use *before
 *   What was in use before the group.
 * @param const struct resource_use *after
 *   What was in use after it.
 *
 * @return bool
 *   true when both numbers are known, and the same as before; otherwise false.
 */
static bool is_same_use(const struct resource_use *before, const struct resource_use *after) {
  // Two numbers that can't be found out are the same one, and prove nothing.
  bool is_known = before->file_count != SIZE_MAX && before->block_count != SIZE_MAX;
  return is_known && after->file_count == before->file_count && after->block_count == before->block_count;
}

/**
 * Write the part of a group's line for its blocks: how many it left, freed too many, or
 * that the number can't be found out.
 *
 * @param char part[USE_SIZE]
 *   Receives it with a zero byte.
 * @param size_t count_before
 *   The blocks in use before the group; SIZE_MAX when the number can't be found out.
 * @param size_t count_after
 *   Those after it, or SIZE_MAX.
 */
static void describe_blocks(char part[USE_SIZE], size_t count_before, size_t count_after) {
  if (count_before == SIZE_MAX || count_after == SIZE_MAX) {
    (void)snprintf(part, USE_SIZE, "; the number of blocks can't be found out"); // It fits.
    return;
  }
  if (count_after < count_before) {
    size_t freed_count = count_before - count_after;
    (void)snprintf(part, USE_SIZE, "; blocks freed that it didn't take: %zu", freed_count); // It fits.
    return;
  }
  size_t left_count = count_after - count_before;
  (void)snprintf(part, USE_SIZE, "; blocks left: %zu", left_count); // It fits.
}

/**
 * Write the part of a group's line for its files: how many it left open, closed
 * that it didn't open, or that the number can't be found out. It is empty when the
 * counts are the same.
 *
 * @param char part[USE_SIZE]
 *   Receives it with a zero byte.
 * @param size_t count_before
 *   The files open before the group; SIZE_MAX when the number can't be found out.
 * @param size_t count_after
 *   Those after it, or SIZE_MAX.
 */
static void describe_files(char part[USE_SIZE], size_t count_before, size_t count_after) {
  part[0] = '\0';
  if (count_before == SIZE_MAX || count_after == SIZE_MAX) {
    (void)snprintf(part, USE_SIZE, "; the number of open files can't be found out"); // It fits.
    return;
  }
  if (count_after > count_before) {
    size_t left_count = count_after - count_before;
    (void)snprintf(part, USE_SIZE, "; files left open: %zu", left_count); // It fits.
  }
  if (count_after < count_before) {
    size_t closed_count = count_before - count_after;
    (void)snprintf(part, USE_SIZE, "; files closed that it didn't open: %zu", closed_count); // It fits.
  }
}

/**
 * Write the part of a group's line for its checks: that all passed, or how many failed, and how
 * many of these failures the group didn't give back.
 *
 * @param char part[CHECKS_SIZE]
 *   Receives it with a zero byte.
 * @param size_t given_count
 *   The failures that the group gave back.
 * @param size_t printed_count
 *   The failures that its checks printed.
 */
static void describe_checks(char part[CHECKS_SIZE], size_t given_count, size_t printed_count) {
  if (given_count == 0 && printed_count == 0) {
    (void)snprintf(part, CHECKS_SIZE, "every check passed"); // It fits.
    return;
  }
  if (printed_count > given_count) {
    size_t lost_count = printed_count - given_count;
    (void)snprintf(part, CHECKS_SIZE, "failed checks: %zu; failures that it didn't give back: %zu", printed_count, lost_count); // It fits.
    return;
  }

  // A group may give more than its checks printed, such as the failures of a program that it
  // started.
  (void)snprintf(part, CHECKS_SIZE, "failed checks: %zu", given_count); // It fits.
}

/**
 * What one group did.
 */
struct group_result {

  /**
   * The failures that the group gave back.
   *
   * @var size_t given_count.
   */
  size_t given_count;

  /**
   * The failures that its checks printed.
   *
   * @var size_t printed_count.
   */
  size_t printed_count;

  /**
   * Whether the group ended within a case.
   *
   * @var bool has_open_case.
   */
  bool has_open_case;

  /**
   * What was in use before the group.
   *
   * @var struct resource_use before.
   */
  struct resource_use before;

  /**
   * What was in use after it.
   *
   * @var struct resource_use after.
   */
  struct resource_use after;
};

/**
 * Print the line of a group that ran.
 *
 * @param const struct unit_test_group *group
 *   The group.
 * @param const struct group_run *run
 *   What all groups share.
 * @param const struct group_result *result
 *   What the group did.
 * @param const char *folder
 *   What is wrong with its folder, as a part of the line; an empty text when nothing is.
 *
 * @return size_t
 *   0 when the group passed; otherwise 1.
 */
static size_t print_group(const struct unit_test_group *group, const struct group_run *run, const struct group_result *result, const char *folder) {
  char checks[CHECKS_SIZE];
  char blocks[USE_SIZE] = "";
  char files[USE_SIZE];
  describe_checks(checks, result->given_count, result->printed_count);
  if (run->is_counting) {
    describe_blocks(blocks, result->before.block_count, result->after.block_count);
  }
  describe_files(files, result->before.file_count, result->after.file_count);
  bool are_checks_good = result->given_count == 0 && result->printed_count == 0 && !result->has_open_case;
  if (are_checks_good && folder[0] == '\0' && is_same_use(&result->before, &result->after)) {
    printf("[Passed] %s: %s%s%s.\n", group->name, checks, blocks, files);
    unit_test_internal_write_out();
    return 0;
  }
  const char *open_case = result->has_open_case ? "; it ended within a case" : "";
  printf("[Failed] %s: %s%s%s%s%s.\n", group->name, checks, blocks, files, folder, open_case);
  return unit_test_internal_fail();
}

/**
 * Run one group, and print its line.
 *
 * @param const struct unit_test_group *group
 *   The group.
 * @param const struct group_run *run
 *   What all groups share.
 *
 * @return size_t
 *   0 when the group passed; otherwise 1.
 */
static size_t run_group(const struct unit_test_group *group, const struct group_run *run) {
  if (group->name == NULL || group->run == NULL) {
    printf("[Failed] %s(): a group has no name or no function.\n", run->function_name);
    return unit_test_internal_fail();
  }
  char folder[UNIT_TEST_FOLDER_TEXT_SIZE] = "";
  if (group->folder != NULL && unit_test_internal_enter_folder(group->folder, folder) != 0) {
    // Its files would be written where the program is.
    printf("[Failed] %s: it didn't run, because %s.\n", group->name, folder);
    return unit_test_internal_fail();
  }
  struct group_result result = {.before = measure_use(run)};
  size_t printed_before = unit_test_internal_count_failures();
  result.given_count = group->run();
  result.printed_count = unit_test_internal_count_failures() - printed_before;

  // The name of its case may not stand before the line of the group, nor before the next checks.
  result.has_open_case = unit_test_internal_is_case_open();
  unit_test_end_case();
  result.after = measure_use(run);
  if (group->folder != NULL) {
    // The part of the line says what went wrong.
    (void)unit_test_internal_leave_folder(folder);
  }
  return print_group(group, run, &result, folder);
}

/**
 * Look at a run before its first group, and print a line for each thing that is wrong with it.
 * A case that is open ends here: its name would stand before the checks of every group, and the
 * first group would fail for a case that it didn't begin.
 *
 * @param const struct unit_test_group *groups
 *   The groups, or NULL.
 * @param size_t count
 *   The number of groups.
 * @param const struct group_run *run
 *   What all of them share.
 *
 * @return int
 *   EXIT_SUCCESS when nothing is wrong; otherwise EXIT_FAILURE.
 */
static int begin_run(const struct unit_test_group *groups, size_t count, const struct group_run *run) {
  int status = EXIT_SUCCESS;
  if (unit_test_internal_is_case_open()) {
    const struct unit_test_line_start *start = unit_test_internal_start_line();
    printf("[Failed] %s%s%s(): it began within a case.\n", start->case_name, start->case_end, run->function_name);
    unit_test_internal_write_out(); // The first group can crash.
    unit_test_end_case();
    status = EXIT_FAILURE;
  }
  if (groups == NULL || count == 0) {
    printf("[Failed] %s(): there is no group to run.\n", run->function_name);
    status = EXIT_FAILURE;
  }
  return status;
}

/**
 * Run the groups one after the other.
 *
 * @param const struct unit_test_group *groups
 *   The groups, or NULL.
 * @param size_t count
 *   The number of groups.
 * @param const struct group_run *run
 *   What all of them share.
 *
 * @return int
 *   EXIT_SUCCESS when every group passed; otherwise EXIT_FAILURE.
 */
static int run_groups(const struct unit_test_group *groups, size_t count, const struct group_run *run) {
  size_t printed_before = unit_test_internal_count_failures();
  int status = begin_run(groups, count, run);
  size_t group_count = (groups == NULL) ? 0 : count;
  for (size_t i = 0; i < group_count; i++) {
    // The others run too, so that one run shows every group with a mistake.
    if (run_group(&groups[i], run) != 0) {
      status = EXIT_FAILURE;
    }
  }

  // A group around this run learns only the exit code, so the run counts as one failure for it.
  size_t printed_count = unit_test_internal_count_failures() - printed_before;
  unit_test_internal_take_back_failures(printed_count);
  if (status != EXIT_SUCCESS) {
    unit_test_internal_add_failure();
  }
  return status;
}

/** {@inheritdoc} */
int unit_test_run_groups(const struct unit_test_group *groups, size_t count) {
  const struct group_run run = {.function_name = "unit_test_run_groups", .is_counting = false};
  return run_groups(groups, count, &run);
}

/** {@inheritdoc} */
int unit_test_run_counted_groups(const struct unit_test_group *groups, size_t count, unit_test_block_counter_function count_blocks, const void *context) {
  const struct group_run run = {.function_name = "unit_test_run_counted_groups", .is_counting = true, .count_blocks = count_blocks, .context = context};
  return run_groups(groups, count, &run);
}
