#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/test.h"
#include "damaged_unit_tests.h"
#include "system_wrapper.h"

/**
 * The most copies that the recording reader keeps.
 */
#define MAX_RECORDED 40

/**
 * One copy as the recording reader saw it.
 */
struct recorded_copy {

  /**
   * How many bytes the copy has.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The bytes of the copy, up to four: the longest copy of a text of 3 bytes.
   *
   * @var char bytes[4].
   */
  char bytes[4];
};

/**
 * Every copy that the recording reader saw, in the order it saw them.
 */
struct recorded_calls {

  /**
   * How many copies were seen.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The copies, in order.
   *
   * @var struct recorded_copy copies[MAX_RECORDED].
   */
  struct recorded_copy copies[MAX_RECORDED];
};

/**
 * Count the calls, and take every copy.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   A size_t count of the calls, or NULL.
 *
 * @return int
 *   Always 0.
 */
static int count_calls(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  if (context != NULL) {
    size_t *count = context;
    (*count)++;
  }
  return 0;
}

/**
 * Keep a copy of each text that it is given.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   A struct recorded_calls.
 *
 * @return int
 *   Always 0.
 */
static int record_copy(const char *text, size_t length, void *context) {
  struct recorded_calls *recorded = context;
  if (recorded->count < MAX_RECORDED) {
    struct recorded_copy *copy = &recorded->copies[recorded->count];
    copy->length = length;
    size_t kept_length = (length < sizeof(copy->bytes)) ? length : sizeof(copy->bytes);
    memcpy(copy->bytes, text, kept_length);
    recorded->count++;
  }
  return 0;
}

/**
 * Tell whether one copy was seen.
 *
 * @param const struct recorded_calls *recorded
 *   The copies seen.
 * @param const char *expected
 *   The bytes of the copy wanted.
 * @param size_t expected_length
 *   How many bytes it has.
 *
 * @return int
 *   1 when the copy was seen; otherwise 0.
 */
static int has_copy(const struct recorded_calls *recorded, const char *expected, size_t expected_length) {
  for (size_t i = 0; i < recorded->count; i++) {
    const struct recorded_copy *copy = &recorded->copies[i];
    if ((copy->length == expected_length) && (memcmp(copy->bytes, expected, expected_length) == 0)) {
      return 1;
    }
  }
  return 0;
}

/**
 * What one copy is, for fail_one_copy().
 */
struct single_failure {

  /**
   * The bytes that fail.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * How many bytes they are.
   *
   * @var size_t expected_length.
   */
  size_t expected_length;

  /**
   * The number of the call that fails, counted from 1. A copy can be made by
   * two kinds of damage, so the number tells them apart.
   *
   * @var size_t fail_call.
   */
  size_t fail_call;

  /**
   * How many calls have been seen.
   *
   * @var size_t calls_seen.
   */
  size_t calls_seen;
};

/**
 * Fail only when the copy is the one named by the context.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   A struct single_failure, with the bytes and length that fail.
 *
 * @return int
 *   1 when the copy is the one named; otherwise 0.
 */
static int fail_one_copy(const char *text, size_t length, void *context) {
  struct single_failure *failure = context;
  failure->calls_seen++;
  if (failure->calls_seen != failure->fail_call) {
    return 0;
  }
  if (length != failure->expected_length) {
    return 0;
  }
  return (memcmp(text, failure->expected, length) == 0) ? 1 : 0;
}

/**
 * Check the number of calls for a text of 3 bytes, counted by hand: 3 shorter
 * beginnings, 3 times 8 replacements, 3 omissions, 3 duplications and the text
 * as it is, which is 34. An empty text has only the text as it is.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_call_counts(void) {
  size_t count = 0;
  int result = unit_test_damaged_texts("a text of 3 bytes", "abc", 3, count_calls, &count);
  int failures = unit_test_report("unit_test_damaged_texts()", (count == 34), "34 calls for a text of 3 bytes");
  failures += unit_test_report("unit_test_damaged_texts()", (result == 0), "a good reader passes");
  count = 0;
  result = unit_test_damaged_texts("an empty text", "", 0, count_calls, &count);
  failures += unit_test_report("unit_test_damaged_texts()", (count == 1), "1 call for an empty text");
  failures += unit_test_report("unit_test_damaged_texts()", (result == 0), "an empty text passes");
  count = 0;
  result = unit_test_damaged_texts("an empty text with no pointer", NULL, 0, count_calls, &count);
  failures += unit_test_report("unit_test_damaged_texts()", (count == 1), "1 call for a NULL text of length 0");
  failures += unit_test_report("unit_test_damaged_texts()", (result == 0), "a NULL text of length 0 passes");
  return failures;
}

/**
 * Compare the block of a copy with its length: the copy is the last block that the
 * library asked for.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   Not used.
 *
 * @return int
 *   0 when the block has no byte more than the copy; otherwise 1.
 */
