#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/test.h"

/**
 * The next smaller number than 0.5 for a float.
 */
#define BELOW_HALF (0.5F - (FLT_EPSILON / 4))

/**
 * Two numbers and a tolerance. A float holds each of them.
 */
struct value_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number to check.
   *
   * @var float actual.
   */
  float actual;

  /**
   * What it has to be.
   *
   * @var float expected.
   */
  float expected;

  /**
   * The largest difference that passes.
   *
   * @var float tolerance.
   */
  float tolerance;
};

/**
 * Two arrays, how many numbers of them are compared, and a tolerance.
 */
struct array_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The numbers to check.
   *
   * @var const double *actual.
   */
  const double *actual;

  /**
   * What they have to be.
   *
   * @var const double *expected.
   */
  const double *expected;

  /**
   * How many of them are compared.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The largest difference that passes; 0 where only the bits are compared.
   *
   * @var double tolerance.
   */
  double tolerance;
};

/**
 * Two arrays of floats, and how many numbers of them are compared.
 */
struct float_array_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * One array.
   *
   * @var const float *first.
   */
  const float *first;

  /**
   * The other array.
   *
   * @var const float *second.
   */
  const float *second;

  /**
   * How many of them are compared.
   *
   * @var size_t count.
   */
  size_t count;
};

/**
 * Two texts.
 */
struct text_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text to check, or NULL.
   *
   * @var const char *actual.
   */
  const char *actual;

  /**
   * What it has to be, or NULL.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * What two streams hold.
 */
struct stream_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The bytes of the first stream.
   *
   * @var const char *first.
   */
  const char *first;

  /**
   * How many they are.
   *
   * @var size_t first_length.
   */
  size_t first_length;

  /**
   * The bytes of the second stream.
   *
   * @var const char *second.
   */
  const char *second;

  /**
   * How many they are.
   *
   * @var size_t second_length.
   */
  size_t second_length;
};

/**
 * The numbers for the three functions that compare one. None of them is infinite.
 */
static const struct value_case value_cases[] = {
  {"the same number", 2.5F, 2.5F, 0},
  {"the next number", 1 + FLT_EPSILON, 1, 0},
  {"larger by the tolerance", 2.5F, 2, 0.5F},
  {"smaller by the tolerance", 1.5F, 2, 0.5F},
  {"larger by more than the tolerance", 2.5F, 2, BELOW_HALF},
  {"smaller by more than the tolerance", 1.5F, 2, BELOW_HALF},
  {"0.0 and -0.0", 0.0F, -0.0F, 0},
  {"not a number, expected", NAN, NAN, 0},
  {"not a number, expected with the other sign", -NAN, NAN, 0},
  {"not a number, not expected", NAN, 1, FLT_MAX},
  {"a number in place of not a number", 1, NAN, FLT_MAX},
  {"a tolerance of -0.0", 2.5F, 2.5F, -0.0F},
  {"a negative tolerance", 2.5F, 2.5F, -0.5F},
  {"a tolerance that is not a number", 2.5F, 2.5F, NAN},
  {NULL, 2.5F, 2.5F, 0},
};

/**
 * The same with an infinity in each case. Every type prints the same text for them.
 */
static const struct value_case infinity_cases[] = {
  {"an infinity, expected", INFINITY, INFINITY, 0},
  {"the other infinity", INFINITY, -INFINITY, 1024},
  {"an infinity, not expected", INFINITY, 1, 1024},
  {"a number in place of an infinity", 1, INFINITY, 1024},
  {"an infinite tolerance", 2.5F, 2.5F, INFINITY},
};

/**
 * Print what a function returned, below the line that it printed.
 *
 * @param int result
 *   What it returned.
 */
static void show(int result) {
  printf("  %d\n", result);
}

/**
 * Report a check that passed, one that failed, and two without a text.
 */
