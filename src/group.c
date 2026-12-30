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
 *   counts the open files for it.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"
#include "check.h"

/**
 * The room for what a group's line says of its blocks or its files: a sentence without a number,
 * or one of less than 40 characters and a number.
 */
#define USE_SIZE 80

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
   * The open files; -1 when their number can't be found out.
   *
   * @var int file_count.
   */
  int file_count;
};

/**
 * Count what the program has in use now.
 *
 * @param unit_test_block_counter_function count_blocks
 *   The function that counts the blocks; NULL when nobody does.
 * @param const void *context
 *   What the function gets.
 *
 * @return struct resource_use
 *   The two numbers.
 */
static struct resource_use measure_use(unit_test_block_counter_function count_blocks, const void *context) {
  struct resource_use use = {.block_count = 0};
  if (count_blocks != NULL) {
    use.block_count = count_blocks(context);
  }
  use.file_count = unit_test_count_open_files();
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
 * @return int
 *   1 when both numbers are known, and the same as before; otherwise 0.
 */
static int is_same_use(const struct resource_use *before, const struct resource_use *after) {
  // Two numbers that can't be found out are the same one, and prove nothing.
  int is_known = before->file_count != -1 && before->block_count != SIZE_MAX;
  return is_known != 0 && after->file_count == before->file_count && after->block_count == before->block_count;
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
 * @param int count_before
 *   The files open before the group; -1 when the number can't be found out.
 * @param int count_after
 *   Those after it, or -1.
 */
static void describe_files(char part[USE_SIZE], int count_before, int count_after) {
  part[0] = '\0';
  if (count_before == -1 || count_after == -1) {
    (void)snprintf(part, USE_SIZE, "; the number of open files can't be found out"); // It fits.
    return;
  }
  if (count_after > count_before) {
    int left_count = count_after - count_before;
    (void)snprintf(part, USE_SIZE, "; files left open: %d", left_count); // It fits.
  }
  if (count_after < count_before) {
    int closed_count = count_before - count_after;
    (void)snprintf(part, USE_SIZE, "; files closed that it didn't open: %d", closed_count); // It fits.
  }
}

/**
 * Run one group, and print its line.
 *
 * @param const struct unit_test_group *group
 *   The group.
 * @param unit_test_block_counter_function count_blocks
 *   The function that counts the blocks in use; may be NULL.
 * @param const void *context
 *   What the function gets.
 *
 * @return int
 *   0 when the group passed; otherwise 1.
 */
static int run_group(const struct unit_test_group *group, unit_test_block_counter_function count_blocks, const void *context) {
  if (group->name == NULL || group->run == NULL) {
    printf("[Failed] unit_test_run_groups(): a group has no name or no function.\n");
    return unit_test_internal_fail();
  }
  struct resource_use before = measure_use(count_blocks, context);
  int group_status = group->run();
  struct resource_use after = measure_use(count_blocks, context);

  int has_passed = group_status == EXIT_SUCCESS && is_same_use(&before, &after);
  const char *mark = (has_passed != 0) ? "Passed" : "Failed";
  const char *result = (group_status == EXIT_SUCCESS) ? "every check passed" : "a check failed";
  char blocks[USE_SIZE] = "";
  char files[USE_SIZE];
  if (count_blocks != NULL) {
    describe_blocks(blocks, before.block_count, after.block_count);
  }
  describe_files(files, before.file_count, after.file_count);
  printf("[%s] %s: %s%s%s.\n", mark, group->name, result, blocks, files);
  unit_test_internal_write_out();
  return (has_passed != 0) ? 0 : 1;
}

/** {@inheritdoc} */
int unit_test_run_groups(const struct unit_test_group *groups, size_t group_count, unit_test_block_counter_function count_blocks, const void *context) {
  if (groups == NULL || group_count == 0) {
    printf("[Failed] unit_test_run_groups(): there is no group to run.\n");
    unit_test_internal_write_out();
    return EXIT_FAILURE;
  }
  int status = EXIT_SUCCESS;
  for (size_t i = 0; i < group_count; i++) {
    // The others run too, so that one run shows every group with a mistake.
    if (run_group(&groups[i], count_blocks, context) != 0) {
      status = EXIT_FAILURE;
    }
  }
  return status;
}