static int compare_block(const char *text, size_t length, void *context) {
  (void)text;
  (void)context;
  size_t block_size = system_wrapper_malloc_size();
  return block_size != length;
}

/**
 * Check that each copy has a block of exactly its length. With a byte more, a sanitizer
 * wouldn't see a reader that looks one byte too far.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_exact_blocks(void) {
  int result = unit_test_damaged_texts("the blocks", "abc", 3, compare_block, NULL);
  return unit_test_report("unit_test_damaged_texts()", (result == 0), "each copy has a block of its exact length");
}

/**
 * One copy that has to have been seen, and what it shows.
 */
struct seen_copy_case {

  /**
   * The bytes of the copy.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * How many bytes it has.
   *
   * @var size_t expected_length.
   */
  size_t expected_length;

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The copies of a text of 3 bytes that have to have been seen.
 */
static const struct seen_copy_case seen_copy_cases[] = {
  {"", 0, "the beginning of 0 bytes"},
  {"a", 1, "the beginning of 1 byte"},
  {"ab", 2, "the beginning of 2 bytes"},
  {"9bc", 3, "a replacement at the first byte"},
  {"a9c", 3, "a replacement at a middle byte"},
  {"ab9", 3, "a replacement at the last byte"},
  {"bc", 2, "an omission at the first byte"},
  {"ac", 2, "an omission at a middle byte"},
  {"ab", 2, "an omission at the last byte"},
  {"aabc", 4, "a duplication at the first byte"},
  {"abbc", 4, "a duplication at a middle byte"},
  {"abcc", 4, "a duplication at the last byte"}
};

/**
 * Check that each kind of damage is given at the first, a middle and the last
 * byte, and that the text as it is comes last.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_each_damage(void) {
  struct recorded_calls recorded = {0};
  int result = unit_test_damaged_texts("each kind of damage", "abc", 3, record_copy, &recorded);
  int failures = unit_test_report("unit_test_damaged_texts()", (result == 0), "the recording reader passes");
  failures += unit_test_report("unit_test_damaged_texts()", (recorded.count == 34), "34 copies were recorded");
  for (size_t i = 0; i < sizeof(seen_copy_cases) / sizeof(seen_copy_cases[0]); i++) {
    const struct seen_copy_case *line = &seen_copy_cases[i];
    int was_seen = has_copy(&recorded, line->expected, line->expected_length);
    failures += unit_test_report("unit_test_damaged_texts()", (was_seen == 1), line->name);
  }
  const struct recorded_copy *last = &recorded.copies[recorded.count - 1];
  int is_last_original = (last->length == 3) && (memcmp(last->bytes, "abc", 3) == 0);
  failures += unit_test_report("unit_test_damaged_texts()", (is_last_original == 1), "the text as it is comes last");
  return failures;
}

/**
 * One copy that fails, and what it shows.
 */
struct failing_copy_case {

  /**
   * The copy that fails.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * How many bytes it has.
   *
   * @var size_t expected_length.
   */
  size_t expected_length;