static void show_reports(void) {
  printf("unit_test_report()\n");
  int result = unit_test_report("example_add()", 1, "two numbers");
  show(result);
  result = unit_test_report("example_add()", -1, "any number but 0 has passed");
  show(result);
  result = unit_test_report("example_add()", 0, "a sum that is too large");
  show(result);
  result = unit_test_report(NULL, 1, "no subject");
  show(result);
  result = unit_test_report("example_add()", 1, NULL);
  show(result);
}

/**
 * Compare the numbers of a table as doubles.
 *
 * @param const struct value_case *cases
 *   The table.
 * @param size_t case_count
 *   How many cases it has.
 */
static void show_doubles(const struct value_case *cases, size_t case_count) {
  for (size_t i = 0; i < case_count; i++) {
    const struct value_case *line = &cases[i];
    int result = unit_test_value(line->name, (double)line->actual, (double)line->expected, (double)line->tolerance);
    show(result);
  }
}

/**
 * Compare the numbers of a table as floats.
 *
 * @param const struct value_case *cases
 *   The table.
 * @param size_t case_count
 *   How many cases it has.
 */
static void show_floats(const struct value_case *cases, size_t case_count) {
  for (size_t i = 0; i < case_count; i++) {
    const struct value_case *line = &cases[i];
    int result = unit_test_valuef(line->name, line->actual, line->expected, line->tolerance);
    show(result);
  }
}

/**
 * Compare the numbers of a table as long doubles.
 *
 * @param const struct value_case *cases
 *   The table.
 * @param size_t case_count
 *   How many cases it has.
 */
static void show_long_doubles(const struct value_case *cases, size_t case_count) {
  for (size_t i = 0; i < case_count; i++) {
    const struct value_case *line = &cases[i];
    int result = unit_test_valuel(line->name, (long double)line->actual, (long double)line->expected, (long double)line->tolerance);
    show(result);
  }
}

/**
 * Compare the numbers of both tables, as each of the three types.
 */
static void show_values(void) {
  size_t case_count = sizeof(value_cases) / sizeof(value_cases[0]);
  size_t infinity_count = sizeof(infinity_cases) / sizeof(infinity_cases[0]);
  printf("\nunit_test_value()\n");
  show_doubles(value_cases, case_count);
  show_doubles(infinity_cases, infinity_count);
  int result = unit_test_value("the last digit of a double", 1 + DBL_EPSILON, 1, 0);
  show(result);
  result = unit_test_value("a difference that is too large for a double", DBL_MAX, -DBL_MAX, DBL_MAX);
  show(result);

  printf("\nunit_test_valuef()\n");
  show_floats(value_cases, case_count);
  show_floats(infinity_cases, infinity_count);
  result = unit_test_valuef("a difference that is too large for a float", FLT_MAX, -FLT_MAX, FLT_MAX);
  show(result);

  printf("\nunit_test_valuel()\n");
  show_long_doubles(value_cases, case_count);
  // Valgrind has no infinite long double. A double prints the same lines there.
  if (getenv("UNDER_VALGRIND") != NULL) {
    show_doubles(infinity_cases, infinity_count);
  } else {
    show_long_doubles(infinity_cases, infinity_count);
  }
}

/**
 * Compare arrays with a tolerance.
 */
static void show_arrays(void) {
  const double numbers[] = {1, 2, NAN};
  const double same_numbers[] = {1, 2, NAN};
  const double close_numbers[] = {1.5, 1.5, NAN};
  const double other_numbers[] = {1, 2.75, 3};
  const double first_numbers[] = {4, 2, NAN};
  const struct array_case cases[] = {
    {"the same numbers", numbers, same_numbers, 3, 0},
    {"the same array twice", numbers, numbers, 3, 0},
    {"two parts of one array", numbers, &numbers[1], 1, 1},
    {"each one within the tolerance", close_numbers, numbers, 3, 0.5},
    {"the first of two differences", other_numbers, numbers, 3, 0.5},
    {"a difference behind the end", other_numbers, numbers, 1, 0.5},
    {"a difference in the first number", first_numbers, numbers, 3, 0.5},
    {"a difference in the last number", numbers, other_numbers, 3, 0.75},
    {"nothing to check", NULL, numbers, 3, 0},
    {"nothing expected", numbers, NULL, 3, 0},
    {"no numbers", numbers, numbers, 0, 0},
    {"a negative tolerance", numbers, same_numbers, 3, -0.5},
    {NULL, numbers, same_numbers, 3, 0},
  };
  printf("\nunit_test_array()\n");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    int result = unit_test_array(cases[i].name, cases[i].actual, cases[i].expected, cases[i].count, cases[i].tolerance);
    show(result);
  }
}

