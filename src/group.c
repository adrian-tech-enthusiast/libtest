#include <stdio.h>
#include <stdlib.h>
#include "../include/test.h"

/**
 * Ask the program how many blocks of memory are in use.
 *
 * @param unit_test_block_counter count_blocks
 *   The function that counts them; NULL when nobody does.
 * @param const void *context
 *   What the function gets.
 *
 * @return size_t
 *   The number of blocks; 0 when nobody counts them.
 */
static size_t blocks_in_use(unit_test_block_counter count_blocks, const void *context) {
  if (count_blocks == NULL) {
    return 0;
  }
  return count_blocks(context);
}

/**
 * Print the end of a group's line: how many blocks it left, or freed too many.
 *
 * @param size_t count_before
 *   The blocks in use before the group.
 * @param size_t count_after
 *   Those after it.
 */
static void print_blocks(size_t count_before, size_t count_after) {
  if (count_after < count_before) {
    size_t freed_count = count_before - count_after;
    printf("; blocks freed that it didn't take: %zu", freed_count);
  } else {
    size_t left_count = count_after - count_before;
    printf("; blocks left: %zu", left_count);
  }
}

/**
 * Run one group, and print its line.
 *
 * @param const struct unit_test_group *group
 *   The group.
 * @param unit_test_block_counter count_blocks
 *   The function that counts the blocks in use; may be NULL.
 * @param const void *context
 *   What the function gets.
 *
 * @return int
 *   0 when the group passed; otherwise 1.
 */
static int run_group(const struct unit_test_group *group, unit_test_block_counter count_blocks, const void *context) {
  if ((group->name == NULL) || (group->run == NULL)) {
    printf("[Failed] unit_test_run_groups(): a group has no name or no function.\n");
    return 1;
  }
  size_t count_before = blocks_in_use(count_blocks, context);
  int group_status = group->run();
  size_t count_after = blocks_in_use(count_blocks, context);

  int has_passed = (group_status == EXIT_SUCCESS) && (count_after == count_before);
  const char *mark = (has_passed == 1) ? "Passed" : "Failed";
  const char *result = (group_status == EXIT_SUCCESS) ? "every check passed" : "a check failed";
  printf("[%s] %s: %s", mark, group->name, result);
  if (count_blocks != NULL) {
    print_blocks(count_before, count_after);
  }
  printf(".\n");
  return (has_passed == 1) ? 0 : 1;
}

/** {@inheritdoc} */
int unit_test_run_groups(const struct unit_test_group *groups, size_t group_count, unit_test_block_counter count_blocks, const void *context) {
  if ((groups == NULL) || (group_count == 0)) {
    printf("[Failed] unit_test_run_groups(): there is no group to run.\n");
    return EXIT_FAILURE;
  }
  int status = EXIT_SUCCESS;
  for (size_t i = 0; i < group_count; i++) {
    int group_status = run_group(&groups[i], count_blocks, context);
    if (group_status != 0) {
      status = EXIT_FAILURE;
    }
  }
  return status;
}