  /**
   * The number of the call that fails, counted from 1.
   *
   * @var size_t fail_call.
   */
  size_t fail_call;

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The copies that fail one at a time, at the first, a middle and the last byte.
 */
static const struct failing_copy_case failing_copy_cases[] = {
  {"", 0, 1, "a shorter beginning of 0 bytes"},
  {"a", 1, 2, "a shorter beginning of 1 byte"},
  {"ab", 2, 3, "a shorter beginning of 2 bytes"},
  {"9bc", 3, 10, "a replacement at the first byte"},
  {"a9c", 3, 18, "a replacement at a middle byte"},
  {"ab9", 3, 26, "a replacement at the last byte"},
  {"bc", 2, 28, "an omission at the first byte"},
  {"ac", 2, 29, "an omission at a middle byte"},
  {"ab", 2, 30, "an omission at the last byte"},
  {"aabc", 4, 31, "a duplication at the first byte"},
  {"abbc", 4, 32, "a duplication at a middle byte"},
  {"abcc", 4, 33, "a duplication at the last byte"},
  {"abc", 3, 34, "the text as it is"}
};

/**
 * Check which call has which copy: the reader fails only when the call with that
 * number has these bytes. failures_main.c shows the line that a call prints.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_one_failure(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(failing_copy_cases) / sizeof(failing_copy_cases[0]); i++) {
    const struct failing_copy_case *line = &failing_copy_cases[i];
    struct single_failure failure = {line->expected, line->expected_length, line->fail_call, 0};
    int result = unit_test_damaged_texts("one failure", "abc", 3, fail_one_copy, &failure);
    failures += unit_test_report("unit_test_damaged_texts()", (result == 1), line->name);
  }
  return failures;
}

/**
 * Fail every copy, with a return other than 1.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   Not used.
 *
 * @return int
 *   Always 2.
 */
static int fail_every_copy(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  (void)context;
  return 2;
}

/**
 * Check that more than ten failures are all counted, and that ten lines are
 * not mistaken for the total. For a text of 2 bytes there are 2 shorter
 * beginnings, 2 times 8 replacements, 2 omissions, 2 duplications and the text
 * as it is: 23 failures.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_more_than_ten_failures(void) {
  int result = unit_test_damaged_texts("more than ten failures", "ab", 2, fail_every_copy, NULL);
  int failures = unit_test_report("unit_test_damaged_texts()", (result == 23), "23 failures for a text of 2 bytes");
  return failures;
}

/**
 * Check that no memory for a copy stops the run with one failure, at each of
 * the five kinds of copy. The numbers name the call of malloc(): the first 3
 * are the shorter beginnings, then the replacements, the omissions, the
 * duplications and the text as it is.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_memory(void) {
  const size_t failing_calls[] = {1, 4, 28, 31, 34};
  int failures = 0;
  for (size_t i = 0; i < sizeof(failing_calls) / sizeof(failing_calls[0]); i++) {
    size_t count = 0;
    system_wrapper_fail_nth_malloc(failing_calls[i]);
    int result = unit_test_damaged_texts("no memory", "abc", 3, count_calls, &count);
    system_wrapper_fail_nth_malloc(0);
    failures += unit_test_report("unit_test_damaged_texts()", (result == 1), "no memory gives one failure");
    failures += unit_test_report("unit_test_damaged_texts()", (count < 34), "no memory stops the run");
  }
  return failures;
}

/**
 * Check that a missing pointer gives one failure and no call to the reader.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_null_arguments(void) {
  size_t count = 0;
  int result = unit_test_damaged_texts(NULL, "abc", 3, count_calls, &count);
  int failures = unit_test_report("unit_test_damaged_texts()", (result == 1), "a NULL label");
  result = unit_test_damaged_texts("a NULL reader", "abc", 3, NULL, &count);
  failures += unit_test_report("unit_test_damaged_texts()", (result == 1), "a NULL reader");
  result = unit_test_damaged_texts("a NULL text", NULL, 3, count_calls, &count);
  failures += unit_test_report("unit_test_damaged_texts()", (result == 1), "a NULL text with a length");
  failures += unit_test_report("unit_test_damaged_texts()", (count == 0), "the reader was not called");
  return failures;
}

/**
 * The room for a copy in read_line(), with bytes left behind it.
 */
#define LINE_ROOM 8

/**
 * Look for the line end of a text, as the reader of a file does. The text stands in a
 * larger block here, with line ends behind it: a search that goes too far finds one of
 * them, in memory that is the test's own.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   How many bytes behind the text the search goes, a size_t: 0 when it is right.
 *
 * @return int
 *   1 when a byte behind the text was taken for its line end; otherwise 0.
 */
static int read_line(const char *text, size_t length, void *context) {
  const size_t *bytes_too_far = context;
  char block[LINE_ROOM];
  memset(block, '\n', sizeof(block));
  memcpy(block, text, length);
  size_t search_end = length + *bytes_too_far;
  size_t line_end = 0;
  while ((line_end < search_end) && (block[line_end] != '\n')) {
    line_end++;
  }
  return (line_end >= length) && (line_end < search_end);
}

/**
 * Check that the damaged copies find a mistake that the right text doesn't: a search
 * that goes one byte too far. For "id\n", these copies have no line end: 3 shorter
 * beginnings, the 7 with another last byte, and the one without it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_planted_mistake(void) {
  size_t bytes_too_far = 0;
  int result = unit_test_damaged_texts("a right search", "id\n", 3, read_line, &bytes_too_far);
  int failures = unit_test_report("unit_test_damaged_texts()", (result == 0), "a right reader passes");
  bytes_too_far = 1;
  int right_text_result = read_line("id\n", 3, &bytes_too_far);
  failures += unit_test_report("unit_test_damaged_texts()", (right_text_result == 0), "the right text doesn't show the mistake");
  result = unit_test_damaged_texts("a search that goes too far", "id\n", 3, read_line, &bytes_too_far);
  failures += unit_test_report("unit_test_damaged_texts()", (result == 11), "the 11 copies without a line end show it");
  return failures;
}

/** {@inheritdoc} */
int run_damaged_unit_tests(void) {
  int failures = check_call_counts();
  failures += check_exact_blocks();
  failures += check_each_damage();
  failures += check_one_failure();
  failures += check_more_than_ten_failures();
  failures += check_missing_memory();
  failures += check_null_arguments();
  failures += check_planted_mistake();
  if (failures > 0) {
    printf("%d checks failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