/**
 * Compare the bits of arrays of doubles.
 */
static void show_identical(void) {
  const double numbers[] = {0.0, 1, NAN};
  const double same_numbers[] = {0.0, 1, NAN};
  const double other_numbers[] = {0.0, 1 + DBL_EPSILON, 2};
  const double signs[] = {-0.0, 1, -NAN};
  const struct array_case cases[] = {
    {"the same bits", numbers, same_numbers, 3, 0},
    {"the same array twice", numbers, numbers, 3, 0},
    {"the first of two differences", numbers, other_numbers, 3, 0},
    {"a difference behind the end", numbers, other_numbers, 1, 0},
    {"0.0 and -0.0", numbers, signs, 3, 0},
    {"not a number, with two signs", &numbers[1], &signs[1], 2, 0},
    {"no first array", NULL, numbers, 3, 0},
    {"no second array", numbers, NULL, 3, 0},
    {"no numbers", numbers, numbers, 0, 0},
    {NULL, numbers, same_numbers, 3, 0},
  };
  printf("\nunit_test_identical()\n");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    int result = unit_test_identical(cases[i].name, cases[i].actual, cases[i].expected, cases[i].count);
    show(result);
  }
}

/**
 * Compare the bits of arrays of floats.
 */
static void show_identical_floats(void) {
  const float numbers[] = {0.0F, 1, NAN};
  const float same_numbers[] = {0.0F, 1, NAN};
  const float other_numbers[] = {0.0F, 1 + FLT_EPSILON, 2};
  const float signs[] = {-0.0F, 1, -NAN};
  const struct float_array_case cases[] = {
    {"the same bits", numbers, same_numbers, 3},
    {"the same array twice", numbers, numbers, 3},
    {"the first of two differences", numbers, other_numbers, 3},
    {"a difference behind the end", numbers, other_numbers, 1},
    {"0.0 and -0.0", numbers, signs, 3},
    {"not a number, with two signs", &numbers[1], &signs[1], 2},
    {"no first array", NULL, numbers, 3},
    {"no second array", numbers, NULL, 3},
    {"no numbers", numbers, numbers, 0},
    {NULL, numbers, same_numbers, 3},
  };
  printf("\nunit_test_identicalf()\n");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    int result = unit_test_identicalf(cases[i].name, cases[i].first, cases[i].second, cases[i].count);
    show(result);
  }
}

/**
 * Compare texts with unit_test_text().
 *
 * @param const struct text_case *cases
 *   The texts.
 * @param size_t case_count
 *   How many cases there are.
 */
static void show_text_lines(const struct text_case *cases, size_t case_count) {
  printf("\nunit_test_text()\n");
  for (size_t i = 0; i < case_count; i++) {
    int result = unit_test_text(cases[i].name, cases[i].actual, cases[i].expected);
    show(result);
  }
}

/**
 * Compare the same texts with unit_test_stream_text(). The lines are the same too, but
 * where a text is missing.
 *
 * @param const struct text_case *cases
 *   The texts.
 * @param size_t case_count
 *   How many cases there are.
 */
static void show_stream_text_lines(const struct text_case *cases, size_t case_count) {
  printf("\nunit_test_stream_text()\n");
  for (size_t i = 0; i < case_count; i++) {
    const struct text_case *line = &cases[i];
    size_t actual_length = (line->actual == NULL) ? 0 : strlen(line->actual);
    size_t expected_length = (line->expected == NULL) ? 0 : strlen(line->expected);
    FILE *stream = unit_test_open_text(line->actual, actual_length);
    int result = unit_test_stream_text(line->name, stream, line->expected, expected_length);
    show(result);
    if (stream != NULL) {
      fclose(stream);
    }
  }
}

/**
 * Compare texts, as they are and in a stream.
 */
static void show_texts(void) {
  // Each group of ten has its own first letter: index 25 is the 5 of c.
  const char *exact = "a123456789b123456789c123456789d123456789e123456789f123456789";
  const char *one_more = "a123456789b123456789c123456789d123456789e123456789f123456789g";
  const char *early = "a123456789b123456789!123456789d123456789e123456789f123456789g123456789";
  const char *late = "a123456789b123456789c!23456789d123456789e123456789f123456789g123456789";
  const char *whole = "a123456789b123456789c123456789d123456789e123456789f123456789g123456789";
  const char *longer = "a123456789b123456789c123456789d123456789e123456789f123456789g123456789h123456789i123456789";
  const struct text_case cases[] = {
    {"the same text", "id,name", "id,name"},
    {"two empty texts", "", ""},
    {"no text, as expected", NULL, NULL},
    {"the first byte differs", "Id", "id"},
    {"the last byte differs", "id,name", "id,namf"},
    {"the text is longer", "id,name", "id"},
    {"the text is shorter", "id", "id,name"},
    {"an empty text", "", "id"},
    {"nothing was expected", "id", ""},
    {"no text", NULL, "NULL"},
    {"a text where none was expected", "NULL", NULL},
    {"bytes that can't be printed", "a\r\n\t\x1F\x7F\xC3\xBC ~", "a\n"},
    {"a line of 60 bytes is whole", exact, "a123456789b123456789c123456789d123456789e123456789f12345678"},
    {"one byte more is cut", one_more, "a"},
    {"the first byte of a long text differs", whole, "b"},
    {"a difference at index 20: both from their start", whole, early},
    {"a difference at index 21: both from index 1", whole, late},
    {"a long text that ends too early", whole, longer},
    {"a long text was expected", "a123456789b123456789c123456789", whole},
    {"a long text where a short one was expected", whole, "a123456789b123456789c123456789"},
    {NULL, "id", "id"},
  };
  size_t case_count = sizeof(cases) / sizeof(cases[0]);
  show_text_lines(cases, case_count);
  show_stream_text_lines(cases, case_count);
}

/**
 * Compare a text with streams that have a zero byte, that can't go back, or that can't be
 * read.
 */
static void show_special_stream_texts(void) {
  FILE *stream = unit_test_open_text("a\0b", 3);
  int result = unit_test_stream_text("a zero byte is a byte like any other", stream, "a\0c", 3);
  show(result);
  result = unit_test_stream_text("the same stream again, from its start", stream, "a\0b", 3);
  show(result);
  result = unit_test_stream_text("only the zero byte is too much", stream, "a", 1);
  show(result);
  fclose(stream);

  stream = unit_test_open_pipe("xabc", 4);
  fgetc(stream);
  result = unit_test_stream_text("a pipe is read from where it is", stream, "abd", 3);
  show(result);
  fclose(stream);

  // The read behind the text fails, so nobody knows what the stream has there.
  int writing_end = -1;
  stream = unit_test_open_unfinished_pipe("abc", 3, &writing_end);
  result = unit_test_stream_text("a read error behind the text", stream, "abc", 3);
  show(result);
  result = unit_test_stream_text("the stream that failed", stream, "", 0);
  show(result);
  fclose(stream);
  close(writing_end);
  stream = unit_test_open_unfinished_pipe("abc", 3, &writing_end);
  result = unit_test_stream_text("a read error behind the difference", stream, "axc", 3);
  show(result);
  fclose(stream);
  close(writing_end);

  // A folder can be opened, and fails when it is read.
  stream = fopen("/", "rb");
  result = unit_test_stream_text("a folder", stream, "", 0);
  show(result);
  fclose(stream);
}

/**
 * Compare streams.
 */
static void show_streams(void) {
  const struct stream_case cases[] = {
    {"the same bytes", "id\n1\n", 5, "id\n1\n", 5},
    {"the same single byte", "a", 1, "a", 1},
    {"a zero byte and the byte 0xFF inside", "a\0\xFF" "b", 4, "a\0\xFF" "b", 4},
    {"the first byte differs", "abc", 3, "xbc", 3},
    {"the last byte differs", "abc", 3, "ab\n", 3},
    {"a difference after a zero byte", "a\0b", 3, "a\0c", 3},
    {"a zero byte against an end", "a\0", 2, "a", 1},
    {"the byte 0xFF is not the end", "\xFF", 1, "", 0},
    {"the first stream ends first", "ab", 2, "abc", 3},
    {"the second stream ends first", "ab c", 4, "ab", 2},
    {"both are empty", "", 0, "", 0},
  };
  printf("\nunit_test_streams()\n");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    FILE *first = unit_test_open_text(cases[i].first, cases[i].first_length);
    FILE *second = unit_test_open_text(cases[i].second, cases[i].second_length);
    int result = unit_test_streams(cases[i].name, first, second);
    show(result);
    fclose(first);
    fclose(second);
  }
}

/**
 * Compare streams that were read before: a file goes back to its start, and a pipe goes on
 * from where it is.
 */
static void show_used_streams(void) {
  FILE *first = unit_test_open_text("abc", 3);
  FILE *second = unit_test_open_text("abd", 3);
  fgetc(first);
  fseek(second, 0, SEEK_END);
  int result = unit_test_streams("two files, from their start up to c and d", first, second);
  show(result);
  result = unit_test_streams("the same two files again", first, second);
  show(result);
  fclose(first);
  fclose(second);

  first = unit_test_open_pipe("xxabc", 5);
  second = unit_test_open_pipe("yabd", 4);
  fgetc(first);
  fgetc(first);
  fgetc(second);
  result = unit_test_streams("two pipes, from where they are up to c and d", first, second);
  show(result);
  result = unit_test_streams("both pipes are at their end now", first, second);
  show(result);
  fclose(first);
  fclose(second);
}

/**
 * Compare streams that can't be read, that failed before, or that are missing.
 */
static void show_refused_streams(void) {
  FILE *file = unit_test_open_text("abc", 3);
  // A folder can be opened, and fails when it is read.
  FILE *folder = fopen("/", "rb");
  int result = unit_test_streams("the first is a folder", folder, file);
  show(result);
  result = unit_test_streams("the first failed before", folder, file);
  show(result);
  result = unit_test_streams("the second failed before", file, folder);
  show(result);
  clearerr(folder);
  result = unit_test_streams("the second is a folder", file, folder);
  show(result);
  FILE *empty = unit_test_open_text("", 0);
  clearerr(folder);
  result = unit_test_streams("a folder and an empty file", folder, empty);
  show(result);
  result = unit_test_streams("no first stream", NULL, file);
  show(result);
  result = unit_test_streams("no second stream", file, NULL);
  show(result);
  // Read in turns, its bytes would be two times "ab".
  FILE *twice = unit_test_open_text("aabb", 4);
  result = unit_test_streams("the same stream twice", twice, twice);
  show(result);
  result = unit_test_streams(NULL, file, twice);
  show(result);
  fclose(file);
  fclose(folder);
  fclose(empty);
  fclose(twice);
}

/**
 * Count the blocks, without finding out how many there are.
 *
 * @param const void *context
 *   Not used.
 *
 * @return size_t
 *   Always SIZE_MAX.
 */
static size_t count_unknown_blocks(const void *context) {
  (void)context;
  return SIZE_MAX;
}

/**
 * The blocks that the groups of show_groups() say are in use.
 */
static size_t used_blocks = 5;

/**
 * A group whose checks pass, and that gives every block back.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_good_group(void) {
  printf("A good group runs.\n");
  return EXIT_SUCCESS;
}

/**
 * A group with a check that fails. It returns another number than EXIT_FAILURE.
 *
 * @return int
 *   -1.
 */
static int run_failing_group(void) {
  printf("A failing group runs.\n");
  return -1;
}

/**
 * A group that leaves two blocks.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_leaking_group(void) {
  used_blocks += 2;
  return EXIT_SUCCESS;
}

/**
 * A group with a check that fails, and that leaves a block.
 *
 * @return int
 *   EXIT_FAILURE.
 */
static int run_failing_and_leaking_group(void) {
  used_blocks++;
  return EXIT_FAILURE;
}

/**
 * A group that frees three blocks of somebody else.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_freeing_group(void) {
  used_blocks -= 3;
  return EXIT_SUCCESS;
}

/**
 * The file that a group leaves open, or that a group closes.
 */
static FILE *left_open_file = NULL;

/**
 * A group that opens a file and forgets to close it.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_file_leaving_group(void) {
  left_open_file = tmpfile();
  return EXIT_SUCCESS;
}

/**
 * A group that closes a file that was open before it.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
static int run_file_closing_group(void) {
  if (left_open_file != NULL) {
    fclose(left_open_file);
    left_open_file = NULL;
  }
  return EXIT_SUCCESS;
}

/**
 * Give the number that the caller keeps.
 *
 * @param const void *context
 *   The number, a size_t.
 *
 * @return size_t
 *   The number.
 */
static size_t count_blocks(const void *context) {
  const size_t *block_count = context;
  return *block_count;
}

/**
 * Run groups that pass and groups that fail, with and without a count of the blocks.
 */
static void show_groups(void) {
  printf("\nunit_test_run_groups()\n");
  const struct unit_test_group good_groups[] = {
    {"the first good group", run_good_group},
    {"the second good group", run_good_group}
  };
  int result = unit_test_run_groups(good_groups, 2, NULL, NULL);
  show(result);
  result = unit_test_run_groups(good_groups, 2, count_blocks, &used_blocks);
  show(result);
  result = unit_test_run_groups(good_groups, 1, NULL, NULL);
  show(result);

  // Each one behind a bad group still runs, and has only its own mistakes.
  const struct unit_test_group bad_groups[] = {
    {"it fails", run_failing_group},
    {"it leaves two blocks", run_leaking_group},
    {"it is good", run_good_group},
    {"it fails and leaves one", run_failing_and_leaking_group},
    {"it frees three", run_freeing_group},
    {"it is good again", run_good_group}
  };
  result = unit_test_run_groups(bad_groups, 6, count_blocks, &used_blocks);
  show(result);
  result = unit_test_run_groups(&bad_groups[1], 2, NULL, NULL);
  show(result);
  const struct unit_test_group last_groups[] = {
    {"it is good", run_good_group},
    {"the last one fails", run_failing_group}
  };
  result = unit_test_run_groups(last_groups, 2, NULL, NULL);
  show(result);

  // The file that one group leaves doesn't count for the group after it.
  const struct unit_test_group file_groups[] = {
    {"it leaves a file", run_file_leaving_group},
    {"it is good after a file", run_good_group}
  };
  result = unit_test_run_groups(file_groups, 2, count_blocks, &used_blocks);
  show(result);
  if (left_open_file != NULL) {
    fclose(left_open_file);
    left_open_file = NULL;
  }

  // A file opened before the group is closed by it.
  left_open_file = tmpfile();
  const struct unit_test_group closing_groups[] = {
    {"it closes a file", run_file_closing_group}
  };
  result = unit_test_run_groups(closing_groups, 1, NULL, NULL);
  show(result);

  // The two numbers are the same, and prove nothing.
  result = unit_test_run_groups(good_groups, 1, count_unknown_blocks, NULL);
  show(result);
}

/**
 * Run groups that are missing, or miss a part.
 */
static void show_refused_groups(void) {
  const struct unit_test_group groups[] = {
    {NULL, run_good_group},
    {"it has no function", NULL},
    {"it is good", run_good_group}
  };
  int result = unit_test_run_groups(NULL, 1, NULL, NULL);
  show(result);
  result = unit_test_run_groups(groups, 0, NULL, NULL);
  show(result);
  result = unit_test_run_groups(groups, 3, NULL, NULL);
  show(result);
}

/**
 * Take every text.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   Not used.
 *
 * @return int
 *   Always 0.
 */
static int accept_every_text(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  (void)context;
  return 0;
}

/**
 * The calls that a reader fails, counted from 1.
 */
struct failing_calls {
  /**
   * The first one.
   *
   * @var int first.
   */
  int first;

  /**
   * The last one.
   *
   * @var int last.
   */
  int last;

  /**
   * How many calls there were.
   *
   * @var int count.
   */
  int count;
};

/**
 * Take a text, or fail it, by the number of the call.
 *
 * @param const char *text
 *   The copy.
 * @param size_t length
 *   How many bytes it has.
 * @param void *context
 *   The struct failing_calls.
 *
 * @return int
 *   1 for the calls that fail; otherwise 0.
 */
static int fail_some_calls(const char *text, size_t length, void *context) {
  (void)text;
  (void)length;
  struct failing_calls *calls = context;
  calls->count++;
  return (calls->count >= calls->first) && (calls->count <= calls->last);
}

/**
 * The calls that fail for the text "abc", which has 34 copies: 3 shorter beginnings,
 * 8 replacements of each byte, 3 omissions, 3 duplications and the text as it is.
 */
static const struct failing_calls damaged_cases[] = {
  {1, 1, 0},    // Cut to nothing.
  {3, 3, 0},    // Cut to 2 bytes.
  {4, 11, 0},   // Each replacement of the first byte.
  {27, 27, 0},  // The last replacement of the last byte.
  {29, 29, 0},  // The middle byte left out.
  {33, 33, 0},  // The last byte twice.
  {34, 34, 0},  // The text as it is.
  {1, 10, 0},   // As many as there are lines for.
  {1, 11, 0},   // One more.
};

/**
 * Give a reader damaged copies of a text.
 */
static void show_damaged_texts(void) {
  printf("\nunit_test_damaged_texts()\n");
  int result = unit_test_damaged_texts("a CSV table", "id\n", 3, accept_every_text, NULL);
  show(result);
  for (size_t i = 0; i < sizeof(damaged_cases) / sizeof(damaged_cases[0]); i++) {
    struct failing_calls calls = damaged_cases[i];
    result = unit_test_damaged_texts("a CSV table", "abc", 3, fail_some_calls, &calls);
    show(result);
  }
  result = unit_test_damaged_texts(NULL, "ab", 2, accept_every_text, NULL);
  show(result);
  result = unit_test_damaged_texts("a CSV table", "ab", 2, NULL, NULL);
  show(result);
  result = unit_test_damaged_texts("a CSV table", NULL, 2, accept_every_text, NULL);
  show(result);
}

/**
 * Call every function that prints, also with what has to fail. The output is
 * compared with expected/failures.txt.
 *
 * @return int
 *   EXIT_SUCCESS.
 */
int main(void) {
  show_reports();
  show_values();
  show_arrays();
  show_identical();
  show_identical_floats();
  show_texts();
  show_special_stream_texts();
  show_streams();
  show_used_streams();
  show_refused_streams();
  show_groups();
  show_refused_groups();
  show_damaged_texts();
  return EXIT_SUCCESS;
}
